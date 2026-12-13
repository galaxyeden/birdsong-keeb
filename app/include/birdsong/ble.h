/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <birdsong/keys.h>
#include <birdsong/ble/profile.h>

#define BIRDSONG_BLE_IS_CENTRAL                                                                         \
    (IS_ENABLED(CONFIG_BIRDSONG_SPLIT_BLE) && IS_ENABLED(CONFIG_BIRDSONG_SPLIT_ROLE_CENTRAL))

#if BIRDSONG_BLE_IS_CENTRAL
#define BIRDSONG_BLE_PROFILE_COUNT (CONFIG_BT_MAX_PAIRED - CONFIG_BIRDSONG_SPLIT_BLE_CENTRAL_PERIPHERALS)
#define BIRDSONG_SPLIT_BLE_PERIPHERAL_COUNT CONFIG_BIRDSONG_SPLIT_BLE_CENTRAL_PERIPHERALS
#else
#define BIRDSONG_BLE_PROFILE_COUNT CONFIG_BT_MAX_PAIRED
#endif

void birdsong_ble_clear_bonds(void);
int birdsong_ble_prof_next(void);
int birdsong_ble_prof_prev(void);
int birdsong_ble_prof_select(uint8_t index);
void birdsong_ble_clear_all_bonds(void);
int birdsong_ble_prof_disconnect(uint8_t index);

int birdsong_ble_active_profile_index(void);
int birdsong_ble_profile_index(const bt_addr_le_t *addr);
bt_addr_le_t *birdsong_ble_profile_address(uint8_t index);

bt_addr_le_t *birdsong_ble_active_profile_addr(void);
struct bt_conn *birdsong_ble_active_profile_conn(void);

bool birdsong_ble_profile_is_connected(uint8_t index);
bool birdsong_ble_profile_is_open(uint8_t index);

bool birdsong_ble_active_profile_is_open(void);
bool birdsong_ble_active_profile_is_connected(void);
char *birdsong_ble_active_profile_name(void);

int birdsong_ble_unpair_all(void);

int birdsong_ble_set_device_name(char *name);

#if IS_ENABLED(CONFIG_BIRDSONG_SPLIT_ROLE_CENTRAL)
int birdsong_ble_put_peripheral_addr(const bt_addr_le_t *addr);
#endif /* IS_ENABLED(CONFIG_BIRDSONG_SPLIT_ROLE_CENTRAL) */
