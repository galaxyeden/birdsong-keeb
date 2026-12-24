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

#include <zephyr/init.h>
#include <zephyr/settings/settings.h>

#include <stdio.h>

#include <birdsong/ble/ble.h>
#include <birdsong/sys/endpoints.h>
#include <birdsong/sys/hid.h>
#include <dt-bindings/birdsong/hid_usage_pages.h>
#include <birdsong/usb/usb_hid.h>
#include <birdsong/ble/ble_hid.h>
#include <birdsong/sys/endpoints.h>
#include <birdsong/events/event_manager.h>
#include <birdsong/events/ble_active_profile_changed.h>
#include <birdsong/events/usb_conn_state_changed.h>
#include <birdsong/events/endpoint_changed.h>

#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

// Name of the subtree for endpoint-related settings
#define SETTING_SUBTREE "endpoints"

// Key of the setting to store the preferred_transport value.
#define SETTING_PREFERRED_TRANSPORT_KEY "preferred2"
// Full name of the setting to store the preferred_transport value.
#define SETTING_PREFERRED_TRANSPORT SETTING_SUBTREE "/" SETTING_PREFERRED_TRANSPORT_KEY

// Key of the deprecated setting which stored preferred_transport with an older type.
#define SETTING_PREFERRED_TRANSPORT_V1_KEY "preferred"
// Full name of the deprecated setting which stored preferred_transport with an older type.
#define SETTING_PREFERRED_TRANSPORT_V1 SETTING_SUBTREE "/" SETTING_PREFERRED_TRANSPORT_V1_KEY

#if IS_ENABLED(CONFIG_BIRDSONG_USB)
#define DEFAULT_TRANSPORT BIRDSONG_TRANSPORT_USB
#elif IS_ENABLED(CONFIG_BIRDSONG_BLE)
#define DEFAULT_TRANSPORT BIRDSONG_TRANSPORT_BLE
#else
#define DEFAULT_TRANSPORT BIRDSONG_TRANSPORT_NONE
#endif

static struct birdsong_endpoint_instance current_instance = {};

// Transport to use if multiple endpoints are ready
static enum birdsong_transport preferred_transport = DEFAULT_TRANSPORT;

static void update_current_endpoint(void);

#if IS_ENABLED(CONFIG_SETTINGS)
static void endpoints_save_preferred_work(struct k_work *work) {
    settings_save_one(SETTING_PREFERRED_TRANSPORT, &preferred_transport,
                      sizeof(preferred_transport));
}

static struct k_work_delayable endpoints_save_work;
#endif

static int endpoints_save_preferred(void) {
#if IS_ENABLED(CONFIG_SETTINGS)
    return k_work_reschedule(&endpoints_save_work, K_MSEC(CONFIG_BIRDSONG_SETTINGS_SAVE_DEBOUNCE));
#else
    return 0;
#endif
}

bool birdsong_endpoint_instance_eq(struct birdsong_endpoint_instance a, struct birdsong_endpoint_instance b) {
    if (a.transport != b.transport) {
        return false;
    }

    switch (a.transport) {
    case BIRDSONG_TRANSPORT_NONE:
    case BIRDSONG_TRANSPORT_USB:
        return true;

    case BIRDSONG_TRANSPORT_BLE:
        return a.ble.profile_index == b.ble.profile_index;
    }

    LOG_ERR("Invalid transport %d", a.transport);
    return false;
}

int birdsong_endpoint_instance_to_str(struct birdsong_endpoint_instance endpoint, char *str, size_t len) {
    switch (endpoint.transport) {
    case BIRDSONG_TRANSPORT_NONE:
        return snprintf(str, len, "None");

    case BIRDSONG_TRANSPORT_USB:
        return snprintf(str, len, "USB");

    case BIRDSONG_TRANSPORT_BLE:
        return snprintf(str, len, "BLE:%d", endpoint.ble.profile_index);

    default:
        return snprintf(str, len, "Invalid");
    }
}

#define INSTANCE_INDEX_OFFSET_NONE 0
#define INSTANCE_INDEX_OFFSET_USB (INSTANCE_INDEX_OFFSET_NONE + BIRDSONG_ENDPOINT_NONE_COUNT)
#define INSTANCE_INDEX_OFFSET_BLE (INSTANCE_INDEX_OFFSET_USB + BIRDSONG_ENDPOINT_USB_COUNT)

int birdsong_endpoint_instance_to_index(struct birdsong_endpoint_instance endpoint) {
    switch (endpoint.transport) {
    case BIRDSONG_TRANSPORT_NONE:
        return INSTANCE_INDEX_OFFSET_NONE;

    case BIRDSONG_TRANSPORT_USB:
        return INSTANCE_INDEX_OFFSET_USB;

    case BIRDSONG_TRANSPORT_BLE:
        return INSTANCE_INDEX_OFFSET_BLE + endpoint.ble.profile_index;
    }

    LOG_ERR("Invalid transport %d", endpoint.transport);
    return 0;
}

