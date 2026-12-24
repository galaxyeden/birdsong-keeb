/*
 * birdsong project keyboard BLE support
 * Copyright (c) 2026 eden ariel and the birdsong team
 *
 * Based on ZMK, which was released under the MIT license
 * and can be found at https://github.com/zmkfirmware/zmk
 * and is Copyright (c) The ZMK Contributors
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <zephyr/device.h>
#include <zephyr/init.h>

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/bluetooth/hci_types.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/settings/settings.h>
#include <zephyr/sys/atomic.h>
#include <zephyr/sys/ring_buffer.h>

#if IS_ENABLED(CONFIG_SETTINGS)
#include <zephyr/settings/settings.h>
#endif  // IS_ENABLED(CONFIG_SETTINGS)

#if IS_ENABLED(CONFIG_BT_STM32WBA)
#include <birdsong/ble/stm32wba_quirks.h>
#endif  // IS_ENABLED(CONFIG_BT_STM32WBA)

#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

#include <birdsong.h>
#include <birdsong/ble/ble.h>
#include <birdsong/ble/ble_hid.h>
#include <birdsong/events/ble_active_profile_changed.h>
#include <birdsong/events/event_manager.h>
#include <birdsong/input/keys.h>
#include <birdsong/split/bluetooth/uuid.h>

extern struct k_work_q* birdsong_main_work_q;

#if IS_ENABLED(CONFIG_BIRDSONG_PRIMARY)
#include <birdsong/events/endpoint_changed.h>
#include <birdsong/sys/endpoints.h>
#endif  // IS_ENABLED(CONFIG_BIRDSONG_PRIMARY)

#if IS_ENABLED(CONFIG_BIRDSONG_BLE_PASSKEY_ENTRY)
#include <birdsong/events/keycode_state_changed.h>
static atomic_ptr_t auth_passkey_entry_conn;
static K_MUTEX_DEFINE(passkey_lock);
RING_BUF_DECLARE(passkey_entries, PASSKEY_DIGITS);

static struct bt_conn* take_passkey_entry(struct bt_conn* conn) {
  struct bt_conn* entry = NULL;
  k_mutex_lock(&passkey_lock, K_FOREVER);
  if (conn == NULL || atomic_ptr_get(&auth_passkey_entry_conn) == conn) {
    entry = atomic_ptr_clear(&auth_passkey_entry_conn);
    ring_buf_reset(&passkey_entries);
  }
  k_mutex_unlock(&passkey_lock);
  return entry;
}

static void cancel_passkey_conn(struct bt_conn* conn) {
  if (conn != NULL) {
    int err = bt_conn_auth_cancel(conn);
    if (err) {
      LOG_DBG("passkey entry cancellation error: %d)", err);
    }
    ble_advert_change_unlock(conn);
    bt_conn_unref(conn);
  }
}

static void clear_passkey_entry(struct bt_conn* conn) {
  struct bt_conn* entry = take_passkey_entry(conn);
  if (entry != NULL) {
    bt_conn_unref(entry);
  }
}
#endif  // IS_ENABLED(CONFIG_BIRDSONG_BLE_PASSKEY_ENTRY)

BUILD_ASSERT((CONFIG_BT_DIS_PNP_PID != 0x0 && CONFIG_BT_DIS_PNP_VID != 0x0),
             "Bluetooth VID and/or PID not set");

struct birdsong_ble_status birdsong_ble_status = {
    .mode            = BLE_MODE_ACTIVE,
    .latency_enabled = true,
};
struct birdsong_ble_status*  birds_ble = &birdsong_ble_status;
static struct bt_le_ext_adv* adv_set;
static int8_t                adv_tx_power;
static atomic_t              adv_name_changed;

static atomic_ptr_t advert_change_lock_conn = ATOMIC_PTR_INIT(NULL);

static inline bool advert_change_locked(void) {
  return atomic_ptr_get(&advert_change_lock_conn) != NULL;
};

static struct birdsong_ble_profile profiles[BIRDSONG_BLE_PROFILE_COUNT];
static uint8_t                     active_profile;

BUILD_ASSERT(DEVICE_NAME_LEN <= CONFIG_BT_DEVICE_NAME_MAX,
             "ERROR: BLE device name is too long. Max length: " STRINGIFY(
                 CONFIG_BT_DEVICE_NAME_MAX));

#if IS_ENABLED(CONFIG_BIRDSONG_SPLIT_BLE) && \
    IS_ENABLED(CONFIG_BIRDSONG_SPLIT_ROLE_CENTRAL)

static bt_addr_le_t peripheral_addrs[BIRDSONG_SPLIT_BLE_PERIPHERAL_COUNT];

#endif /* IS_ENABLED(CONFIG_BIRDSONG_SPLIT_ROLE_CENTRAL) */

static void raise_profile_changed_event(void) {
  raise_birdsong_ble_active_profile_changed(
      (struct birdsong_ble_active_profile_changed){
          .index = active_profile, .profile = &profiles[active_profile]});
}

static void raise_profile_changed_event_callback(struct k_work* work) {
  raise_profile_changed_event();
}

K_WORK_DEFINE(raise_profile_changed_event_work,
              raise_profile_changed_event_callback);

bool birdsong_ble_active_profile_is_open(void) {
  return birdsong_ble_profile_is_open(active_profile);
}

bool birdsong_ble_profile_is_open(uint8_t index) {
  if (index >= BIRDSONG_BLE_PROFILE_COUNT) {
    return false;
  }
  return !bt_addr_le_cmp(&profiles[index].peer, BT_ADDR_LE_ANY);
}

static void refresh_conn_power(void);

void set_profile_address(uint8_t index, const bt_addr_le_t* addr) {
  char setting_name[17];
  char addr_str[BT_ADDR_LE_STR_LEN];

  bt_addr_le_to_str(addr, addr_str, sizeof(addr_str));

  memcpy(&profiles[index].peer, addr, sizeof(bt_addr_le_t));
  sprintf(setting_name, "ble/profiles/%d", index);
  LOG_DBG("Setting profile addr for %s to %s", setting_name, addr_str);
#if IS_ENABLED(CONFIG_SETTINGS)
  settings_save_one(setting_name, &profiles[index],
                    sizeof(struct birdsong_ble_profile));
#endif  // IS_ENABLED(CONFIG_SETTINGS)
  k_work_submit(&raise_profile_changed_event_work);
  refresh_conn_power();
}

bool birdsong_ble_active_profile_is_connected(void) {
  return birdsong_ble_profile_is_connected(active_profile);
}

bool birdsong_ble_profile_is_connected(uint8_t index) {
  if (index >= BIRDSONG_BLE_PROFILE_COUNT) {
    return false;
  }
  struct bt_conn*     conn;
  struct bt_conn_info info;
  bt_addr_le_t*       addr = &profiles[index].peer;
  if (!bt_addr_le_cmp(addr, BT_ADDR_LE_ANY)) {
    return false;
  } else if ((conn = bt_conn_lookup_addr_le(BT_ID_DEFAULT, addr)) == NULL) {
    return false;
  }

  int err = bt_conn_get_info(conn, &info);
  bt_conn_unref(conn);

  return err == 0 && info.state == BT_CONN_STATE_CONNECTED;
}

static int checked_adv_stop(void) {
  int err;

  if (adv_set != NULL) {
    err = bt_le_ext_adv_stop(adv_set);
    if (err) {
      LOG_ERR("Failed to stop advertising (err %d)", err);
      return err;
    }
  }

  birds_ble->adv_type = BIRDSONG_ADV_NONE;
  return 0;
}

