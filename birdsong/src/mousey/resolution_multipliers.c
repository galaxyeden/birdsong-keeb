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

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <birdsong/ble/ble.h>
#include <birdsong/sys/endpoints.h>
#include <birdsong/pointing/resolution_multipliers.h>

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

static struct birdsong_pointingresolution_multipliers multipliers[BIRDSONG_ENDPOINT_COUNT] = {
    [0 ... BIRDSONG_ENDPOINT_COUNT - 1] =
        {
            .wheel = 15,
            .hor_wheel = 15,
        },
};

struct birdsong_pointingresolution_multipliers
birdsong_pointingresolution_multipliers_get_current_profile(void) {
    return birdsong_pointingresolution_multipliers_get_profile(birdsong_endpoint_get_selected());
}

struct birdsong_pointingresolution_multipliers
birdsong_pointingresolution_multipliers_get_profile(struct birdsong_endpoint_instance endpoint) {
    const int profile = birdsong_endpoint_instance_to_index(endpoint);
    return multipliers[profile];
}

void birdsong_pointingresolution_multipliers_set_profile(struct birdsong_pointingresolution_multipliers m,
                                                     struct birdsong_endpoint_instance endpoint) {
    int profile = birdsong_endpoint_instance_to_index(endpoint);

    // This write is not happening on the main thread. To prevent potential data races, every
    // operation involving hid_indicators must be atomic. Currently, each function either reads
    // or writes only one entry at a time, so it is safe to do these operations without a lock.
    multipliers[profile] = m;
}

void birdsong_pointingresolution_multipliers_process_report(
    const struct birdsong_hid_mouse_resolution_feature_report_body *report,
    struct birdsong_endpoint_instance endpoint) {
    struct birdsong_pointingresolution_multipliers vals = {
        .wheel = report->wheel_res,
        .hor_wheel = report->hwheel_res,
    };
    birdsong_pointingresolution_multipliers_set_profile(vals, endpoint);

    LOG_DBG("Update resolution multipliers: endpoint=%d, wheel=%d, hor_wheel=%d",
            endpoint.transport, vals.wheel, vals.hor_wheel);
}
