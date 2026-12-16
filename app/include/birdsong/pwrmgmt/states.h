/*
 * Copyright (c) 2026 eden ariel and ember ana
 * birdsong power management states for nRF5340
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#pragma once

enum birdsong_power_state {
    PWR_STATE_HIGH, // highest performance/low latency state
    PWR_STATE_BALANCED, // normal use
    PWR_STATE_LOW, // idle
    PWR_STATE_SLEEP, // deep idle, wakable
    PWR_STATE_OFF, // requires action to wake
    PWR_STATE_REBOOP, // special state to restart keyboard
    PWR_STATE_HW_REBOOP, // as above, but hard disconnects power if possible
    PWR_STATE_BOOPLOADER, // enter system bootloader
    PWR_STATE_SHIP, // enter charger ship mode if possible
    PWR_STATE_COUNT,
};

int set_birdsong_pwrmgmt_state(enum birdsong_power_state);