static enum advertising_rate desired_advertising_rate(void) {
  if (birds_ble->mode != BLE_MODE_ACTIVE) {
    return BIRDSONG_ADV_RATE_SLOW;
  }

  if (birdsong_ble_active_profile_is_open()) {
    return BIRDSONG_ADV_RATE_FAST;
  }

#if IS_ENABLED(CONFIG_BIRDSONG_PRIMARY)
  if (birdsong_endpoint_is_connected()) {
    return BIRDSONG_ADV_RATE_SLOW;
  }
#else
  if (birdsong_ble_active_profile_is_connected()) {
    return BIRDSONG_ADV_RATE_SLOW;
  }
#endif  // IS_ENABLED(CONFIG_BIRDSONG_PRIMARY)

  return BIRDSONG_ADV_RATE_FAST;
}

static void update_advertising_callback(struct k_work* work);

static K_WORK_DELAYABLE_DEFINE(update_advertising_work,
                               update_advertising_callback);

static void queue_advertising_update(void) {
  k_work_reschedule_for_queue(birdsong_main_work_q, &update_advertising_work,
                              K_NO_WAIT);
}

static void advertising_connected(struct bt_le_ext_adv*                adv,
                                  struct bt_le_ext_adv_connected_info* info) {
  queue_advertising_update();
}

#if IS_ENABLED(CONFIG_BT_PRIVACY)
static void check_rpa_advertising(struct k_work* work) {
  queue_advertising_update();
}

static K_WORK_DELAYABLE_DEFINE(rpa_advertising_work, check_rpa_advertising);

static bool advertising_rpa_expired(struct bt_le_ext_adv* adv) {
  int err = k_work_reschedule(&rpa_advertising_work, K_SECONDS(3));
  if (err < 0) {
    LOG_ERR("Failed to schedule advertising check after RPA expiry, err: %d)",
            err);
  }
  return true;
}
#endif  // IS_ENABLED(CONFIG_BT_PRIVACY)

static const struct bt_le_ext_adv_cb advertising_callbacks = {
    .connected = advertising_connected,
#if IS_ENABLED(CONFIG_BT_PRIVACY)
    .rpa_expired = advertising_rpa_expired,
#endif  // IS_ENABLED(CONFIG_BT_PRIVACY)
};

static int configure_adv_set(const bt_addr_le_t*   peer,
                             enum advertising_rate rate) {
  int      err;
  uint32_t options = BIRDSONG_ADV_OPTIONS;
  uint16_t int_min = BLE_ADVERT_INTERVAL_MIN_ACTIVE_SEEKING;
  uint16_t int_max = BLE_ADVERT_INTERVAL_MAX_ACTIVE_SEEKING;

  if (rate == BIRDSONG_ADV_RATE_SLOW) {
    int_min = BLE_ADVERT_INTERVAL_MIN_CONN_OR_INACT;
    int_max = BLE_ADVERT_INTERVAL_MAX_CONN_OR_INACT;
  }

  if (peer != NULL) {
    options |= BT_LE_ADV_OPT_DIR_MODE_LOW_DUTY;
  }

  struct bt_le_adv_param param =
      BT_LE_ADV_PARAM_INIT(options, int_min, int_max, peer);

  if (adv_set == NULL) {
    err = bt_le_ext_adv_create(&param, &advertising_callbacks, &adv_set);
  } else {
    err = bt_le_ext_adv_update_param(adv_set, &param);
  }

  if (err) {
    LOG_ERR("Failed to configure advertising set,err: %d", err);
    return err;
  }

  struct bt_le_ext_adv_info info;
  if (bt_le_ext_adv_get_info(adv_set, &info) == 0) {
    adv_tx_power = info.tx_power;
  }

  return 0;
}

static int set_adv_data(bool directed) {
  const char* name = bt_get_name();
  if (!name) {
    name = CONFIG_BT_DEVICE_NAME;
  }

  const uint8_t flags =
      directed ? BT_LE_AD_NO_BREDR : (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR);

  struct bt_data ad[] = {
      BT_DATA(BT_DATA_FLAGS, &flags, sizeof(flags)),
      BT_DATA_BYTES(BT_DATA_GAP_APPEARANCE,
                    BT_BYTES_LIST_LE16(CONFIG_BT_DEVICE_APPEARANCE)),
#if IS_ENABLED(CONFIG_BT_BAS)
      BT_DATA_BYTES(BT_DATA_UUID16_SOME,
                    BT_UUID_16_ENCODE(BT_UUID_HIDS_VAL), /* HID Service */
                    BT_UUID_16_ENCODE(BT_UUID_BAS_VAL)   /* Battery Service */
                    ),
#else
      BT_DATA_BYTES(BT_DATA_UUID16_SOME,
                    BT_UUID_16_ENCODE(BT_UUID_HIDS_VAL) /* HID Service */
                    ),
#endif  // IS_ENABLED(CONFIG_BT_BAS)
      BT_DATA(BT_DATA_TX_POWER, &adv_tx_power, sizeof(adv_tx_power)),
      BT_DATA_BYTES(BT_DATA_PERIPHERAL_INT_RANGE,
                    BT_BYTES_LIST_LE16(CONFIG_BT_PERIPHERAL_PREF_MIN_INT),
                    BT_BYTES_LIST_LE16(CONFIG_BT_PERIPHERAL_PREF_MAX_INT)),
      BT_DATA(BT_DATA_NAME_COMPLETE, name, strlen(name)),
  };

  int err = bt_le_ext_adv_set_data(adv_set, ad, ARRAY_SIZE(ad), NULL, 0);

  if (err) {
    LOG_ERR("Failed to set advertising data (err %d)", err);
  }

  return err;
}

static int checked_dir_adv(enum advertising_rate rate) {
  int             err;
  bt_addr_le_t*   addr = birdsong_ble_active_profile_addr();
  struct bt_conn* conn = bt_conn_lookup_addr_le(BT_ID_DEFAULT, addr);

  if (conn != NULL) { /* TODO: Check status of connection */
    LOG_DBG("Skipping advertising, profile host is already connected");
    bt_conn_unref(conn);
    return 0;
  }

  err = configure_adv_set(addr, rate);
  if (err) {
    return err;
  }

  err = set_adv_data(true);
  if (err) {
    return err;
  }

  err = bt_le_ext_adv_start(adv_set, BT_LE_EXT_ADV_START_DEFAULT);
  if (err) {
    LOG_ERR("Advertising failed to start (err %d)", err);
    return err;
  }
  birds_ble->adv_type = BIRDSONG_ADV_DIR;
  birds_ble->adv_rate = rate;

  return err;
}

static int checked_open_adv(enum advertising_rate rate) {
  int err;

  err = configure_adv_set(NULL, rate);
  if (err) {
    return err;
  }

  err = set_adv_data(false);
  if (err) {
    return err;
  }

  err = bt_le_ext_adv_start(adv_set, BT_LE_EXT_ADV_START_DEFAULT);
  if (err) {
    LOG_ERR("Advertising failed to start (err %d)", err);
    return err;
  }
  birds_ble->adv_type = BIRDSONG_ADV_CONN;
  birds_ble->adv_rate = rate;

  return err;
}

