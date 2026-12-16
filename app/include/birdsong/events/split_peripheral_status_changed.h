/*
 * Copyright (c) 2022 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <zephyr/kernel.h>
#include <birdsong/events/event_manager.h>

struct birdsong_split_peripheral_status_changed {
    bool connected;
};

BIRDSONG_EVENT_DECLARE(birdsong_split_peripheral_status_changed);
