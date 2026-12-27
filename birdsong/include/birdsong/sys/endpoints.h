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

#include <birdsong/ble/ble.h>
#include <birdsong/sys/endpoints_types.h>

// Recommended length of string buffer for printing endpoint identifiers.
#define BIRDS_ENDPOINT_STR_LEN 10

#define BIRDSONG_ENDPOINT_NONE_COUNT 1

#ifdef CONFIG_BIRDSONG_USB
#define BIRDSONG_ENDPOINT_USB_COUNT 1
#else
#define BIRDSONG_ENDPOINT_USB_COUNT 0
#endif

#ifdef CONFIG_BIRDSONG_BLE
#define BIRDSONG_ENDPOINT_BLE_COUNT BIRDSONG_BLE_PROFILE_COUNT
#else
#define BIRDSONG_ENDPOINT_BLE_COUNT 0
#endif

/**
 * The total number of different (struct birdsong_endpoint_instance) values that can
 * be selected.
 *
 * Note that this value may change between firmware versions, so it should not
 * be used in any persistent storage.
 */
#define BIRDSONG_ENDPOINT_COUNT                                                                         \
    (BIRDSONG_ENDPOINT_NONE_COUNT + BIRDSONG_ENDPOINT_USB_COUNT + BIRDSONG_ENDPOINT_BLE_COUNT)

bool birdsong_endpoint_instance_eq(struct birdsong_endpoint_instance a, struct birdsong_endpoint_instance b);

/**
 * Writes a string identifying an endpoint instance.
 *
 * @param str Address of output string buffer
 * @param len Length of string buffer. See BIRDS_ENDPOINT_STR_LEN for recommended length.
 *
 * @returns Number of characters written.
 */
int birdsong_endpoint_instance_to_str(struct birdsong_endpoint_instance endpoint, char *str, size_t len);

/**
 * Gets a unique index for an endpoint instance. This can be used together with
 * BIRDSONG_ENDPOINT_COUNT to manage separate state for each endpoint instance.
 *
 * Note that the index for a specific instance may change between firmware versions,
 * so it should not be used in any persistent storage.
 */
int birdsong_endpoint_instance_to_index(struct birdsong_endpoint_instance endpoint);

/**
 * Sets the preferred endpoint transport to use.
 *
 * If the preferred endpoint is not available, birdsong_endpoint_get_selected() may
 * automatically fall back to another transport.
 */
int birdsong_endpoint_set_preferred_transport(enum birdsong_transport transport);

enum birdsong_transport birdsong_endpoint_get_preferred_transport(void);

/**
 * If the preferred endpoint transport is USB, sets it to BLE, else sets it to USB.
 */
int birdsong_endpoint_toggle_preferred_transport(void);

/**
 * Gets the endpoint instance that will be preferred if it is connected.
 */
struct birdsong_endpoint_instance birdsong_endpoint_get_preferred(void);

/**
 * Gets the endpoint instance that is currently in use.
 *
 * This may differ from birdsong_endpoint_get_preferred(), for example if the preferred
 * endpoint is not connected, then this will return an instance for BIRDSONG_TRANSPORT_NONE.
 */
struct birdsong_endpoint_instance birdsong_endpoint_get_selected(void);

/**
 * Returns whether the keyboard is connected to an endpoint.
 *
 * This is equivalent to birdsong_endpoint_get_selected().transport != BIRDSONG_TRANSPORT_NONE
 */
bool birdsong_endpoint_is_connected(void);

/**
 * Sends the HID report for the given usage page to the selected endpoint.
 */
int birdsong_endpoint_send_report(uint16_t usage_page);

#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)
/**
 * Sends the HID mouse report to the selected endpoint.
 */
int birdsong_endpoint_send_mouse_report();
#endif // IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)

/**
 * Clears all HID reports for the selected endpoint.
 */
void birdsong_endpoint_clear_reports(void);
