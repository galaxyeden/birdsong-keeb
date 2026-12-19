/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

// clang-format Language: C

#pragma once

#include <lvgl.h>
#include <zephyr/kernel.h>

struct birdsong_widget_battery_status {
    sys_snode_t node;
    lv_obj_t *obj;
};

int birdsong_widget_battery_status_init(struct birdsong_widget_battery_status *widget, lv_obj_t *parent);
lv_obj_t *birdsong_widget_battery_status_obj(struct birdsong_widget_battery_status *widget);