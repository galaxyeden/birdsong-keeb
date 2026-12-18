/*
 * Copyright (c) 2026 eden ariel and ember ana
 * birdsong activity monitoring headers
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#pragma once

#include <birdsong/ble/ble.h>

enum birdsong_activity_state {
    BIRDSONG_ACTIVITY_ACTIVE, // active use state for the highest performance
    BIRDSONG_ACTIVITY_IDLE, // this state slows down activity but will resume to active in short time
    BIRDSONG_ACTIVITY_BOOT, // pre-boot state
    BIRDSONG_ACTIVITY_SLEEP, // this state is for the deepest running power saving
    BIRDSONG_ACTIVITY_POWEROFF, // this state indicates the system is preparing for power off
    BIRDSONG_ACTIVITY_COUNT // number of activity states
};

struct birdsong_activity_stats {
    int64_t                         last_act_time;
    enum birdsong_activity_state    state;
    enum birdsong_ble_mode          mode;
};

enum birdsong_activity_state birdsong_activity_get_state(void);
