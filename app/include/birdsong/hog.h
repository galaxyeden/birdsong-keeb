/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <birdsong/keys.h>
#include <birdsong/hid.h>

int zmk_hog_send_keyboard_report(struct birdsong_hid_keyboard_report_body *body);
int zmk_hog_send_consumer_report(struct birdsong_hid_consumer_report_body *body);

#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)
int zmk_hog_send_mouse_report(struct birdsong_hid_mouse_report_body *body);
#endif // IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)
