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

#include <zephyr/kernel.h>

#include <birdsong/events/event_manager.h>
#include <birdsong/usb/usb.h>

struct birdsong_usb_conn_state_changed {
    enum birdsong_usb_conn_state conn_state;
};

BIRDSONG_EVENT_DECLARE(birdsong_usb_conn_state_changed);
