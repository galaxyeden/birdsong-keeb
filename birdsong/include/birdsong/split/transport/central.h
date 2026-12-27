/*
 * Copyright (c) 2025 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

// clang-format Language: C

#pragma once

#include <zephyr/types.h>

#include <birdsong/split/transport/types.h>

struct birdsong_split_transport_central;

typedef int (*birdsong_split_transport_central_status_changed_cb_t)(
    const struct birdsong_split_transport_central *transport, struct birdsong_split_transport_status status);

typedef int (*birdsong_split_transport_central_send_command_t)(
    uint8_t source, struct birdsong_split_transport_central_command cmd);
typedef int (*birdsong_split_transport_central_get_available_source_ids_t)(uint8_t *sources);
typedef int (*birdsong_split_transport_central_set_status_callback_t)(
    birdsong_split_transport_central_status_changed_cb_t cb);

struct birdsong_split_transport_central_api {
    birdsong_split_transport_central_send_command_t send_command;
    birdsong_split_transport_central_get_available_source_ids_t get_available_source_ids;
    birdsong_split_transport_set_enabled_t set_enabled;
    birdsong_split_transport_get_status_t get_status;
    birdsong_split_transport_central_set_status_callback_t set_status_callback;
};

struct birdsong_split_transport_central {
    const struct birdsong_split_transport_central_api *api;
};

int birdsong_split_transport_central_peripheral_event_handler(
    const struct birdsong_split_transport_central *transport, uint8_t source,
    struct birdsong_split_transport_peripheral_event ev);

#define BIRDSONG_SPLIT_TRANSPORT_CENTRAL_REGISTER(name, _api, priority)                                 \
    STRUCT_SECTION_ITERABLE_NAMED(birdsong_split_transport_central, _CONCAT(priority, _##name),         \
                                  name) = {                                                        \
        .api = _api,                                                                               \
    };
