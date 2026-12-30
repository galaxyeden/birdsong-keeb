/*
 * Copyright (c) 2026 eden ariel and ember ana
 * birdsong power management states for nRF5340
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

// clang-format Language: C

#pragma once

/*
 * The 30s idle timer is hardcoded because it is used to notify BLE hosts of
 * user inactivity. Apple's design guidelines require this within 30 seconds,
 * and are available at
 * https://developer.apple.com/accessories/Accessory-Design-Guidelines.pdf
 */
#define BIRDSONG_IDLE_TIME_MSEC       30000
#define BIRDSONG_SLEEP_TIME_MSEC      CONFIG_BIRDSONG_SLEEP_TIMER
#define BIRDSONG_SOFT_OFF_TIME_MSEC   CONFIG_BIRDSONG_SOFT_OFF_TIMER
#define BOOT_MODE_ADAFRUIT_BOOTLOADER 0x57

enum birdsong_pwr_state {
  PWR_STATE_HIGH,        // highest performance/low latency state
  PWR_STATE_BALANCED,    // normal use
  PWR_STATE_LOW,         // idle
  PWR_STATE_SLEEP,       // deep idle, wakable
  PWR_STATE_OFF,         // requires action to wake (system lock)
  PWR_STATE_REBOOP,      // special state to restart keyboard
  PWR_STATE_HW_REBOOP,   // as above, but hard disconnects power if possible
  PWR_STATE_BOOPLOADER,  // enter system bootloader
  PWR_STATE_SHIP,        // enter charger ship mode if possible
  PWR_STATE_COUNT,
};

int set_birdsong_pwrmgmt_state(enum birdsong_pwr_state);