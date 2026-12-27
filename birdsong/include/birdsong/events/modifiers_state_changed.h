/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

// clang-format Language: C

#pragma once

#include <zephyr/kernel.h>
#include <birdsong/input/keys.h>
#include <birdsong/events/event_manager.h>

struct birdsong_modifiers_state_changed {
    birds_mod_flags_t modifiers;
    bool state;
};

BIRDSONG_EVENT_DECLARE(birdsong_modifiers_state_changed);