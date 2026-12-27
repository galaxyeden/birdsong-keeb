/*
 * Copyright (c) 2025 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

// clang-format Language: C

#pragma once

#include <birdsong/split/transport/types.h>

int birdsong_split_peripheral_report_event(const struct birdsong_split_transport_peripheral_event *event);
