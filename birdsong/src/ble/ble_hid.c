/*
 * birdsong project keyboard BLE HID support
 * Copyright (c) 2026 eden ariel and the birdsong team
 *
 * Based on ZMK, which was released under the MIT license
 * and can be found at https://github.com/zmkfirmware/zmk
 * and is Copyright (c) The ZMK Contributors
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/services/hids.h>

#include <birdsong/ble/ble.h>
#include <birdsong/ble/ble_hid.h>
#include <birdsong/sys/endpoints_types.h>
#include <birdsong/sys/hid.h>
#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY_SMOOTH_SCROLLING)
#include <birdsong/events/ble_active_profile_changed.h>
#include <birdsong/events/event_manager.h>
#include <birdsong/pointing/resolution_multipliers.h>
#endif  // IS_ENABLED(CONFIG_BIRDSONG_MOUSEY_SMOOTH_SCROLLING)
#if IS_ENABLED(CONFIG_BIRDSONG_HID_INDICATORS)
#include <birdsong/sys/hid_indicators.h>
#endif  // IS_ENABLED(CONFIG_BIRDSONG_HID_INDICATORS)
#if IS_ENABLED(CONFIG_BT_STM32WBA)
#include <birdsong/ble/stm32wba_quirks.h>
#endif  // IS_ENABLED(CONFIG_BT_STM32WBA)

#define BIRDSONG_BLE_HID_BCD_HID 0x0111

BUILD_ASSERT(sizeof(birdsong_hid_report_desc) <= BT_HIDS_REPORT_MAP_MAX_LEN,
             "HID report descriptor is too long for the HID Service");
BUILD_ASSERT(
    CONFIG_BT_HIDS_INPUT_REPORT_COUNT == 2 + IS_ENABLED(CONFIG_BIRDSONG_MOUSEY),
    "BT_HIDS_INPUT_REPORT_COUNT must match the registered input reports");
BUILD_ASSERT(
    CONFIG_BT_HIDS_OUTPUT_REPORT_COUNT ==
        IS_ENABLED(CONFIG_BIRDSONG_HID_INDICATORS),
    "BT_HIDS_OUTPUT_REPORT_COUNT must match the registered output reports");
BUILD_ASSERT(
    CONFIG_BT_HIDS_FEATURE_REPORT_COUNT ==
        IS_ENABLED(CONFIG_BIRDSONG_MOUSEY_SMOOTH_SCROLLING),
    "BT_HIDS_FEATURE_REPORT_COUNT must match the registered feature reports");
BUILD_ASSERT(sizeof(struct birdsong_hid_keyboard_report_body) <=
             CONFIG_BT_HIDS_MAX_REPORT_LEN);
BUILD_ASSERT(sizeof(struct birdsong_hid_consumer_report_body) <=
             CONFIG_BT_HIDS_MAX_REPORT_LEN);

extern struct birdsong_ble_status* birds_ble;
extern atomic_t                    birds_wba_quirks_flags;

#if IS_ENABLED(CONFIG_BIRDSONG_HID_INDICATORS) || \
    IS_ENABLED(CONFIG_BIRDSONG_MOUSEY_SMOOTH_SCROLLING)
static int profile_endpoint(struct bt_conn*                    conn,
                            struct birdsong_endpoint_instance* endpoint) {
  int profile = birdsong_ble_profile_index(bt_conn_get_dst(conn));
  if (profile < 0) {
    return profile;
  }

  *endpoint = (struct birdsong_endpoint_instance){
      .transport = BIRDSONG_TRANSPORT_BLE,
      .ble       = {.profile_index = profile},
  };

  return 0;
}
#endif

static int set_report(struct bt_conn*          conn,
                      enum bt_hids_report_type report_type, uint8_t report_id,
                      const uint8_t* data, uint16_t len) {
#if IS_ENABLED(CONFIG_BIRDSONG_HID_INDICATORS)
  if (report_type == BT_HIDS_REPORT_TYPE_OUTPUT &&
      report_id == BIRDSONG_HID_REPORT_ID_LEDS) {
    struct birdsong_hid_led_report_body report;
    struct birdsong_endpoint_instance   endpoint;

    if (len != sizeof(report)) {
      return BT_GATT_ERR(BT_ATT_ERR_INVALID_ATTRIBUTE_LEN);
    }
    if (profile_endpoint(conn, &endpoint) < 0) {
      return BT_GATT_ERR(BT_ATT_ERR_UNLIKELY);
    }

    memcpy(&report, data, sizeof(report));
    birdsong_hid_indicators_process_report(&report, endpoint);
    return 0;
  }
#endif  // IS_ENABLED(CONFIG_BIRDSONG_HID_INDICATORS)

#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY_SMOOTH_SCROLLING)
  if (report_type == BT_HIDS_REPORT_TYPE_FEATURE &&
      report_id == BIRDSONG_HID_REPORT_ID_MOUSE) {
    struct birdsong_hid_mouse_resolution_feature_report_body report;
    struct birdsong_endpoint_instance                        endpoint;

    if (len != sizeof(report)) {
      return BT_GATT_ERR(BT_ATT_ERR_INVALID_ATTRIBUTE_LEN);
    }
    if (profile_endpoint(conn, &endpoint) < 0) {
      return BT_GATT_ERR(BT_ATT_ERR_UNLIKELY);
    }

    memcpy(&report, data, sizeof(report));
    birdsong_pointingresolution_multipliers_process_report(&report, endpoint);
    return 0;
  }
#endif  // IS_ENABLED(CONFIG_BIRDSONG_MOUSEY_SMOOTH_SCROLLING)

  return BT_GATT_ERR(BT_ATT_ERR_VALUE_NOT_ALLOWED);
}

static int set_boot_report(struct bt_conn*          conn,
                           enum bt_hids_boot_report report, const void* data,
                           uint16_t len) {
#if IS_ENABLED(CONFIG_BIRDSONG_HID_INDICATORS)
  if (report == BT_HIDS_BOOT_REPORT_KEYBOARD_OUTPUT) {
    return set_report(conn, BT_HIDS_REPORT_TYPE_OUTPUT,
                      BIRDSONG_HID_REPORT_ID_LEDS, data, len);
  }
#endif  // IS_ENABLED(CONFIG_BIRDSONG_HID_INDICATORS)

  return 0;
}

static void protocol_mode_changed(struct bt_conn*            conn,
                                  enum bt_hids_protocol_mode protocol) {
  LOG_DBG("Host selected %s protocol mode",
          protocol == BT_HIDS_PROTOCOL_BOOT ? "boot" : "report");
}

static void ctrl_point(struct bt_conn* conn, enum bt_hids_ctrl_point cmd) {
  LOG_DBG("Host %s suspend",
          cmd == BT_HIDS_CTRL_SUSPEND ? "entered" : "exited");
}

static const struct bt_hids_cb hids_cb = {
    .set_report            = set_report,
    .protocol_mode_changed = protocol_mode_changed,
    .ctrl_point            = ctrl_point,
    .set_boot_report       = set_boot_report,
};

static bool host_in_boot_mode(struct bt_conn* conn) {
#if IS_ENABLED(CONFIG_BT_HIDS_PROTOCOL_MODE)
  enum bt_hids_protocol_mode mode;

  return bt_hids_protocol_mode_get(conn, &mode) == 0 &&
         mode == BT_HIDS_PROTOCOL_BOOT;
#else
  return false;
#endif
}

static void handle_send_err(struct bt_conn* conn, int err) {
  if (err == -EPERM) {
    bt_conn_set_security(conn, BT_SECURITY_L2);
  } else if (err) {
    LOG_DBG("Error notifying %d", err);
  }
}

#if IS_ENABLED(CONFIG_BT_STM32WBA)
static void disable_stm32wba_latency_callback(struct k_work* work) {
  if (!bt_is_ready()) {
    return;
  };

  int err;
  err = wba_peripheral_latency_mode(false);
  if (err && err != -EALREADY) {
    LOG_ERR("Failed to disable stm32wba latency, err: %d", err);
  };
};

K_WORK_DEFINE(disable_stm32wba_latency_work, disable_stm32wba_latency_callback);
#endif  // IS_ENABLED(CONFIG_BT_STM32WBA)

#if IS_ENABLED(CONFIG_BT_STM32WBA)
void birdsong_wba_latency_check(void) {
  if (birds_ble->latency_enabled) {
    k_work_submit(&disable_stm32wba_latency_work);
  };
}
#endif // IS_ENABLED(CONFIG_BT_STM32WBA)

static struct bt_conn* profile_conn(uint8_t profile) {
  const bt_addr_le_t* addr = birdsong_ble_profile_address(profile);

  if (!bt_addr_le_cmp(addr, BT_ADDR_LE_ANY) ||
      !bt_addr_le_cmp(addr, BT_ADDR_LE_NONE)) {
    return NULL;
  }

  return bt_conn_lookup_addr_le(BT_ID_DEFAULT, addr);
}

static void send_input_report(uint8_t profile, uint8_t report_id,
                              const void* report, uint16_t len) {
  int err =
      bt_hids_report_set(BT_HIDS_REPORT_TYPE_INPUT, report_id, report, len);
  if (err) {
    LOG_WRN("Failed to set input report %d (%d)", report_id, err);
  }
#if IS_ENABLED(CONFIG_BT_STM32WBA)
  birdsong_wba_latency_check();
#endif // IS_ENABLED(CONFIG_BT_STM32WBA)

  struct bt_conn* conn = profile_conn(profile);
  if (conn == NULL) {
    return;
  }

  if (!host_in_boot_mode(conn)) {
    handle_send_err(
        conn, bt_hids_report_send(conn, report_id, report, len, NULL, NULL));
  }

  bt_conn_unref(conn);
}

static void send_boot_report(uint8_t profile, enum bt_hids_boot_report boot,
                             const void* report, uint16_t len) {
  int err = bt_hids_boot_report_set(boot, report, len);
  if (err) {
    LOG_WRN("Failed to set boot report %d (%d)", boot, err);
  }
#if IS_ENABLED(CONFIG_BT_STM32WBA)
  birdsong_wba_latency_check();
#endif // IS_ENABLED(CONFIG_BT_STM32WBA)
  struct bt_conn* conn = profile_conn(profile);
  if (conn == NULL) {
    return;
  }

  if (host_in_boot_mode(conn)) {
    handle_send_err(
        conn, bt_hids_boot_report_send(conn, boot, report, len, NULL, NULL));
  }

  bt_conn_unref(conn);
}

static void keyboard_boot_report(
    const struct birdsong_hid_keyboard_report_body* body,
    struct bt_hids_boot_kb_in_report*               boot) {
  *boot = (struct bt_hids_boot_kb_in_report){.modifier = body->modifiers};

#if IS_ENABLED(CONFIG_BIRDSONG_HID_REPORT_TYPE_NKRO)
  size_t count = 0;

  for (uint16_t usage = 0; usage <= BIRDSONG_HID_KEEB_NKRO_MAX_USAGE; usage++) {
    if (!(body->keys[usage / 8] & BIT(usage % 8))) {
      continue;
    }

    if (count == ARRAY_SIZE(boot->keys)) {
      // too many keys for the boot report: report ErrorRollOver in every slot
      memset(boot->keys, HID_ERROR_ROLLOVER, sizeof(boot->keys));
      return;
    }

    boot->keys[count++] = usage;
  }
#else
  BUILD_ASSERT(sizeof(body->keys) == sizeof(boot->keys));
  memcpy(boot->keys, body->keys, sizeof(boot->keys));
#endif // IS_ENABLED(CONFIG_BIRDSONG_HID_REPORT_TYPE_NKRO)
}

K_THREAD_STACK_DEFINE(hog_q_stack, CONFIG_BIRDSONG_BLE_THREAD_STACK_SIZE);

static struct k_work_q hog_work_q;

#define HOG_REPORT_QUEUE(name, body_type, queue_size, send_fn, label)        \
  struct hog_##name##_item {                                                 \
    uint8_t   profile;                                                       \
    body_type body;                                                          \
  };                                                                         \
                                                                             \
  K_MSGQ_DEFINE(birdsong_ble_hid_##name##_msgq,                              \
                sizeof(struct hog_##name##_item), queue_size, 4);            \
                                                                             \
  static void send_##name##_report_callback(struct k_work* work) {           \
    struct hog_##name##_item item;                                           \
                                                                             \
    while (k_msgq_get(&birdsong_ble_hid_##name##_msgq, &item, K_NO_WAIT) ==  \
           0) {                                                              \
      send_fn(item.profile, &item.body);                                     \
    }                                                                        \
  }                                                                          \
                                                                             \
  static K_WORK_DEFINE(hog_##name##_work, send_##name##_report_callback);    \
                                                                             \
  int birdsong_ble_hid_send_##name##_report(uint8_t    profile,              \
                                            body_type* report) {             \
    struct hog_##name##_item item = {.profile = profile, .body = *report};   \
    int err = k_msgq_put(&birdsong_ble_hid_##name##_msgq, &item, K_NO_WAIT); \
    while (err == -EAGAIN || err == -ENOMSG) {                               \
      struct hog_##name##_item discarded;                                    \
                                                                             \
      LOG_WRN(                                                               \
          "message queue %s full, popping first message and queueing again", \
          label);                                                            \
      k_msgq_get(&birdsong_ble_hid_##name##_msgq, &discarded, K_NO_WAIT);    \
      err = k_msgq_put(&birdsong_ble_hid_##name##_msgq, &item, K_NO_WAIT);   \
    }                                                                        \
    if (err) {                                                               \
      LOG_WRN("Failed to queue %s report to send, err: %d", label, err);     \
      return err;                                                            \
    }                                                                        \
                                                                             \
    k_work_submit_to_queue(&hog_work_q, &hog_##name##_work);                 \
                                                                             \
    return 0;                                                                \
  }

static void send_keyboard(
    uint8_t profile, const struct birdsong_hid_keyboard_report_body* report) {
  send_input_report(profile, BIRDSONG_HID_REPORT_ID_KEYBOARD, report,
                    sizeof(*report));

  struct bt_hids_boot_kb_in_report boot;
  keyboard_boot_report(report, &boot);
  send_boot_report(profile, BT_HIDS_BOOT_REPORT_KEYBOARD_INPUT, &boot,
                   sizeof(boot));
}

HOG_REPORT_QUEUE(keyboard, struct birdsong_hid_keyboard_report_body,
                 CONFIG_BIRDSONG_BLE_KEYBOARD_REPORT_QUEUE_SIZE, send_keyboard,
                 "Keyboard")

static void send_consumer(
    uint8_t profile, const struct birdsong_hid_consumer_report_body* report) {
  // the boot protocol has no consumer report
  send_input_report(profile, BIRDSONG_HID_REPORT_ID_CONSUMER, report,
                    sizeof(*report));
}

HOG_REPORT_QUEUE(consumer, struct birdsong_hid_consumer_report_body,
                 CONFIG_BIRDSONG_BLE_CONSUMER_REPORT_QUEUE_SIZE, send_consumer,
                 "Consumer")

#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)

BUILD_ASSERT(sizeof(struct birdsong_hid_mouse_report_body) <=
             CONFIG_BT_HIDS_MAX_REPORT_LEN);

static void send_mouse(uint8_t                                      profile,
                       const struct birdsong_hid_mouse_report_body* report) {
  send_input_report(profile, BIRDSONG_HID_REPORT_ID_MOUSE, report,
                    sizeof(*report));

  struct bt_hids_boot_mouse_in_report boot = {
      .buttons = report->buttons,
      .x       = CLAMP(report->d_x, INT8_MIN, INT8_MAX),
      .y       = CLAMP(report->d_y, INT8_MIN, INT8_MAX),
  };
  send_boot_report(profile, BT_HIDS_BOOT_REPORT_MOUSE_INPUT, &boot,
                   sizeof(boot));
}

HOG_REPORT_QUEUE(mouse, struct birdsong_hid_mouse_report_body,
                 CONFIG_BIRDSONG_BLE_MOUSE_REPORT_QUEUE_SIZE, send_mouse,
                 "Mouse")

#endif  // IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)

#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY_SMOOTH_SCROLLING)

static void update_mouse_feature_report(uint8_t profile) {
  struct birdsong_endpoint_instance endpoint = {
      .transport = BIRDSONG_TRANSPORT_BLE,
      .ble       = {.profile_index = profile},
  };
  struct birdsong_pointingresolution_multipliers mult =
      birdsong_pointingresolution_multipliers_get_profile(endpoint);
  struct birdsong_hid_mouse_resolution_feature_report_body report = {
      .wheel_res  = mult.wheel,
      .hwheel_res = mult.hor_wheel,
  };

  int err = bt_hids_report_set(BT_HIDS_REPORT_TYPE_FEATURE,
                               BIRDSONG_HID_REPORT_ID_MOUSE,
                               (const uint8_t*)&report, sizeof(report));
  if (err) {
    LOG_WRN("Failed to set mouse feature report (%d)", err);
  }
}

static int ble_hid_profile_listener(const birdsong_event_t* eh) {
  const struct birdsong_ble_active_profile_changed* ev =
      as_birdsong_ble_active_profile_changed(eh);
  if (ev != NULL) {
    update_mouse_feature_report(ev->index);
  }

  return BIRDSONG_EV_EVENT_BUBBLE;
}

BIRDSONG_LISTENER(birdsong_ble_hid, ble_hid_profile_listener);
BIRDSONG_SUBSCRIPTION(birdsong_ble_hid, birdsong_ble_active_profile_changed);

#endif  // IS_ENABLED(CONFIG_BIRDSONG_MOUSEY_SMOOTH_SCROLLING)

int birdsong_ble_hid_init(void) {
  static const struct k_work_queue_config queue_config = {
      .name = "HID Over GATT Send Work"};
  const struct bt_hids_register_param param = {
      .bcd_hid        = BIRDSONG_BLE_HID_BCD_HID,
      .country_code   = 0,
      .flags          = BT_HIDS_INFO_FLAG_REMOTE_WAKE |
                        BT_HIDS_INFO_FLAG_NORMALLY_CONNECTABLE,
      .report_map     = birdsong_hid_report_desc,
      .report_map_len = sizeof(birdsong_hid_report_desc),
      .input_report_ids =
          {
                             BIRDSONG_HID_REPORT_ID_KEYBOARD, BIRDSONG_HID_REPORT_ID_CONSUMER,
#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)
                             BIRDSONG_HID_REPORT_ID_MOUSE,
#endif  // IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)
                             },
#if IS_ENABLED(CONFIG_BIRDSONG_HID_INDICATORS)
      .output_report_ids = {BIRDSONG_HID_REPORT_ID_LEDS},
#endif  // IS_ENABLED(CONFIG_BIRDSONG_HID_INDICATORS)
#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY_SMOOTH_SCROLLING)
      .feature_report_ids = {BIRDSONG_HID_REPORT_ID_MOUSE},
#endif  // IS_ENABLED(CONFIG_BIRDSONG_MOUSEY_SMOOTH_SCROLLING)
      .cb = &hids_cb,
  };

  int err = bt_hids_register(&param);
  if (err) {
    LOG_ERR("Failed to register the HID Service (%d)", err);
    return err;
  }

  struct birdsong_hid_keyboard_report_body keyboard      = {0};
  struct birdsong_hid_consumer_report_body consumer      = {0};
  struct bt_hids_boot_kb_in_report         boot_keyboard = {0};

  bt_hids_report_set(BT_HIDS_REPORT_TYPE_INPUT, BIRDSONG_HID_REPORT_ID_KEYBOARD,
                     (const uint8_t*)&keyboard, sizeof(keyboard));
  bt_hids_report_set(BT_HIDS_REPORT_TYPE_INPUT, BIRDSONG_HID_REPORT_ID_CONSUMER,
                     (const uint8_t*)&consumer, sizeof(consumer));
  bt_hids_boot_report_set(BT_HIDS_BOOT_REPORT_KEYBOARD_INPUT, &boot_keyboard,
                          sizeof(boot_keyboard));

#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)
  struct birdsong_hid_mouse_report_body mouse      = {0};
  struct bt_hids_boot_mouse_in_report   boot_mouse = {0};

  bt_hids_report_set(BT_HIDS_REPORT_TYPE_INPUT, BIRDSONG_HID_REPORT_ID_MOUSE,
                     (const uint8_t*)&mouse, sizeof(mouse));
  bt_hids_boot_report_set(BT_HIDS_BOOT_REPORT_MOUSE_INPUT, &boot_mouse,
                          sizeof(boot_mouse));
#endif  // IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)

#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY_SMOOTH_SCROLLING)
  update_mouse_feature_report(0);
#endif  // IS_ENABLED(CONFIG_BIRDSONG_MOUSEY_SMOOTH_SCROLLING)

  k_work_queue_start(&hog_work_q, hog_q_stack,
                     K_THREAD_STACK_SIZEOF(hog_q_stack),
                     CONFIG_BIRDSONG_BLE_THREAD_PRIORITY, &queue_config);

  return 0;
}
