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

#define DT_DRV_COMPAT skji_birdsong_behavior_key_toggle

#include <zephyr/device.h>
#include <drivers/behavior.h>
#include <zephyr/logging/log.h>

#include <birdsong/sys/hid.h>
#include <birdsong/events/event_manager.h>
#include <birdsong/events/keycode_state_changed.h>
#include <birdsong/input/behavior.h>

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

enum toggle_mode {
    ON,
    OFF,
    FLIP,
};

struct behavior_key_toggle_config {
    enum toggle_mode toggle_mode;
};

static int on_keymap_binding_pressed(struct birdsong_behavior_binding *binding,
                                     struct birdsong_behavior_binding_event event) {
    LOG_DBG("position %d keycode 0x%02X", event.position, binding->param1);
    const struct behavior_key_toggle_config *cfg =
        birdsong_behavior_get_binding(binding->behavior_dev)->config;
    switch (cfg->toggle_mode) {
    case ON:
        return raise_birdsong_keycode_state_changed_from_encoded(binding->param1, true, event.timestamp);
    case OFF:
        return raise_birdsong_keycode_state_changed_from_encoded(binding->param1, false,
                                                            event.timestamp);
    case FLIP:
        bool pressed = birdsong_hid_is_pressed(binding->param1);
        return raise_birdsong_keycode_state_changed_from_encoded(binding->param1, !pressed,
                                                            event.timestamp);
    default:
        return -ENOTSUP;
    };
}

static int on_keymap_binding_released(struct birdsong_behavior_binding *binding,
                                      struct birdsong_behavior_binding_event event) {
    return BIRDSONG_BEHAVIOR_OPAQUE;
}

#if IS_ENABLED(CONFIG_BIRDSONG_BEHAVIOR_METADATA)

static const struct behavior_parameter_value_metadata param_values[] = {
    {
        .display_name = "Key",
        .type = BEHAVIOR_PARAMETER_VALUE_TYPE_HID_USAGE,
    },
};

static const struct behavior_parameter_metadata_set param_metadata_set[] = {{
    .param1_values = param_values,
    .param1_values_len = ARRAY_SIZE(param_values),
}};

static const struct behavior_parameter_metadata metadata = {
    .sets_len = ARRAY_SIZE(param_metadata_set),
    .sets = param_metadata_set,
};

#endif

static const struct behavior_driver_api behavior_key_toggle_driver_api = {
    .binding_pressed = on_keymap_binding_pressed,
    .binding_released = on_keymap_binding_released,
#if IS_ENABLED(CONFIG_BIRDSONG_BEHAVIOR_METADATA)
    .parameter_metadata = &metadata,
#endif // IS_ENABLED(CONFIG_BIRDSONG_BEHAVIOR_METADATA)
};

#define KT_INST(n)                                                                                 \
    static const struct behavior_key_toggle_config behavior_key_toggle_config_##n = {              \
        .toggle_mode = DT_ENUM_IDX(DT_DRV_INST(n), toggle_mode),                                   \
    };                                                                                             \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, NULL, &behavior_key_toggle_config_##n, POST_KERNEL,     \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &behavior_key_toggle_driver_api);

DT_INST_FOREACH_STATUS_OKAY(KT_INST)
