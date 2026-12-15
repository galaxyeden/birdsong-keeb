/*
 * birdsong project keyboard activity state
 * Copyright (c) 2026 eden ariel and the birdsong team
 *
 * Based on ZMK, which was released under the MIT license
 * and can be found at https://github.com/zmkfirmware/zmk
 * and is Copyright (c) The ZMK Contributors
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <zephyr/device.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/poweroff.h>

#include <zephyr/logging/log.h>

#include <birdsong/events/event_manager.h>
#include <birdsong/events/activity_state_changed.h>
#include <birdsong/events/position_state_changed.h>
#include <birdsong/events/sensor_event.h>

#include <birdsong/pm.h>




static enum birdsong_activity_state activity_state;

static uint32_t activity_last_uptime;

#define MAX_IDLE_MS CONFIG_BIRDSONG_IDLE_TIMER

int raise_event(void) {
    return raise_birdsong_activity_state_changed(
        (struct birdsong_activity_state_changed){.state = activity_state});
}

int set_state(enum birdsong_activity_state state) {
    if (activity_state == state)
        return 0;

    activity_state = state;
    return raise_event();
}

enum birdsong_activity_state birdsong_activity_get_state(void) { return activity_state; }

static int note_activity(void) {
    activity_last_uptime = k_uptime_get();

    return set_state(BIRDSONG_ACTIVITY_ACTIVE);
}

static int activity_event_listener(const birdsong_event_t *eh) { return note_activity(); }

void activity_work_handler(struct k_work *work) {
    int32_t current = k_uptime_get();
    int32_t inactive_time = current - activity_last_uptime;
#if IS_ENABLED(CONFIG_ZMK_SLEEP)
    if (inactive_time > MAX_SLEEP_MS && !is_usb_power_present()) {
        // Put devices in suspend power mode before sleeping
        set_state(BIRDSONG_ACTIVITY_SLEEP);

        if (zmk_pm_suspend_devices() < 0) {
            LOG_ERR("Failed to suspend all the devices");
            zmk_pm_resume_devices();
            return;
        }

        sys_poweroff();
    } else
#endif /* IS_ENABLED(CONFIG_ZMK_SLEEP) */
        if (inactive_time > MAX_IDLE_MS) {
            set_state(BIRDSONG_ACTIVITY_IDLE);
        }
}

K_WORK_DEFINE(activity_work, activity_work_handler);

void activity_expiry_function(struct k_timer *_timer) { k_work_submit(&activity_work); }

K_TIMER_DEFINE(activity_timer, activity_expiry_function, NULL);

static int activity_init(void) {
    activity_last_uptime = k_uptime_get();

    k_timer_start(&activity_timer, K_SECONDS(1), K_SECONDS(1));
    return 0;
}

BIRDSONG_LISTENER(activity, activity_event_listener);
BIRDSONG_SUBSCRIPTION(activity, birdsong_position_state_changed);
BIRDSONG_SUBSCRIPTION(activity, birdsong_sensor_event);

#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)

static void note_activity_work_cb(struct k_work *_work) { note_activity(); }

K_WORK_DEFINE(note_activity_work, note_activity_work_cb);

static void activity_input_listener(struct input_event *ev, void *user_data) {
    k_work_submit(&note_activity_work);
}

INPUT_CALLBACK_DEFINE(NULL, activity_input_listener, NULL);

#endif

SYS_INIT(activity_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
