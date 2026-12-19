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

#define BIRDSONG_DANCE_MATRIX_NODE_ID DT_CHOSEN(birdsong_dance)
#define BIRDSONG_INPUT_MATRIX_NODE_ID DT_CHOSEN(skji_birdsong_matrix_input)
#define BIRDSONG_KEEB_MATRIX_HAS_TRANSFORM DT_HAS_CHOSEN(skji_birdsong_matrix_transform)

#if DT_HAS_COMPAT_STATUS_OKAY(skji_birdsong_physical_layout)

#define BIRDSONG_PHYS_LAYOUT_BYTE_ARRAY(node_id)                                                    \
    uint8_t _CONCAT(prop_, node_id)[DT_PROP_LEN(DT_PHANDLE(node_id, transform), map)];

#define BIRDSONG_KEYMAP_LEN                                                                             \
    sizeof(union {DT_FOREACH_STATUS_OKAY(skji_birdsong_physical_layout, BIRDSONG_PHYS_LAYOUT_BYTE_ARRAY)})

#elif BIRDSONG_KEEB_MATRIX_HAS_TRANSFORM

#define BIRDSONG_KEYMAP_TRANSFORM_NODE DT_CHOSEN(skji_birdsong_matrix_transform)
#define BIRDSONG_KEYMAP_LEN DT_PROP_LEN(BIRDSONG_KEYMAP_TRANSFORM_NODE, map)

#else /* DT_HAS_CHOSEN(skji_birdsong_matrix_transform) */

#if DT_HAS_CHOSEN(skji_birdsong_matrix_input)
#define MATRIX_NODE BIRDSONG_INPUT_MATRIX_NODE_ID
#else
#define MATRIX_NODE BIRDSONG_DANCE_MATRIX_NODE_ID
#endif

#if DT_NODE_HAS_PROP(MATRIX_NODE, row_gpios)
#define BIRDSONG_KEEB_MATRIX_ROWS DT_PROP_LEN(MATRIX_NODE, row_gpios)
#define BIRDSONG_KEEB_MATRIX_COLS DT_PROP_LEN(MATRIX_NODE, col_gpios)
#elif DT_NODE_HAS_PROP(MATRIX_NODE, input_gpios)
#define BIRDSONG_KEEB_MATRIX_ROWS 1
#define BIRDSONG_KEEB_MATRIX_COLS DT_PROP_LEN(MATRIX_NODE, input_gpios)
#else
#define BIRDSONG_KEEB_MATRIX_ROWS DT_PROP(MATRIX_NODE, rows)
#define BIRDSONG_KEEB_MATRIX_COLS DT_PROP(MATRIX_NODE, columns)
#endif

#define BIRDSONG_KEYMAP_LEN (BIRDSONG_KEEB_MATRIX_COLS * BIRDSONG_KEEB_MATRIX_ROWS)

#endif /* !DT_HAS_CHOSEN(skji_birdsong_matrix_transform) */
