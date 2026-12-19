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

#include <zephyr/devicetree.h>

#define BIRDSONG_INPUT_LISTENERS_UTIL_ONE(n) 1 +

#define BIRDSONG_INPUT_LISTENERS_LEN                                                                    \
    (DT_FOREACH_STATUS_OKAY(skji_birdsong_input_listener, BIRDSONG_INPUT_LISTENERS_UTIL_ONE) 0)
