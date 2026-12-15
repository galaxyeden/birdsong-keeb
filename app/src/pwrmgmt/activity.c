/*
 * Copyright (c) 2026 eden ariel and ember ana
 * birdsong activity monitoring
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <birdsong/pwrmgmt/activity.h>
#include <birdsong/pwrmgmt/pm.h>

#include <zephyr/input/input.h>

#if IS_ENABLED(CONFIG_BIRDSONG_USB)
#include <birdsong/usb/usb.h>
#endif // IS_ENABLED(CONFIG_BIRDSONG_USB)

struct birdsong_activity_stats  birdsong_act_stats = {
    .last_update    = 0,
    .state          = BIRDSONG_ACTIVITY_BOOT,
};

struct birdsong_activity_stats* birds_act   = &birdsong_act_stats;

bool birdsong_usb_powered(void) {
#if IS_ENABLED(CONFIG_BIRDSONG_USB)
    return birdsong_usb_get_conn_state() != BIRDSONG_USB_CONN_NONE;
#else
    return false;
#endif // IS_ENABLED(CONFIG_BIRDSONG_USB)
}

static int activity_init(void) {
    birds_act->last_update = k_uptime_get();

    k_timer_start(&activity_timer, K_SECONDS(1), K_SECONDS(1));
    return 0;
}

BIRDSONG_LISTENER(activity, activity_event_listener);
BIRDSONG_SUBSCRIPTION(activity, birdsong_position_state_changed);
BIRDSONG_SUBSCRIPTION(activity, birdsong_sensor_event);

SYS_INIT(activity_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);