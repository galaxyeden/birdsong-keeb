/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

// clang-format Language: C

#pragma once

struct birdsong_led_hsb {
    uint16_t h;
    uint8_t s;
    uint8_t b;
};

int birdsong_rgb_underglow_toggle(void);
int birdsong_rgb_underglow_get_state(bool *state);
int birdsong_rgb_underglow_on(void);
int birdsong_rgb_underglow_off(void);
int birdsong_rgb_underglow_cycle_effect(int direction);
int birdsong_rgb_underglow_calc_effect(int direction);
int birdsong_rgb_underglow_select_effect(int effect);
struct birdsong_led_hsb birdsong_rgb_underglow_calc_hue(int direction);
struct birdsong_led_hsb birdsong_rgb_underglow_calc_sat(int direction);
struct birdsong_led_hsb birdsong_rgb_underglow_calc_brt(int direction);
int birdsong_rgb_underglow_change_hue(int direction);
int birdsong_rgb_underglow_change_sat(int direction);
int birdsong_rgb_underglow_change_brt(int direction);
int birdsong_rgb_underglow_change_spd(int direction);
int birdsong_rgb_underglow_set_hsb(struct birdsong_led_hsb color);
