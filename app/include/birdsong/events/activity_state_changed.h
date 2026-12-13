/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <zephyr/kernel.h>
#include <birdsong/event_manager.h>
#include <birdsong/activity.h>

struct zmk_activity_state_changed {
    enum zmk_activity_state state;
};

ZMK_EVENT_DECLARE(zmk_activity_state_changed);