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

#define DT_DRV_COMPAT skji_birdsong_behavior_outputs

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <drivers/behavior.h>

#include <dt-bindings/birdsong/outputs.h>

#include <birdsong/input/behavior.h>
#include <birdsong/sys/endpoints.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

#if IS_ENABLED(CONFIG_BIRDSONG_BEHAVIOR_METADATA)

static const struct behavior_parameter_value_metadata std_values[] = {
    {
        .value = OUT_TOG,
        .display_name = "Toggle Outputs",
        .type = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE,
    },
#if IS_ENABLED(CONFIG_BIRDSONG_USB)
    {
        .value = OUT_USB,
        .display_name = "USB Output",
        .type = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE,
    },
#endif // IS_ENABLED(CONFIG_BIRDSONG_USB)
#if IS_ENABLED(CONFIG_BIRDSONG_BLE)
    {
        .value = OUT_BLE,
        .display_name = "BLE Output",
        .type = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE,
    },
#endif // IS_ENABLED(CONFIG_BIRDSONG_BLE)
    {
        .value = OUT_NONE,
        .display_name = "No Output",
        .type = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE,
    },
};

static const struct behavior_parameter_metadata_set std_set = {
    .param1_values = std_values,
    .param1_values_len = ARRAY_SIZE(std_values),
};

static const struct behavior_parameter_metadata metadata = {
    .sets_len = 1,
    .sets = &std_set,
};

#endif // IS_ENABLED(CONFIG_BIRDSONG_BEHAVIOR_METADATA)

static int on_keymap_binding_pressed(struct birdsong_behavior_binding *binding,
                                     struct birdsong_behavior_binding_event event) {
    switch (binding->param1) {
    case OUT_TOG:
        return birdsong_endpoint_toggle_preferred_transport();
    case OUT_USB:
        return birdsong_endpoint_set_preferred_transport(BIRDSONG_TRANSPORT_USB);
    case OUT_BLE:
        return birdsong_endpoint_set_preferred_transport(BIRDSONG_TRANSPORT_BLE);
    case OUT_NONE:
        return birdsong_endpoint_set_preferred_transport(BIRDSONG_TRANSPORT_NONE);
    default:
        LOG_ERR("Unknown output command: %d", binding->param1);
    }

    return -ENOTSUP;
}

static const struct behavior_driver_api behavior_outputs_driver_api = {
    .binding_pressed = on_keymap_binding_pressed,
#if IS_ENABLED(CONFIG_BIRDSONG_BEHAVIOR_METADATA)
    .parameter_metadata = &metadata,
#endif // IS_ENABLED(CONFIG_BIRDSONG_BEHAVIOR_METADATA)
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,
                        &behavior_outputs_driver_api);

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */
