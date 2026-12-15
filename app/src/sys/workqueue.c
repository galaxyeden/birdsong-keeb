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

#include <zephyr/kernel.h>
#include <zephyr/device.h>

#include <birdsong/sys/workqueue.h>

K_THREAD_STACK_DEFINE(lowprio_q_stack, CONFIG_BIRDSONG_LOW_PRI_THREAD_STACK_SIZE);

static struct k_work_q lowprio_work_q;

struct k_work_q *birdsong_workqueue_lowpri_work_q(void) { return &lowprio_work_q; }

static int workqueue_init(void) {
    static const struct k_work_queue_config queue_config = {.name = "Low Priority Work Queue"};
    k_work_queue_start(&lowprio_work_q, lowprio_q_stack, K_THREAD_STACK_SIZEOF(lowprio_q_stack),
                       CONFIG_BIRDSONG_LOW_PRI_THREAD_PRIORITY, &queue_config);
    return 0;
}

SYS_INIT(workqueue_init, POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT);