static int update_advertising_state(bool name_changed) {
  int                   err          = 0;
  enum advertising_type desired_adv  = BIRDSONG_ADV_NONE;
  enum advertising_rate desired_rate = desired_advertising_rate();

  if (adv_set != NULL) {
    struct bt_le_ext_adv_info info;

    err = bt_le_ext_adv_get_info(adv_set, &info);
    if (err == -EINVAL) {
      // this ensures that an invalid advertising set updates the current
      // advertising status
      adv_set             = NULL;
      birds_ble->adv_type = BIRDSONG_ADV_NONE;
    } else if (err) {
      LOG_ERR("Failed to check advertising state, error: %d)", err);
      return err;
    } else if ((birds_ble->adv_type == BIRDSONG_ADV_NONE) !=
               (info.ext_adv_state == BT_LE_EXT_ADV_STATE_DISABLED)) {
      // Stop also releases the slot reserved by an advertiser paused for RPA.
      err = checked_adv_stop();
      if (err) {
        return err;
      }
    }
  }

  if (birdsong_ble_active_profile_is_open() ||
      !birdsong_ble_active_profile_is_connected()) {
    // don't use directed advertising for private addresses
    desired_adv = BIRDSONG_ADV_CONN;
  }
  LOG_DBG("advertising from %d to %d, rate %d to %d", birds_ble->adv_type,
          desired_adv, birds_ble->adv_rate, desired_rate);

  // directed advertising is always restarted, since the active profile may have
  // changed
  if (desired_adv == birds_ble->adv_type && desired_adv != BIRDSONG_ADV_DIR &&
      (desired_adv == BIRDSONG_ADV_NONE ||
       desired_rate == birds_ble->adv_rate)) {
    return desired_adv == BIRDSONG_ADV_CONN && name_changed
               ? set_adv_data(false)
               : 0;
  }

  if (birds_ble->adv_type != BIRDSONG_ADV_NONE) {
    err = checked_adv_stop();
    if (err) {
      return err;
    }
  }

  switch (desired_adv) {
    case BIRDSONG_ADV_DIR:
      err = checked_dir_adv(desired_rate);
      break;
    case BIRDSONG_ADV_CONN:
      err = checked_open_adv(desired_rate);
      break;
    case BIRDSONG_ADV_NONE:
      break;
    default:
      LOG_WRN("desired advertising type not valid");
  }

  return err;
}

static void update_advertising_callback(struct k_work* work) {
  if (birds_ble->mode == BLE_MODE_SLEEP || !bt_is_ready() ||
      advert_change_locked()) {
    return;
  }

  bool name_changed = atomic_clear(&adv_name_changed) != 0;
  if (update_advertising_state(name_changed) != 0) {
    if (name_changed) {
      atomic_set(&adv_name_changed, 1);
    }
    int err = k_work_schedule_for_queue(birdsong_main_work_q,
                                        &update_advertising_work, K_SECONDS(5));
    if (err < 0) {
      LOG_ERR("Failed to schedule advertising recovery retry, err: %d", err);
    }
  }
}

static bool is_conn_inactive_profile(const struct bt_conn* conn) {
  ARRAY_FOR_EACH(profiles, i) {
    if (i != active_profile &&
        bt_addr_le_cmp(bt_conn_get_dst(conn), &profiles[i].peer) == 0) {
      return true;
    }
  }
  return false;
}

static enum conn_power_level conn_power_level(const struct bt_conn* conn) {
  if (is_conn_inactive_profile(conn)) {
    return CONN_POWER_INACTIVE;
  }
  return birds_ble->mode == BLE_MODE_ACTIVE ? CONN_POWER_ACTIVE
                                            : CONN_POWER_IDLE;
}

static void schedule_conn_power_update(void);

static atomic_t conn_param_pending[CONFIG_BT_MAX_CONN];
static int64_t  conn_param_sent_at[CONFIG_BT_MAX_CONN];

// Both policies share one outstanding parameter update per connection.
static bool conn_param_update_pending(uint8_t index, int64_t* next_retry) {
  atomic_val_t pending = atomic_get(&conn_param_pending[index]);
  if (!pending) {
    return false;
  }

  int64_t remaining = CONFIG_BT_CONN_PARAM_RETRY_TIMEOUT -
                      (k_uptime_get() - conn_param_sent_at[index]);
  if (remaining <= 0) {
    atomic_clear(&conn_param_pending[index]);
    return false;
  }

  *next_retry = MIN(*next_retry, remaining);
  return true;
}

static int request_conn_params(struct bt_conn*                conn,
                               const struct bt_le_conn_param* param,
                               int64_t*                       next_retry) {
  uint8_t index = bt_conn_index(conn);
  int     err;

  conn_param_sent_at[index] = k_uptime_get();
  atomic_set(&conn_param_pending[index], param->latency + 1);
  *next_retry = MIN(*next_retry, CONFIG_BT_CONN_PARAM_RETRY_TIMEOUT);
  err         = bt_conn_le_param_update(conn, param);
  if (err) {
    atomic_clear(&conn_param_pending[index]);
  }
  return err;
}

struct conn_param_lvl {
  uint16_t interval_min;
  uint16_t interval_max;
  uint16_t latency;
};

// parameters requested from the host in turn while the active profile is in
// use, if the max is refused the host's parameters are accepted for the
// connection
static const struct conn_param_lvl conn_param_lvls[] = {
    {         CONFIG_BT_PERIPHERAL_PREF_MIN_INT,CONFIG_BT_PERIPHERAL_PREF_MAX_INT,
     CONFIG_BT_PERIPHERAL_PREF_LATENCY                                                        },
    {CONFIG_BIRDSONG_BLE_FALLBACK_CONN_INTERVAL,
     CONFIG_BIRDSONG_BLE_FALLBACK_CONN_INTERVAL,          CONFIG_BIRDSONG_BLE_FALLBACK_LATENCY},
    {     CONFIG_BIRDSONG_BLE_MAX_CONN_INTERVAL,
     CONFIG_BIRDSONG_BLE_MAX_CONN_INTERVAL, CONFIG_BIRDSONG_BLE_MAX_CONN_INTERVAL_LATENCY     },
};

#define CONN_PARAM_LVL_COUNT ARRAY_SIZE(conn_param_lvls)

static uint8_t  conn_param_lvl[CONFIG_BT_MAX_CONN];
static atomic_t conn_param_lvl_request[CONFIG_BT_MAX_CONN];
static int64_t  conn_connected_at[CONFIG_BT_MAX_CONN];

static uint16_t active_latency(uint16_t interval) {
  ARRAY_FOR_EACH(conn_param_lvls, i) {
    if (interval <= conn_param_lvls[i].interval_max) {
      return conn_param_lvls[i].latency;
    }
  }
  return conn_param_lvls[CONN_PARAM_LVL_COUNT - 1].latency;
}

// if the host sets parameters that are at least as low latency as a level not
// tried yet, we can accept what the host says
static bool conn_params_settled(uint8_t index, uint16_t interval,
                                uint16_t latency) {
  if (conn_param_lvl[index] >= CONN_PARAM_LVL_COUNT) {
    return true;
  }

  for (uint8_t i = 0; i <= conn_param_lvl[index]; i++) {
    if (interval <= conn_param_lvls[i].interval_max &&
        latency <= conn_param_lvls[i].latency) {
      return true;
    }
  }
  return false;
}

static void conn_param_lvl_answered(uint8_t index, bool refused) {
  atomic_val_t requested = atomic_get(&conn_param_lvl_request[index]);

  if (!requested || !atomic_cas(&conn_param_lvl_request[index], requested, 0)) {
    return;
  }

  uint8_t lvl = requested - 1;
  if (!refused) {
    LOG_DBG("host accepted connection parameter level %u", lvl);
    return;
  }

  if (conn_param_lvl[index] == lvl) {
    conn_param_lvl[index] = lvl + 1;
  }

  if (conn_param_lvl[index] >= CONN_PARAM_LVL_COUNT) {
    LOG_INF("host refused all connection parameter levels, using host params");
  } else {
    LOG_DBG("host refused connection parameter levels %u", lvl);
  }
}

