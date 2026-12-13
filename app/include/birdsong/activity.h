/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

enum birdsong_activity_state { BIRDSONG_ACTIVITY_ACTIVE, BIRDSONG_ACTIVITY_IDLE, BIRDSONG_ACTIVITY_SLEEP };

enum birdsong_activity_state birdsong_activity_get_state(void);
