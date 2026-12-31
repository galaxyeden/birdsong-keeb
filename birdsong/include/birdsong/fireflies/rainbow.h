/*
 * Copyright (c) 2027 eden ariel and ember ana
 * birdsong fireflies color conversion utilities
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

// clang-format Language: C

#pragma once

#include <stdint.h>

struct oklch_color {
    float l;
    float c;
    float h;
};

struct hsv_color {
    uint16_t    hue;
    uint8_t     sat;
    uint8_t     bri;
};

struct rgb_16bit {
    uint16_t    red;
    uint16_t    green;
    uint16_t    blue;
};

struct fireflies_calibration {
    uint8_t red_bri;
    float   red_gamma;
    uint8_t green_bri;
    float   green_gamma;
    uint8_t blue_bri;
    float   blue_gamma;
};

uint32_t oklch_to_rgb_8bit (struct oklch_color ok);
uint32_t hsv_to_rgb_8bit (struct hsv_color hsv);

struct rgb_16bit oklch_to_rgb_16bit (struct oklch_color ok);
struct rgb_16bit hsv_color_to_rgb_16bit (struct hsv_color hsv);

struct rgb_16bit apply_calibration_profile(struct rgb_16bit in, struct fireflies_calibration profile);