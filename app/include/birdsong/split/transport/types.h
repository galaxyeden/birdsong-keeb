/*
 * Copyright (c) 2025 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

// clang-format Language: C

#pragma once

#include <birdsong/sys/hid_indicators_types.h>
#include <birdsong/input/sensors.h>
#include <zephyr/sys/util.h>

enum birdsong_split_transport_connections_status {
    BIRDSONG_SPLIT_TRANSPORT_CONNECTIONS_STATUS_DISCONNECTED = 0,
    BIRDSONG_SPLIT_TRANSPORT_CONNECTIONS_STATUS_SOME_CONNECTED,
    BIRDSONG_SPLIT_TRANSPORT_CONNECTIONS_STATUS_ALL_CONNECTED,
};

struct birdsong_split_transport_status {
    bool available;
    bool enabled;
    enum birdsong_split_transport_connections_status connections;
};

typedef struct birdsong_split_transport_status (*birdsong_split_transport_get_status_t)(void);
typedef int (*birdsong_split_transport_set_enabled_t)(bool enabled);

enum birdsong_split_transport_peripheral_event_type {
    BIRDSONG_SPLIT_TRANSPORT_PERIPHERAL_EVENT_TYPE_KEY_POSITION_EVENT,
    BIRDSONG_SPLIT_TRANSPORT_PERIPHERAL_EVENT_TYPE_SENSOR_EVENT,
    BIRDSONG_SPLIT_TRANSPORT_PERIPHERAL_EVENT_TYPE_INPUT_EVENT,
    BIRDSONG_SPLIT_TRANSPORT_PERIPHERAL_EVENT_TYPE_BATTERY_EVENT,
};

struct birdsong_split_transport_peripheral_event {
    enum birdsong_split_transport_peripheral_event_type type;

    union {
        struct {
            uint8_t position;
            uint8_t pressed;
        } key_position_event;

        struct {
            struct birdsong_sensor_channel_data channel_data;

            uint8_t sensor_index;
        } sensor_event;

        struct {
            uint8_t reg;
            uint8_t sync;
            uint8_t type;
            uint16_t code;
            int32_t value;
        } input_event;

        struct {
            uint8_t level;
        } battery_event;
    } data;
} __packed;

enum birdsong_split_transport_central_command_type {
    BIRDSONG_SPLIT_TRANSPORT_CENTRAL_CMD_TYPE_POLL_EVENTS,
    BIRDSONG_SPLIT_TRANSPORT_CENTRAL_CMD_TYPE_INVOKE_BEHAVIOR,
    BIRDSONG_SPLIT_TRANSPORT_CENTRAL_CMD_TYPE_SET_PHYSICAL_LAYOUT,
    BIRDSONG_SPLIT_TRANSPORT_CENTRAL_CMD_TYPE_SET_HID_INDICATORS,
} __packed;

struct birdsong_split_transport_central_command {
    enum birdsong_split_transport_central_command_type type;

    union {
        struct {
            char behavior_dev[16];
            uint32_t param1, param2;
            uint32_t position;
            uint8_t event_source;
            uint8_t state;
        } invoke_behavior;

        struct {
            uint8_t layout_idx;
        } set_physical_layout;

        struct {
            birdsong_hid_indicators_t indicators;
        } set_hid_indicators;
    } data;
} __packed;