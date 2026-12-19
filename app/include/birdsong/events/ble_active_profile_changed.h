/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

// clang-format Language: C

#pragma once

#include <zephyr/kernel.h>
#include <birdsong/events/event_manager.h>
#include <zephyr/device.h>

#include <birdsong/ble/profile.h>

struct birdsong_ble_active_profile_changed {
    uint8_t index;
    struct birdsong_ble_profile *profile;
};

BIRDSONG_EVENT_DECLARE(birdsong_ble_active_profile_changed);
