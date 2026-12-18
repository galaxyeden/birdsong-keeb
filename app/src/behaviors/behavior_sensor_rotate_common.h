/*
 * Copyright (c) 2023 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <drivers/behavior.h>
#include <birdsong/input/behavior.h>
#include <birdsong/input/keymap.h>
#include <birdsong/input/sensors.h>

struct behavior_sensor_rotate_config {
    struct birdsong_behavior_binding cw_binding;
    struct birdsong_behavior_binding ccw_binding;
    int tap_ms;
    bool override_params;
};

struct behavior_sensor_rotate_data {
    struct sensor_value remainder[BIRDSONG_KEYMAP_SENSORS_LEN][BIRDSONG_KEYMAP_LAYERS_LEN];
    int triggers[BIRDSONG_KEYMAP_SENSORS_LEN][BIRDSONG_KEYMAP_LAYERS_LEN];
};

int birdsong_behavior_sensor_rotate_common_accept_data(
    struct birdsong_behavior_binding *binding, struct birdsong_behavior_binding_event event,
    const struct birdsong_sensor_config *sensor_config, size_t channel_data_size,
    const struct birdsong_sensor_channel_data *channel_data);
int birdsong_behavior_sensor_rotate_common_process(struct birdsong_behavior_binding *binding,
                                              struct birdsong_behavior_binding_event event,
                                              enum behavior_sensor_binding_process_mode mode);