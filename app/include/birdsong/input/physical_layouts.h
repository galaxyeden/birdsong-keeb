/*
 * Copyright (c) 2024 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

// clang-format Language: C

#pragma once

#include <zephyr/kernel.h>
#include <birdsong/input/matrix_transform.h>
#include <birdsong/events/event_manager.h>

struct birdsong_physical_layout_selection_changed {
    uint8_t selection;
};

BIRDSONG_EVENT_DECLARE(birdsong_physical_layout_selection_changed);

struct birdsong_key_physical_attrs {
    int16_t width;
    int16_t height;
    int16_t x;
    int16_t y;
#if IS_ENABLED(CONFIG_BIRDSONG_PHYS_LAYOUT_KEY_ROTATION)
    int16_t rx;
    int16_t ry;
    int16_t r;
#endif
};

struct birdsong_physical_layout {
    const char *display_name;
    birdsong_matrix_transform_t matrix_transform;
    const struct device *input;
    const struct birdsong_key_physical_attrs *keys;
    size_t keys_len;
};

#define BIRDSONG_PHYS_LAYOUTS_FOREACH(_ref) STRUCT_SECTION_FOREACH(birdsong_physical_layout, _ref)

size_t birdsong_physical_layouts_get_list(struct birdsong_physical_layout const *const **phys_layouts);

int birdsong_physical_layouts_select(uint8_t index);
int birdsong_physical_layouts_get_selected(void);

int birdsong_physical_layouts_check_unsaved_selection(void);
int birdsong_physical_layouts_save_selected(void);
int birdsong_physical_layouts_revert_selected(void);

int birdsong_physical_layouts_get_position_map(uint8_t source, uint8_t dest, size_t map_size,
                                          uint32_t map[map_size]);

/**
 * @brief Get a pointer to a position map array for mapping a key position in the selected
 *        physical layout to the stock/chosen physical layout
 *
 * @retval a negative errno value in the case of errors
 * @retval a positive length of the position map array that map is updated to point to.
 */
int birdsong_physical_layouts_get_selected_to_stock_position_map(uint32_t const **map);