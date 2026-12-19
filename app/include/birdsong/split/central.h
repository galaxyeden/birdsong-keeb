/*
 * Copyright (c) 2025 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

// clang-format Language: C

#pragma once

#include <zephyr/bluetooth/addr.h>
#include <birdsong/input/behavior.h>

#if IS_ENABLED(CONFIG_BIRDSONG_SPLIT_BLE)

#include <birdsong/ble/ble.h>
#define BLE_PERIPHERAL_COUNT BIRDSONG_SPLIT_BLE_PERIPHERAL_COUNT

#else

#define BLE_PERIPHERAL_COUNT 0

#endif

#if IS_ENABLED(CONFIG_BIRDSONG_SPLIT_WIRED)
#define WIRED_PERIPHERAL_COUNT 1
#else
#define WIRED_PERIPHERAL_COUNT 0
#endif

#define BIRDSONG_SPLIT_CENTRAL_PERIPHERAL_COUNT MAX(BLE_PERIPHERAL_COUNT, WIRED_PERIPHERAL_COUNT)

#if IS_ENABLED(CONFIG_BIRDSONG_SPLIT_PERIPHERAL_HID_INDICATORS)
#include <birdsong/sys/hid_indicators_types.h>
#endif // IS_ENABLED(CONFIG_BIRDSONG_SPLIT_PERIPHERAL_HID_INDICATORS)

int birdsong_split_central_invoke_behavior(uint8_t source, struct birdsong_behavior_binding *binding,
                                      struct birdsong_behavior_binding_event event, bool state);

#if IS_ENABLED(CONFIG_BIRDSONG_SPLIT_PERIPHERAL_HID_INDICATORS)

int birdsong_split_central_update_hid_indicator(birdsong_hid_indicators_t indicators);

#endif // IS_ENABLED(CONFIG_BIRDSONG_SPLIT_PERIPHERAL_HID_INDICATORS)

#if IS_ENABLED(CONFIG_BIRDSONG_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_FETCHING)

int birdsong_split_central_get_peripheral_battery_level(uint8_t source, uint8_t *level);

#endif // IS_ENABLED(CONFIG_BIRDSONG_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_FETCHING)
