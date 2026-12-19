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
#include <stdint.h>
#include <birdsong/input/behavior.h>

int birdsong_behavior_queue_add(const struct birdsong_behavior_binding_event *event,
                           const struct birdsong_behavior_binding behavior, bool press, uint32_t wait);
