/*
 * Copyright (c) 2021 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <zephyr/kernel.h>

#include <birdsong/endpoints_types.h>
#include <birdsong/events/event_manager.h>

struct zmk_endpoint_changed {
    struct zmk_endpoint_instance endpoint;
};

BIRDSONG_EVENT_DECLARE(zmk_endpoint_changed);
