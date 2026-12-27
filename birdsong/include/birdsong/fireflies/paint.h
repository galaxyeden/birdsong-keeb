/*
 * Copyright (c) 2026 eden ariel and ember ana
 * birdsong fireflies output painter
 *
 * SPDX-License-Identifier: EUPL-1.2
 */
// clang-format Language: C

#pragma once

#include "fireflies.h"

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

int oklch_to_rgb_8bit (struct oklch_color ok);
int hsv_to_rgb_8bit (struct hsv_color hsv);

struct rgb_16bit oklch_to_rgb_16bit (struct oklch_color ok);
struct rgb_16bit hsv_color_to_rgb_16bit (struct hsv_color hsv);

int fireflies_paint_frame(void);
int fireflies_set_dot(int x, int y, int val);
int fireflies_set_pixel_rgb(int x, int y, int rgb);
int fireflies_set_pixel_oklch(int x, int y, int oklch);
int fireflies_cleanup(void);

struct device_frame {

};
