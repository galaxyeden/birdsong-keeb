/*
 * Copyright (c) 2022 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <birdsong/endpoints_types.h>
#include <birdsong/hid.h>
#include <birdsong/hid_indicators_types.h>

birdsong_hid_indicators_t birdsong_hid_indicators_get_current_profile(void);
birdsong_hid_indicators_t birdsong_hid_indicators_get_profile(struct zmk_endpoint_instance endpoint);
void birdsong_hid_indicators_set_profile(birdsong_hid_indicators_t indicators,
                                    struct zmk_endpoint_instance endpoint);

void birdsong_hid_indicators_process_report(struct birdsong_hid_led_report_body *report,
                                       struct zmk_endpoint_instance endpoint);
