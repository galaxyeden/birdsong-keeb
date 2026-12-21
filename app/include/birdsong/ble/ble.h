/*
 * birdsong project keyboard firmware
 * bluetooth headers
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

#include <birdsong/ble/profile.h>
#include <birdsong/input/keys.h>

#define BLE_ADVERT_INTERVAL_MIN_ACTIVE_SEEKING 32  // 20ms
#define BLE_ADVERT_INTERVAL_MAX_ACTIVE_SEEKING 32
#define BLE_ADVERT_INTERVAL_MIN_CONN_OR_INACT  668  // 417.5ms
#define BLE_ADVERT_INTERVAL_MAX_CONN_OR_INACT  668
#define BLE_ADVERT_CHANGE_LOCK_TIMEOUT \
  K_SECONDS(60)  // max time to lock advert changes
#define DEVICE_NAME     CONFIG_BT_DEVICE_NAME
#define DEVICE_NAME_LEN (sizeof(DEVICE_NAME) - 1)

#define BIRDSONG_BLE_IS_CENTRAL             \
  (IS_ENABLED(CONFIG_BIRDSONG_SPLIT_BLE) && \
   IS_ENABLED(CONFIG_BIRDSONG_SPLIT_ROLE_CENTRAL))

#if BIRDSONG_BLE_IS_CENTRAL
#define BIRDSONG_BLE_PROFILE_COUNT \
  (CONFIG_BT_MAX_PAIRED - CONFIG_BIRDSONG_SPLIT_BLE_CENTRAL_PERIPHERALS)
#define BIRDSONG_SPLIT_BLE_PERIPHERAL_COUNT \
  CONFIG_BIRDSONG_SPLIT_BLE_CENTRAL_PERIPHERALS
#else
#define BIRDSONG_BLE_PROFILE_COUNT CONFIG_BT_MAX_PAIRED
#endif

#if IS_ENABLED(CONFIG_BIRDSONG_BLE_EXT_ADV)
#define BIRDSONG_ADV_OPTIONS \
  (BT_LE_ADV_OPT_CONN | BT_LE_ADV_OPT_EXT_ADV | BT_LE_ADV_OPT_USE_TX_POWER)
#else
#define BIRDSONG_ADV_OPTIONS (BT_LE_ADV_OPT_CONN)
#endif

#if IS_ENABLED(CONFIG_BT_SUBRATING)
// BT Core 5.4 Vol 4 Part E 7.8.123: supervision timeout is 10..3200 (N * 10 ms)
#define SUBRATE_SUPERVISION_TIMEOUT_MIN  10
#define SUBRATE_SUPERVISION_TIMEOUT_MAX  3200
#define SUBRATE_FACTOR_MAX               500
#define SUBRATE_MAX_RETRIES              8
#define SUBRATE_RETRY_DELAY_MSEC         250
#define SUBRATE_RESTORE_RETRY_DELAY_MSEC 1000
#define SUBRATE_COMPLETION_TIMEOUT_MSEC  42000  // > kernel's 40 second timeout
#define SUBRATE_COMPLETION_UNKNOWN       (-1)
#endif  //  IS_ENABLED(CONFIG_BT_SUBRATING)

#if IS_ENABLED(CONFIG_BIRDSONG_BLE_PASSKEY_ENTRY)
#define PASSKEY_DIGITS 6
#endif  // IS_ENABLED(CONFIG_BIRDSONG_BLE_PASSKEY_ENTRY)

enum birdsong_ble_mode {
  BLE_MODE_ACTIVE,
  BLE_MODE_IDLE,
  BLE_MODE_SLEEP,
  BLE_MODE_COUNT,
};

enum advertising_type {
  BIRDSONG_ADV_NONE,
  BIRDSONG_ADV_DIR,
  BIRDSONG_ADV_CONN,
  BIRDSONG_ADV_COUNT,
};

enum advertising_rate {
  BIRDSONG_ADV_RATE_FAST,
  BIRDSONG_ADV_RATE_SLOW,
  BIRDSONG_ADV_RATE_COUNT,
};

enum conn_power_level {
  CONN_POWER_ACTIVE,
  CONN_POWER_IDLE,
  CONN_POWER_INACTIVE,
  CONN_POWER_COUNT,
};

struct birdsong_ble_status {
  enum birdsong_ble_mode mode;
  enum advertising_type  adv_type;
  enum advertising_rate  adv_rate;
};

void birdsong_ble_clear_bonds(void);
int  birdsong_ble_prof_next(void);
int  birdsong_ble_prof_prev(void);
int  birdsong_ble_prof_select(uint8_t index);
void birdsong_ble_clear_all_bonds(void);
int  birdsong_ble_prof_disconnect(uint8_t index);

int           birdsong_ble_active_profile_index(void);
int           birdsong_ble_profile_index(const bt_addr_le_t* addr);
bt_addr_le_t* birdsong_ble_profile_address(uint8_t index);

bt_addr_le_t*   birdsong_ble_active_profile_addr(void);
struct bt_conn* birdsong_ble_active_profile_conn(void);

bool birdsong_ble_profile_is_connected(uint8_t index);
bool birdsong_ble_profile_is_open(uint8_t index);

bool  birdsong_ble_active_profile_is_open(void);
bool  birdsong_ble_active_profile_is_connected(void);
char* birdsong_ble_active_profile_name(void);

int birdsong_ble_unpair_all(void);

int birdsong_ble_set_device_name(char* name);

#if IS_ENABLED(CONFIG_BIRDSONG_SPLIT_ROLE_CENTRAL)
int birdsong_ble_put_peripheral_addr(const bt_addr_le_t* addr);
#endif /* IS_ENABLED(CONFIG_BIRDSONG_SPLIT_ROLE_CENTRAL) */

int birdsong_update_ble_mode(enum birdsong_ble_mode);

void ble_advert_change_lock(struct bt_conn* conn);
void ble_advert_change_unlock(struct bt_conn* conn);