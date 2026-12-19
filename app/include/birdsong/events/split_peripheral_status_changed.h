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

// clang-format Language: C

#pragma once

#include <birdsong/events/event_manager.h>
#include <zephyr/kernel.h>

struct birdsong_split_peripheral_status_changed {
  bool connected;
};

BIRDSONG_EVENT_DECLARE(birdsong_split_peripheral_status_changed);
