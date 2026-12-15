/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <zephyr/kernel.h>
#include <birdsong/events/event_manager.h>
#include <birdsong/wpm.h>

struct zmk_wpm_state_changed {
    int state;
};

BIRDSONG_EVENT_DECLARE(zmk_wpm_state_changed);
