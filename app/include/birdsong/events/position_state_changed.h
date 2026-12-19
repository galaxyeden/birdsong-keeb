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

#include <zephyr/kernel.h>
#include <birdsong/events/event_manager.h>

#define BIRDSONG_POSITION_STATE_CHANGE_SOURCE_LOCAL UINT8_MAX

struct birdsong_position_state_changed {
    uint8_t source;
    uint32_t position;
    bool state;
    int64_t timestamp;
};

BIRDSONG_EVENT_DECLARE(birdsong_position_state_changed);
