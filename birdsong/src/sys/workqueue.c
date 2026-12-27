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

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

K_THREAD_STACK_DEFINE(lowprio_q_stack,
                      CONFIG_BIRDSONG_LOW_PRI_THREAD_STACK_SIZE);
K_THREAD_STACK_DEFINE(birds_main_q_stack,
                      CONFIG_BIRDSONG_MAIN_QUEUE_THREAD_STACK_SIZE);

static struct k_work_q lowprio_work_q;
static struct k_work_q birds_main_q;

struct k_work_q* birdsong_workqueue_lowpri_work_q = &lowprio_work_q;
struct k_work_q* birdsong_main_work_q             = &birds_main_q;

#if IS_ENABLED(CONFIG_BIRDSONG_FIREFLIES)
K_THREAD_STACK_DEFINE(fireflies_q_stack,
                      CONFIG_BIRDSONG_FIREFLIES_THREAD_STACK_SIZE);
static struct k_work_q fireflies_q;
struct k_work_q*       fireflies_work_q = &fireflies_q;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_FIREFLIES)

static int workqueue_init(void) {
  static const struct k_work_queue_config lowprio_q_config = {
      .name = "birdsong low pri q"};
  static const struct k_work_queue_config main_q_config = {
      .name = "birdsong main q"};
  k_work_queue_start(&lowprio_work_q, lowprio_q_stack,
                     K_THREAD_STACK_SIZEOF(lowprio_q_stack),
                     CONFIG_BIRDSONG_LOW_PRI_THREAD_PRIO, &lowprio_q_config);
  k_work_queue_start(&birds_main_q, birds_main_q_stack,
                     K_THREAD_STACK_SIZEOF(birds_main_q_stack),
                     CONFIG_BIRDSONG_MAIN_QUEUE_THREAD_PRIO, &main_q_config);
#if IS_ENABLED(CONFIG_BIRDSONG_FIREFLIES)
  static const struct k_work_queue_config fireflies_q_config = {
      .name = "birdsong fireflies q"};
  k_work_queue_start(&fireflies_q, fireflies_q_stack,
                     K_THREAD_STACK_SIZEOF(fireflies_q_stack),
                     CONFIG_BIRDSONG_FIREFLIES_THREAD_PRIO, &fireflies_q_config);
#endif  // IS_ENABLED(CONFIG_BIRDSONG_FIREFLIES)
  LOG_DBG("birdsong work queues started");
  return 0;
}

SYS_INIT(workqueue_init, POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT);
