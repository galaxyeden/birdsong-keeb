/*
 * Copyright (c) 2025 eden ariel and ember ana
 * birdsong display zmk listener headers
 *
 * SPDX-License-Identifier: EUPL-1.2
 */
// clang-format Language: C

#pragma once

#include <birdsong/birdsong_independent_api.h>

#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <zmk/ble.h>
#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/activity_state_changed.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/usb.h>