/*
 * birdsong project keyboard firmware
 * Copyright (c) 2026 eden ariel and the birdsong team
 *
 * Based on ZMK, which was released under the MIT license
 * and can be found at https://github.com/zmkfirmware/zmk
 * ZMK is Copyright (c) The ZMK Contributors
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/settings/settings.h>

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(skji, CONFIG_BIRDSONG_LOG_LEVEL);

#if IS_ENABLED(CONFIG_BIRDSONG_DISPLAY)

#include <birdsong.h>
#include <birdsong/display.h>
#include <lvgl.h>

#endif

#if IS_ENABLED(CONFIG_BIRDSONG_SETTINGS)
K_SEM_DEFINE(birdsong_settings_sem, 0, 1);
#endif // IS_ENABLED(CONFIG_BIRDSONG_SETTINGS)

int main(void) {
    LOG_INF("birdsong keeb starting\n");

#if IS_ENABLED(CONFIG_SETTINGS)
    settings_subsys_init();
    settings_load();
    k_sem_give(&birdsong_settings_sem);
#endif

#ifdef CONFIG_BIRDSONG_DISPLAY
    birdsong_display_init();

#if IS_ENABLED(CONFIG_ARCH_POSIX)
    // Workaround for an SDL display issue:
    // https://github.com/zephyrproject-rtos/zephyr/issues/71410
    while (1) {
        lv_task_handler();
        k_sleep(K_MSEC(10));
    }
#endif

#endif /* CONFIG_ZMK_DISPLAY */
    LOG_INF("birdsong keeb startup complete\n");
    printf("welcome to birdsong!\n");
    return 0;
}
