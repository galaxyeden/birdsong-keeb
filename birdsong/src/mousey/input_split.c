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

#define DT_DRV_COMPAT skji_birdsong_input_split

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/input/input.h>
#include <drivers/input_processor.h>

#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

#if IS_ENABLED(CONFIG_BIRDSONG_SPLIT_ROLE_CENTRAL)

struct zis_entry {
    uint8_t reg;
    const struct device *dev;
};

#define ZIS_ENTRY(n) {.reg = DT_INST_REG_ADDR(n), .dev = DEVICE_DT_GET(DT_DRV_INST(n))},

static const struct zis_entry proxy_inputs[] = {DT_INST_FOREACH_STATUS_OKAY(ZIS_ENTRY)};

static uint16_t proxy_active_keys[DT_NUM_INST_STATUS_OKAY(DT_DRV_COMPAT)]
                                 [CONFIG_BIRDSONG_INPUT_SPLIT_MAX_TRACKED_KEYS];

static int replace_active_key(size_t input, uint16_t find, uint16_t replace) {
    for (size_t k = 0; k < CONFIG_BIRDSONG_INPUT_SPLIT_MAX_TRACKED_KEYS; k++) {
        if (proxy_active_keys[input][k] == find) {
            proxy_active_keys[input][k] = replace;
            return 0;
        }
    }

    return -ENODEV;
}

int birdsong_input_split_report_peripheral_event(uint8_t reg, uint8_t type, uint16_t code,
                                                 int32_t value) {
    LOG_DBG("Got peripheral event for %d!", reg);
    for (size_t i = 0; i < ARRAY_SIZE(proxy_inputs); i++) {
        if (reg == proxy_inputs[i].reg) {
            if (type == INPUT_EV_KEY) {
                uint16_t find, replace;

                if (value) {
                    find = 0;
                    replace = code;
                } else {
                    find = code;
                    replace = 0;
                }

                int ret = replace_active_key(i, find, replace);
                if (ret < 0) {
                    LOG_WRN("Failed to %s key %d", value ? "track pressed" : "untrack released",
                            ret);
                }
            }
            return input_report(proxy_inputs[i].dev, type, code, value, K_NO_WAIT);
        }
    }

    return -ENODEV;
}

int birdsong_input_split_peripheral_disconnected(uint8_t reg) {
    for (size_t i = 0; i < ARRAY_SIZE(proxy_inputs); i++) {
        if (reg == proxy_inputs[i].reg) {
            for (size_t k = 0; k < CONFIG_BIRDSONG_INPUT_SPLIT_MAX_TRACKED_KEYS; k++) {
                if (proxy_active_keys[i][k] != 0) {
                    int ret = input_report(proxy_inputs[i].dev, INPUT_EV_KEY,
                                           proxy_active_keys[i][k], 0, K_NO_WAIT);
                    if (ret < 0) {
                        LOG_WRN("Failed to report release event on disconnect (%d)", ret);
                    }

                    proxy_active_keys[i][k] = 0;
                }
            }

            input_report(proxy_inputs[i].dev, INPUT_EV_SYN, INPUT_SYN_REPORT, 0, K_NO_WAIT);
        }
    }

    return -ENODEV;
}

#define ZIS_INST(n)                                                                                \
    static struct input_common_data zis_data_##n;                                                  \
    DEVICE_DT_INST_DEFINE(n, NULL, NULL, &zis_data_##n, NULL, POST_KERNEL,                         \
                          CONFIG_BIRDSONG_INPUT_SPLIT_INIT_PRIORITY, NULL);

#else

#include <birdsong/split/peripheral.h>

#define ZIS_INST(n)                                                                                \
    static const struct birdsong_input_processor_entry processors_##n[] =                               \
        COND_CODE_1(DT_INST_NODE_HAS_PROP(n, input_processors),                                    \
                    ({LISTIFY(DT_INST_PROP_LEN(n, input_processors),                               \
                              BIRDSONG_INPUT_PROCESSOR_ENTRY_AT_IDX, (, ), DT_DRV_INST(n))}),           \
                    ({}));                                                                         \
    BUILD_ASSERT(DT_INST_NODE_HAS_PROP(n, device),                                                 \
                 "Peripheral input splits need an `input` property set");                          \
    void split_input_handler_##n(struct input_event *evt, void *user_data) {                       \
        for (size_t i = 0; evt->type != INPUT_EV_SYN && i < ARRAY_SIZE(processors_##n); i++) {     \
            int ret = birdsong_input_processor_handle_event(processors_##n[i].dev, evt,                 \
                                                       processors_##n[i].param1,                   \
                                                       processors_##n[i].param2, NULL);            \
            if (ret != BIRDSONG_INPUT_PROC_CONTINUE) {                                                  \
                return;                                                                            \
            }                                                                                      \
        }                                                                                          \
        struct birdsong_split_transport_peripheral_event ev = {                                         \
            .type = BIRDSONG_SPLIT_TRANSPORT_PERIPHERAL_EVENT_TYPE_INPUT_EVENT,                         \
            .data = {.input_event = {                                                              \
                         .reg = DT_INST_REG_ADDR(n),                                               \
                         .type = evt->type,                                                        \
                         .code = evt->code,                                                        \
                         .value = evt->value,                                                      \
                     }}};                                                                          \
        birdsong_split_peripheral_report_event(&ev);                                                    \
    }                                                                                              \
    INPUT_CALLBACK_DEFINE(DEVICE_DT_GET(DT_INST_PHANDLE(n, device)), split_input_handler_##n, NULL);

#endif

DT_INST_FOREACH_STATUS_OKAY(ZIS_INST)
