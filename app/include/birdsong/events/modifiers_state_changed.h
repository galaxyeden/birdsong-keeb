/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <zephyr/kernel.h>
#include <birdsong/keys.h>
#include <birdsong/events/event_manager.h>

struct zmk_modifiers_state_changed {
    birds_mod_flags_t modifiers;
    bool state;
};

BIRDSONG_EVENT_DECLARE(zmk_modifiers_state_changed);