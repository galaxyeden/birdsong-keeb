/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

// clang-format Language: C

#pragma once

#include <zephyr/kernel.h>
#include <birdsong/events/event_manager.h>

struct birdsong_battery_state_changed {
    // TODO: Other battery channels
    uint8_t state_of_charge;
};

BIRDSONG_EVENT_DECLARE(birdsong_battery_state_changed);

struct birdsong_peripheral_battery_state_changed {
    uint8_t source;
    // TODO: Other battery channels
    uint8_t state_of_charge;
};

BIRDSONG_EVENT_DECLARE(birdsong_peripheral_battery_state_changed);