int birdsong_endpoint_set_preferred_transport(enum birdsong_transport transport) {
    LOG_DBG("Selected endpoint transport %d", transport);

    if (preferred_transport == transport) {
        return 0;
    }

    preferred_transport = transport;

    endpoints_save_preferred();

    update_current_endpoint();

    return 0;
}

enum birdsong_transport birdsong_endpoint_get_preferred_transport(void) { return preferred_transport; }

int birdsong_endpoint_toggle_preferred_transport(void) {
    enum birdsong_transport new_transport =
        (preferred_transport == BIRDSONG_TRANSPORT_USB) ? BIRDSONG_TRANSPORT_BLE : BIRDSONG_TRANSPORT_USB;
    return birdsong_endpoint_set_preferred_transport(new_transport);
}

static struct birdsong_endpoint_instance get_instance_from_transport(enum birdsong_transport transport) {
    struct birdsong_endpoint_instance instance = {.transport = transport};
    switch (instance.transport) {
    case BIRDSONG_TRANSPORT_BLE:
#if IS_ENABLED(CONFIG_BIRDSONG_BLE)
        instance.ble.profile_index = birdsong_ble_active_profile_index();
#endif // IS_ENABLED(CONFIG_BIRDSONG_BLE)
        break;

    default:
        // No extra data for this transport.
        break;
    }

    return instance;
}

struct birdsong_endpoint_instance birdsong_endpoint_get_preferred(void) {
    return get_instance_from_transport(preferred_transport);
}

struct birdsong_endpoint_instance birdsong_endpoint_get_selected(void) { return current_instance; }

bool birdsong_endpoint_is_connected(void) { return current_instance.transport != BIRDSONG_TRANSPORT_NONE; }

static int send_keyboard_report(void) {
    switch (current_instance.transport) {
    case BIRDSONG_TRANSPORT_NONE:
        return 0;

    case BIRDSONG_TRANSPORT_USB: {
#if IS_ENABLED(CONFIG_BIRDSONG_USB)
        int err = birdsong_usb_hid_send_keyboard_report();
        if (err) {
            LOG_ERR("FAILED TO SEND OVER USB: %d", err);
        }
        return err;
#else
        LOG_ERR("USB endpoint is not supported");
        return -ENOTSUP;
#endif /* IS_ENABLED(CONFIG_BIRDSONG_USB) */
    }

    case BIRDSONG_TRANSPORT_BLE: {
#if IS_ENABLED(CONFIG_BIRDSONG_BLE)
        struct birdsong_hid_keyboard_report *keyboard_report = birdsong_hid_get_keyboard_report();
        int err = birdsong_ble_hid_send_keyboard_report(current_instance.ble.profile_index,
                                                         &keyboard_report->body);
        if (err) {
            LOG_ERR("FAILED TO SEND OVER HOG: %d", err);
        }
        return err;
#else
        LOG_ERR("BLE HOG endpoint is not supported");
        return -ENOTSUP;
#endif /* IS_ENABLED(CONFIG_BIRDSONG_BLE) */
    }
    }

    LOG_ERR("Unhandled endpoint transport %d", current_instance.transport);
    return -ENOTSUP;
}

static int send_consumer_report(void) {
    switch (current_instance.transport) {
    case BIRDSONG_TRANSPORT_NONE:
        return 0;

    case BIRDSONG_TRANSPORT_USB: {
#if IS_ENABLED(CONFIG_BIRDSONG_USB)
        int err = birdsong_usb_hid_send_consumer_report();
        if (err) {
            LOG_ERR("FAILED TO SEND OVER USB: %d", err);
        }
        return err;
#else
        LOG_ERR("USB endpoint is not supported");
        return -ENOTSUP;
#endif /* IS_ENABLED(CONFIG_BIRDSONG_USB) */
    }

    case BIRDSONG_TRANSPORT_BLE: {
#if IS_ENABLED(CONFIG_BIRDSONG_BLE)
        struct birdsong_hid_consumer_report *consumer_report = birdsong_hid_get_consumer_report();
        int err = birdsong_ble_hid_send_consumer_report(current_instance.ble.profile_index,
                                                         &consumer_report->body);
        if (err) {
            LOG_ERR("FAILED TO SEND OVER HOG: %d", err);
        }
        return err;
#else
        LOG_ERR("BLE HOG endpoint is not supported");
        return -ENOTSUP;
#endif /* IS_ENABLED(CONFIG_BIRDSONG_BLE) */
    }
    }

    LOG_ERR("Unhandled endpoint transport %d", current_instance.transport);
    return -ENOTSUP;
}

