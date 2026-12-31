/*
 * Copyright (c) 2027 the birdsong team
 * birdsong power management states for stm32wba
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <birdsong.h>
#include <birdsong/ble/ble.h>
#include <birdsong/events/activity_state_changed.h>
#include <birdsong/events/event_manager.h>
#include <birdsong/pwrmgmt/pm.h>
#include <birdsong/pwrmgmt/states.h>
#if IS_ENABLED(CONFIG_BIRDSONG_USB)
#include <birdsong/usb/usb.h>
#endif  // IS_ENABLED(CONFIG_BIRDSONG_USB)

#include <zephyr/logging/log.h>
#include <zephyr/pm/device.h>
#include <zephyr/pm/device_runtime.h>
#include <zephyr/retention/bootmode.h>
#include <zephyr/retention/retention.h>
#include <zephyr/sys/poweroff.h>
#include <zephyr/sys/reboot.h>

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

extern struct birdsong_pwr_stats* bird_pwr;
extern struct k_work_q*           birdsong_workqueue_lowpri_work_q;

#if IS_ENABLED(CONFIG_BIRDSONG_BLE)

static void ble_mode_retry_handler(struct k_work* work);

static K_WORK_DELAYABLE_DEFINE(ble_mode_retry_work, ble_mode_retry_handler);

// when waking the radio, track targeted BLE mode – these variable are accessed
// from the workqueue
static enum birdsong_ble_mode ble_mode_target      = BLE_MODE_ACTIVE;
static uint8_t                ble_mode_retry_count = 0;

// activity events are only raised when the state changes, so if the transition
// fails, we need to catch it and retry – a failure will leave BLE disabled
// until the next state change
static void apply_ble_mode(void) {
  int err = birdsong_update_ble_mode(ble_mode_target);
  if (err == 0) {
    return;
  };
  if (ble_mode_retry_count > 3) {
    ble_mode_retry_count = 0;
    LOG_ERR("Bluetooth mode change failed too often, err: %d", err);
    return;
  };
  LOG_WRN("Bluetooth mode change to %d failed, err %d, retrying",
          ble_mode_target, err);
  err = k_work_reschedule_for_queue(birdsong_workqueue_lowpri_work_q,
                                    &ble_mode_retry_work,
                                    K_MSEC(BLE_MODE_RETRY_MSEC));
  if (err < 0) {
    LOG_ERR("failed to schedule Bluetooth mode retry, err: %d", err);
  };
  ble_mode_retry_count++;
};

static void ble_mode_retry_handler(struct k_work* work) { apply_ble_mode(); }

static void request_ble_mode(enum birdsong_ble_mode mode) {
  k_work_cancel_delayable(&ble_mode_retry_work);
  ble_mode_target      = mode;
  ble_mode_retry_count = 0;
  apply_ble_mode();
}
#endif  // IS_ENABLED(CONFIG_BIRDSONG_BLE)

void birdsong_state_fast_handler(struct k_work* work) {
  bird_pwr->pwr_state = PWR_STATE_HIGH;
#if IS_ENABLED(CONFIG_BIRDSONG_USB)
  birdsong_usb_wake();
#endif  // IS_ENABLED(CONFIG_BIRDSONG_USB)
#if IS_ENABLED(CONFIG_BIRDSONG_BLE)
  request_ble_mode(BLE_MODE_ACTIVE);
#endif  // IS_ENABLED(CONFIG_BIRDSONG_BLE)
};

void birdsong_state_balanced_handler(struct k_work* work) {
  bird_pwr->pwr_state = PWR_STATE_BALANCED;
#if IS_ENABLED(CONFIG_BIRDSONG_BLE)
  request_ble_mode(BLE_MODE_ACTIVE);
#endif  // IS_ENABLED(CONFIG_BIRDSONG_BLE)
};

void birdsong_state_slow_handler(struct k_work* work) {
  bird_pwr->pwr_state = PWR_STATE_LOW;
#if IS_ENABLED(CONFIG_BIRDSONG_BLE)
  request_ble_mode(BLE_MODE_IDLE);
#endif  // IS_ENABLED(CONFIG_BIRDSONG_BLE)
};

void birdsong_state_sleep_handler(struct k_work* work) {
  bird_pwr->pwr_state = PWR_STATE_SLEEP;
#if IS_ENABLED(CONFIG_BIRDSONG_BLE)
  request_ble_mode(BLE_MODE_SLEEP);
#endif  // IS_ENABLED(CONFIG_BIRDSONG_BLE)
};

void birdsong_state_off_handler(struct k_work* work) {
  bird_pwr->pwr_state = PWR_STATE_OFF;
#if IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
  int err;
  err = bootmode_clear();
  if (err < 0) {
    LOG_INF("failed to clear boot mode, err %d", err);
  };
#endif  // IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
};

void birdsong_state_reboop_handler(struct k_work* work) {
  bird_pwr->pwr_state = PWR_STATE_REBOOP;
#if IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
  int err;
  err = bootmode_clear();
  if (err < 0) {
    LOG_INF("failed to clear boot mode, err %d", err);
  };
#endif  // IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
  sys_reboot(SYS_REBOOT_WARM);
};

#if IS_ENABLED(CONFIG_BIRDSONG_CHARGER_PWR_CYCLE)
void birdsong_state_hw_reboop_handler(struct k_work* work) {
  bird_pwr->pwr_state = PWR_STATE_HW_REBOOP;
#if IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
  err = bootmode_clear();
  if (err < 0) {
    LOG_INF("failed to clear boot mode, err %d", ret);
  };
#endif  // IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
  LOG_WRN("charger doesn't support hardware power cycle, sending reboot cmd");
  sys_reboot(SYS_REBOOT_COLD);
  return;
};
#endif  // IS_ENABLED(CONFIG_BIRDSONG_CHARGER_PWR_CYCLE)

#if IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
void birdsong_state_booploader_handler(struct k_work* work) {
  bird_pwr->pwr_state = PWR_STATE_BOOPLOADER;
#if IS_ENABLED(CONFIG_BIRDSONG_BOOTLOADER_ADAFRUIT)
  int err             = bootmode_set(BOOT_MODE_ADAFRUIT_BOOTLOADER);
#else
  int err             = bootmode_set(BOOT_MODE_TYPE_BOOTLOADER);
#endif // IS_ENABLED(CONFIG_BIRDSONG_BOOTLOADER_ADAFRUIT)
  if (err < 0) {
    LOG_ERR("failed to set bootloader retention mode, err %d", err);
  } else {
    sys_reboot(SYS_REBOOT_WARM);
  };
};
#endif  // IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)

#if IS_ENABLED(CONFIG_BIRDSONG_CHARGER_SHIP)
void birdsong_state_ship_handler(struct k_work* work) {
  if(bird_pwr->pg) {
    LOG_WRN("power good, can't enter ship mode now");
  } else {
    LOG_INF("ship mode requested, powering off via charger");
    bird_pwr->pwr_state = PWR_STATE_SHIP;
    int err = birdsong_charger_ship(true);
    if(err) {
      LOG_ERR("charger ship mode failed, error: %d", err);
    };
  };
};
#endif  // IS_ENABLED(CONFIG_BIRDSONG_CHARGER_SHIP)

K_WORK_DEFINE(birdsong_state_fast_work, birdsong_state_fast_handler);
K_WORK_DEFINE(birdsong_state_balanced_work, birdsong_state_balanced_handler);
K_WORK_DEFINE(birdsong_state_slow_work, birdsong_state_slow_handler);
K_WORK_DEFINE(birdsong_state_sleep_work, birdsong_state_sleep_handler);
K_WORK_DEFINE(birdsong_state_off_work, birdsong_state_off_handler);
K_WORK_DEFINE(birdsong_state_reboop_work, birdsong_state_reboop_handler);
#if IS_ENABLED(CONFIG_BIRDSONG_CHARGER_PWR_CYCLE)
K_WORK_DEFINE(birdsong_state_hw_reboop_work, birdsong_state_hw_reboop_handler);
#endif  // IS_ENABLED(CONFIG_BIRDSONG_CHARGER_PWR_CYCLE)
#if IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
K_WORK_DEFINE(birdsong_state_booploader_work,
              birdsong_state_booploader_handler);
#endif  // IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
#if IS_ENABLED(CONFIG_BIRDSONG_CHARGER_SHIP)
K_WORK_DEFINE(birdsong_state_ship_work, birdsong_state_ship_handler);
#endif  // IS_ENABLED(CONFIG_BIRDSONG_CHARGER_SHIP)

int set_birdsong_pwrmgmt_state(enum birdsong_pwr_state state) {
  switch (state) {
    case PWR_STATE_HIGH:
      k_work_submit_to_queue(birdsong_workqueue_lowpri_work_q,
                             &birdsong_state_fast_work);
      break;
    case PWR_STATE_BALANCED:
      k_work_submit_to_queue(birdsong_workqueue_lowpri_work_q,
                             &birdsong_state_balanced_work);
      break;
    case PWR_STATE_LOW:
      k_work_submit_to_queue(birdsong_workqueue_lowpri_work_q,
                             &birdsong_state_slow_work);
      break;
    case PWR_STATE_SLEEP:
      k_work_submit_to_queue(birdsong_workqueue_lowpri_work_q,
                             &birdsong_state_sleep_work);
      break;
    case PWR_STATE_OFF:
      k_work_submit_to_queue(birdsong_workqueue_lowpri_work_q,
                             &birdsong_state_off_work);
      break;
    case PWR_STATE_REBOOP:
      k_work_submit_to_queue(birdsong_workqueue_lowpri_work_q,
                             &birdsong_state_reboop_work);
      break;
    case PWR_STATE_HW_REBOOP:
#if IS_ENABLED(CONFIG_BIRDSONG_CHARGER_PWR_CYCLE)
      k_work_submit_to_queue(birdsong_workqueue_lowpri_work_q,
                             &birdsong_state_hw_reboop_work);
      break;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_CHARGER_PWR_CYCLE)
      LOG_WRN(
          "charger doesn't support hardware power cycle, sending MCU reboot "
          "instead");
      k_work_submit_to_queue(birdsong_workqueue_lowpri_work_q,
                             &birdsong_state_reboop_work);
      break;
    case PWR_STATE_BOOPLOADER:
#if IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
      k_work_submit_to_queue(birdsong_workqueue_lowpri_work_q,
                             &birdsong_state_booploader_work);
      break;
#endif  // IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
      break;
    case PWR_STATE_SHIP:
#if IS_ENABLED(CONFIG_BIRDSONG_CHARGER_SHIP)
      k_work_submit_to_queue(birdsong_workqueue_lowpri_work_q,
                             &birdsong_state_ship_work);
#endif  // IS_ENABLED(CONFIG_BIRDSONG_CHARGER_SHIP)
      LOG_WRN("birdsong ship mode command not supported by charger");
      break;
    default:
      return -ENOTSUP;
  };
  return 0;
};

static int birdsong_states_activity_listener(const birdsong_event_t* eh) {
  const struct birdsong_activity_state_changed* ev =
      as_birdsong_activity_state_changed(eh);
  if (ev == NULL) {
    return BIRDSONG_EV_EVENT_BUBBLE;
  };
  switch (ev->state) {
    case BIRDSONG_ACTIVITY_ACTIVE:
      set_birdsong_pwrmgmt_state(PWR_STATE_HIGH);
      break;
    case BIRDSONG_ACTIVITY_IDLE:
      set_birdsong_pwrmgmt_state(PWR_STATE_LOW);
      break;
    case BIRDSONG_ACTIVITY_SLEEP:
      set_birdsong_pwrmgmt_state(PWR_STATE_SLEEP);
      break;
    default:
      break;
  };
  return BIRDSONG_EV_EVENT_BUBBLE;
};

BIRDSONG_LISTENER(birdsong_states, birdsong_states_activity_listener);
BIRDSONG_SUBSCRIPTION(birdsong_states, birdsong_activity_state_changed);
