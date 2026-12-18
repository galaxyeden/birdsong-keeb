/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

#include <birdsong/display/display.h>
#include <birdsong/display/widgets/wpm_status.h>
#include <birdsong/events/wpm_state_changed.h>
#include <birdsong/events/event_manager.h>
#include <birdsong/sys/endpoints.h>
#include <birdsong/wpm.h>

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

struct wpm_status_state {
    uint8_t wpm;
};

struct wpm_status_state wpm_status_get_state(const birdsong_event_t *eh) {
    return (struct wpm_status_state){.wpm = birdsong_wpm_get_state()};
};

void set_wpm_symbol(lv_obj_t *label, struct wpm_status_state state) {
    char text[4] = {};

    LOG_DBG("WPM changed to %i", state.wpm);
    snprintf(text, sizeof(text), "%i", state.wpm);

    lv_label_set_text(label, text);
    lv_obj_align(label, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
}

void wpm_status_update_cb(struct wpm_status_state state) {
    struct birdsong_widget_wpm_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_wpm_symbol(widget->obj, state); }
}

BIRDSONG_DISPLAY_WIDGET_LISTENER(widget_wpm_status, struct wpm_status_state, wpm_status_update_cb,
                            wpm_status_get_state)
BIRDSONG_SUBSCRIPTION(widget_wpm_status, birdsong_wpm_state_changed);

int birdsong_widget_wpm_status_init(struct birdsong_widget_wpm_status *widget, lv_obj_t *parent) {
    widget->obj = lv_label_create(parent);
    lv_obj_align(widget->obj, LV_ALIGN_RIGHT_MID, 0, 0);

    sys_slist_append(&widgets, &widget->node);

    widget_wpm_status_init();
    return 0;
}

lv_obj_t *birdsong_widget_wpm_status_obj(struct birdsong_widget_wpm_status *widget) { return widget->obj; }
