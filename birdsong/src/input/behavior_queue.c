/*
 * birdsong project keyboard
 * Copyright (c) 2026 eden ariel and the birdsong team
 *
 * Based on ZMK, which was released under the MIT license
 * and can be found at https://github.com/zmkfirmware/zmk
 * and is Copyright (c) The ZMK Contributors
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <birdsong/input/behavior_queue.h>
#include <birdsong/input/behavior.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <drivers/behavior.h>

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

struct q_item {
    uint32_t position;
#if IS_ENABLED(CONFIG_BIRDSONG_SPLIT)
    uint8_t source;
#endif
    struct birdsong_behavior_binding binding;
    bool press : 1;
    uint32_t wait : 31;
};

K_MSGQ_DEFINE(birdsong_behavior_queue_msgq, sizeof(struct q_item), CONFIG_BIRDSONG_BEHAVIOR_QUEUE_SIZE, 4);

static void behavior_queue_process_next(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(queue_work, behavior_queue_process_next);

static void behavior_queue_process_next(struct k_work *work) {
    struct q_item item = {.wait = 0};

    while (k_msgq_get(&birdsong_behavior_queue_msgq, &item, K_NO_WAIT) == 0) {
        LOG_DBG("Invoking %s: 0x%02x 0x%02x", item.binding.behavior_dev, item.binding.param1,
                item.binding.param2);

        struct birdsong_behavior_binding_event event = {.position = item.position,
                                                   .timestamp = k_uptime_get(),
#if IS_ENABLED(CONFIG_BIRDSONG_SPLIT)
                                                   .source = item.source
#endif
        };

        if (item.press) {
            birdsong_behavior_invoke_binding(&item.binding, event, true);
        } else {
            birdsong_behavior_invoke_binding(&item.binding, event, false);
        }

        LOG_DBG("Processing next queued behavior in %dms", item.wait);

        if (item.wait > 0) {
            k_work_schedule(&queue_work, K_MSEC(item.wait));
            break;
        }
    }
}

int birdsong_behavior_queue_add(const struct birdsong_behavior_binding_event *event,
                           const struct birdsong_behavior_binding binding, bool press, uint32_t wait) {
    struct q_item item = {
        .press = press,
        .binding = binding,
        .wait = wait,
        .position = event->position,
#if IS_ENABLED(CONFIG_BIRDSONG_SPLIT)
        .source = event->source,
#endif
    };

    const int ret = k_msgq_put(&birdsong_behavior_queue_msgq, &item, K_NO_WAIT);
    if (ret < 0) {
        return ret;
    }

    if (!k_work_delayable_is_pending(&queue_work)) {
        behavior_queue_process_next(&queue_work.work);
    }

    return 0;
}
