/*
 * Copyright (c) 2026 eden ariel and ember ana
 * birdsong power management
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <birdsong.h>
#include <birdsong/pwrmgmt/activity.h>
#include <birdsong/events/activity_state_changed.h>
#include <birdsong/pwrmgmt/pm.h>

#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/adc/voltage_divider.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/services/bas.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/init.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>
#include <zephyr/usb/usbd.h>

#if IS_ENABLED(CONFIG_SOC_NRF5340_CPUAPP)
#include <nrfx_clock_hfclk.h>
#endif // IS_ENABLED(CONFIG_SOC_NRF5340_CPUAPP)

#if IS_ENABLED(CONFIG_CHARGER_BQ25186_BIRDSONG)
#include <charger/bq25186_birdsong.h>
#endif // IS_ENABLED(CONFIG_CHARGER_BQ25186_BIRDSONG)

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

#if DT_HAS_CHOSEN(skji_charger)
#if DT_NODE_HAS_STATUS_OKAY(DT_CHOSEN(skji_charger))
static const struct device* const chgdev =
DEVICE_DT_GET(DT_CHOSEN(skji_charger));
#if DT_NODE_HAS_COMPAT(DT_CHOSEN(skji_charger), ti_bq25186_birdsong)
static const struct device* chgi2c =
DEVICE_DT_GET(DT_PARENT(DT_CHOSEN(skji_charger)));
#define CHARGER_IS_BIRDSONG_BQ25186 true
extern struct bq25186_device_status* chg_stat;
#else
static const struct device* const chgdev =
DEVICE_DT_GET(DT_CHOSEN(skji_charger));
#endif  // DT_NODE_HAS_COMPAT(DT_CHOSEN(skji_charger), ti_bq25186_birdsong)
#endif  // DT_NODE_HAS_STATUS_OKAY(DT_CHOSEN(skji_charger))
#else
static const struct device* const cqbtns = DEVICE_DT_GET(DT_NODELABEL(buttons));
#endif  // DT_HAS_CHOSEN(skji_charger)

#if DT_HAS_CHOSEN(skji_birdsong_keeb_matrix)
static const struct device* keeb =
DEVICE_DT_GET(DT_CHOSEN(skji_birdsong_keeb_matrix));
#endif  // DT_HAS_CHOSEN(skji_birdsong_keeb_matrix)

struct birdsong_pwr_stats  birdsong_pwr_stats = {
    .last_battery_update = 0,
    .indicator   = BATTERY_EMPTY,
    .bat_percent = 0,
    .mv          = 0,
    .pg          = false,
    .eepy        = false,
};

struct birdsong_pwr_stats* bird_pwr           = &birdsong_pwr_stats;

extern struct birdsong_activity_stats* birds_act;

void birdsong_eepy_handler(struct k_work* work) {
    int ret = 0;
    #if CHARGER_IS_BIRDSONG_BQ25186
    k_sleep(K_MSEC(4));
    i2c_configure(chgi2c, I2C_SPEED_SET(I2C_SPEED_STANDARD));
    ret = i2c_reg_update_byte(chgi2c, 0x6a, BQ25186_SHIP_RST,
                              BQ25186_SHIP_RST_EN_RST_SHIP_MSK, 0x40);
    if (ret < 0) {
        LOG_WRN("failed to set ship mode, err %d", ret);
    };
    k_msleep(360);
    #endif

    // if display is enabled, shut down the display at this time
    #if IS_ENABLED(CONFIG_BIRDSONG_DISPLAY)
    ret = birdsong_display_sleep();
    if (ret < 0) {
        LOG_WRN("display failed to go eepy time, err %d", ret);
    };
    #endif  // IS_ENABLED(CONFIG_BIRDSONG_DISPLAY)

    #if IS_ENABLED(CONFIG_BT)
    bt_disable();
    #endif  // IS_ENABLED(CONFIG_BT)
    #if DT_HAS_CHOSEN(skji_fireflies_argb_pwr)
    pm_device_runtime_put(argb_pwr);
    #endif  // DT_HAS_CHOSEN(skji_fireflies_argb_pwr)
    #if DT_HAS_CHOSEN(skji_fireflies_glow)
    pm_device_runtime_put(glow);
    #endif  // DT_HAS_CHOSEN(skji_fireflies_argb_pwr)
    #if DT_HAS_CHOSEN(skji_birdsong_keeb_matrix)
    pm_device_runtime_put(keeb);
    #endif  // DT_HAS_CHOSEN(skji_birdsong_keeb_matrix)
    #if IS_ENABLED(CONFIG_BIRDSONG_LS0XX_DYNAMIC_VCOM)
    ls0xx_set_vcom_idle();
    #endif  // IS_ENABLED(CONFIG_BIRDSONG_LS0XX_DYNAMIC_VCOM)
};


/* handler for software wake, which isn't yet complete but
 * which can currently clear pending ship mode operations
 */
