/*
 * Copyright (c) 2022 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

// clang-format Language: C

#pragma once

#include <birdsong/input/matrix.h>
#include <birdsong/input/combos.h>
#include <birdsong/input/input_listeners.h>
#include <birdsong/input/sensors.h>

/**
 * Gets the virtual key position to use for the sensor with the given index.
 */
#define BIRDSONG_SENSOR_KEY_POSITION_SENSOR(index) (BIRDSONG_KEYMAP_LEN + (index))

/**
 * Gets the sensor number from the virtual key position.
 */
#define BIRDSONG_SENSOR_POSITION_FROM_VIRTUAL_KEY_POSITION(vkp) ((vkp) - BIRDSONG_KEYMAP_LEN)

/**
 * Gets the virtual key position to use for the combo with the given index.
 */
#define BIRDSONG_SENSOR_KEY_POSITION_COMBO(index)                                                      \
    (BIRDSONG_SENSOR_KEY_POSITION_SENSOR(BIRDSONG_KEYMAP_SENSORS_LEN) + (index))

#define BIRDSONG_SENSOR_KEY_POSITION_BEHAVIOR_INPUT_PROCESSOR(listener_index, processor_index)         \
    (BIRDSONG_SENSOR_KEY_POSITION_COMBO(BIRDSONG_COMBOS_LEN) +                                              \
     (BIRDSONG_INPUT_LISTENERS_LEN * (processor_index)) + (listener_index))