int birdsong_endpoint_send_report(uint16_t usage_page) {
    LOG_DBG("usage page 0x%02X", usage_page);
    switch (usage_page) {
    case HID_USAGE_KEY:
        return send_keyboard_report();

    case HID_USAGE_CONSUMER:
        return send_consumer_report();
    }

    LOG_ERR("Unsupported usage page %d", usage_page);
    return -ENOTSUP;
}

#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)
int birdsong_endpoint_send_mouse_report() {
    switch (current_instance.transport) {
    case BIRDSONG_TRANSPORT_NONE:
        return 0;

    case BIRDSONG_TRANSPORT_USB: {
#if IS_ENABLED(CONFIG_BIRDSONG_USB)
        int err = birdsong_usb_hid_send_mouse_report();
        if (err) {
            LOG_ERR("FAILED TO SEND OVER USB: %d", err);
        }
        return err;
#else
        LOG_ERR("USB endpoint is not supported");
        return -ENOTSUP;
#endif /* IS_ENABLED(CONFIG_BIRDSONG_USB) */
    }

    case BIRDSONG_TRANSPORT_BLE: {
#if IS_ENABLED(CONFIG_BIRDSONG_BLE)
        struct birdsong_hid_mouse_report *mouse_report = birdsong_hid_get_mouse_report();
        int err = birdsong_ble_hid_send_mouse_report(current_instance.ble.profile_index,
                                                      &mouse_report->body);
        if (err) {
            LOG_ERR("FAILED TO SEND OVER HOG: %d", err);
        }
        return err;
#else
        LOG_ERR("BLE HOG endpoint is not supported");
        return -ENOTSUP;
#endif /* IS_ENABLED(CONFIG_BIRDSONG_BLE) */
    }
    }

    LOG_ERR("Unhandled endpoint transport %d", current_instance.transport);
    return -ENOTSUP;
}
#endif // IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)

#if IS_ENABLED(CONFIG_SETTINGS)

// Type for the deprecated SETTING_PREFERRED_TRANSPORT_V1 setting. To maintain backwards
// compatibility when BIRDSONG_TRANSPORT_NONE was inserted into the beginning of enum birdsong_transport, the
// setting was moved to SETTING_PREFERRED_TRANSPORT. If the deprecated setting exists, it must be
// upgraded to the new type and setting name.
enum transport_v1 {
    TRANSPORT_V1_USB = 0,
    TRANSPORT_V1_BLE = 1,
};

static enum birdsong_transport upgrade_transport_v1(enum transport_v1 value) {
    switch (value) {
    case TRANSPORT_V1_USB:
        return BIRDSONG_TRANSPORT_USB;

    case TRANSPORT_V1_BLE:
        return BIRDSONG_TRANSPORT_BLE;
    };

    LOG_ERR("Invalid transport_v1 value: %d", value);
    return BIRDSONG_TRANSPORT_USB;
}

/**
 * Loads the deprecated SETTING_PREFERRED_TRANSPORT_V1 setting and upgrades it to the new type,
 * storing the value in SETTING_PREFERRED_TRANSPORT and deleting the original setting.
 */
static int endpoint_settings_load_preferred_v1(size_t len, settings_read_cb read_cb, void *cb_arg) {
    enum transport_v1 value;

    if (len != sizeof(value)) {
        LOG_ERR("Invalid birdsong_transport size (got %zu expected %zu)", len, sizeof(value));
        return -EINVAL;
    }

    ssize_t len_read = read_cb(cb_arg, &value, sizeof(value));
    if (len_read < 0) {
        LOG_ERR("Failed to read preferred endpoint v1 from settings (err %d)", len_read);
        return len_read;
    }

    preferred_transport = upgrade_transport_v1(value);

    int err = settings_delete(SETTING_PREFERRED_TRANSPORT_V1);
    if (err != 0) {
        LOG_ERR("Failed to delete preferred endpoint v1 setting (err %d)", err);
        return err;
    }

    err = settings_save_one(SETTING_PREFERRED_TRANSPORT, &preferred_transport,
                            sizeof(preferred_transport));
    if (err == 0) {
        LOG_INF("Upgraded preferred endpoint setting");
    } else {
        LOG_ERR("Failed to save upgraded endpoint value (err %d)", err);
    }

    return err;
}

/**
 * Loads the SETTING_PREFERRED_TRANSPORT setting.
 */
static int endpoint_settings_load_preferred_v2(size_t len, settings_read_cb read_cb, void *cb_arg) {
    if (len != sizeof(preferred_transport)) {
        LOG_ERR("Invalid birdsong_transport size (got %zu expected %zu)", len,
                sizeof(preferred_transport));
        return -EINVAL;
    }

    ssize_t len_read = read_cb(cb_arg, &preferred_transport, sizeof(preferred_transport));
    if (len_read < 0) {
        LOG_ERR("Failed to read preferred endpoint from settings (err %d)", len_read);
        return len_read;
    }

    return 0;
}

