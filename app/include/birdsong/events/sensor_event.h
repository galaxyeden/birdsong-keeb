/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>

#include <birdsong/events/event_manager.h>
#include <birdsong/sensors.h>

// TODO: Move to Kconfig when we need more than one channel
#define BIRDSONG_SENSOR_EVENT_MAX_CHANNELS 1

struct birdsong_sensor_event {
    size_t channel_data_size;
    struct birdsong_sensor_channel_data channel_data[BIRDSONG_SENSOR_EVENT_MAX_CHANNELS];

    int64_t timestamp;

    uint8_t sensor_index;
};

BIRDSONG_EVENT_DECLARE(birdsong_sensor_event);