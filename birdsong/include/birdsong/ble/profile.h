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

#include <zephyr/bluetooth/addr.h>

#define BIRDSONG_BLE_PROFILE_NAME_MAX 15

struct birdsong_ble_profile {
    char name[BIRDSONG_BLE_PROFILE_NAME_MAX];
    bt_addr_le_t peer;
};
