/*
 * Copyright (c) 2022 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

// clang-format Language: C

#pragma once

#include <birdsong/sys/hid_indicators_types.h>
#include <birdsong/events/event_manager.h>

struct birdsong_hid_indicators_changed {
    birdsong_hid_indicators_t indicators;
};

BIRDSONG_EVENT_DECLARE(birdsong_hid_indicators_changed);
