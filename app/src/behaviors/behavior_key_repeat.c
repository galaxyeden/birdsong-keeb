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

#define DT_DRV_COMPAT skji_birdsong_behavior_key_repeat

#include <zephyr/device.h>
#include <drivers/behavior.h>
#include <zephyr/logging/log.h>
#include <birdsong/input/behavior.h>
#include <birdsong/sys/hid.h>

#include <birdsong/events/event_manager.h>
#include <birdsong/events/keycode_state_changed.h>

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

struct behavior_key_repeat_config {
    uint8_t index;
    uint8_t usage_pages_count;
    uint16_t usage_pages[];
};

struct behavior_key_repeat_data {
    struct birdsong_keycode_state_changed last_keycode_pressed;
    struct birdsong_keycode_state_changed current_keycode_pressed;
};

static int on_key_repeat_binding_pressed(struct birdsong_behavior_binding *binding,
                                         struct birdsong_behavior_binding_event event) {
    const struct device *dev = birdsong_behavior_get_binding(binding->behavior_dev);
    struct behavior_key_repeat_data *data = dev->data;

    if (data->last_keycode_pressed.usage_page == 0) {
        return BIRDSONG_BEHAVIOR_OPAQUE;
    }

    memcpy(&data->current_keycode_pressed, &data->last_keycode_pressed,
           sizeof(struct birdsong_keycode_state_changed));
    data->current_keycode_pressed.timestamp = k_uptime_get();

    raise_birdsong_keycode_state_changed(data->current_keycode_pressed);

    return BIRDSONG_BEHAVIOR_OPAQUE;
}

static int on_key_repeat_binding_released(struct birdsong_behavior_binding *binding,
                                          struct birdsong_behavior_binding_event event) {
    const struct device *dev = birdsong_behavior_get_binding(binding->behavior_dev);
    struct behavior_key_repeat_data *data = dev->data;

    if (data->current_keycode_pressed.usage_page == 0) {
        return BIRDSONG_BEHAVIOR_OPAQUE;
    }

    data->current_keycode_pressed.timestamp = k_uptime_get();
    data->current_keycode_pressed.state = false;

    raise_birdsong_keycode_state_changed(data->current_keycode_pressed);
    return BIRDSONG_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api behavior_key_repeat_driver_api = {
    .binding_pressed = on_key_repeat_binding_pressed,
    .binding_released = on_key_repeat_binding_released,
#if IS_ENABLED(CONFIG_BIRDSONG_BEHAVIOR_METADATA)
    .get_parameter_metadata = birdsong_behavior_get_empty_param_metadata,
#endif // IS_ENABLED(CONFIG_BIRDSONG_BEHAVIOR_METADATA)
};

static int key_repeat_keycode_state_changed_listener(const birdsong_event_t *eh);

BIRDSONG_LISTENER(behavior_key_repeat, key_repeat_keycode_state_changed_listener);
BIRDSONG_SUBSCRIPTION(behavior_key_repeat, birdsong_keycode_state_changed);

#define GET_DEV(inst) DEVICE_DT_INST_GET(inst),
static const struct device *devs[] = {DT_INST_FOREACH_STATUS_OKAY(GET_DEV)};

static int key_repeat_keycode_state_changed_listener(const birdsong_event_t *eh) {
    struct birdsong_keycode_state_changed *ev = as_birdsong_keycode_state_changed(eh);
    if (ev == NULL || !ev->state) {
        return BIRDSONG_EV_EVENT_BUBBLE;
    }

    for (int i = 0; i < ARRAY_SIZE(devs); i++) {
        const struct device *dev = devs[i];

        struct behavior_key_repeat_data *data = dev->data;
        const struct behavior_key_repeat_config *config = dev->config;

        for (int u = 0; u < config->usage_pages_count; u++) {
            if (config->usage_pages[u] == ev->usage_page) {
                memcpy(&data->last_keycode_pressed, ev, sizeof(struct birdsong_keycode_state_changed));
                data->last_keycode_pressed.implicit_modifiers |= birdsong_hid_get_explicit_mods();
                break;
            }
        }
    }

    return BIRDSONG_EV_EVENT_BUBBLE;
}

#define KR_INST(n)                                                                                 \
    static struct behavior_key_repeat_data behavior_key_repeat_data_##n = {};                      \
    static struct behavior_key_repeat_config behavior_key_repeat_config_##n = {                    \
        .usage_pages = DT_INST_PROP(n, usage_pages),                                               \
        .usage_pages_count = DT_INST_PROP_LEN(n, usage_pages),                                     \
    };                                                                                             \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, &behavior_key_repeat_data_##n,                          \
                            &behavior_key_repeat_config_##n, POST_KERNEL,                          \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &behavior_key_repeat_driver_api);

DT_INST_FOREACH_STATUS_OKAY(KR_INST)

#endif