static int endpoint_settings_set(const char *name, size_t len, settings_read_cb read_cb,
                                 void *cb_arg) {
    LOG_DBG("Setting endpoint value %s", name);

    if (settings_name_steq(name, SETTING_PREFERRED_TRANSPORT_KEY, NULL)) {
        return endpoint_settings_load_preferred_v2(len, read_cb, cb_arg);
    }

    if (settings_name_steq(name, SETTING_PREFERRED_TRANSPORT_V1_KEY, NULL)) {
        return endpoint_settings_load_preferred_v1(len, read_cb, cb_arg);
    }

    return 0;
}

static int endpoint_settings_commit(void) {
    update_current_endpoint();
    return 0;
}

SETTINGS_STATIC_HANDLER_DEFINE(endpoints, SETTING_SUBTREE, NULL, endpoint_settings_set,
                               endpoint_settings_commit, NULL);

#endif /* IS_ENABLED(CONFIG_SETTINGS) */

static bool is_usb_ready(void) {
#if IS_ENABLED(CONFIG_BIRDSONG_USB)
    return birdsong_usb_is_hid_ready();
#else
    return false;
#endif
}

static bool is_ble_ready(void) {
#if IS_ENABLED(CONFIG_BIRDSONG_BLE)
    return birdsong_ble_active_profile_is_connected();
#else
    return false;
#endif
}

static enum birdsong_transport get_selected_transport(void) {
    switch (preferred_transport) {
    case BIRDSONG_TRANSPORT_NONE:
        LOG_DBG("No endpoint transport selected");
        return BIRDSONG_TRANSPORT_NONE;

    case BIRDSONG_TRANSPORT_USB:
        if (is_usb_ready()) {
            LOG_DBG("USB is preferred and ready");
            return BIRDSONG_TRANSPORT_USB;
        }
        if (is_ble_ready()) {
            LOG_DBG("USB is not ready. Falling back to BLE");
            return BIRDSONG_TRANSPORT_BLE;
        }
        break;

    case BIRDSONG_TRANSPORT_BLE:
        if (is_ble_ready()) {
            LOG_DBG("BLE is preferred and ready");
            return BIRDSONG_TRANSPORT_BLE;
        }
        if (is_usb_ready()) {
            LOG_DBG("BLE is not ready. Falling back to USB");
            return BIRDSONG_TRANSPORT_USB;
        }
        break;
    }

    LOG_DBG("Preferred endpoint transport is %d but no transports are ready", preferred_transport);
    return BIRDSONG_TRANSPORT_NONE;
}

static struct birdsong_endpoint_instance get_selected_instance(void) {
    return get_instance_from_transport(get_selected_transport());
}

static int birdsong_endpoints_init(void) {
#if IS_ENABLED(CONFIG_SETTINGS)
    k_work_init_delayable(&endpoints_save_work, endpoints_save_preferred_work);
#endif

    current_instance = get_selected_instance();

    return 0;
}

void birdsong_endpoint_clear_reports(void) {
    birdsong_hid_keyboard_clear();
    birdsong_hid_consumer_clear();
#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)
    birdsong_hid_mouse_clear();
#endif // IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)

    birdsong_endpoint_send_report(HID_USAGE_KEY);
    birdsong_endpoint_send_report(HID_USAGE_CONSUMER);
}

static void update_current_endpoint(void) {
    struct birdsong_endpoint_instance new_instance = get_selected_instance();

    if (!birdsong_endpoint_instance_eq(new_instance, current_instance)) {
        // Cancel all current keypresses so keys don't stay held on the old endpoint.
        birdsong_endpoint_clear_reports();

        current_instance = new_instance;

        char endpoint_str[BIRDS_ENDPOINT_STR_LEN];
        birdsong_endpoint_instance_to_str(current_instance, endpoint_str, sizeof(endpoint_str));
        LOG_INF("Endpoint changed: %s", endpoint_str);

        raise_birdsong_endpoint_changed((struct birdsong_endpoint_changed){.endpoint = current_instance});
    }
}

static int endpoint_listener(const birdsong_event_t *eh) {
    update_current_endpoint();
    return 0;
}

BIRDSONG_LISTENER(endpoint_listener, endpoint_listener);
#if IS_ENABLED(CONFIG_BIRDSONG_USB)
BIRDSONG_SUBSCRIPTION(endpoint_listener, birdsong_usb_conn_state_changed);
#endif
#if IS_ENABLED(CONFIG_BIRDSONG_BLE)
BIRDSONG_SUBSCRIPTION(endpoint_listener, birdsong_ble_active_profile_changed);
#endif

SYS_INIT(birdsong_endpoints_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