static bool    idle_latency_raised[CONFIG_BT_MAX_CONN];
static uint8_t idle_latency_attempts[CONFIG_BT_MAX_CONN];

static void apply_idle_latency(struct bt_conn*            conn,
                               const struct bt_conn_info* info,
                               int64_t*                   next_retry) {
  char                  addr[BT_ADDR_LE_STR_LEN];
  uint8_t               index  = bt_conn_index(conn);
  enum conn_power_level level  = conn_power_level(conn);
  bool                  active = level == CONN_POWER_ACTIVE;
  uint16_t              latency;
  int                   err;

  switch (level) {
    case CONN_POWER_INACTIVE:
      latency = CONFIG_BIRDSONG_BLE_INACTIVE_LATENCY;
      break;
    case CONN_POWER_ACTIVE:
      latency = active_latency(info->le.interval_us / 1250U);
      break;
    default:
      latency = CONFIG_BIRDSONG_BLE_IDLE_LATENCY;
      break;
  }

  if (active && !idle_latency_raised[index]) {
    return;
  }

  if (conn_param_update_pending(index, next_retry)) {
    return;
  }

  uint32_t interval_us = info->le.interval_us;
  if (!IN_RANGE(interval_us, 7500U, 4000000U) || interval_us % 1250U) {
    LOG_WRN("Cannot request peripheral latency at interval %u us", interval_us);
    if (active) {
      idle_latency_raised[index] = false;
    }
    return;
  }

  uint32_t max_latency =
      (BLE_SUPERVISION_TIMEOUT_MAX * 10000U - 1U) / (2U * interval_us) - 1U;
  latency = MIN(latency, max_latency);
  if (info->le.latency == latency) {
    idle_latency_attempts[index] = 0;
    idle_latency_raised[index] =
        !active && latency != active_latency(interval_us / 1250U);
    return;
  }

  int64_t elapsed = k_uptime_get() - conn_param_sent_at[index];
  if (idle_latency_attempts[index] > 0 &&
      elapsed < CONFIG_BT_CONN_PARAM_RETRY_TIMEOUT) {
    *next_retry =
        MIN(*next_retry, CONFIG_BT_CONN_PARAM_RETRY_TIMEOUT - elapsed);
    return;
  }

  bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));

  if (idle_latency_attempts[index] >= CONFIG_BT_CONN_PARAM_RETRY_COUNT) {
    if (active) {
      LOG_WRN("%s: host refused restoring peripheral latency", addr);
      idle_latency_raised[index] = false;
    }
    return;
  }

  uint16_t interval = interval_us / 1250U;
  uint32_t needed_timeout =
      (uint64_t)2U * interval_us * (latency + 1U) / 10000U + 1U;
  const struct bt_le_conn_param param = BT_LE_CONN_PARAM_INIT(
      interval, interval, latency,
      CLAMP(MAX(info->le.timeout, needed_timeout), BLE_SUPERVISION_TIMEOUT_MIN,
            BLE_SUPERVISION_TIMEOUT_MAX));

  idle_latency_attempts[index]++;
  if (!active) {
    idle_latency_raised[index] = true;
  }

  LOG_DBG("%s: requesting peripheral latency %d (attempt %d)", addr, latency,
          idle_latency_attempts[index]);
  err = request_conn_params(conn, &param, next_retry);
  if (err) {
    LOG_WRN("%s: peripheral latency request failed (err %d)", addr, err);
  }
}

static void refresh_conn_power(void) {
  ARRAY_FOR_EACH(idle_latency_attempts, i) { idle_latency_attempts[i] = 0; }
  schedule_conn_power_update();
}

// this function runs vendor-specific startup configuration (quirks)
static void ble_chip_config(void) {
  birds_ble->latency_enabled = true;
#if IS_ENABLED(CONFIG_BT_STM32WBA)
  int err;
  err = wba_set_tx_power_config();
  if (err) {
    LOG_ERR("Failed to set stm32wba power config, err: %d", err);
    return;
  };
  err = wba_peripheral_latency_mode(false);
  if (err) {
    LOG_ERR("Failed to disable stm32wba latency, err: %d", err);
    return;
  };
#endif  // IS_ENABLED(CONFIG_BT_STM32WBA)
};

static int ble_stack_close(void) {
#if IS_ENABLED(CONFIG_BT_PRIVACY)
  k_work_cancel_delayable(&rpa_advertising_work);
#endif  // IS_ENABLED(CONFIG_BT_PRIVACY)
  k_work_cancel_delayable(&update_advertising_work);

  int err = bt_disable();
  if (err && err != -EALREADY) {
    LOG_ERR("failed to disable bluetooth, err %d", err);
    return err;
  }

  adv_set             = NULL;
  birds_ble->adv_type = BIRDSONG_ADV_NONE;
  return 0;
}

static int ble_stack_disable(void) {
  if (advert_change_locked()) {
    LOG_WRN("deferring sleep due to advert change lock");
    return -EBUSY;
  }

  if (bt_is_ready() && adv_set != NULL) {
    checked_adv_stop();
  }
  return ble_stack_close();
}

static int ble_stack_enable(void) {
  if (bt_is_ready()) {
    return 0;
  };

  int err = bt_enable(NULL);
  if (err == 0) {
    ble_chip_config();
    if (IS_ENABLED(CONFIG_BT_SETTINGS)) {
      err = settings_load_subtree("bt");
    };
  };

  if (bt_is_ready()) {
    if (err != 0) {
      LOG_WRN("Bluetooth enabled, but settings errored: %d", err);
    };
    return 0;
  };

  LOG_ERR("Bluetooth is not ready after enabling, closing stack");
  ble_stack_close();
  return err != 0 ? err : -EAGAIN;
};

int birdsong_update_ble_mode(enum birdsong_ble_mode mode) {
  enum birdsong_ble_mode previous_mode = birds_ble->mode;
  int                    err           = 0;

  if (mode >= BLE_MODE_COUNT) {
    return -EINVAL;
  };

  if (mode != BLE_MODE_SLEEP) {
    err = ble_stack_enable();
    if (err != 0) {
      return err;
    };
  };

  if (mode != birds_ble->mode) {
    LOG_DBG("BLE mode %d -> %d", birds_ble->mode, mode);
    birds_ble->mode = mode;
    if (mode != BLE_MODE_SLEEP) {
      refresh_conn_power();
    };
  };

  if (mode == BLE_MODE_SLEEP) {
    err = ble_stack_disable();
    if (err) {
      birds_ble->mode = previous_mode;
      refresh_conn_power();
    };
  };

  queue_advertising_update();

  return err;
};

// this section creates a lock on advertising changes that can be used, for
// example during pairing to avoid canceling the pairing process

// releases the advertising lock if passkey entry gets stuck, then clears the
// stale connection
static void advert_change_lock_timeout_callback(struct k_work* work) {
  struct bt_conn* conn = atomic_ptr_get(&advert_change_lock_conn);

  if (conn) {
    LOG_DBG("advertising lock timeout reached, releasing lock");
#if IS_ENABLED(CONFIG_BIRDSONG_BLE_PASSKEY_ENTRY)
    struct bt_conn* entry = take_passkey_entry(conn);
    if (entry != NULL) {
      cancel_passkey_conn(entry);
      return;
    }
#endif
    ble_advert_change_unlock(conn);
  }
}

static K_WORK_DELAYABLE_DEFINE(advert_change_lock_timeout_work,
                               advert_change_lock_timeout_callback);

