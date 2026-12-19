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

#include <zephyr/sys/util.h>

typedef const struct birdsong_matrix_transform *birdsong_matrix_transform_t;

#define BIRDSONG_KEEB_MATRIX_TRANSFORM_DEFAULT_EXTERN()                                                      \
    extern const struct birdsong_matrix_transform birdsong_matrix_transform_default
#define BIRDSONG_KEEB_MATRIX_TRANSFORM_EXTERN(node_id)                                                       \
    extern const struct birdsong_matrix_transform _CONCAT(birdsong_matrix_transform_, node_id)

#define BIRDSONG_KEEB_MATRIX_TRANSFORM_T_FOR_NODE(node_id) &_CONCAT(birdsong_matrix_transform_, node_id)

int32_t birdsong_matrix_transform_row_column_to_position(birdsong_matrix_transform_t mt, uint32_t row,
                                                    uint32_t column);
