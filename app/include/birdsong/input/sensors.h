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

#include <zephyr/drivers/sensor.h>

#define BIRDSONG_KEYMAP_SENSORS_NODE DT_INST(0, skji_birdsong_keymap_sensors)
#define BIRDSONG_KEYMAP_HAS_SENSORS DT_NODE_HAS_STATUS(BIRDSONG_KEYMAP_SENSORS_NODE, okay)
#define BIRDSONG_KEYMAP_SENSORS_BY_IDX(idx) DT_PHANDLE_BY_IDX(BIRDSONG_KEYMAP_SENSORS_NODE, sensors, idx)

#if BIRDSONG_KEYMAP_HAS_SENSORS
#define BIRDSONG_KEYMAP_SENSORS_LEN DT_PROP_LEN(BIRDSONG_KEYMAP_SENSORS_NODE, sensors)
#else
#define BIRDSONG_KEYMAP_SENSORS_LEN 0
#endif

const struct birdsong_sensor_config *birdsong_sensors_get_config_at_index(uint8_t sensor_index);

struct birdsong_sensor_config {
    uint16_t triggers_per_rotation;
};

// This struct is also used for data transfer for splits, so any changes to the size, layout, etc
// is a breaking change for the split GATT service protocol.
struct birdsong_sensor_channel_data {
    struct sensor_value value;
    enum sensor_channel channel;
} __packed;
