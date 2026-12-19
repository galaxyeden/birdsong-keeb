/*
 * Copyright (c) 2021 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

// clang-format Language: C

#pragma once

#include <zephyr/kernel.h>

#include <birdsong/sys/endpoints_types.h>
#include <birdsong/events/event_manager.h>

struct birdsong_endpoint_changed {
    struct birdsong_endpoint_instance endpoint;
};

BIRDSONG_EVENT_DECLARE(birdsong_endpoint_changed);
