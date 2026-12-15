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

#include <birdsong/activity.h>
#include <birdsong/events/activity_state_changed.h>
#include <birdsong/pwrmgmt/pm.c>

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
#include <zephyr/drivers/sensor.h>
#include <zephyr/init.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/pm/device.h>
#include <zephyr/pm/device_runtime.h>
#include <zephyr/retention/bootmode.h>
#include <zephyr/retention/retention.h>
#include <zephyr/sys/poweroff.h>
#include <zephyr/sys/reboot.h>
#include <zephyr/sys/util.h>
#include <zephyr/usb/usbd.h>

#if IS_ENABLED(CONFIG_SOC_NRF5340_CPUAPP)
#include <nrfx_clock_hfclk.h>
#endif // IS_ENABLED(CONFIG_SOC_NRF5340_CPUAPP)

#if IS_ENABLED(CONFIG_BT_STMWBA)
#include <ble/stm32wba_quirks.h>
#endif // IS_ENABLED(CONFIG_BT_STMWBA)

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
#define CHARGER_IS_BQ25186 true
extern struct bq25186_device_status* chg_stat;
#else
static const struct device* const chgdev =
DEVICE_DT_GET(DT_CHOSEN(skji_charger));
#endif  // DT_NODE_HAS_COMPAT(DT_CHOSEN(skji_charger), ti_bq25186_birdsong)
#endif  // DT_NODE_HAS_STATUS_OKAY(DT_CHOSEN(skji_charger))
#else
static const struct device* const cqbtns = DEVICE_DT_GET(DT_NODELABEL(buttons));
#endif  // DT_HAS_CHOSEN(skji_charger)

#if DT_HAS_CHOSEN(skji_battery)
static const struct device* const skji_battery =
DEVICE_DT_GET(DT_CHOSEN(skji_battery));;
#endif  // DT_HAS_CHOSEN(skji_battery)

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
    .sys_idle    = false
};

struct birdsong_pwr_stats* bird_pwr           = &birdsong_pwr_stats;

static int birdsong_pwrmgmt_birdsong_event_listener(const birdsong_event_t *zmkevent) {
    const struct birdsong_activity_state_changed *event = as_birdsong_activity_state_changed(zmkevent);
    switch (event->state) {
        case BIRDSONG_ACTIVITY_ACTIVE:
            bird_pwr->sys_idle=false;
            break;
        case BIRDSONG_ACTIVITY_SLEEP:
        case BIRDSONG_ACTIVITY_IDLE:
            bird_pwr->sys_idle=true;
            break;
    };
    return 0;
};

BIRDSONG_LISTENER(birdsong_pwrmgmt_zmk, birdsong_pwrmgmt_birdsong_event_listener);
BIRDSONG_SUBSCRIPTION(birdsong_pwrmgmt_zmk, birdsong_activity_state_changed);

void birdsong_eepy_handler(struct k_work* work) {
    int ret = 0;
    #if CHARGER_IS_BQ25186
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
    #if CHARGER_IS_BQ25186  // remove any pending ship mode ops on charger
    int ret;
    k_sleep(K_MSEC(4));
    i2c_configure(chgi2c, I2C_SPEED_SET(I2C_SPEED_STANDARD));
    ret = i2c_reg_update_byte(chgi2c, 0x6a, BQ25186_SHIP_RST,
                              BQ25186_SHIP_RST_EN_RST_SHIP_MSK, 0x00);
    #endif  // CHARGER_IS_BQ25186
};

void birdsong_reboop_handler(struct k_work* work) {
    int ret = 0;
    #if IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
    ret = bootmode_clear();
    if (ret < 0) {
        LOG_INF("failed to clear boot mode, err %d", ret);
    };
    #endif                  // IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
    #if CHARGER_IS_BQ25186  // hard reset with charger if known
    k_sleep(K_MSEC(4));
    i2c_configure(chgi2c, I2C_SPEED_SET(I2C_SPEED_STANDARD));
    ret = i2c_reg_update_byte(chgi2c, 0x6a, BQ25186_SHIP_RST,
                              BQ25186_SHIP_RST_EN_RST_SHIP_MSK, 0x60);
    if (ret < 0) {
        sys_reboot(SYS_REBOOT_COLD);
    }
    #else
    sys_reboot(SYS_REBOOT_COLD);
    #endif  // CHARGER_IS_BQ25186
};

void birdsong_booploader_handler(struct k_work* work) {
    int ret;
    ret = bootmode_set(BOOT_MODE_TYPE_BOOTLOADER);
    if (ret != 0) {
        LOG_ERR("failed to set bootloader retention mode, err %d", ret);
    } else {
        sys_reboot(SYS_REBOOT_WARM);
    };
};

