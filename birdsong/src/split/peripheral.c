/*
 * birdsong project keyboard firmware
 * Copyright (c) 2026 the birdsong team
 *
 * Based on ZMK, which was released under the MIT license
 * and can be found at https://github.com/zmkfirmware/zmk
 * and is Copyright (c) The ZMK Contributors
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <errno.h>

#include <birdsong/sys/stdlib.h>
#include <birdsong/split/transport/peripheral.h>

#include <drivers/behavior.h>
#include <birdsong/input/behavior.h>
#include <birdsong/input/physical_layouts.h>

#include <birdsong/events/event_manager.h>
#include <birdsong/events/position_state_changed.h>
#include <birdsong/events/sensor_event.h>
#include <birdsong/events/battery_state_changed.h>

#if IS_ENABLED(CONFIG_BIRDSONG_SPLIT_PERIPHERAL_HID_INDICATORS)
#include <birdsong/events/hid_indicators_changed.h>
#endif

#include <zephyr/init.h>
#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

const struct birdsong_split_transport_peripheral *active_transport;

int birdsong_split_transport_peripheral_command_handler(
    const struct birdsong_split_transport_peripheral *transport,
    struct birdsong_split_transport_central_command cmd) {
    LOG_DBG("");

    switch (cmd.type) {
    case BIRDSONG_SPLIT_TRANSPORT_CENTRAL_CMD_TYPE_INVOKE_BEHAVIOR: {
        struct birdsong_behavior_binding binding = {
            .param1 = cmd.data.invoke_behavior.param1,
            .param2 = cmd.data.invoke_behavior.param2,
            .behavior_dev = cmd.data.invoke_behavior.behavior_dev,
        };
        LOG_DBG("%s with params %d %d: pressed? %d", binding.behavior_dev, binding.param1,
                binding.param2, cmd.data.invoke_behavior.state);
        struct birdsong_behavior_binding_event event = {.position = cmd.data.invoke_behavior.position,
                                                   .timestamp = k_uptime_get()};
        int err;
        if (cmd.data.invoke_behavior.state > 0) {
            err = behavior_keymap_binding_pressed(&binding, event);
        } else {
            err = behavior_keymap_binding_released(&binding, event);
        }

        if (err) {
            LOG_ERR("Failed to invoke behavior %s: %d", binding.behavior_dev, err);
        }
        return err;
    }
    case BIRDSONG_SPLIT_TRANSPORT_CENTRAL_CMD_TYPE_SET_PHYSICAL_LAYOUT: {
        return birdsong_physical_layouts_select(cmd.data.set_physical_layout.layout_idx);
    }
#if IS_ENABLED(CONFIG_BIRDSONG_SPLIT_PERIPHERAL_HID_INDICATORS)
    case BIRDSONG_SPLIT_TRANSPORT_CENTRAL_CMD_TYPE_SET_HID_INDICATORS: {
        return raise_birdsong_hid_indicators_changed((struct birdsong_hid_indicators_changed){
            .indicators = cmd.data.set_hid_indicators.indicators});
    }
#endif
    default:
        LOG_WRN("Unhandled command type %d", cmd.type);
        return -ENOTSUP;
    }
    return 0;
}

int birdsong_split_peripheral_report_event(const struct birdsong_split_transport_peripheral_event *event) {
    if (!active_transport || !active_transport->api || !active_transport->api->report_event) {
        LOG_WRN("No active transport that supports reporting events!");
        return -ENODEV;
    }

    return active_transport->api->report_event(event);
}

static int select_first_available_transport(void) {
    // Transports are sorted by priority, so find the first
    // One that's available, and enable it. Any transport that
    // Doesn't support `get_status` is assumed to be always
    // available and fully connected.
    STRUCT_SECTION_FOREACH(birdsong_split_transport_peripheral, t) {
        if (!t->api->get_status || t->api->get_status().available) {
            if (active_transport == t) {
                LOG_DBG("First available is already selected, moving on");
                return 0;
            }

            if (active_transport && active_transport->api->set_enabled) {
                int err = active_transport->api->set_enabled(false);
                if (err < 0) {
                    LOG_WRN("Error disabling previously selected split transport (%d)", err);
                }
            }

            active_transport = t;
            int err = 0;
            if (active_transport->api->set_enabled) {
                err = active_transport->api->set_enabled(true);
            }

            return err;
        }
    }

    return -ENODEV;
}

static int transport_status_changed_cb(const struct birdsong_split_transport_peripheral *p,
                                       struct birdsong_split_transport_status status) {
    if (p == active_transport) {
        LOG_DBG("Peripheral at %p changed status: enabled %d, available %d, connections %d", p,
                status.enabled, status.available, status.connections);
        if (status.connections == BIRDSONG_SPLIT_TRANSPORT_CONNECTIONS_STATUS_DISCONNECTED) {
            LOG_DBG("Find us a new active transport!");

            return select_first_available_transport();
        }
    } else {
        select_first_available_transport();
    }

    return 0;
}

static int peripheral_init(void) {
    STRUCT_SECTION_FOREACH(birdsong_split_transport_peripheral, t) {
        if (!t->api->set_status_callback) {
            continue;
        }

        t->api->set_status_callback(transport_status_changed_cb);
    }

    return select_first_available_transport();
}

SYS_INIT(peripheral_init, APPLICATION, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT);

int split_peripheral_listener(const birdsong_event_t *eh) {
    LOG_DBG("");
    const struct birdsong_position_state_changed *pos_ev;
    if ((pos_ev = as_birdsong_position_state_changed(eh)) != NULL) {
        struct birdsong_split_transport_peripheral_event ev = {
            .type = BIRDSONG_SPLIT_TRANSPORT_PERIPHERAL_EVENT_TYPE_KEY_POSITION_EVENT,
            .data = {.key_position_event = {
                         .position = pos_ev->position,
                         .pressed = pos_ev->state,
                     }}};

        birdsong_split_peripheral_report_event(&ev);
    }

#if BIRDSONG_KEYMAP_HAS_SENSORS
    const struct birdsong_sensor_event *sensor_ev;
    if ((sensor_ev = as_birdsong_sensor_event(eh)) != NULL) {
        if (sensor_ev->channel_data_size != 1) {
            return -ENOTSUP;
        }

        struct birdsong_split_transport_peripheral_event ev = {
            .type = BIRDSONG_SPLIT_TRANSPORT_PERIPHERAL_EVENT_TYPE_SENSOR_EVENT,
            .data = {.sensor_event = {
                         .channel_data = sensor_ev->channel_data[0],
                         .sensor_index = sensor_ev->sensor_index,
                     }}};

        birdsong_split_peripheral_report_event(&ev);
    }
#endif /* BIRDSONG_KEYMAP_HAS_SENSORS */

