/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/kernel.h>
#include <zephyr/init.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

#include <zephyr/drivers/display.h>
#include <zephyr/drivers/led.h>
#include <lvgl.h>

#include "theme.h"

#include <birdsong/events/event_manager.h>
#include <birdsong/events/activity_state_changed.h>
#include <birdsong/display/status_screen.h>

static const struct device *display = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));

#if DT_HAS_CHOSEN(birdsong_display_led)

static const struct device *display_led = DEVICE_DT_GET(DT_PARENT(DT_CHOSEN(birdsong_display_led)));
static const uint8_t display_led_idx = DT_NODE_CHILD_IDX(DT_CHOSEN(birdsong_display_led));

#endif

static bool initialized = false;

static lv_obj_t *screen;

__attribute__((weak)) lv_obj_t *birdsong_display_status_screen() { return NULL; }

void display_tick_cb(struct k_work *work) { lv_task_handler(); }

K_WORK_DEFINE(display_tick_work, display_tick_cb);

#if IS_ENABLED(CONFIG_BIRDSONG_DISPLAY_WORK_QUEUE_DEDICATED)

K_THREAD_STACK_DEFINE(display_work_stack_area, CONFIG_BIRDSONG_DISPLAY_DEDICATED_THREAD_STACK_SIZE);

static struct k_work_q display_work_q;

#endif

struct k_work_q *birdsong_display_work_q() {
#if IS_ENABLED(CONFIG_BIRDSONG_DISPLAY_WORK_QUEUE_DEDICATED)
    return &display_work_q;
#else
    return &k_sys_work_q;
#endif
}

void display_timer_cb() { k_work_submit_to_queue(birdsong_display_work_q(), &display_tick_work); }

K_TIMER_DEFINE(display_timer, display_timer_cb, NULL);

void unblank_display_cb(struct k_work *work) {
#if DT_HAS_CHOSEN(birdsong_display_led)
    led_on(display_led, display_led_idx);
#endif
    display_blanking_off(display);
#if !IS_ENABLED(CONFIG_ARCH_POSIX)
    k_timer_start(&display_timer, K_MSEC(CONFIG_BIRDSONG_DISPLAY_TICK_PERIOD_MS),
                  K_MSEC(CONFIG_BIRDSONG_DISPLAY_TICK_PERIOD_MS));
#endif // !IS_ENABLED(CONFIG_ARCH_POSIX)
}

#if IS_ENABLED(CONFIG_BIRDSONG_DISPLAY_BLANK_ON_IDLE)

void blank_display_cb(struct k_work *work) {
#if !IS_ENABLED(CONFIG_ARCH_POSIX)
    k_timer_stop(&display_timer);
#endif // !IS_ENABLED(CONFIG_ARCH_POSIX)
    display_blanking_on(display);
#if DT_HAS_CHOSEN(birdsong_display_led)
    led_off(display_led, display_led_idx);
#endif
}
K_WORK_DEFINE(blank_display_work, blank_display_cb);
K_WORK_DEFINE(unblank_display_work, unblank_display_cb);

static void start_display_updates() {
    if (display == NULL) {
        return;
    }

    k_work_submit_to_queue(birdsong_display_work_q(), &unblank_display_work);
}

static void stop_display_updates() {
    if (display == NULL) {
        return;
    }

    k_work_submit_to_queue(birdsong_display_work_q(), &blank_display_work);
}

#endif

int birdsong_display_is_initialized() { return initialized; }

static void initialize_theme() {
#if IS_ENABLED(CONFIG_LV_USE_THEME_MONO)
    lv_disp_t *disp = lv_disp_get_default();
    lv_theme_t *theme =
        lv_theme_mono_init(disp, IS_ENABLED(CONFIG_BIRDSONG_DISPLAY_INVERT), CONFIG_LV_FONT_DEFAULT,
                           CONFIG_BIRDSONG_LV_FONT_DEFAULT_SMALL, CONFIG_LV_FONT_DEFAULT);

    lv_display_set_theme(disp, theme);
#endif // CONFIG_LV_USE_THEME_MONO
}

void initialize_display(struct k_work *work) {
    LOG_DBG("");

    if (!device_is_ready(display)) {
        LOG_ERR("Failed to find display device");
        return;
    }

    initialized = true;

    initialize_theme();

    screen = birdsong_display_status_screen();

    if (screen == NULL) {
        LOG_ERR("No status screen provided");
        return;
    }

    lv_scr_load(screen);

    unblank_display_cb(work);
}

K_WORK_DEFINE(init_work, initialize_display);

int birdsong_display_init() {
#if IS_ENABLED(CONFIG_BIRDSONG_DISPLAY_WORK_QUEUE_DEDICATED)
    struct k_work_queue_config config = {
#if IS_ENABLED(CONFIG_THREAD_NAME)
        .name = "display queue",
#endif
    };
    k_work_queue_start(&display_work_q, display_work_stack_area,
                       K_THREAD_STACK_SIZEOF(display_work_stack_area),
                       CONFIG_BIRDSONG_DISPLAY_DEDICATED_THREAD_PRIORITY, &config);
#endif

#if IS_ENABLED(CONFIG_ARCH_POSIX)
    initialize_display(NULL);
#else
    k_work_submit_to_queue(birdsong_display_work_q(), &init_work);
#endif

    LOG_DBG("");
    return 0;
}

#if IS_ENABLED(CONFIG_BIRDSONG_DISPLAY_BLANK_ON_IDLE)
int display_event_handler(const birdsong_event_t *eh) {
    struct birdsong_activity_state_changed *ev = as_birdsong_activity_state_changed(eh);
    if (ev == NULL) {
        return -ENOTSUP;
    }

    switch (ev->state) {
    case BIRDSONG_ACTIVITY_ACTIVE:
        start_display_updates();
        break;
    case BIRDSONG_ACTIVITY_IDLE:
    case BIRDSONG_ACTIVITY_SLEEP:
        stop_display_updates();
        break;
    default:
        LOG_WRN("Unhandled activity state: %d", ev->state);
        return -EINVAL;
    }
    return 0;
}

BIRDSONG_LISTENER(display, display_event_handler);
BIRDSONG_SUBSCRIPTION(display, birdsong_activity_state_changed);

#endif /* IS_ENABLED(CONFIG_BIRDSONG_DISPLAY_BLANK_ON_IDLE) */
