/*
 * birdsong project keyboard firmware
 * Copyright (c) 2027 eden ariel and the birdsong team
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
#include <birdsong/sys/hid_indicators.h>
#include <birdsong/events/hid_indicators_changed.h>
#include <birdsong/events/endpoint_changed.h>
#include <birdsong/split/central.h>

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

extern struct k_work_q *birdsong_workqueue_lowpri_work_q;

static birdsong_hid_indicators_t hid_indicators[BIRDSONG_ENDPOINT_COUNT];

birdsong_hid_indicators_t birdsong_hid_indicators_get_current_profile(void) {
    return birdsong_hid_indicators_get_profile(birdsong_endpoint_get_selected());
}

birdsong_hid_indicators_t birdsong_hid_indicators_get_profile(struct birdsong_endpoint_instance endpoint) {
    const int profile = birdsong_endpoint_instance_to_index(endpoint);
    return hid_indicators[profile];
}

static void raise_led_changed_event(struct k_work *_work) {
    const birdsong_hid_indicators_t indicators = birdsong_hid_indicators_get_current_profile();

    raise_birdsong_hid_indicators_changed((struct birdsong_hid_indicators_changed){.indicators = indicators});

#if IS_ENABLED(CONFIG_BIRDSONG_SPLIT_PERIPHERAL_HID_INDICATORS) && IS_ENABLED(CONFIG_BIRDSONG_SPLIT)
    birdsong_split_central_update_hid_indicator(indicators);
#endif
}

static K_WORK_DEFINE(led_changed_work, raise_led_changed_event);

void birdsong_hid_indicators_set_profile(birdsong_hid_indicators_t indicators,
                                    struct birdsong_endpoint_instance endpoint) {
    int profile = birdsong_endpoint_instance_to_index(endpoint);

    // This write is not happening on the main thread. To prevent potential data races, every
    // operation involving hid_indicators must be atomic. Currently, each function either reads
    // or writes only one entry at a time, so it is safe to do these operations without a lock.
    hid_indicators[profile] = indicators;

    k_work_submit_to_queue(birdsong_workqueue_lowpri_work_q, &led_changed_work);
}

void birdsong_hid_indicators_process_report(struct birdsong_hid_led_report_body *report,
                                       struct birdsong_endpoint_instance endpoint) {
    const birdsong_hid_indicators_t indicators = (birdsong_hid_indicators_t)report->leds;
    birdsong_hid_indicators_set_profile(indicators, endpoint);

    LOG_DBG("Update HID indicators: endpoint=%d, indicators=%x", endpoint.transport, indicators);
}

static int profile_listener(const birdsong_event_t *eh) {
    raise_led_changed_event(NULL);
    return 0;
}

BIRDSONG_LISTENER(profile_listener, profile_listener);
BIRDSONG_SUBSCRIPTION(profile_listener, birdsong_endpoint_changed);
