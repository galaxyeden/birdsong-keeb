/*
 * Copyright (c) 2026 eden ariel and ember ana
 * birdsong activity monitoring headers
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

// clang-format Language: C

#pragma once

#include <birdsong/ble/ble.h>

#define BLE_MODE_RETRY_MSEC 500
#define LATENCY_QUIRK_MODE_MSEC 10000

enum birdsong_activity_state {
    BIRDSONG_ACTIVITY_ACTIVE, // active use state for the highest performance
    BIRDSONG_ACTIVITY_IDLE, // this state slows down activity but will resume to active in short time
    BIRDSONG_ACTIVITY_SLEEP, // this state is for the deepest running power saving
    BIRDSONG_ACTIVITY_COUNT, // number of activity states
};

enum birdsong_activity_state birdsong_activity_get_state(void);
