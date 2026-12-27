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

#include <birdsong/sys/hid.h>
#include <birdsong/sys/endpoints.h>

struct birdsong_pointingresolution_multipliers {
    uint8_t wheel;
    uint8_t hor_wheel;
};

struct birdsong_pointingresolution_multipliers
birdsong_pointingresolution_multipliers_get_current_profile(void);
struct birdsong_pointingresolution_multipliers
birdsong_pointingresolution_multipliers_get_profile(struct birdsong_endpoint_instance endpoint);
void birdsong_pointingresolution_multipliers_set_profile(
    struct birdsong_pointingresolution_multipliers multipliers, struct birdsong_endpoint_instance endpoint);

void birdsong_pointingresolution_multipliers_process_report(
    const struct birdsong_hid_mouse_resolution_feature_report_body *report,
    struct birdsong_endpoint_instance endpoint);
