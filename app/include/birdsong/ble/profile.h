/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <zephyr/bluetooth/addr.h>

#define BIRDSONG_BLE_PROFILE_NAME_MAX 15

struct birdsong_ble_profile {
    char name[BIRDSONG_BLE_PROFILE_NAME_MAX];
    bt_addr_le_t peer;
};
