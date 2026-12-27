/*
 * birdsong project keyboard firmware
 * Copyright (c) 2026 the birdsong team
 *
 * Based on ZMK, which was released under the MIT license
 * and can be found at https://github.com/zmkfirmware/zmk
 * and is Copyright (c) The ZMK Contributors
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <zephyr/linker/linker-defs.h>

            __event_type_start = .; \
            KEEP(*(".event_type")); \
            __event_type_end = .; \

            __event_subscriptions_start = .; \
            KEEP(*(".event_subscription")); \
            __event_subscriptions_end = .; \

