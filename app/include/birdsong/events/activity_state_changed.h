/*
 * birdsong project keyboard firmware
 * Copyright (c) 2026 eden ariel and the birdsong team
 *
 * Based on ZMK, which was released under the MIT license
 * and can be found at https://github.com/zmkfirmware/zmk
 * ZMK is Copyright (c) The ZMK Contributors
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

// clang-format Language: C

#pragma once

#include <zephyr/kernel.h>
#include <birdsong/events/event_manager.h>
#include <birdsong/pwrmgmt/activity.h>

struct birdsong_activity_state_changed {
    enum birdsong_activity_state state;
};

BIRDSONG_EVENT_DECLARE(birdsong_activity_state_changed);