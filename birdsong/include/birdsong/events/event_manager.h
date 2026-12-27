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

#include <stddef.h>
#include <zephyr/kernel.h>
#include <zephyr/types.h>

struct birdsong_event_type {
    const char *name;
};

typedef struct {
    const struct birdsong_event_type *event;
    uint8_t last_listener_index;
} birdsong_event_t;

#define BIRDSONG_EV_EVENT_BUBBLE 0
#define BIRDSONG_EV_EVENT_HANDLED 1
#define BIRDSONG_EV_EVENT_CAPTURED 2

typedef int (*birdsong_listener_callback_t)(const birdsong_event_t *eh);
struct birdsong_listener {
    birdsong_listener_callback_t callback;
};

struct birdsong_event_subscription {
    const struct birdsong_event_type *event_type;
    const struct birdsong_listener *listener;
};

#define BIRDSONG_EVENT_DECLARE(event_type)                                                              \
    struct event_type##_event {                                                                    \
        birdsong_event_t header;                                                                        \
        struct event_type data;                                                                    \
    };                                                                                             \
    struct event_type##_event copy_raised_##event_type(const struct event_type *ev);               \
    int raise_##event_type(struct event_type);                                                     \
    struct event_type *as_##event_type(const birdsong_event_t *eh);                                     \
    extern const struct birdsong_event_type birdsong_event_##event_type;

#define BIRDSONG_EVENT_IMPL(event_type)                                                                 \
    const struct birdsong_event_type birdsong_event_##event_type = {.name = STRINGIFY(event_type)};          \
    const struct birdsong_event_type *birdsong_event_ref_##event_type __used                                 \
        __attribute__((__section__(".event_type"))) = &birdsong_event_##event_type;                     \
    struct event_type##_event copy_raised_##event_type(const struct event_type *ev) {              \
        struct event_type##_event *outer = CONTAINER_OF(ev, struct event_type##_event, data);      \
        return *outer;                                                                             \
    };                                                                                             \
    int raise_##event_type(struct event_type data) {                                               \
        struct event_type##_event ev = {.data = data,                                              \
                                        .header = {.event = &birdsong_event_##event_type}};             \
        return BIRDSONG_EVENT_RAISE(ev);                                                                \
    };                                                                                             \
    struct event_type *as_##event_type(const birdsong_event_t *eh) {                                    \
        return (eh->event == &birdsong_event_##event_type) ? &((struct event_type##_event *)eh)->data   \
                                                      : NULL;                                      \
    };

#define BIRDSONG_LISTENER(mod, cb) const struct birdsong_listener birdsong_listener_##mod = {.callback = cb};

#define BIRDSONG_SUBSCRIPTION(mod, ev_type)                                                             \
    extern const struct birdsong_listener birdsong_listener_##mod;                                           \
    const Z_DECL_ALIGN(struct birdsong_event_subscription)                                              \
        _CONCAT(_CONCAT(birdsong_event_sub_, mod), ev_type) __used                                      \
        __attribute__((__section__(".event_subscription"))) = {                                    \
            .event_type = &birdsong_event_##ev_type,                                                    \
            .listener = &birdsong_listener_##mod,                                                       \
    };

#define BIRDSONG_EVENT_RAISE(ev) birdsong_event_manager_raise(&(ev).header)

#define BIRDSONG_EVENT_RAISE_AFTER(ev, mod)                                                             \
    birdsong_event_manager_raise_after(&(ev).header, &birdsong_listener_##mod)

#define BIRDSONG_EVENT_RAISE_AT(ev, mod) birdsong_event_manager_raise_at(&(ev).header, &birdsong_listener_##mod)

#define BIRDSONG_EVENT_RELEASE(ev) birdsong_event_manager_release(&(ev).header)

int birdsong_event_manager_raise(birdsong_event_t *event);
int birdsong_event_manager_raise_after(birdsong_event_t *event, const struct birdsong_listener *listener);
int birdsong_event_manager_raise_at(birdsong_event_t *event, const struct birdsong_listener *listener);
int birdsong_event_manager_release(birdsong_event_t *event);
