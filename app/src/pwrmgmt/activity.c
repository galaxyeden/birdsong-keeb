/*
 * Copyright (c) 2026 eden ariel and ember ana
 * birdsong activity monitoring
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <birdsong/pwrmgmt/activity.h>
#include <birdsong/pwrmgmt/pm.h>

#include <zephyr/input/input.h>

#if IS_ENABLED(CONFIG_BIRDSONG_USB)
#include <birdsong/usb/usb.h>
#endif // IS_ENABLED(CONFIG_BIRDSONG_USB)

bool birdsong_usb_powered(void) {
#if IS_ENABLED(CONFIG_BIRDSONG_USB)
    return birdsong_usb_get_conn_state() != BIRDSONG_USB_CONN_NONE;
#else
    return false;
#endif // IS_ENABLED(CONFIG_BIRDSONG_USB)
}
