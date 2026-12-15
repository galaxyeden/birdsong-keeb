/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <zephyr/kernel.h>
#include <birdsong/events/event_manager.h>
#include <birdsong/activity.h>

struct birdsong_activity_state_changed {
    enum birdsong_activity_state state;
};

BIRDSONG_EVENT_DECLARE(birdsong_activity_state_changed);