K_WORK_DEFINE(birdsong_eepy_work, birdsong_eepy_handler);
K_WORK_DEFINE(birdsong_morning_work, birdsong_morning_handler);
K_WORK_DEFINE(birdsong_reboop_work, birdsong_reboop_handler);
K_WORK_DEFINE(birdsong_booploader_work, birdsong_booploader_handler);

int mv_to_lion_percent(int mv) {
    // Simple approximation of a battery fully charged at 4.14V and empty at 3V
    int purr;
    if (mv >= 4136) {
        purr = 100;
    } else if (mv >= 3920) {
        purr = mv * 9 / 99 - 276;
    } else if (mv >= 3650) {
        purr = mv * 22 / 99 - 791;
    } else if (mv <= 3006) {
        purr = 0;
    } else {
        purr = mv * 3 / 98 - 92;
    };
    purr = purr > 100 ? 100 : (purr < 0 ? 0 : purr);
    return purr;
};

int birdsong_pwroff() {
    k_work_submit(&birdsong_eepy_work);
    k_msleep(200);
    bird_pwr->eepy = true;
    return 0;
};

int birdsong_awake() { return -ENOTSUP; };

int birdsong_reboop() {
    k_work_submit(&birdsong_reboop_work);
    return 0;
};

int birdsong_booploader() {

#if IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
    k_work_submit(&birdsong_booploader_work);
#endif  // IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)

    LOG_INF("booploader requires retention boot mode support");
    return -ENOTSUP;
};

int birdsong_send_bas_update() {

    #if CHARGER_IS_BQ25186
    uint8_t chg  = (chg_stat->last_int_stat0 & BQ25186_STAT0_CHG_STAT_MASK) >> 5;
    if (chg == BQ25186_STAT0_CHG_STAT_NOT_CHARGING) {
        bt_bas_bls_set_battery_charge_state(
            BT_BAS_BLS_CHARGE_STATE_DISCHARGING_ACTIVE);
        bt_bas_bls_set_battery_charge_type(BT_BAS_BLS_CHARGE_TYPE_UNKNOWN);
    } else if (chg == BQ25186_STAT0_CHG_STAT_CONSTANT_CURRENT && bird_pwr->pg) {
        bt_bas_bls_set_battery_charge_state(BT_BAS_BLS_CHARGE_STATE_CHARGING);
        bt_bas_bls_set_battery_charge_type(BT_BAS_BLS_CHARGE_TYPE_CONSTANT_CURRENT);
        bird_pwr->indicator = CONNECTED_CHARGING;
    } else if (chg == BQ25186_STAT0_CHG_STAT_CONSTANT_VOLTAGE && bird_pwr->pg) {
        bt_bas_bls_set_battery_charge_state(BT_BAS_BLS_CHARGE_STATE_CHARGING);
        bt_bas_bls_set_battery_charge_type(BT_BAS_BLS_CHARGE_TYPE_CONSTANT_VOLTAGE);
        bird_pwr->indicator = CONNECTED_CHARGING;
    } else if (chg == BQ25186_STAT0_CHG_STAT_DONE && bird_pwr->pg) {
        bt_bas_bls_set_battery_charge_state(
            BT_BAS_BLS_CHARGE_STATE_DISCHARGING_INACTIVE);
        bt_bas_bls_set_battery_charge_type(BT_BAS_BLS_CHARGE_TYPE_UNKNOWN);
        bird_pwr->indicator = CONNECTED_CHARGED;
    } else {
        bt_bas_bls_set_battery_charge_state(
            BT_BAS_BLS_CHARGE_STATE_DISCHARGING_ACTIVE);
        bt_bas_bls_set_battery_charge_type(BT_BAS_BLS_CHARGE_TYPE_UNKNOWN);
    };
    #endif //CHARGER_IS_BQ25186

    if (bird_pwr->pg) {
        bt_bas_bls_set_wired_external_power_source(
            BT_BAS_BLS_WIRED_POWER_CONNECTED);
    } else {
        bt_bas_bls_set_wired_external_power_source(
            BT_BAS_BLS_WIRED_POWER_NOT_CONNECTED);
    };
    int ret = bt_bas_get_battery_level();
    if (ret != bird_pwr->bat_percent) {
        bt_bas_set_battery_level(bird_pwr->bat_percent);
    };

    return 0;
};

