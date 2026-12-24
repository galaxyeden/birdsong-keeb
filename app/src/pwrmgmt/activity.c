/*
 * Copyright (c) 2026 eden ariel and ember ana
 * birdsong activity monitoring
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <birdsong/events/activity_state_changed.h>
#include <birdsong/events/event_manager.h>
#include <birdsong/events/position_state_changed.h>
#include <birdsong/events/sensor_event.h>
#include <birdsong/pwrmgmt/activity.h>
#include <birdsong/pwrmgmt/pm.h>
#include <birdsong/pwrmgmt/states.h>

#include <zephyr/input/input.h>
#include <zephyr/logging/log.h>

#include <birdsong/ble/ble.h>
#if IS_ENABLED(CONFIG_BT_STM32WBA)
#include <birdsong/ble/stm32wba_quirks.h>
#endif  // IS_ENABLED(CONFIG_BT_STM32WBA)
#if IS_ENABLED(CONFIG_BIRDSONG_USB)
#include <birdsong/usb/usb.h>
#endif  // IS_ENABLED(CONFIG_BIRDSONG_USB)

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

extern struct birdsong_pwr_stats*  bird_pwr;
extern struct birdsong_ble_status* birds_ble;
extern struct k_work_q *birdsong_main_work_q;

#if IS_ENABLED(CONFIG_BT_STM32WBA)
extern atomic_t birds_wba_quirks_flags;
#endif  // IS_ENABLED(CONFIG_BT_STM32WBA)

bool birdsong_usb_powered(void) {
#if IS_ENABLED(CONFIG_BIRDSONG_USB)
  return birdsong_usb_get_conn_state() != BIRDSONG_USB_CONN_NONE;
#else
  return false;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_USB)
}

int raise_event(void) {
  int ret;
  ret = raise_birdsong_activity_state_changed(
      (struct birdsong_activity_state_changed){.state = bird_pwr->act_state});
  return ret;
}

int set_state(enum birdsong_activity_state state) {
  if (bird_pwr->act_state == state) {
    return 0;
  } else {
    bird_pwr->act_state = state;
  };
  return raise_event();
}

enum birdsong_activity_state birdsong_activity_get_state(void) {
  return bird_pwr->act_state;
}

static void activity_expiry_function(struct k_timer* _timer);

K_TIMER_DEFINE(activity_timer, activity_expiry_function, NULL);

static void start_activity_timer(void) {
  k_timer_start(&activity_timer, K_MSEC(CONFIG_BIRDSONG_ACTIVITY_CHECKIN_MSEC),
                K_MSEC(CONFIG_BIRDSONG_ACTIVITY_CHECKIN_MSEC));
}

static int note_activity(void) {
  bird_pwr->last_act_time = k_uptime_get();
  int ret                 = set_state(BIRDSONG_ACTIVITY_ACTIVE);

  // restart timer for new activity if stopped
  if (k_timer_remaining_get(&activity_timer) == 0) {
    start_activity_timer();
  }
  return ret;
}

static int activity_event_listener(const birdsong_event_t* eh) {
  return note_activity();
}

void activity_work_handler(struct k_work* work) {
  int64_t current       = k_uptime_get();
  int64_t inactive_time = current - bird_pwr->last_act_time;

  if (inactive_time > BIRDSONG_SLEEP_TIME_MSEC) {
    set_state(BIRDSONG_ACTIVITY_SLEEP);
  } else if (inactive_time > BIRDSONG_IDLE_TIME_MSEC) {
    set_state(BIRDSONG_ACTIVITY_IDLE);
  }
#if IS_ENABLED(CONFIG_BT_STM32WBA)
  if ((inactive_time > LATENCY_QUIRK_MODE_MSEC) &&
      !atomic_test_bit(&birds_wba_quirks_flags, BIRDS_WBA_LATENCY_BIT)) {
    int err;
    err = wba_peripheral_latency_mode(true);
    if (err) {
      LOG_ERR("Failed to set stm32wba latency, err: %d", err);
    };
  };
  // nothing is left to check until the next activity, so stop the timer
  if (bird_pwr->act_state == BIRDSONG_ACTIVITY_SLEEP &&
      atomic_test_bit(&birds_wba_quirks_flags, BIRDS_WBA_LATENCY_BIT)) {
    k_timer_stop(&activity_timer);
  };
#else
  if (bird_pwr->act_state == BIRDSONG_ACTIVITY_SLEEP) {
    k_timer_stop(&activity_timer);
  };
#endif  // IS_ENABLED(CONFIG_BT_STM32WBA)
}

K_WORK_DEFINE(activity_work, activity_work_handler);

static void activity_expiry_function(struct k_timer* _timer) {
  k_work_submit_to_queue(birdsong_main_work_q, &activity_work);
}

static int activity_init(void) {
  bird_pwr->last_act_time = k_uptime_get();

  start_activity_timer();
  return 0;
}

#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)

static void note_activity_work_cb(struct k_work* _work) { note_activity(); }

K_WORK_DEFINE(note_activity_work, note_activity_work_cb);

static void activity_input_listener(struct input_event* ev, void* user_data) {
  k_work_submit_to_queue(birdsong_main_work_q, &note_activity_work);
}

INPUT_CALLBACK_DEFINE(NULL, activity_input_listener, NULL);

#endif

BIRDSONG_LISTENER(activity, activity_event_listener);
BIRDSONG_SUBSCRIPTION(activity, birdsong_position_state_changed);
BIRDSONG_SUBSCRIPTION(activity, birdsong_sensor_event);

SYS_INIT(activity_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);