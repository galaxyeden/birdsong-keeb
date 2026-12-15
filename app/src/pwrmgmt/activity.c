/*
* Copyright (c) 2026 eden ariel and ember ana
* birdsong activity monitoring
*
* SPDX-License-Identifier: EUPL-1.2
*/

#include <birdsong/pwrmgmt/activity.h>
#include <birdsong/pwrmgmt/pm.h>
#include <birdsong/events/event_manager.h>
#include <birdsong/events/activity_state_changed.h>
#include <birdsong/events/position_state_changed.h>
#include <birdsong/events/sensor_event.h>

#include <zephyr/input/input.h>
#include <zephyr/logging/log.h>

#if IS_ENABLED(CONFIG_BIRDSONG_USB)
#include <birdsong/usb/usb.h>
#endif // IS_ENABLED(CONFIG_BIRDSONG_USB)

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

struct birdsong_activity_stats  birdsong_act_stats = {
    .last_act_change    = 0,
    .state              = BIRDSONG_ACTIVITY_BOOT,
};

struct birdsong_activity_stats* birds_act   = &birdsong_act_stats;

bool birdsong_usb_powered(void) {
    #if IS_ENABLED(CONFIG_BIRDSONG_USB)
    return birdsong_usb_get_conn_state() != BIRDSONG_USB_CONN_NONE;
    #else
    return false;
    #endif // IS_ENABLED(CONFIG_BIRDSONG_USB)
}

int raise_event(void) {
    int ret;
    ret = raise_birdsong_activity_state_changed(
        (struct birdsong_activity_state_changed){.state = activity_state});
    return ;
}

int set_state(enum birdsong_activity_state state) {
    if (birds_act->state == state) {
        return 0;
    } else {
        birds_act->state = state;
    };
    return raise_event();
}

enum birdsong_activity_state birdsong_activity_get_state(void) {
    return birds_act->state; 
}

static int note_activity(void) {
    birds_act->last_act_time = k_uptime_get();
    return set_state(BIRDSONG_ACTIVITY_ACTIVE);
}

static int activity_event_listener(const birdsong_event_t *eh) { 
    return note_activity(); 
}

void activity_work_handler(struct k_work *work) {
    int64_t current = k_uptime_get();
    int64_t inactive_time = current - birds_act->last_act_time;
    // to-do: implement sleep, here's the ZMK code that did this:
    // if (inactive_time > MAX_SLEEP_MS && !is_usb_power_present()) {
    //     // Put devices in suspend power mode before sleeping
    //     set_state(BIRDSONG_ACTIVITY_SLEEP);
    
    //     if (zmk_pm_suspend_devices() < 0) {
    //         LOG_ERR("Failed to suspend all the devices");
    //         zmk_pm_resume_devices();
    //         return;
    //     }
    
    //     sys_poweroff();
    // } else
    if (inactive_time > MAX_IDLE_MS) {
        set_state(BIRDSONG_ACTIVITY_IDLE);
    }
}

K_WORK_DEFINE(activity_work, activity_work_handler);

void activity_expiry_function(struct k_timer *_timer) { k_work_submit(&activity_work); }

K_TIMER_DEFINE(activity_timer, activity_expiry_function, NULL);

static int activity_init(void) {
    birds_act->last_update = k_uptime_get();
    
    k_timer_start(&activity_timer, K_SECONDS(1), K_SECONDS(1));
    return 0;
}

#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)

static void note_activity_work_cb(struct k_work *_work) { note_activity(); }

K_WORK_DEFINE(note_activity_work, note_activity_work_cb);

static void activity_input_listener(struct input_event *ev, void *user_data) {
    k_work_submit(&note_activity_work);
}

INPUT_CALLBACK_DEFINE(NULL, activity_input_listener, NULL);

#endif

BIRDSONG_LISTENER(activity, activity_event_listener);
BIRDSONG_SUBSCRIPTION(activity, birdsong_position_state_changed);
BIRDSONG_SUBSCRIPTION(activity, birdsong_sensor_event);

SYS_INIT(activity_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);