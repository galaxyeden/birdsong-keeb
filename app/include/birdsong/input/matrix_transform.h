/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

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
