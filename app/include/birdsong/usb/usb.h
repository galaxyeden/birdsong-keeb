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

#include <birdsong/input/keys.h>
#include <birdsong/sys/hid.h>

#include <zephyr/usb/usbd.h>

#define USB_ATTRIBUTES                                                         \
  ((IS_ENABLED(CONFIG_BIRDSONG_USB_SELF_POWERED) ? USB_SCD_SELF_POWERED : 0) | \
   (IS_ENABLED(CONFIG_BIRDSONG_USB_REMOTE_WAKEUP) ? USB_SCD_REMOTE_WAKEUP      \
                                                  : 0))
#define USB_PWR_MODE_BUS_READY_MSEC 20
#define USB_PWR_MODE_RETRY_MSEC     150
#define CHARGER_VBUS_DELAY_MSEC     36

enum birdsong_usb_conn_state {
  BIRDSONG_USB_CONN_NONE,
  BIRDSONG_USB_CONN_POWERED,
  BIRDSONG_USB_CONN_HID,
};

enum birdsong_usb_status {
  BIRDSONG_USB_STATUS_DISCONNECTED,
  BIRDSONG_USB_STATUS_POWERED,
  BIRDSONG_USB_STATUS_CONFIGURED,
  BIRDSONG_USB_STATUS_SUSPENDED,
};

enum birdsong_usb_conn_state birdsong_usb_get_conn_state(void);
enum birdsong_usb_status     birdsong_usb_get_status(void);

struct usbd_context* birdsong_usb_get_context(void);

bool birdsong_usb_is_hid_ready(void);

void birdsong_usb_wake(void);
