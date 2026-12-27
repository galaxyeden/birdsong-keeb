/*
 * Copyright (c) 2026 eden ariel and ember ana
 * birdsong battery widget for lvgl
 */
// clang-format Language: C

#pragma once

#include <lvgl.h>
#include <zephyr/kernel.h>

struct birdsong_battery_widget {
    sys_snode_t node;
    lv_obj_t *obj;
};

void birdbat_update_icon_callback(void);
int birdbat_widget_init(struct birdsong_battery_widget *widget, lv_obj_t *parent);
lv_obj_t *birdbat_widget_obj(struct birdsong_battery_widget *widget);
