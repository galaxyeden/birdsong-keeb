/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

// clang-format Language: C

#pragma once

#include <birdsong/events/sensor_event.h>
#include <birdsong/input/sensors.h>

#define BIRDSONG_SPLIT_RUN_BEHAVIOR_DEV_LEN 9

struct sensor_event {
    uint8_t sensor_index;

    uint8_t channel_data_size;
    struct birdsong_sensor_channel_data channel_data[BIRDSONG_SENSOR_EVENT_MAX_CHANNELS];
} __packed;

struct birdsong_split_run_behavior_data {
    uint8_t position;
    uint8_t source;
    uint8_t state;
    uint32_t param1;
    uint32_t param2;
} __packed;

struct birdsong_split_run_behavior_payload {
    struct birdsong_split_run_behavior_data data;
    char behavior_dev[BIRDSONG_SPLIT_RUN_BEHAVIOR_DEV_LEN];
} __packed;

struct birdsong_split_input_event_payload {
    uint8_t type;
    uint16_t code;
    uint32_t value;
    uint8_t sync;
} __packed;
