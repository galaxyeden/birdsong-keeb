/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <zephyr/kernel.h>

#include <birdsong/events/event_manager.h>
#include <birdsong/usb/usb.h>

struct birdsong_usb_conn_state_changed {
    enum birdsong_usb_conn_state conn_state;
};

BIRDSONG_EVENT_DECLARE(birdsong_usb_conn_state_changed);
