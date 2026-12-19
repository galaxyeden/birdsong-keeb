/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

// clang-format Language: C

#pragma once

#include <zephyr/kernel.h>
#include <birdsong/events/event_manager.h>

struct birdsong_layer_state_changed {
    uint8_t layer;
    bool state;
    bool locked;
    int64_t timestamp;
};

BIRDSONG_EVENT_DECLARE(birdsong_layer_state_changed);

static inline int raise_layer_state_changed(uint8_t layer, bool state, bool locked) {
    return raise_birdsong_layer_state_changed((struct birdsong_layer_state_changed){
        .layer = layer, .state = state, .locked = locked, .timestamp = k_uptime_get()});
}
