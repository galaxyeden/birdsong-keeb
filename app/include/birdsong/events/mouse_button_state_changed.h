
/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <birdsong/hid.h>
#include <birdsong/events/event_manager.h>
#include <birdsong/pointing.h>

struct zmk_mouse_button_state_changed {
    zmk_mouse_button_t buttons;
    bool state;
    int64_t timestamp;
};

BIRDSONG_EVENT_DECLARE(zmk_mouse_button_state_changed);

static inline int raise_zmk_mouse_button_state_changed_from_encoded(uint32_t encoded, bool pressed,
                                                                    int64_t timestamp) {
    return raise_zmk_mouse_button_state_changed((struct zmk_mouse_button_state_changed){
        .buttons = BIRDSONG_HID_USAGE_ID(encoded), .state = pressed, .timestamp = timestamp});
}