void ble_advert_change_lock(struct bt_conn* conn) {
  struct bt_conn* prev =
      atomic_ptr_set(&advert_change_lock_conn, bt_conn_ref(conn));
  if (prev != NULL) {
    bt_conn_unref(prev);
  };
  LOG_DBG("advertising updates locked for 60s");
  k_work_reschedule(&advert_change_lock_timeout_work,
                    BLE_ADVERT_CHANGE_LOCK_TIMEOUT);
};

// releases the lock if it's held for this connection, then applies deferred
// updates
void ble_advert_change_unlock(struct bt_conn* conn) {
  if (!atomic_ptr_cas(&advert_change_lock_conn, conn, NULL)) {
    return;
  }
  bt_conn_unref(conn);

  LOG_DBG("lock released, applying deferred advertising updates");
  queue_advertising_update();
  schedule_conn_power_update();
}

static void clear_profile_bond(uint8_t profile) {
  if (bt_addr_le_cmp(&profiles[profile].peer, BT_ADDR_LE_ANY)) {
    bt_unpair(BT_ID_DEFAULT, &profiles[profile].peer);
    set_profile_address(profile, BT_ADDR_LE_ANY);
  }
}

void birdsong_ble_clear_bonds(void) {
  LOG_DBG("birdsong_ble_clear_bonds()");

  clear_profile_bond(active_profile);
  queue_advertising_update();
};

void birdsong_ble_clear_all_bonds(void) {
  LOG_DBG("birdsong_ble_clear_all_bonds()");

  // Unpair all profiles
  for (int i = 0; i < BIRDSONG_BLE_PROFILE_COUNT; i++) {
    clear_profile_bond(i);
  }

  // Automatically switch to profile 0
  birdsong_ble_prof_select(0);
};

int birdsong_ble_active_profile_index(void) { return active_profile; }

int birdsong_ble_profile_index(const bt_addr_le_t* addr) {
  for (int i = 0; i < BIRDSONG_BLE_PROFILE_COUNT; i++) {
    if (bt_addr_le_cmp(addr, &profiles[i].peer) == 0) {
      return i;
    }
  }
  return -ENODEV;
}

bt_addr_le_t* birdsong_ble_profile_address(uint8_t index) {
  if (index >= BIRDSONG_BLE_PROFILE_COUNT) {
    return (bt_addr_le_t*)(BT_ADDR_LE_NONE);
  }
  return &profiles[index].peer;
}

#if IS_ENABLED(CONFIG_SETTINGS)
static void ble_save_profile_work(struct k_work* work) {
  settings_save_one("ble/active_profile", &active_profile,
                    sizeof(active_profile));
}

static struct k_work_delayable ble_save_work;
#endif  // IS_ENABLED(CONFIG_SETTINGS)

static int ble_save_profile(void) {
#if IS_ENABLED(CONFIG_SETTINGS)
  return k_work_reschedule(&ble_save_work,
                           K_MSEC(CONFIG_BIRDSONG_SETTINGS_SAVE_DEBOUNCE));
#else
  return 0;
#endif  // IS_ENABLED(CONFIG_SETTINGS)
}

int birdsong_ble_prof_select(uint8_t index) {
  if (index >= BIRDSONG_BLE_PROFILE_COUNT) {
    return -ERANGE;
  };

  LOG_DBG("profile %d", index);
  if (active_profile == index) {
    queue_advertising_update();
    return 0;
  };

  active_profile = index;
#if IS_ENABLED(CONFIG_BIRDSONG_BLE_PASSKEY_ENTRY)
  cancel_passkey_conn(take_passkey_entry(NULL));
#endif  // IS_ENABLED(CONFIG_BIRDSONG_BLE_PASSKEY_ENTRY)
  if (birdsong_ble_active_profile_is_connected()) {
    birdsong_ble_hid_request_wake();
  };
  ble_save_profile();
  refresh_conn_power();
  raise_profile_changed_event();
  queue_advertising_update();
  return 0;
};

int birdsong_ble_prof_next(void) {
  LOG_DBG("");
  return birdsong_ble_prof_select((active_profile + 1) %
                                  BIRDSONG_BLE_PROFILE_COUNT);
};

int birdsong_ble_prof_prev(void) {
  LOG_DBG("");
  return birdsong_ble_prof_select(
      (active_profile + BIRDSONG_BLE_PROFILE_COUNT - 1) %
      BIRDSONG_BLE_PROFILE_COUNT);
};

int birdsong_ble_prof_disconnect(uint8_t index) {
  if (index >= BIRDSONG_BLE_PROFILE_COUNT) return -ERANGE;

  bt_addr_le_t*   addr = &profiles[index].peer;
  struct bt_conn* conn;
  int             result;

  if (!bt_addr_le_cmp(addr, BT_ADDR_LE_ANY)) {
    return -ENODEV;
  } else if ((conn = bt_conn_lookup_addr_le(BT_ID_DEFAULT, addr)) == NULL) {
    return -ENODEV;
  }

  result = bt_conn_disconnect(conn, BT_HCI_ERR_REMOTE_USER_TERM_CONN);
  LOG_DBG("Disconnected from profile %d: %d", index, result);

  bt_conn_drop(&conn);
  return result;
}

bt_addr_le_t* birdsong_ble_active_profile_addr(void) {
  return &profiles[active_profile].peer;
}

struct bt_conn* birdsong_ble_active_profile_conn(void) {
  struct bt_conn* conn;
  bt_addr_le_t*   addr = birdsong_ble_active_profile_addr();

  if (!bt_addr_le_cmp(addr, BT_ADDR_LE_ANY)) {
    LOG_WRN("Not sending, no active address for current profile");
    return NULL;
  } else if ((conn = bt_conn_lookup_addr_le(BT_ID_DEFAULT, addr)) == NULL) {
    LOG_WRN("Not sending, not connected to active profile");
    return NULL;
  }

  return conn;
}

char* birdsong_ble_active_profile_name(void) {
  return profiles[active_profile].name;
}

int birdsong_ble_set_device_name(char* name) {
  int err = bt_set_name(name);
  LOG_DBG("new device name is %s", name);
  if (err) {
    LOG_ERR("Failed to set new device name, error %d", err);
    return err;
  };
  atomic_set(&adv_name_changed, 1);
  queue_advertising_update();
  return 0;
}

#if IS_ENABLED(CONFIG_BIRDSONG_SPLIT_BLE) && \
    IS_ENABLED(CONFIG_BIRDSONG_SPLIT_ROLE_CENTRAL)

int birdsong_ble_put_peripheral_addr(const bt_addr_le_t* addr) {
  for (int i = 0; i < BIRDSONG_SPLIT_BLE_PERIPHERAL_COUNT; i++) {
    // If the address is recognized and already stored in settings, return
    // index and no additional action is necessary.
    if (bt_addr_le_cmp(&peripheral_addrs[i], addr) == 0) {
      LOG_DBG("found existing peripheral address in slot %d", i);
      return i;
    } else {
      char addr_str[BT_ADDR_LE_STR_LEN];
      bt_addr_le_to_str(&peripheral_addrs[i], addr_str, sizeof(addr_str));
      LOG_DBG("peripheral slot %d occupied by %s", i, addr_str);
    }

    // If the peripheral address slot is open, store new peripheral in the
    // slot and return index. This compares against BT_ADDR_LE_ANY as that
    // is the zero value.
    if (bt_addr_le_cmp(&peripheral_addrs[i], BT_ADDR_LE_ANY) == 0) {
      char addr_str[BT_ADDR_LE_STR_LEN];
      bt_addr_le_to_str(addr, addr_str, sizeof(addr_str));
      LOG_DBG("Storing peripheral %s in slot %d", addr_str, i);
      bt_addr_le_copy(&peripheral_addrs[i], addr);

#if IS_ENABLED(CONFIG_SETTINGS)
      char setting_name[32];
      sprintf(setting_name, "ble/peripheral_addresses/%d", i);
      settings_save_one(setting_name, addr, sizeof(bt_addr_le_t));
#endif  // IS_ENABLED(CONFIG_SETTINGS)
      return i;
    }
  }

  // The peripheral does not match a known peripheral and there is no
  // available slot.
  return -ENOMEM;
}

