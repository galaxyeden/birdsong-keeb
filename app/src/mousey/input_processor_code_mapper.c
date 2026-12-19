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

#define DT_DRV_COMPAT skji_birdsong_input_processor_code_mapper

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <drivers/input_processor.h>

#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

struct cm_config {
    uint8_t type;
    size_t mapping_size;
    uint16_t mapping[];
};

static int cm_handle_event(const struct device *dev, struct input_event *event, uint32_t param1,
                           uint32_t param2, struct birdsong_input_processor_state *state) {
    const struct cm_config *cfg = dev->config;

    if (event->type != cfg->type) {
        return BIRDSONG_INPUT_PROC_CONTINUE;
    }

    for (int i = 0; i < cfg->mapping_size / 2; i++) {
        if (cfg->mapping[i * 2] == event->code) {
            uint16_t orig = event->code;
            event->code = cfg->mapping[(i * 2) + 1];
            LOG_DBG("Remapped %d to %d", orig, event->code);
            break;
        }
    }

    return BIRDSONG_INPUT_PROC_CONTINUE;
}

static struct birdsong_input_processor_driver_api cm_driver_api = {
    .handle_event = cm_handle_event,
};

#define TL_INST(n)                                                                                 \
    static const struct cm_config cm_config_##n = {                                                \
        .type = DT_INST_PROP_OR(n, type, INPUT_EV_REL),                                            \
        .mapping_size = DT_INST_PROP_LEN(n, map),                                                  \
        .mapping = DT_INST_PROP(n, map),                                                           \
    };                                                                                             \
    BUILD_ASSERT(DT_INST_PROP_LEN(n, map) % 2 == 0,                                                \
                 "Must have an even number of mapping entries");                                   \
    DEVICE_DT_INST_DEFINE(n, NULL, NULL, NULL, &cm_config_##n, POST_KERNEL,                        \
                          CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &cm_driver_api);

DT_INST_FOREACH_STATUS_OKAY(TL_INST)