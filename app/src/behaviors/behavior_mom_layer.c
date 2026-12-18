/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#define DT_DRV_COMPAT skji_birdsong_behavior_mom_layer

#include <zephyr/device.h>
#include <drivers/behavior.h>
#include <zephyr/logging/log.h>

#include <birdsong/input/keymap.h>
#include <birdsong/input/behavior.h>

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

#if IS_ENABLED(CONFIG_BIRDSONG_BEHAVIOR_METADATA)

static const struct behavior_parameter_value_metadata param_values[] = {
    {
        .display_name = "Layer",
        .type = BEHAVIOR_PARAMETER_VALUE_TYPE_LAYER_ID,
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

static int mo_keymap_binding_pressed(struct birdsong_behavior_binding *binding,
                                     struct birdsong_behavior_binding_event event) {
    LOG_DBG("position %d layer %d", event.position, binding->param1);
    return birdsong_keymap_layer_activate(binding->param1);
}

static int mo_keymap_binding_released(struct birdsong_behavior_binding *binding,
                                      struct birdsong_behavior_binding_event event) {
    LOG_DBG("position %d layer %d", event.position, binding->param1);
    return birdsong_keymap_layer_deactivate(binding->param1);
}

static const struct behavior_driver_api behavior_mo_driver_api = {
    .binding_pressed = mo_keymap_binding_pressed,
    .binding_released = mo_keymap_binding_released,
#if IS_ENABLED(CONFIG_BIRDSONG_BEHAVIOR_METADATA)
    .parameter_metadata = &metadata,
#endif // IS_ENABLED(CONFIG_BIRDSONG_BEHAVIOR_METADATA)
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,
                        &behavior_mo_driver_api);