void birdsong_morning_handler(struct k_work* work) {
    // currently you will need a reboot to start but this clears ship en
    #if CHARGER_IS_BIRDSONG_BQ25186  // remove any pending ship mode ops on charger
    int ret;
    k_sleep(K_MSEC(4));
    i2c_configure(chgi2c, I2C_SPEED_SET(I2C_SPEED_STANDARD));
    ret = i2c_reg_update_byte(chgi2c, 0x6a, BQ25186_SHIP_RST,
                              BQ25186_SHIP_RST_EN_RST_SHIP_MSK, 0x00);
    #endif  // CHARGER_IS_BIRDSONG_BQ25186
};

void birdsong_reboop_handler(struct k_work* work) {
    int ret = 0;
    #if IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
    ret = bootmode_clear();
    if (ret < 0) {
        LOG_INF("failed to clear boot mode, err %d", ret);
    };
    #endif                  // IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
    #if CHARGER_IS_BIRDSONG_BQ25186  // hard reset with charger if known
    k_sleep(K_MSEC(4));
    i2c_configure(chgi2c, I2C_SPEED_SET(I2C_SPEED_STANDARD));
    ret = i2c_reg_update_byte(chgi2c, 0x6a, BQ25186_SHIP_RST,
                              BQ25186_SHIP_RST_EN_RST_SHIP_MSK, 0x60);
    if (ret < 0) {
        sys_reboot(SYS_REBOOT_COLD);
    }
    #else
    sys_reboot(SYS_REBOOT_COLD);
    #endif  // CHARGER_IS_BIRDSONG_BQ25186
};

int birdsong_pwroff() {
    k_work_submit(&birdsong_eepy_work);
    k_msleep(200);
    bird_pwr->eepy = true;
    return 0;
};

int birdsong_awake() { return -ENOTSUP; };

static void bird_pwr_callback(struct input_event* evt, void* user_data) {
    int ret;
    ARG_UNUSED(user_data);
    switch (evt->code) {
        case INPUT_KEY_SLEEP:
            if (evt->value) {
                ret = birdsong_pwroff();
                if (ret < 0) {
                    LOG_ERR("power command failed");
                };
            };
            break;
        case INPUT_KEY_COFFEE:
            if (evt->value) {
                ret = birdsong_booploader();
                if (ret < 0) {
                    LOG_ERR("booploader failed");
                };
            };
            break;
        case INPUT_KEY_SYSRQ:
#if IS_ENABLED(CONFIG_BIRDSONG_BATTERY)
            if (evt->value) {
                k_work_submit(&birdsong_update_battery_status);
            }
            break;
#endif // IS_ENABLED(CONFIG_BIRDSONG_BATTERY)
            LOG_INF("battery not present, battery update skipped");
            break;
        default:
            LOG_INF("unsupported input event for birdsong pwrmgmt");
            break;
    };
};

#if CHARGER_IS_BIRDSONG_BQ25186
INPUT_CALLBACK_DEFINE(chgdev, bird_pwr_callback, NULL);
#elif IS_ENABLED(CONFIG_BOARD_COQUETTE)
INPUT_CALLBACK_DEFINE(cqbtns, bird_pwr_callback, NULL);
#endif  // CHARGER_IS_BIRDSONG_BQ25186

static int birdsong_pwrmgmt_init(void) {
    #if DT_HAS_CHOSEN(skji_fireflies_argb_pwr)
    int ret;
    ret = pm_device_runtime_put(argb_pwr);
    if (ret < 0 && ret != -EALREADY) {
        LOG_ERR_PM_DEVICE_RUNTIME_PUT(argb_pwr, ret);
    };
    #endif  // DT_HAS_CHOSEN(skji_fireflies_argb_pwr)
    #if CHARGER_IS_BIRDSONG_BQ25186
    k_work_submit(&birdsong_morning_work);
    #endif  // CHARGER_IS_BIRDSONG_BQ25186

    return 0;
};

SYS_INIT(birdsong_pwrmgmt_init, APPLICATION, CONFIG_BIRDSONG_PWRMGMT_INIT_PRIO);
