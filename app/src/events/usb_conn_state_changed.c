/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/kernel.h>
#include <birdsong/events/usb_conn_state_changed.h>

BIRDSONG_EVENT_IMPL(birdsong_usb_conn_state_changed);