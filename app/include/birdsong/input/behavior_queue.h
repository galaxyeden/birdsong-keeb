/*
 * Copyright (c) 2022 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <zephyr/kernel.h>
#include <stdint.h>
#include <birdsong/behavior.h>

int birdsong_behavior_queue_add(const struct birdsong_behavior_binding_event *event,
                           const struct birdsong_behavior_binding behavior, bool press, uint32_t wait);
