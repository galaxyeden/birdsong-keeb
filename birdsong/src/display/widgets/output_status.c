/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/kernel.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

#include <birdsong/display/display.h>
#include <birdsong/display/widgets/output_status.h>
#include <birdsong/events/event_manager.h>
#include <birdsong/events/ble_active_profile_changed.h>
#include <birdsong/events/endpoint_changed.h>
#include <birdsong/usb/usb.h>
#include <birdsong/ble/ble.h>
#include <birdsong/sys/endpoints.h>

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

struct output_status_state {
    struct birdsong_endpoint_instance selected_endpoint;
    struct birdsong_endpoint_instance preferred_endpoint;
    bool active_profile_connected;
    bool active_profile_bonded;
};

static struct output_status_state get_state(const birdsong_event_t *_eh) {
    return (struct output_status_state){
        .selected_endpoint = birdsong_endpoint_get_selected(),
        .preferred_endpoint = birdsong_endpoint_get_preferred(),
        .active_profile_connected = birdsong_ble_active_profile_is_connected(),
        .active_profile_bonded = !birdsong_ble_active_profile_is_open(),
    };
}

static void set_status_symbol(lv_obj_t *label, struct output_status_state state) {
    char text[20] = {};

    struct birdsong_endpoint_instance endpoint = state.selected_endpoint;
    bool connected = endpoint.transport != BIRDSONG_TRANSPORT_NONE;

    // If we aren't connected, show what we're *trying* to connect to.
    if (!connected) {
        endpoint = state.preferred_endpoint;
    }

    switch (endpoint.transport) {
    case BIRDSONG_TRANSPORT_NONE:
        strcat(text, LV_SYMBOL_UPLOAD);
        break;

    case BIRDSONG_TRANSPORT_USB:
        strcat(text, LV_SYMBOL_USB);
        if (!connected) {
            strcat(text, " " LV_SYMBOL_UPLOAD);
        }
        break;

    case BIRDSONG_TRANSPORT_BLE:
        if (state.active_profile_bonded) {
            if (state.active_profile_connected) {
                snprintf(text, sizeof(text), LV_SYMBOL_RIGHT " %i " LV_SYMBOL_EYE_OPEN,
                         endpoint.ble.profile_index + 1);
            } else {
                snprintf(text, sizeof(text), LV_SYMBOL_RIGHT " %i " LV_SYMBOL_EYE_CLOSE,
                         endpoint.ble.profile_index + 1);
            }
        } else {
            snprintf(text, sizeof(text), LV_SYMBOL_RIGHT " %i " LV_SYMBOL_SETTINGS,
                     endpoint.ble.profile_index + 1);
        }
        break;
    }

    lv_label_set_text(label, text);
}

static void output_status_update_cb(struct output_status_state state) {
    struct birdsong_widget_output_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_status_symbol(widget->obj, state); }
}

BIRDSONG_DISPLAY_WIDGET_LISTENER(widget_output_status, struct output_status_state,
                            output_status_update_cb, get_state)
BIRDSONG_SUBSCRIPTION(widget_output_status, birdsong_endpoint_changed);
// We don't get an endpoint changed event when the active profile connects/disconnects
// but there wasn't another endpoint to switch from/to, so update on BLE events too.
#if defined(CONFIG_BIRDSONG_BLE)
BIRDSONG_SUBSCRIPTION(widget_output_status, birdsong_ble_active_profile_changed);
#endif

int birdsong_widget_output_status_init(struct birdsong_widget_output_status *widget, lv_obj_t *parent) {
    widget->obj = lv_label_create(parent);

    sys_slist_append(&widgets, &widget->node);

    widget_output_status_init();
    return 0;
}

lv_obj_t *birdsong_widget_output_status_obj(struct birdsong_widget_output_status *widget) {
    return widget->obj;
}
