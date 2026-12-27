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

#pragma once

#include <birdsong/split/transport/types.h>
#include <birdsong/split/transport/peripheral.h>

struct birdsong_split_transport_peripheral *birdsong_split_transport_peripheral_bt(void);