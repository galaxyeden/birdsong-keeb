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

#include <birdsong.h>

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/settings/settings.h>

#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(skji, CONFIG_BIRDSONG_LOG_LEVEL);

#if IS_ENABLED(CONFIG_BIRDSONG_DISPLAY)
#include <birdsong/display/display.h>
#include <lvgl.h>
#endif // IS_ENABLED(CONFIG_BIRDSONG_DISPLAY)

int main(void) {
    LOG_INF("birdsong keeb starting\n");

#if IS_ENABLED(CONFIG_SETTINGS)
    settings_subsys_init();
    settings_load();
#endif // IS_ENABLED(CONFIG_SETTINGS)

#if IS_ENABLED(CONFIG_BIRDSONG_DISPLAY)
    birdsong_display_init();
#endif // IS_ENABLED(CONFIG_BIRDSONG_DISPLAY)

    LOG_INF("birdsong keeb startup complete\n");
    printk("welcome to birdsong!\n");
    return 0;
}
