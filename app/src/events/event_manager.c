/*
 * birdsong project keyboard event manager
 * Copyright (c) 2026 eden ariel and the birdsong team
 *
 * Based on ZMK, which was released under the MIT license
 * and can be found at https://github.com/zmkfirmware/zmk
 * and is Copyright (c) The ZMK Contributors
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

#include <birdsong/events/event_manager.h>

extern struct birdsong_event_type *__event_type_start[];
extern struct birdsong_event_type *__event_type_end[];

extern struct birdsong_event_subscription __event_subscriptions_start[];
extern struct birdsong_event_subscription __event_subscriptions_end[];

int birdsong_event_manager_handle_from(birdsong_event_t *event, uint8_t start_index) {
    int ret = 0;
    uint8_t len = __event_subscriptions_end - __event_subscriptions_start;
    for (int i = start_index; i < len; i++) {
        struct birdsong_event_subscription *ev_sub = __event_subscriptions_start + i;
        if (ev_sub->event_type != event->event) {
            continue;
        }
        event->last_listener_index = i;
        ret = ev_sub->listener->callback(event);
        switch (ret) {
        case BIRDSONG_EV_EVENT_BUBBLE:
            continue;
        case BIRDSONG_EV_EVENT_HANDLED:
            LOG_DBG("Listener handled the event");
            return 0;
        case BIRDSONG_EV_EVENT_CAPTURED:
            LOG_DBG("Listener captured the event");
            return 0;
        default:
            LOG_DBG("Listener returned an error: %d", ret);
            return ret;
        }
    }

    return 0;
}

int birdsong_event_manager_raise(birdsong_event_t *event) { return birdsong_event_manager_handle_from(event, 0); }

int birdsong_event_manager_raise_after(birdsong_event_t *event, const struct birdsong_listener *listener) {
    uint8_t len = __event_subscriptions_end - __event_subscriptions_start;
    for (int i = 0; i < len; i++) {
        struct birdsong_event_subscription *ev_sub = __event_subscriptions_start + i;

        if (ev_sub->event_type == event->event && ev_sub->listener == listener) {
            return birdsong_event_manager_handle_from(event, i + 1);
        }
    }

    LOG_WRN("Unable to find where to raise this after event");

    return -EINVAL;
}

int birdsong_event_manager_raise_at(birdsong_event_t *event, const struct birdsong_listener *listener) {
    uint8_t len = __event_subscriptions_end - __event_subscriptions_start;
    for (int i = 0; i < len; i++) {
        struct birdsong_event_subscription *ev_sub = __event_subscriptions_start + i;

        if (ev_sub->event_type == event->event && ev_sub->listener == listener) {
            return birdsong_event_manager_handle_from(event, i);
        }
    }

    LOG_WRN("Unable to find where to raise this event");

    return -EINVAL;
}

int birdsong_event_manager_release(birdsong_event_t *event) {
    return birdsong_event_manager_handle_from(event, event->last_listener_index + 1);
}
