/*
 * Copyright (c) 2025 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

// clang-format Language: C

#pragma once

#include <zephyr/types.h>

#include <birdsong/split/transport/types.h>

struct birdsong_split_transport_peripheral;

typedef int (*birdsong_split_transport_peripheral_status_changed_cb_t)(
    const struct birdsong_split_transport_peripheral *transport,
    struct birdsong_split_transport_status status);

typedef int (*birdsong_split_transport_peripheral_report_event_callback_t)(
    const struct birdsong_split_transport_peripheral_event *event);
typedef int (*birdsong_split_transport_peripheral_set_status_callback_t)(
    birdsong_split_transport_peripheral_status_changed_cb_t cb);

struct birdsong_split_transport_peripheral_api {
    birdsong_split_transport_peripheral_report_event_callback_t report_event;
    birdsong_split_transport_set_enabled_t set_enabled;
    birdsong_split_transport_get_status_t get_status;
    birdsong_split_transport_peripheral_set_status_callback_t set_status_callback;
};

struct birdsong_split_transport_peripheral {
    const struct birdsong_split_transport_peripheral_api *api;
};

int birdsong_split_transport_peripheral_command_handler(
    const struct birdsong_split_transport_peripheral *transport,
    struct birdsong_split_transport_central_command cmd);

#define BIRDSONG_SPLIT_TRANSPORT_PERIPHERAL_REGISTER(name, _api, priority)                              \
    STRUCT_SECTION_ITERABLE_NAMED(birdsong_split_transport_peripheral, _CONCAT(priority, _##name),      \
                                  name) = {                                                        \
        .api = _api,                                                                               \
    };
