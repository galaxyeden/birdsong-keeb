/*
 * birdsong project keyboard firmware
 * Copyright (c) 2026 eden ariel and the birdsong team
 *
 * Based on ZMK, which was released under the MIT license
 * and can be found at https://github.com/zmkfirmware/zmk
 * and is Copyright (c) The ZMK Contributors
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#pragma once

enum birdsong_activity_state { BIRDSONG_ACTIVITY_ACTIVE, BIRDSONG_ACTIVITY_IDLE, BIRDSONG_ACTIVITY_SLEEP };

enum birdsong_activity_state birdsong_activity_get_state(void);
