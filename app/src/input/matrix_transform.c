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
 
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>
#include <birdsong/input/matrix_transform.h>
#include <birdsong/input/matrix.h>
#include <dt-bindings/birdsong/matrix_transform.h>

#define DT_DRV_COMPAT skji_birdsong_matrix_transform

struct birdsong_matrix_transform {
    uint32_t const *lookup_table;
    size_t len;
    uint8_t rows;
    uint8_t columns;
    uint8_t col_offset;
    uint8_t row_offset;
};

/* the transform in the device tree is a list of (row,column) pairs that is
 * indexed by by the keymap position of that key. We want to invert this in
 * order to be able to quickly determine what keymap position a particular
 * row,column pair is associated with, using a single lookup.
 *
 * We do this by creating the `transform` array at compile time, which is
 * indexed by (row * BIRDSONG_KEEB_MATRIX_COLS) + column, and the value contains an
 * encoded keymap index it is associated with. The keymap index is encoded
 * by adding INDEX_OFFSET to it, because not all row,column pairs have an
 * associated keymap index (some matrices are sparse), C globals are
 * initialized to 0, and the keymap index of 0 is a valid index. We want to
 * be able to detect the condition when an unassigned matrix position is
 * pressed and we want to return an error.
 */

#define INDEX_OFFSET 1

#if DT_HAS_COMPAT_STATUS_OKAY(skji_birdsong_matrix_transform)

#define TRANSFORM_LOOKUP_ENTRY(i, n)                                                               \
    [(KT_ROW(DT_INST_PROP_BY_IDX(n, map, i)) * DT_INST_PROP(n, columns)) +                         \
        KT_COL(DT_INST_PROP_BY_IDX(n, map, i))] = i + INDEX_OFFSET

#define MATRIX_TRANSFORM_INIT(n)                                                                   \
    static const uint32_t _CONCAT(birdsong_transform_lookup_table_, n)[] = {                            \
        LISTIFY(DT_INST_PROP_LEN(n, map), TRANSFORM_LOOKUP_ENTRY, (, ), n)};                       \
    const struct birdsong_matrix_transform _CONCAT(birdsong_matrix_transform_, DT_DRV_INST(n)) = {           \
        .rows = DT_INST_PROP(n, rows),                                                             \
        .columns = DT_INST_PROP(n, columns),                                                       \
        .col_offset = DT_INST_PROP(n, col_offset),                                                 \
        .row_offset = DT_INST_PROP(n, row_offset),                                                 \
        .lookup_table = _CONCAT(birdsong_transform_lookup_table_, n),                                   \
        .len = ARRAY_SIZE(_CONCAT(birdsong_transform_lookup_table_, n)),                                \
    };

DT_INST_FOREACH_STATUS_OKAY(MATRIX_TRANSFORM_INIT);

#elif (DT_HAS_CHOSEN(birdsong_dance) || DT_HAS_CHOSEN(skji_birdsong_matrix_input)) && defined(BIRDSONG_KEEB_MATRIX_COLS) && defined(BIRDSONG_KEEB_MATRIX_ROWS)

const struct birdsong_matrix_transform birdsong_matrix_transform_default = {
    .rows = BIRDSONG_KEEB_MATRIX_ROWS,
    .columns = BIRDSONG_KEEB_MATRIX_COLS,
    .len = BIRDSONG_KEYMAP_LEN,
};

#else

#error "Need a matrix transform selected to determine keymap size!"

#endif // DT_HAS_COMPAT_STATUS_OKAY(skji_birdsong_matrix_transform)

int32_t birdsong_matrix_transform_row_column_to_position(birdsong_matrix_transform_t mt, uint32_t row,
                                                    uint32_t column) {
    column += mt->col_offset;
    row += mt->row_offset;

    if (!mt->lookup_table) {
        return (row * mt->columns) + column;
    }

    uint16_t lookup_index = ((row * mt->columns) + column);
    if (lookup_index >= mt->len) {
        return -EINVAL;
    }

    int32_t val = mt->lookup_table[lookup_index];
    if (val == 0) {
        return -EINVAL;
    }

    return val - INDEX_OFFSET;
};
