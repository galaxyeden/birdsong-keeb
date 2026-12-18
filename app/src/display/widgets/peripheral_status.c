/*
 * Copyright (c) 2022 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/kernel.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

#include <birdsong/display/display.h>
#include <birdsong/display/widgets/peripheral_status.h>
#include <birdsong/events/event_manager.h>
#include <birdsong/split/bluetooth/peripheral.h>
#include <birdsong/events/split_peripheral_status_changed.h>

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

struct peripheral_status_state {
    bool connected;
};

static struct peripheral_status_state get_state(const birdsong_event_t *_eh) {
    return (struct peripheral_status_state){.connected = birdsong_split_bt_peripheral_is_connected()};
}

static void set_status_symbol(lv_obj_t *label, struct peripheral_status_state state) {
    const char *text =
        state.connected ? (LV_SYMBOL_WIFI " " LV_SYMBOL_OK) : (LV_SYMBOL_WIFI " " LV_SYMBOL_CLOSE);

    LOG_DBG("connected? %s", state.connected ? "true" : "false");
    lv_label_set_text(label, text);
}

static void output_status_update_cb(struct peripheral_status_state state) {
    struct birdsong_widget_peripheral_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_status_symbol(widget->obj, state); }
}

BIRDSONG_DISPLAY_WIDGET_LISTENER(widget_peripheral_status, struct peripheral_status_state,
                            output_status_update_cb, get_state)
BIRDSONG_SUBSCRIPTION(widget_peripheral_status, birdsong_split_peripheral_status_changed);

int birdsong_widget_peripheral_status_init(struct birdsong_widget_peripheral_status *widget,
                                      lv_obj_t *parent) {
    widget->obj = lv_label_create(parent);

    sys_slist_append(&widgets, &widget->node);

    widget_peripheral_status_init();
    return 0;
}

lv_obj_t *birdsong_widget_peripheral_status_obj(struct birdsong_widget_peripheral_status *widget) {
    return widget->obj;
}