#endif /* IS_ENABLED(CONFIG_BIRDSONG_SPLIT_ROLE_CENTRAL) */

#if IS_ENABLED(CONFIG_SETTINGS)

static int ble_profiles_handle_set(const char* name, size_t len,
                                   settings_read_cb read_cb, void* cb_arg) {
  const char* next;

  LOG_DBG("Setting BLE value %s", name);
  if (settings_name_steq(name, "profiles", &next) && next) {
    char*   endptr;
    uint8_t idx = strtoul(next, &endptr, 10);
    if (*endptr != '\0') {
      LOG_WRN("Invalid profile index: %s", next);
      return -EINVAL;
    }

    if (len != sizeof(struct birdsong_ble_profile)) {
      LOG_ERR("invalid profile size %d, expected %d)", len,
              sizeof(struct birdsong_ble_profile));
      return -EINVAL;
    }

    if (idx >= BIRDSONG_BLE_PROFILE_COUNT) {
      LOG_WRN("profile address for index %d is larger than max %d", idx,
              BIRDSONG_BLE_PROFILE_COUNT);
      return -EINVAL;
    }

    int err =
        read_cb(cb_arg, &profiles[idx], sizeof(struct birdsong_ble_profile));
    if (err <= 0) {
      LOG_ERR("error on profile address from settings: %d)", err);
      return err;
    }

    char addr_str[BT_ADDR_LE_STR_LEN];
    bt_addr_le_to_str(&profiles[idx].peer, addr_str, sizeof(addr_str));

    LOG_DBG("loaded %s address for profile %d", addr_str, idx);
  } else if (settings_name_steq(name, "active_profile", &next) && !next) {
    if (len != sizeof(active_profile)) {
      return -EINVAL;
    }

    int err = read_cb(cb_arg, &active_profile, sizeof(active_profile));
    if (err <= 0) {
      LOG_ERR("failed to handle active profile from settings, error: %d", err);
      return err;
    }
  }
#if IS_ENABLED(CONFIG_BIRDSONG_SPLIT_BLE) && \
    IS_ENABLED(CONFIG_BIRDSONG_SPLIT_ROLE_CENTRAL)
  else if (settings_name_steq(name, "peripheral_addresses", &next) && next) {
    if (len != sizeof(bt_addr_le_t)) {
      return -EINVAL;
    }

    int i = atoi(next);
    if (i < 0 || i >= BIRDSONG_SPLIT_BLE_PERIPHERAL_COUNT) {
      LOG_ERR("failed to store peripheral address in memory");
      return -EINVAL;
    } else {
      int err = read_cb(cb_arg, &peripheral_addrs[i], sizeof(bt_addr_le_t));
      if (err <= 0) {
        LOG_ERR("failed to handle peripheral address from settings, error: %d)",
                err);
        return err;
      }
    }
  }
#endif  // IS_ENABLED(CONFIG_BIRDSONG_SPLIT_BLE) &&
        // IS_ENABLED(CONFIG_BIRDSONG_SPLIT_ROLE_CENTRAL)
  return 0;
};

static int birdsong_ble_complete_startup(void);

static struct settings_handler profiles_handler = {
    .name     = "ble",
    .h_set    = ble_profiles_handle_set,
    .h_commit = birdsong_ble_complete_startup};

#endif /* IS_ENABLED(CONFIG_SETTINGS) */

static bool is_conn_active_profile(const struct bt_conn* conn) {
  return bt_addr_le_cmp(bt_conn_get_dst(conn),
                        &profiles[active_profile].peer) == 0;
}

static void apply_conn_param_lvls(struct bt_conn*            conn,
                                  const struct bt_conn_info* info,
                                  int64_t*                   next_retry) {
  uint8_t  index    = bt_conn_index(conn);
  uint16_t interval = info->le.interval_us / 1250U;
  int64_t  now      = k_uptime_get();
  int      err;

  if (atomic_get(&conn_param_lvl_request[index])) {
    int64_t remaining =
        CONFIG_BT_CONN_PARAM_RETRY_TIMEOUT - (now - conn_param_sent_at[index]);
    if (remaining > 0) {
      *next_retry = MIN(*next_retry, remaining);
      return;
    }
    LOG_DBG("no answer from host to connection parameter request");
    conn_param_lvl_answered(index, true);
  }

  if (conn_power_level(conn) != CONN_POWER_ACTIVE ||
      idle_latency_raised[index] ||
      conn_params_settled(index, interval, info->le.latency)) {
    return;
  }

  if (conn_param_update_pending(index, next_retry)) {
    return;
  }

  int64_t remaining =
      CONFIG_BT_CONN_PARAM_UPDATE_TIMEOUT - (now - conn_connected_at[index]);
  if (remaining > 0) {
    *next_retry = MIN(*next_retry, remaining);
    return;
  }

  uint8_t                      lvl = conn_param_lvl[index];
  const struct conn_param_lvl* t   = &conn_param_lvls[lvl];
  const uint16_t               min_timeout =
      MAX(BLE_SUPERVISION_TIMEOUT_MIN,
          ((t->interval_max * (t->latency + 1U) * 3U) / 8U));
  const uint16_t super_timeout = MAX(info->le.timeout, min_timeout);
  const struct bt_le_conn_param param =
      BT_LE_CONN_PARAM_INIT(t->interval_min, t->interval_max, t->latency,
                            MIN(super_timeout, BLE_SUPERVISION_TIMEOUT_MAX));

  LOG_DBG(
      "host set interval %u latency %u, requesting level %u: interval %u-%u "
      "latency %u timeout %u",
      interval, info->le.latency, lvl, param.interval_min, param.interval_max,
      param.latency, param.timeout);

  atomic_set(&conn_param_lvl_request[index], lvl + 1);
  err = request_conn_params(conn, &param, next_retry);
  if (err) {
    // move on even for local errors, so a request that can't be sent can't
    // keep the negotiation from ending
    LOG_WRN("connection parameter level %u request failed, error: %d", lvl, err);
    conn_param_lvl_answered(index, true);
  }
}

static void apply_conn_power(struct bt_conn* conn, void* data) {
  int64_t*            next_retry = data;
  struct bt_conn_info info;

  if (bt_conn_get_info(conn, &info) || info.role != BT_CONN_ROLE_PERIPHERAL ||
      info.state != BT_CONN_STATE_CONNECTED) {
    return;
  }

  if (!bt_is_ready() || birds_ble->mode == BLE_MODE_SLEEP ||
      advert_change_locked()) {
    return;
  }

  if (bt_conn_get_security(conn) >= BT_SECURITY_L2) {
    apply_idle_latency(conn, &info, next_retry);
  }
  apply_conn_param_lvls(conn, &info, next_retry);
}

static void conn_power_update_callback(struct k_work* work);

static K_WORK_DELAYABLE_DEFINE(conn_power_update_work,
                               conn_power_update_callback);

