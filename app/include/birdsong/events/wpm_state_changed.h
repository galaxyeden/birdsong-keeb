/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

// clang-format Language: C

#pragma once

#include <zephyr/kernel.h>
#include <birdsong/events/event_manager.h>
#include <birdsong/wpm.h>

struct birdsong_wpm_state_changed {
    int state;
};

BIRDSONG_EVENT_DECLARE(birdsong_wpm_state_changed);
