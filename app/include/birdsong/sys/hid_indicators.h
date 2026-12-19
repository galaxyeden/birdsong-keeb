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

#include <birdsong/sys/endpoints_types.h>
#include <birdsong/sys/hid.h>
#include <birdsong/sys/hid_indicators_types.h>

birdsong_hid_indicators_t birdsong_hid_indicators_get_current_profile(void);
birdsong_hid_indicators_t birdsong_hid_indicators_get_profile(struct birdsong_endpoint_instance endpoint);
void birdsong_hid_indicators_set_profile(birdsong_hid_indicators_t indicators,
                                    struct birdsong_endpoint_instance endpoint);

void birdsong_hid_indicators_process_report(struct birdsong_hid_led_report_body *report,
                                       struct birdsong_endpoint_instance endpoint);