#if IS_ENABLED(CONFIG_BIRDSONG_BAS_REPORTING)
    const struct birdsong_battery_state_changed *battery_ev;
    if ((battery_ev = as_birdsong_battery_state_changed(eh)) != NULL) {
        struct birdsong_split_transport_peripheral_event ev = {
            .type = BIRDSONG_SPLIT_TRANSPORT_PERIPHERAL_EVENT_TYPE_BATTERY_EVENT,
            .data = {.battery_event = {
                         .level = battery_ev->state_of_charge,
                     }}};

        birdsong_split_peripheral_report_event(&ev);
    }
#endif // IS_ENABLED(CONFIG_BIRDSONG_BAS_REPORTING)

    return BIRDSONG_EV_EVENT_BUBBLE;
}

BIRDSONG_LISTENER(split_peripheral, split_peripheral_listener);
BIRDSONG_SUBSCRIPTION(split_peripheral, birdsong_position_state_changed);

#if BIRDSONG_KEYMAP_HAS_SENSORS
BIRDSONG_SUBSCRIPTION(split_peripheral, birdsong_sensor_event);
#endif /* BIRDSONG_KEYMAP_HAS_SENSORS */

#if IS_ENABLED(CONFIG_BIRDSONG_BAS_REPORTING)
BIRDSONG_SUBSCRIPTION(split_peripheral, birdsong_battery_state_changed);
#endif