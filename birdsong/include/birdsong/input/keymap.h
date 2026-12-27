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

#include <birdsong/events/position_state_changed.h>

#include <zephyr/sys/util.h>
#include <zephyr/devicetree.h>

#define BIRDSONG_KEYMAP_LAYERS_FOREACH(_fn)                                                             \
    COND_CODE_1(IS_ENABLED(CONFIG_BIRDSONG_KEYMAP_LAYER_REORDERING),                                    \
                (DT_FOREACH_CHILD(DT_INST(0, skji_birdsong_keymap), _fn)),                                   \
                (DT_FOREACH_CHILD_STATUS_OKAY(DT_INST(0, skji_birdsong_keymap), _fn)))

#define BIRDSONG_KEYMAP_LAYERS_FOREACH_SEP(_fn, _sep)                                                   \
    COND_CODE_1(IS_ENABLED(CONFIG_BIRDSONG_KEYMAP_LAYER_REORDERING),                                    \
                (DT_FOREACH_CHILD_SEP(DT_INST(0, skji_birdsong_keymap), _fn, _sep)),                         \
                (DT_FOREACH_CHILD_STATUS_OKAY_SEP(DT_INST(0, skji_birdsong_keymap), _fn, _sep)))

#define BIRDSONG_LAYER_CHILD_LEN_PLUS_ONE(node) 1 +
#define BIRDSONG_KEYMAP_LAYERS_LEN (BIRDSONG_KEYMAP_LAYERS_FOREACH(BIRDSONG_LAYER_CHILD_LEN_PLUS_ONE) 0)

/**
 * @brief A layer ID is a stable identifier to refer to a layer, regardless of ordering.
 */
typedef uint8_t birdsong_keymap_layer_id_t;

/**
 * @brief A way to return/reference a missing or invalid layer ID
 */
#define BIRDSONG_KEYMAP_LAYER_ID_INVAL UINT8_MAX

/**
 * @brief A layer index is a identifier to refer layer at a particular position in the order.
 */
typedef uint8_t birdsong_keymap_layer_index_t;

typedef uint32_t birdsong_keymap_layers_state_t;

birdsong_keymap_layer_id_t birdsong_keymap_layer_index_to_id(birdsong_keymap_layer_index_t layer_index);

birdsong_keymap_layer_id_t birdsong_keymap_layer_default(void);
birdsong_keymap_layers_state_t birdsong_keymap_layer_state(void);
birdsong_keymap_layers_state_t birdsong_keymap_layer_locks(void);
bool birdsong_keymap_layer_active(birdsong_keymap_layer_id_t layer);
bool birdsong_keymap_layer_locked(birdsong_keymap_layer_id_t layer);
birdsong_keymap_layer_index_t birdsong_keymap_highest_layer_active(void);
int birdsong_keymap_layer_activate(birdsong_keymap_layer_id_t layer, bool locking);
int birdsong_keymap_layer_deactivate(birdsong_keymap_layer_id_t layer, bool locking);
int birdsong_keymap_layer_toggle(birdsong_keymap_layer_id_t layer, bool locking);
int birdsong_keymap_layer_to(birdsong_keymap_layer_id_t layer, bool locking);
const char *birdsong_keymap_layer_name(birdsong_keymap_layer_id_t layer);

const struct birdsong_behavior_binding *birdsong_keymap_get_layer_binding_at_idx(birdsong_keymap_layer_id_t layer,
                                                                       uint16_t binding_idx);
int birdsong_keymap_set_layer_binding_at_idx(birdsong_keymap_layer_id_t layer, uint16_t binding_idx,
                                        const struct birdsong_behavior_binding binding);

#if IS_ENABLED(CONFIG_BIRDSONG_KEYMAP_LAYER_REORDERING)

int birdsong_keymap_add_layer(void);
int birdsong_keymap_remove_layer(birdsong_keymap_layer_index_t index);
int birdsong_keymap_restore_layer(birdsong_keymap_layer_id_t id, birdsong_keymap_layer_index_t at_index);

int birdsong_keymap_move_layer(birdsong_keymap_layer_index_t start_idx, birdsong_keymap_layer_index_t dest_idx);

int birdsong_keymap_set_layer_name(birdsong_keymap_layer_id_t id, const char *name, size_t size);

#endif

/*
 * @brief Check if there are any unsaved keymap changes.
 *
 * @retval 0 if there are no changes.
 * @retval 1 if there are changes.
 */
int birdsong_keymap_check_unsaved_changes(void);

int birdsong_keymap_save_changes(void);
int birdsong_keymap_discard_changes(void);
int birdsong_keymap_reset_settings(void);

int birdsong_keymap_position_state_changed(uint8_t source, uint32_t position, bool pressed,
                                      int64_t timestamp);

#define BIRDSONG_KEYMAP_EXTRACT_BINDING(idx, drv_inst)                                                  \
    {                                                                                              \
        .behavior_dev = DEVICE_DT_NAME(DT_PHANDLE_BY_IDX(drv_inst, bindings, idx)),                \
        .param1 = COND_CODE_0(DT_PHA_HAS_CELL_AT_IDX(drv_inst, bindings, idx, param1), (0),        \
                              (DT_PHA_BY_IDX(drv_inst, bindings, idx, param1))),                   \
        .param2 = COND_CODE_0(DT_PHA_HAS_CELL_AT_IDX(drv_inst, bindings, idx, param2), (0),        \
                              (DT_PHA_BY_IDX(drv_inst, bindings, idx, param2))),                   \
    }
