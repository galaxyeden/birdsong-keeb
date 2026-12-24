/*
 * Copyright (c) 2026 eden ariel and ember ana
 * birdsong fireflies output painter
 *
 * SPDX-License-Identifier: EUPL-1.2
 */
// clang-format Language: C

#pragma once

#include "fireflies.h"
#include "fireflies_rainbow.h"

int fireflies_paint_frame(void);
int fireflies_set_dot(int x, int y, int val);
int fireflies_set_pixel_rgb(int x, int y, int rgb);
int fireflies_set_pixel_oklch(int x, int y, int oklch);
int fireflies_cleanup(void);

struct device_frame {

};
