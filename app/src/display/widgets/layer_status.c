/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

#include <birdsong/display/display.h>
#include <birdsong/display/widgets/layer_status.h>
#include <birdsong/events/layer_state_changed.h>
#include <birdsong/events/event_manager.h>
#include <birdsong/sys/endpoints.h>
#include <birdsong/input/keymap.h>

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

struct layer_status_state {
    birdsong_keymap_layer_index_t index;
    const char *label;
};

static void set_layer_symbol(lv_obj_t *label, struct layer_status_state state) {
    if (state.label == NULL || strlen(state.label) == 0) {
        char text[8] = {};

        snprintk(text, sizeof(text), "%i", state.index);

        lv_label_set_text(label, text);
    } else {
        char text[14] = {};

        snprintk(text, sizeof(text), "%s", state.label);

        lv_label_set_text(label, text);
    }
}

static void layer_status_update_cb(struct layer_status_state state) {
    struct birdsong_widget_layer_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_layer_symbol(widget->obj, state); }
}

static struct layer_status_state layer_status_get_state(const birdsong_event_t *eh) {
    birdsong_keymap_layer_index_t index = birdsong_keymap_highest_layer_active();
    return (struct layer_status_state){
        .index = index, .label = birdsong_keymap_layer_name(birdsong_keymap_layer_index_to_id(index))};
}

BIRDSONG_DISPLAY_WIDGET_LISTENER(widget_layer_status, struct layer_status_state, layer_status_update_cb,
                            layer_status_get_state)

BIRDSONG_SUBSCRIPTION(widget_layer_status, birdsong_layer_state_changed);

int birdsong_widget_layer_status_init(struct birdsong_widget_layer_status *widget, lv_obj_t *parent) {
    widget->obj = lv_label_create(parent);

    sys_slist_append(&widgets, &widget->node);

    widget_layer_status_init();
    return 0;
}

lv_obj_t *birdsong_widget_layer_status_obj(struct birdsong_widget_layer_status *widget) {
    return widget->obj;
}
