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

#pragma once

/**
 * The method by which data is sent.
 * @note This type is used in settings. Do not modify existing values.
 */
enum birdsong_transport {
    BIRDSONG_TRANSPORT_NONE = 0,
    BIRDSONG_TRANSPORT_USB = 1,
    BIRDSONG_TRANSPORT_BLE = 2,
};

/**
 * Configuration to select an endpoint on BIRDSONG_TRANSPORT_USB.
 */
struct birdsong_transport_usb_data {};

/**
 * Configuration to select an endpoint on BIRDSONG_TRANSPORT_BLE.
 */
struct birdsong_transport_ble_data {
    int profile_index;
};

/**
 * A specific endpoint to which data may be sent.
 */
struct birdsong_endpoint_instance {
    enum birdsong_transport transport;
    union {
        struct birdsong_transport_usb_data usb; // BIRDSONG_TRANSPORT_USB
        struct birdsong_transport_ble_data ble; // BIRDSONG_TRANSPORT_BLE
    };
};