static void conn_power_update_callback(struct k_work* work) {
  int64_t next_retry = INT64_MAX;

  bt_conn_foreach(BT_CONN_TYPE_LE, apply_conn_power, &next_retry);

  if (next_retry != INT64_MAX) {
    k_work_schedule_for_queue(birdsong_main_work_q, &conn_power_update_work,
                              K_MSEC(next_retry));
  }
}

static void schedule_conn_power_update(void) {
  k_work_reschedule_for_queue(birdsong_main_work_q, &conn_power_update_work,
                              K_NO_WAIT);
}

static void connected(struct bt_conn* conn, uint8_t err) {
  char                addr[BT_ADDR_LE_STR_LEN];
  struct bt_conn_info info;
  LOG_DBG("Connected thread: %p", k_current_get());

  if (bt_conn_get_info(conn, &info)) {
    LOG_WRN("No connection information for BLE connect callback");
    return;
  }

  if (info.role != BT_CONN_ROLE_PERIPHERAL) {
    LOG_DBG("skipping role %d", info.role);
    return;
  }

  bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));
  idle_latency_raised[bt_conn_index(conn)]   = false;
  idle_latency_attempts[bt_conn_index(conn)] = 0;
  conn_param_lvl[bt_conn_index(conn)]        = 0;
  conn_param_sent_at[bt_conn_index(conn)]    = 0;
  conn_connected_at[bt_conn_index(conn)]     = k_uptime_get();
  atomic_clear(&conn_param_lvl_request[bt_conn_index(conn)]);
  atomic_clear(&conn_param_pending[bt_conn_index(conn)]);

  if (err) {
    LOG_WRN("Failed to connect to %s (%u)", addr, err);
    queue_advertising_update();
    return;
  };

  LOG_DBG("connected address %s", addr);

  schedule_conn_power_update();

  if (is_conn_active_profile(conn)) {
    LOG_DBG("active profile connected");
    k_work_submit(&raise_profile_changed_event_work);
  };
};

static void disconnected(struct bt_conn* conn, uint8_t reason) {
  char                addr[BT_ADDR_LE_STR_LEN];
  struct bt_conn_info info;

  bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));

  LOG_DBG("disconnected from %s (reason 0x%02x)", addr, reason);

#if IS_ENABLED(CONFIG_BIRDSONG_BLE_PASSKEY_ENTRY)
  clear_passkey_entry(conn);
#endif
  ble_advert_change_unlock(conn);

  if (bt_conn_get_info(conn, &info)) {
    LOG_WRN("No connection information for BLE disconnect callback");
    return;
  }

  if (info.role != BT_CONN_ROLE_PERIPHERAL) {
    LOG_DBG("skipping role %d", info.role);
    return;
  }

  // We need to do this in a work callback, otherwise the advertising update
  // will still see the connection for a profile as active, and not start
  // advertising yet.
  queue_advertising_update();

  if (is_conn_active_profile(conn)) {
    LOG_DBG("Active profile disconnected");
    k_work_submit(&raise_profile_changed_event_work);
  }
}

static void security_changed(struct bt_conn* conn, bt_security_t level,
                             enum bt_security_err err) {
  char addr[BT_ADDR_LE_STR_LEN];

  bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));

  if (!err) {
    LOG_DBG("Security changed: %s level %u", addr, level);

    // new connections start at the full rate and then apply the
    // idle or inactive profile latency once encrypted
    if (level >= BT_SECURITY_L2) {
      schedule_conn_power_update();
    }

  } else {
    LOG_ERR("Security failed: %s level %u err %d", addr, level, err);
  }
}

static void le_param_updated(struct bt_conn* conn, uint16_t interval,
                             uint16_t latency, uint16_t timeout) {
  char addr[BT_ADDR_LE_STR_LEN];

  bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));

  LOG_DBG("%s: interval %d latency %d timeout %d", addr, interval, latency,
          timeout);

  uint8_t index = bt_conn_index(conn);

  atomic_cas(&conn_param_pending[index], latency + 1, 0);

  if (atomic_get(&conn_param_lvl_request[index])) {
    atomic_clear(&conn_param_pending[index]);
    conn_param_lvl_answered(index,
                            !conn_params_settled(index, interval, latency));
  }

  schedule_conn_power_update();
}

static void le_param_update_rejected(struct bt_conn* conn, uint8_t hci_err) {
  uint8_t index = bt_conn_index(conn);

  LOG_DBG("connection parameter update rejected, err: 0x%02x)", hci_err);

  atomic_clear(&conn_param_pending[index]);
  conn_param_lvl_answered(index, true);
  schedule_conn_power_update();
}

static struct bt_conn_cb conn_callbacks = {
    .connected                = connected,
    .disconnected             = disconnected,
    .security_changed         = security_changed,
    .le_param_updated         = le_param_updated,
    .le_param_update_rejected = le_param_update_rejected,
};

#if IS_ENABLED(CONFIG_BIRDSONG_BLE_PASSKEY_ENTRY)

static void auth_passkey_entry(struct bt_conn* conn) {
  char addr[BT_ADDR_LE_STR_LEN];

  bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));

  LOG_DBG("Passkey entry requested for %s", addr);
  ble_advert_change_lock(conn);
  k_mutex_lock(&passkey_lock, K_FOREVER);
  ring_buf_reset(&passkey_entries);
  struct bt_conn* previous =
      atomic_ptr_set(&auth_passkey_entry_conn, bt_conn_ref(conn));
  k_mutex_unlock(&passkey_lock);
  if (previous != NULL) {
    bt_conn_unref(previous);
  }
}

#endif

static void auth_cancel(struct bt_conn* conn) {
  char addr[BT_ADDR_LE_STR_LEN];

  bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));

#if IS_ENABLED(CONFIG_BIRDSONG_BLE_PASSKEY_ENTRY)
  clear_passkey_entry(conn);
#endif  // IS_ENABLED(CONFIG_BIRDSONG_BLE_PASSKEY_ENTRY)

  ble_advert_change_unlock(conn);

  LOG_DBG("Pairing cancelled: %s", addr);
}

static bool pairing_allowed_for_current_profile(struct bt_conn* conn) {
  return birdsong_ble_active_profile_is_open() ||
         (IS_ENABLED(CONFIG_BT_SMP_ALLOW_UNAUTH_OVERWRITE) &&
          bt_addr_le_cmp(birdsong_ble_active_profile_addr(),
                         bt_conn_get_dst(conn)) == 0);
}

static enum bt_security_err auth_pairing_accept(
    struct bt_conn* conn, const struct bt_conn_pairing_feat* const feat) {
  struct bt_conn_info info;
  bt_conn_get_info(conn, &info);

  LOG_DBG("role %d, open? %s", info.role,
          birdsong_ble_active_profile_is_open() ? "yes" : "no");
  if (info.role == BT_CONN_ROLE_PERIPHERAL &&
      !pairing_allowed_for_current_profile(conn)) {
    LOG_WRN("Rejecting pairing request to taken profile %d", active_profile);
    return BT_SECURITY_ERR_PAIR_NOT_ALLOWED;
  }

  return BT_SECURITY_ERR_SUCCESS;
};

static void auth_pairing_complete(struct bt_conn* conn, bool bonded) {
  struct bt_conn_info info;
  char                addr[BT_ADDR_LE_STR_LEN];
  const bt_addr_le_t* dst = bt_conn_get_dst(conn);

  bt_addr_le_to_str(dst, addr, sizeof(addr));
  bt_conn_get_info(conn, &info);

#if IS_ENABLED(CONFIG_BIRDSONG_BLE_PASSKEY_ENTRY)
  clear_passkey_entry(conn);
#endif
  ble_advert_change_unlock(conn);

  if (info.role != BT_CONN_ROLE_PERIPHERAL) {
    LOG_DBG("SKIPPING FOR ROLE %d", info.role);
    return;
  }

  if (!pairing_allowed_for_current_profile(conn)) {
    LOG_ERR("Pairing completed but current profile is not open: %s", addr);
    bt_unpair(BT_ID_DEFAULT, dst);
    return;
  }

  set_profile_address(active_profile, dst);
  queue_advertising_update();
};

