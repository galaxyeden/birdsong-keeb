/*
 * Copyright (c) 2026 eden ariel and ember ana
 * birdsong power management
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <birdsong.h>
#include <birdsong/events/activity_state_changed.h>
#include <birdsong/pwrmgmt/activity.h>
#include <birdsong/pwrmgmt/battery.h>
#include <birdsong/pwrmgmt/pm.h>
#include <birdsong/pwrmgmt/states.h>

#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/bluetooth/services/bas.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/init.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/pm/device.h>
#include <zephyr/pm/device_runtime.h>
#include <zephyr/sys/util.h>
#include <zephyr/usb/usbd.h>

#if IS_ENABLED(CONFIG_SOC_NRF5340_CPUAPP)
#include <nrfx_clock_hfclk.h>
#endif  // IS_ENABLED(CONFIG_SOC_NRF5340_CPUAPP)

#if IS_ENABLED(CONFIG_CHARGER_BQ25186_BIRDSONG)
#include <charger/bq25186_birdsong.h>
#endif  // IS_ENABLED(CONFIG_CHARGER_BQ25186_BIRDSONG)

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

extern struct k_work_q *birdsong_main_work_q;

// we get the argb gpio power domain so we can ensure usage is at zero – this it
// a temp workaround until we get proper tracking and power management in the
// new fireflies RGB code
#if DT_HAS_CHOSEN(skji_fireflies_argb_pwr)
#if DT_NODE_HAS_STATUS_OKAY(DT_CHOSEN(skji_fireflies_argb_pwr))
static const struct device* argb_pwr =
    DEVICE_DT_GET(DT_CHOSEN(skji_fireflies_argb_pwr));
#endif  // DT_NODE_HAS_STATUS_OKAY(DT_CHOSEN(skji_fireflies_argb_pwr))
#endif  // DT_HAS_CHOSEN(skji_fireflies_argb_pwr)

#if DT_HAS_CHOSEN(skji_charger)
#if DT_NODE_HAS_STATUS_OKAY(DT_CHOSEN(skji_charger))
static const struct device* const chgdev =
    DEVICE_DT_GET(DT_CHOSEN(skji_charger));
#if DT_NODE_HAS_COMPAT(DT_CHOSEN(skji_charger), ti_bq25186_birdsong)
#define CHARGER_IS_BIRDSONG_BQ25186 true
extern struct bq25186_device_status* chg_stat;
#endif  // DT_NODE_HAS_COMPAT(DT_CHOSEN(skji_charger), ti_bq25186_birdsong)
#endif  // DT_NODE_HAS_STATUS_OKAY(DT_CHOSEN(skji_charger))
#else
static const struct device* const cqbtns = DEVICE_DT_GET(DT_NODELABEL(buttons));
#endif  // DT_HAS_CHOSEN(skji_charger)

// #if DT_HAS_CHOSEN(skji_birdsong_keeb_matrix)
// static const struct device* keeb =
//     DEVICE_DT_GET(DT_CHOSEN(skji_birdsong_keeb_matrix));
// #endif  // DT_HAS_CHOSEN(skji_birdsong_keeb_matrix)

struct birdsong_pwr_stats birdsong_pwr_stats = {
    .last_act_time       = 0,
    .last_battery_update = 0,
    .indicator           = BATTERY_EMPTY,
    .bat_percent         = 0,
    .mv                  = 0,
    .pg                  = false,
    .eepy                = false,
    .ble_mode            = BLE_MODE_ACTIVE,
    .pwr_state           = PWR_STATE_HIGH,
    .act_state           = BIRDSONG_ACTIVITY_ACTIVE,
};

struct birdsong_pwr_stats* bird_pwr = &birdsong_pwr_stats;

/* handler for software wake, which isn't yet complete but
 * which can currently clear pending ship mode operations
 */
void birdsong_morning_handler(struct k_work* work) {
// currently you will need a reboot to start but this clears ship en
#if IS_ENABLED(CONFIG_BIRDSONG_CHARGER_SHIP) // remove any pending ship mode ops on charger
  int err = birdsong_charger_ship(false);
  if(err < 0) {
    LOG_ERR("ship mode clear failed, error: %d", err);
  };
#endif // IS_ENABLED(CONFIG_BIRDSONG_CHARGER_SHIP)
};
K_WORK_DEFINE(birdsong_morning_work, birdsong_morning_handler);

static void bird_pwr_callback(struct input_event* evt, void* user_data) {
  int ret;
  ARG_UNUSED(user_data);
  if (evt->type != INPUT_EV_KEY) {
    return;
  }
  switch (evt->code) {
    case INPUT_KEY_SLEEP:
      if (evt->value) {
        ret = set_birdsong_pwrmgmt_state(PWR_STATE_SHIP);
        if (ret < 0) {
          LOG_ERR("power command failed");
        };
      };
      break;
    case INPUT_KEY_COFFEE:
      if (evt->value) {
        ret = set_birdsong_pwrmgmt_state(PWR_STATE_BOOPLOADER);
        if (ret < 0) {
          LOG_ERR("booploader failed");
        };
      };
      break;
    case INPUT_KEY_SYSRQ:
#if IS_ENABLED(CONFIG_BIRDSONG_BATTERY)
      if (evt->value) {
        birdsong_battery_checkin();
      }
      break;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_BATTERY)
      LOG_INF("battery not present, battery update skipped");
      break;
    default:
      LOG_INF("unsupported input event for birdsong pwrmgmt");
      break;
  };
};

#if DT_HAS_CHOSEN(skji_charger)
INPUT_CALLBACK_DEFINE(chgdev, bird_pwr_callback, NULL);
#elif IS_ENABLED(CONFIG_BOARD_COQUETTE)
INPUT_CALLBACK_DEFINE(cqbtns, bird_pwr_callback, NULL);
#endif  // DT_HAS_CHOSEN(skji_charger)

static int birdsong_pwrmgmt_init(void) {
#if DT_HAS_CHOSEN(skji_fireflies_argb_pwr)
  int ret;
  ret = pm_device_runtime_put(argb_pwr);
  if (ret < 0 && ret != -EALREADY) {
    LOG_ERR_PM_DEVICE_RUNTIME_PUT(argb_pwr, ret);
  };
#endif  // DT_HAS_CHOSEN(skji_fireflies_argb_pwr)
#if DT_HAS_CHOSEN(skji_charger)
  k_work_submit_to_queue(birdsong_main_work_q,
                         &birdsong_morning_work);
#endif  // DT_HAS_CHOSEN(skji_charger)

  return 0;
};

SYS_INIT(birdsong_pwrmgmt_init, APPLICATION, CONFIG_BIRDSONG_PWRMGMT_INIT_PRIO);
