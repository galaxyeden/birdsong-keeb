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

#define DT_DRV_COMPAT skji_birdsong_input_processor_behaviors

#include <zephyr/dt-bindings/input/input-event-codes.h>

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <drivers/input_processor.h>

#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

#include <birdsong/input/keymap.h>
#include <birdsong/input/behavior.h>
#include <birdsong/input/virtual_key_position.h>

struct ip_behaviors_config {
    uint8_t index;
    size_t size;
    uint16_t type;

    const uint16_t *codes;
    const struct birdsong_behavior_binding *bindings;
};

static int ip_behaviors_handle_event(const struct device *dev, struct input_event *event,
                                     uint32_t param1, uint32_t param2,
                                     struct birdsong_input_processor_state *state) {
    const struct ip_behaviors_config *cfg = dev->config;

    if (event->type != cfg->type) {
        return 0;
    }

    for (size_t i = 0; i < cfg->size; i++) {
        if (cfg->codes[i] == event->code) {
            struct birdsong_behavior_binding_event behavior_event = {
                .position = BIRDSONG_SENSOR_KEY_POSITION_BEHAVIOR_INPUT_PROCESSOR(
                    state->input_device_index, cfg->index),
                .timestamp = k_uptime_get(),
#if IS_ENABLED(CONFIG_BIRDSONG_SPLIT)
                .source = BIRDSONG_POSITION_STATE_CHANGE_SOURCE_LOCAL,
#endif
            };

            LOG_DBG("FOUND A MATCHING CODE, invoke %s for position %d with %d listeners",
                    cfg->bindings[i].behavior_dev, behavior_event.position,
                    BIRDSONG_INPUT_LISTENERS_LEN);
            int ret = birdsong_behavior_invoke_binding(&cfg->bindings[i], behavior_event, event->value);
            if (ret < 0) {
                return ret;
            }

            return BIRDSONG_INPUT_PROC_STOP;
        }
    }

    return 0;
}

static struct birdsong_input_processor_driver_api ip_behaviors_driver_api = {
    .handle_event = ip_behaviors_handle_event,
};

static int ip_behaviors_init(const struct device *dev) { return 0; }

#define ENTRY(i, node) BIRDSONG_KEYMAP_EXTRACT_BINDING(i, node)

#define IP_BEHAVIORS_INST(n)                                                                       \
    static const uint16_t ip_behaviors_codes_##n[] = DT_INST_PROP(n, codes);                       \
    static const struct birdsong_behavior_binding ip_behaviors_bindings_##n[] = {                       \
        LISTIFY(DT_INST_PROP_LEN(n, bindings), BIRDSONG_KEYMAP_EXTRACT_BINDING, (, ), DT_DRV_INST(n))}; \
    BUILD_ASSERT(ARRAY_SIZE(ip_behaviors_codes_##n) == ARRAY_SIZE(ip_behaviors_bindings_##n),      \
                 "codes and bindings need to be the same length");                                 \
    static const struct ip_behaviors_config ip_behaviors_config_##n = {                            \
        .index = n,                                                                                \
        .type = DT_INST_PROP_OR(n, type, INPUT_EV_KEY),                                            \
        .size = DT_INST_PROP_LEN(n, codes),                                                        \
        .codes = ip_behaviors_codes_##n,                                                           \
        .bindings = ip_behaviors_bindings_##n,                                                     \
    };                                                                                             \
    DEVICE_DT_INST_DEFINE(n, &ip_behaviors_init, NULL, NULL, &ip_behaviors_config_##n,             \
                          POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,                        \
                          &ip_behaviors_driver_api);

DT_INST_FOREACH_STATUS_OKAY(IP_BEHAVIORS_INST)