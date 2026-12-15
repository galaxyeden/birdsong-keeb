/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <zephyr/kernel.h>
#include <birdsong/events/event_manager.h>

struct birdsong_battery_state_changed {
    // TODO: Other battery channels
    uint8_t state_of_charge;
};

BIRDSONG_EVENT_DECLARE(birdsong_battery_state_changed);

struct zmk_peripheral_battery_state_changed {
    uint8_t source;
    // TODO: Other battery channels
    uint8_t state_of_charge;
};

BIRDSONG_EVENT_DECLARE(zmk_peripheral_battery_state_changed);