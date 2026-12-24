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

// clang-format Language: C

#pragma once

#include <birdsong/input/keys.h>
#include <birdsong/sys/hid.h>

// Registers the HID Service. Must be called before bt_enable(), since GATT services can't be
// registered between bt_enable() and settings_load().
int birdsong_ble_hid_init(void);
void birdsong_wba_latency_check(void);

// reports are sent to the given BLE profile, even if the active profile changes before sending
int birdsong_ble_hid_send_keyboard_report(uint8_t profile, struct birdsong_hid_keyboard_report_body *body);
int birdsong_ble_hid_send_consumer_report(uint8_t profile, struct birdsong_hid_consumer_report_body *body);

#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)
int birdsong_ble_hid_send_mouse_report(uint8_t profile, struct birdsong_hid_mouse_report_body *body);
#endif // IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)
