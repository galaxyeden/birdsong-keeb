/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <zephyr/devicetree.h>

#define BIRDSONG_INPUT_LISTENERS_UTIL_ONE(n) 1 +

#define BIRDSONG_INPUT_LISTENERS_LEN                                                                    \
    (DT_FOREACH_STATUS_OKAY(zmk_input_listener, BIRDSONG_INPUT_LISTENERS_UTIL_ONE) 0)
