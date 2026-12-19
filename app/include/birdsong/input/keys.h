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

#pragma once

#include <zephyr/kernel.h>
#include <dt-bindings/birdsong/hid_usage.h>
#include <dt-bindings/birdsong/hid_usage_pages.h>
#include <dt-bindings/birdsong/modifiers.h>

typedef uint32_t birds_key_t;
typedef uint8_t birds_mod_t;
typedef uint8_t birds_mod_flags_t;

struct birdsong_key_event {
    uint32_t column;
    uint32_t row;
    birds_key_t key;
    bool pressed;
};

static inline bool is_mod(uint8_t usage_page, uint32_t keycode) {
    return (keycode >= HID_USAGE_KEY_KEYBOARD_LEFTCONTROL &&
            keycode <= HID_USAGE_KEY_KEYBOARD_RIGHT_GUI && usage_page == HID_USAGE_KEY);
}