void birdsong_update_battery_status_handler(struct k_work* work) {
    int ret;

    bird_pwr->last_battery_update = k_uptime_get();
    #if DT_HAS_CHOSEN(skji_charger)
    #if CHARGER_IS_BQ25186
    ret = i2c_reg_read_byte(chgi2c, BQ25186_I2C_ADDR, BQ25186_STAT0,
                            &chg_stat->last_int_stat0);
    if (ret < 0) {
        LOG_ERR("unable to read stat0, err: %d", ret);
    };
    if ((chg_stat->last_int_stat0 & BQ25186_STAT0_VIN_PGOOD_STAT) == 0x00) {
        chg_stat->pg = false;
    } else {
        chg_stat->pg = true;
    };
    bird_pwr->pg = chg_stat->pg;

    #endif  // CHARGER_IS_BQ25186
    #endif  // DT_HAS_CHOSEN(skji_charger)

#if DT_HAS_CHOSEN(skji_battery)

    k_msleep(30);
    if (!device_is_ready(skji_battery)) {
        LOG_ERR("battery voltage divider is not ready");
    };
    ret = sensor_sample_fetch(skji_battery);
    if (ret < 0) {
        LOG_ERR("failed to sample battery sensor %d", ret);
    };
    ret = sensor_channel_get(skji_battery, SENSOR_CHAN_VOLTAGE,
                             &bird_pwr->bat_voltage);
    if (ret < 0) {
        LOG_ERR("failed to get battery voltage %d", ret);
    };

    bird_pwr->mv          = sensor_value_to_milli(&bird_pwr->bat_voltage);
    bird_pwr->bat_percent = mv_to_lion_percent(bird_pwr->mv);

    if (bird_pwr->bat_percent > 86 && !bird_pwr->pg) {
        bird_pwr->indicator = BATTERY_4_4;
    } else if (bird_pwr->bat_percent > 54 && !bird_pwr->pg) {
        bird_pwr->indicator = BATTERY_3_4;
    } else if (bird_pwr->bat_percent > 36 && !bird_pwr->pg) {
        bird_pwr->indicator = BATTERY_2_4;
    } else if (bird_pwr->bat_percent > 18 && !bird_pwr->pg) {
        bird_pwr->indicator = BATTERY_1_4;
    } else if (!bird_pwr->pg) {
        bird_pwr->indicator = BATTERY_EMPTY;
    };
#endif  // DT_HAS_CHOSEN(skji_battery)

#if IS_ENABLED(CONFIG_BIRDSONG_DISPLAY_BATTERY)
    birdbat_update_icon_callback();
#endif  // IS_ENABLED(CONFIG_BIRDSONG_DISPLAY_BATTERY)

    if (!bird_pwr->sys_idle) {
        birdsong_send_bas_update();
    };
};

K_WORK_DEFINE(birdsong_update_battery_status, birdsong_update_battery_status_handler);

void birdbat_checkin_handler(struct k_timer* dummy) {
    k_work_submit(&birdsong_update_battery_status);
};

K_TIMER_DEFINE(birdbat_checkin, birdbat_checkin_handler, NULL);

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
            if (evt->value) {
                k_work_submit(&birdsong_update_battery_status);
            }
            break;
        default:
            LOG_INF("unsupported input event for birdsong pwrmgmt");
            break;
    };
};

#if CHARGER_IS_BQ25186
INPUT_CALLBACK_DEFINE(chgdev, bird_pwr_callback, NULL);
#elif IS_ENABLED(CONFIG_BOARD_COQUETTE)
INPUT_CALLBACK_DEFINE(cqbtns, bird_pwr_callback, NULL);
#endif  // CHARGER_IS_BQ25186

static int birdsong_pwrmgmt_init(void) {
    #if DT_HAS_CHOSEN(skji_fireflies_argb_pwr)
    int ret;
    ret = pm_device_runtime_put(argb_pwr);
    if (ret < 0 && ret != -EALREADY) {
        LOG_ERR_PM_DEVICE_RUNTIME_PUT(argb_pwr, ret);
    };
    #endif  // DT_HAS_CHOSEN(skji_fireflies_argb_pwr)
    #if CHARGER_IS_BQ25186
    k_work_submit(&birdsong_morning_work);
    #endif  // CHARGER_IS_BQ25186

    k_timer_start(&birdbat_checkin, K_MSEC(1100), K_SECONDS(CONFIG_BIRDSONG_BATTERY_REPORT_INT));
    return 0;
};

SYS_INIT(birdsong_pwrmgmt_init, APPLICATION, CONFIG_BIRDSONG_PWRMGMT_INIT_PRIO);
