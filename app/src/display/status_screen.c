/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <birdsong/display/widgets/output_status.h>
#include <birdsong/display/widgets/peripheral_status.h>
#include <birdsong/display/widgets/battery_status.h>
#include <birdsong/display/widgets/layer_status.h>
#include <birdsong/display/widgets/wpm_status.h>
#include <birdsong/display/status_screen.h>

#if IS_ENABLED(CONFIG_BIRDSONG_DISPLAY_BATTERY)
#include <birdbat_widget.h>
#endif // IS_ENABLED(CONFIG_BIRDSONG_DISPLAY_BATTERY)

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

#if IS_ENABLED(CONFIG_BIRDSONG_WIDGET_BATTERY_STATUS)
static struct birdsong_widget_battery_status battery_status_widget;
#endif

#if IS_ENABLED(CONFIG_BIRDSONG_WIDGET_OUTPUT_STATUS)
static struct birdsong_widget_output_status output_status_widget;
#endif

#if IS_ENABLED(CONFIG_BIRDSONG_WIDGET_PERIPHERAL_STATUS)
static struct birdsong_widget_peripheral_status peripheral_status_widget;
#endif

#if IS_ENABLED(CONFIG_BIRDSONG_WIDGET_LAYER_STATUS)
static struct birdsong_widget_layer_status layer_status_widget;
#endif

#if IS_ENABLED(CONFIG_BIRDSONG_WIDGET_WPM_STATUS)
static struct birdsong_widget_wpm_status wpm_status_widget;
#endif

#if IS_ENABLED(CONFIG_BIRDSONG_DISPLAY_BATTERY)
static struct birdsong_battery_widget birdbat_widget;
#endif // IS_ENABLED(CONFIG_BIRDSONG_DISPLAY_BATTERY)

#if IS_ENABLED(CONFIG_BOARD_COQUETTE)
extern const lv_image_dsc_t cq_background;
#endif // IS_ENABLED(CONFIG_BOARD_COQUETTE)

lv_obj_t *birdsong_display_status_screen() {
    lv_obj_t *screen;
    screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_img_src(screen, &cq_background, 0);
#if IS_ENABLED(CONFIG_BIRDSONG_WIDGET_BATTERY_STATUS)
    birdsong_widget_battery_status_init(&battery_status_widget, screen);
    lv_obj_align(birdsong_widget_battery_status_obj(&battery_status_widget), LV_ALIGN_TOP_RIGHT, 0, 0);
#endif

#if IS_ENABLED(CONFIG_BIRDSONG_WIDGET_OUTPUT_STATUS)
    birdsong_widget_output_status_init(&output_status_widget, screen);
    lv_obj_align(birdsong_widget_output_status_obj(&output_status_widget), LV_ALIGN_TOP_LEFT, 0, 0);
#endif

#if IS_ENABLED(CONFIG_BIRDSONG_WIDGET_PERIPHERAL_STATUS)
    birdsong_widget_peripheral_status_init(&peripheral_status_widget, screen);
    lv_obj_align(birdsong_widget_peripheral_status_obj(&peripheral_status_widget), LV_ALIGN_TOP_LEFT, 0,
                 0);
#endif

#if IS_ENABLED(CONFIG_BIRDSONG_WIDGET_LAYER_STATUS)
    birdsong_widget_layer_status_init(&layer_status_widget, screen);
    lv_obj_set_style_text_font(birdsong_widget_layer_status_obj(&layer_status_widget),
                               lv_theme_get_font_small(screen), LV_PART_MAIN);
    lv_obj_align(birdsong_widget_layer_status_obj(&layer_status_widget), LV_ALIGN_BOTTOM_RIGHT, 0, 0);
#endif

#if IS_ENABLED(CONFIG_BIRDSONG_WIDGET_WPM_STATUS)
    birdsong_widget_wpm_status_init(&wpm_status_widget, screen);
    lv_obj_align(birdsong_widget_wpm_status_obj(&wpm_status_widget), LV_ALIGN_BOTTOM_RIGHT, 0, 0);
#endif

#if IS_ENABLED(CONFIG_BIRDSONG_DISPLAY_BATTERY)
    birdbat_widget_init(&birdbat_widget, screen);
    lv_obj_align(birdbat_widget_obj(&birdbat_widget), LV_ALIGN_TOP_RIGHT, 0, 0);
#endif // IS_ENABLED(CONFIG_BIRDSONG_DISPLAY_BATTERY)
    return screen;
}