static void auth_pairing_failed(struct bt_conn*      conn,
                                enum bt_security_err reason) {
  char addr[BT_ADDR_LE_STR_LEN];

  bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));
  LOG_WRN("Pairing failed with %s (reason %d)", addr, reason);

#if IS_ENABLED(CONFIG_BIRDSONG_BLE_PASSKEY_ENTRY)
  clear_passkey_entry(conn);
#endif
  ble_advert_change_unlock(conn);
}

static struct bt_conn_auth_cb birdsong_ble_auth_cb_display = {
    .pairing_accept = auth_pairing_accept,

#if IS_ENABLED(CONFIG_BIRDSONG_BLE_PASSKEY_ENTRY)
    .passkey_entry = auth_passkey_entry,
#endif
    .cancel = auth_cancel,
};

static struct bt_conn_auth_info_cb birdsong_ble_auth_info_cb_display = {
    .pairing_complete = auth_pairing_complete,
    .pairing_failed   = auth_pairing_failed,
};

static void birdsong_ble_ready(int err) {
  LOG_DBG("ready? %d", err);
  if (err) {
    LOG_ERR("Bluetooth init failed (err %d)", err);
    return;
  }

  queue_advertising_update();
}

static int birdsong_ble_complete_startup(void) {
  bt_conn_cb_register(&conn_callbacks);
  bt_conn_auth_cb_register(&birdsong_ble_auth_cb_display);
  bt_conn_auth_info_cb_register(&birdsong_ble_auth_info_cb_display);

  birdsong_ble_ready(0);

  return 0;
}

static int birdsong_ble_init(void) {
  int err = birdsong_ble_hid_init();
  if (err) {
    return err;
  }

  err = bt_enable(NULL);

  if (err < 0 && err != -EALREADY) {
    LOG_ERR("BLUETOOTH FAILED (%d)", err);
    return err;
  }
  ble_chip_config();  // needed to run vendor-specific commands not covered by
                      // Zephyr APIs
#if IS_ENABLED(CONFIG_SETTINGS)
  settings_register(&profiles_handler);
  k_work_init_delayable(&ble_save_work, ble_save_profile_work);
#else
  birdsong_ble_complete_startup();
#endif  // IS_ENABLED(CONFIG_SETTINGS)

  return 0;
}

#if IS_ENABLED(CONFIG_BIRDSONG_BLE_PASSKEY_ENTRY)

static bool birdsong_ble_numeric_usage_to_value(const birds_key_t key,
                                                const birds_key_t one,
                                                const birds_key_t zero,
                                                uint8_t*          value) {
  if (key < one || key > zero) {
    return false;
  }

  *value = (key == zero) ? 0 : (key - one + 1);
  return true;
}

static int birdsong_ble_handle_key_user(
    struct birdsong_keycode_state_changed* event) {
  birds_key_t key = event->keycode;

  LOG_DBG("key %d", key);

  if (!atomic_ptr_get(&auth_passkey_entry_conn)) {
    return BIRDSONG_EV_EVENT_BUBBLE;
  }

  k_mutex_lock(&passkey_lock, K_FOREVER);
  if (!atomic_ptr_get(&auth_passkey_entry_conn)) {
    k_mutex_unlock(&passkey_lock);
    LOG_DBG("No connection for passkey entry");
    return BIRDSONG_EV_EVENT_BUBBLE;
  }

  if (event->state) {
    k_mutex_unlock(&passkey_lock);
    LOG_DBG("Key press, ignoring");
    return BIRDSONG_EV_EVENT_HANDLED;
  }

  if (key == HID_USAGE_KEY_KEYBOARD_ESCAPE ||
      key == HID_USAGE_KEY_KEYBOARD_RETURN ||
      key == HID_USAGE_KEY_KEYBOARD_RETURN_ENTER) {
    struct bt_conn* conn = atomic_ptr_clear(&auth_passkey_entry_conn);
    uint8_t         digits[PASSKEY_DIGITS];
    uint32_t count = ring_buf_get(&passkey_entries, digits, PASSKEY_DIGITS);
    k_mutex_unlock(&passkey_lock);

    if (key == HID_USAGE_KEY_KEYBOARD_ESCAPE) {
      cancel_passkey_conn(conn);
      return BIRDSONG_EV_EVENT_HANDLED;
    }

    uint32_t passkey = 0;
    for (int i = 0; i < count; i++) {
      passkey = (passkey * 10) + digits[i];
    }

    int err = bt_conn_auth_passkey_entry(conn, passkey);
    if (err) {
      LOG_WRN("Could not submit passkey (err %d)", err);
      ble_advert_change_unlock(conn);
    }
    bt_conn_unref(conn);
    return BIRDSONG_EV_EVENT_HANDLED;
  }

  uint8_t val;
  if (!(birdsong_ble_numeric_usage_to_value(
            key, HID_USAGE_KEY_KEYBOARD_1_AND_EXCLAMATION,
            HID_USAGE_KEY_KEYBOARD_0_AND_RIGHT_PARENTHESIS, &val) ||
        birdsong_ble_numeric_usage_to_value(key, HID_USAGE_KEY_KEYPAD_1_AND_END,
                                            HID_USAGE_KEY_KEYPAD_0_AND_INSERT,
                                            &val))) {
    k_mutex_unlock(&passkey_lock);
    LOG_DBG("Key not a number, ignoring");
    return BIRDSONG_EV_EVENT_HANDLED;
  }

  if (ring_buf_space_get(&passkey_entries) <= 0) {
    uint8_t discard_val;
    ring_buf_get(&passkey_entries, &discard_val, 1);
  }
  ring_buf_put(&passkey_entries, &val, 1);
  k_mutex_unlock(&passkey_lock);

  return BIRDSONG_EV_EVENT_HANDLED;
}

static int birdsong_ble_listener(const birdsong_event_t* eh) {
  struct birdsong_keycode_state_changed* kc_state;

  kc_state = as_birdsong_keycode_state_changed(eh);

  if (kc_state != NULL) {
    return birdsong_ble_handle_key_user(kc_state);
  }

  return 0;
}

BIRDSONG_LISTENER(birdsong_ble, birdsong_ble_listener);
BIRDSONG_SUBSCRIPTION(birdsong_ble, birdsong_keycode_state_changed);
#endif /* IS_ENABLED(CONFIG_BIRDSONG_BLE_PASSKEY_ENTRY) */

#if IS_ENABLED(CONFIG_BIRDSONG_PRIMARY)

static int birdsong_ble_adv_listener(const birdsong_event_t* eh) {
  if (as_birdsong_endpoint_changed(eh) != NULL) {
    queue_advertising_update();
  }

  return BIRDSONG_EV_EVENT_BUBBLE;
}

BIRDSONG_LISTENER(birdsong_ble_adv, birdsong_ble_adv_listener);
BIRDSONG_SUBSCRIPTION(birdsong_ble_adv, birdsong_endpoint_changed);

#endif /* IS_ENABLED(CONFIG_BIRDSONG_PRIMARY) */

SYS_INIT(birdsong_ble_init, APPLICATION, CONFIG_BIRDSONG_BLE_INIT_PRIORITY);
