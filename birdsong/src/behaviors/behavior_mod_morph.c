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

#define DT_DRV_COMPAT skji_birdsong_behavior_mod_morph

#include <zephyr/device.h>
#include <drivers/behavior.h>
#include <zephyr/logging/log.h>
#include <birdsong/input/behavior.h>

#include <birdsong/input/matrix.h>
#include <birdsong/sys/endpoints.h>
#include <birdsong/events/event_manager.h>
#include <birdsong/events/position_state_changed.h>
#include <birdsong/events/keycode_state_changed.h>
#include <birdsong/events/modifiers_state_changed.h>
#include <birdsong/sys/hid.h>

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

struct behavior_mod_morph_config {
    struct birdsong_behavior_binding normal_binding;
    struct birdsong_behavior_binding morph_binding;
    birds_mod_flags_t mods;
    birds_mod_flags_t masked_mods;
};

struct behavior_mod_morph_data {
    struct birdsong_behavior_binding *pressed_binding;
};

static int on_mod_morph_binding_pressed(struct birdsong_behavior_binding *binding,
                                        struct birdsong_behavior_binding_event event) {
    const struct device *dev = birdsong_behavior_get_binding(binding->behavior_dev);
    const struct behavior_mod_morph_config *cfg = dev->config;
    struct behavior_mod_morph_data *data = dev->data;

    if (data->pressed_binding != NULL) {
        LOG_ERR("Can't press the same mod-morph twice");
        return -ENOTSUP;
    }

    if (birdsong_hid_get_explicit_mods() & cfg->mods) {
        birdsong_hid_masked_modifiers_set(cfg->masked_mods);
        data->pressed_binding = (struct birdsong_behavior_binding *)&cfg->morph_binding;
    } else {
        data->pressed_binding = (struct birdsong_behavior_binding *)&cfg->normal_binding;
    }
    return birdsong_behavior_invoke_binding(data->pressed_binding, event, true);
}

static int on_mod_morph_binding_released(struct birdsong_behavior_binding *binding,
                                         struct birdsong_behavior_binding_event event) {
    const struct device *dev = birdsong_behavior_get_binding(binding->behavior_dev);
    struct behavior_mod_morph_data *data = dev->data;

    if (data->pressed_binding == NULL) {
        LOG_ERR("Mod-morph already released");
        return -ENOTSUP;
    }

    struct birdsong_behavior_binding *pressed_binding = data->pressed_binding;
    data->pressed_binding = NULL;
    int err;
    err = birdsong_behavior_invoke_binding(pressed_binding, event, false);
    birdsong_hid_masked_modifiers_clear();
    return err;
}

static const struct behavior_driver_api behavior_mod_morph_driver_api = {
    .binding_pressed = on_mod_morph_binding_pressed,
    .binding_released = on_mod_morph_binding_released,
#if IS_ENABLED(CONFIG_BIRDSONG_BEHAVIOR_METADATA)
    .get_parameter_metadata = birdsong_behavior_get_empty_param_metadata,
#endif // IS_ENABLED(CONFIG_BIRDSONG_BEHAVIOR_METADATA)
};

#define _TRANSFORM_ENTRY(idx, node)                                                                \
    {                                                                                              \
        .behavior_dev = DEVICE_DT_NAME(DT_INST_PHANDLE_BY_IDX(node, bindings, idx)),               \
        .param1 = COND_CODE_0(DT_INST_PHA_HAS_CELL_AT_IDX(node, bindings, idx, param1), (0),       \
                              (DT_INST_PHA_BY_IDX(node, bindings, idx, param1))),                  \
        .param2 = COND_CODE_0(DT_INST_PHA_HAS_CELL_AT_IDX(node, bindings, idx, param2), (0),       \
                              (DT_INST_PHA_BY_IDX(node, bindings, idx, param2))),                  \
    }

#define KP_INST(n)                                                                                 \
    static struct behavior_mod_morph_config behavior_mod_morph_config_##n = {                      \
        .normal_binding = _TRANSFORM_ENTRY(0, n),                                                  \
        .morph_binding = _TRANSFORM_ENTRY(1, n),                                                   \
        .mods = DT_INST_PROP(n, mods),                                                             \
        .masked_mods = COND_CODE_0(DT_INST_NODE_HAS_PROP(n, keep_mods), (DT_INST_PROP(n, mods)),   \
                                   (DT_INST_PROP(n, mods) & ~DT_INST_PROP(n, keep_mods))),         \
    };                                                                                             \
    static struct behavior_mod_morph_data behavior_mod_morph_data_##n = {};                        \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, &behavior_mod_morph_data_##n,                           \
                            &behavior_mod_morph_config_##n, POST_KERNEL,                           \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &behavior_mod_morph_driver_api);

DT_INST_FOREACH_STATUS_OKAY(KP_INST)

#endif
