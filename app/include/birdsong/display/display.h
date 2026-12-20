/*
 * birdsong project keyboard firmware
 * Copyright (c) 2026 eden ariel and the birdsong team
 *
 * Based on ZMK, which was released under the MIT license
 * and can be found at https://github.com/zmkfirmware/zmk
 * and is Copyright (c) The ZMK Contributors
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

// clang-format Language: C

/** @file display.h
 *  @brief Display functions and macros.
 */

#pragma once

struct k_work_q *birdsong_display_work_q(void);

bool birdsong_display_is_initialized(void);
int birdsong_display_init(void);

/**
 * @brief Macro to define a ZMK event listener that handles the thread safety of fetching
 * the necessary state from the system work queue context, invoking a work callback
 * in the display queue context, and properly accessing that state safely when performing
 * display/LVGL updates.
 *
 * @param listener THe ZMK Event manager listener name.
 * @param state_type The struct/enum type used to store/transfer state.
 * @param cb The callback to invoke in the display queue context to update the UI. Should be `void
 * func(state_type)` signature.
 * @param state_func The callback function to invoke to fetch the updated state from ZMK core.
 * Should be `state type func(const birdsong_event_t *eh)` signature.
 * @retval listener##_init Generates a function `listener##_init` that should be called by the
 * widget once ready to be updated.
 **/
#define BIRDSONG_DISPLAY_WIDGET_LISTENER(listener, state_type, cb, state_func)                          \
    K_MUTEX_DEFINE(listener##_mutex);                                                              \
    static state_type __##listener##_state;                                                        \
    static state_type listener##_get_local_state() {                                               \
        k_mutex_lock(&listener##_mutex, K_FOREVER);                                                \
        state_type copy = __##listener##_state;                                                    \
        k_mutex_unlock(&listener##_mutex);                                                         \
        return copy;                                                                               \
    };                                                                                             \
    static void listener##_work_cb(struct k_work *work) { cb(listener##_get_local_state()); };     \
    K_WORK_DEFINE(listener##_work, listener##_work_cb);                                            \
    static void listener##_refresh_state(const birdsong_event_t *eh) {                                  \
        k_mutex_lock(&listener##_mutex, K_FOREVER);                                                \
        __##listener##_state = state_func(eh);                                                     \
        k_mutex_unlock(&listener##_mutex);                                                         \
    };                                                                                             \
    static void listener##_init() {                                                                \
        listener##_refresh_state(NULL);                                                            \
        listener##_work_cb(NULL);                                                                  \
    }                                                                                              \
    static int listener##_cb(const birdsong_event_t *eh) {                                              \
        if (birdsong_display_is_initialized()) {                                                        \
            listener##_refresh_state(eh);                                                          \
            k_work_submit_to_queue(birdsong_display_work_q(), &listener##_work);                        \
        }                                                                                          \
        return BIRDSONG_EV_EVENT_BUBBLE;                                                                \
    }                                                                                              \
    BIRDSONG_LISTENER(listener, listener##_cb);
