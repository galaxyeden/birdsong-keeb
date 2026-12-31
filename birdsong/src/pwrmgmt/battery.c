/*
 * Copyright (c) 2026 the birdsong team
 * birdsong battery monitoring
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <birdsong/ble/ble.h>
#include <birdsong/pwrmgmt/activity.h>
#include <birdsong/pwrmgmt/battery.h>
#include <birdsong/pwrmgmt/pm.h>

#include <zephyr/bluetooth/services/bas.h>
#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

extern struct birdsong_pwr_stats* bird_pwr;
extern struct k_work_q*           birdsong_workqueue_lowpri_work_q;
#if IS_ENABLED(CONFIG_CHARGER_BQ25186_BIRDSONG)
#include <charger/bq25186_birdsong.h>
extern struct bq25186_device_status* chg_stat;
#endif  // IS_ENABLED(CONFIG_CHARGER_BQ25186_BIRDSONG)

#if DT_HAS_CHOSEN(skji_battery)
static const struct device* const skji_battery =
    DEVICE_DT_GET(DT_CHOSEN(skji_battery));
;
#endif  // DT_HAS_CHOSEN(skji_battery)

uint8_t mv_to_lion_percent(int mv) {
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

#if IS_ENABLED(CONFIG_BIRDSONG_BLE)
int birdsong_send_bas_update() {
#if IS_ENABLED(CONFIG_CHARGER_BQ25186_BIRDSONG)
  uint8_t chg = (chg_stat->last_int_stat0 & BQ25186_STAT0_CHG_STAT_MASK) >> 5;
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
#endif  // IS_ENABLED(CONFIG_CHARGER_BQ25186_BIRDSONG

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
#endif  // IS_ENABLED(CONFIG_BIRDSONG_BLE)

void birdsong_update_battery_status_handler(struct k_work* work) {
  int ret;

  bird_pwr->last_battery_update = k_uptime_get();
#if DT_HAS_CHOSEN(skji_charger)
#if CHARGER_IS_BIRDSONG_BQ25186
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
#endif  // CHARGER_IS_BIRDSONG_BQ25186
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
#elif IS_ENABLED(CONFIG_SOC_NRF52840_QIAA)
#endif  // DT_HAS_CHOSEN(skji_battery)

#if IS_ENABLED(CONFIG_BIRDSONG_DISPLAY_BATTERY)
  birdbat_update_icon_callback();
#endif  // IS_ENABLED(CONFIG_BIRDSONG_DISPLAY_BATTERY)

  switch (bird_pwr->pwr_state) {
    case PWR_STATE_HIGH:
    case PWR_STATE_BALANCED:
#if IS_ENABLED(CONFIG_BIRDSONG_BLE)
      LOG_INF("sending BAS update request");
      birdsong_send_bas_update();
      break;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_BLE)
    default:
      // we need to skip BAS updates when system idle to avoid waking some
      // devices
      LOG_INF("battery info updated, skipping BAS update");
  };
};

K_WORK_DEFINE(birdsong_update_battery_status,
              birdsong_update_battery_status_handler);

void birdbat_checkin_handler(struct k_timer* dummy) {
  k_work_submit_to_queue(birdsong_workqueue_lowpri_work_q,
                         &birdsong_update_battery_status);
};

void birdsong_battery_checkin(void) {
  k_work_submit_to_queue(birdsong_workqueue_lowpri_work_q,
                         &birdsong_update_battery_status);
};

K_TIMER_DEFINE(birdbat_checkin, birdbat_checkin_handler, NULL);

static int birdsong_battery_init(void) {
  k_timer_start(&birdbat_checkin, K_MSEC(1100),
                K_SECONDS(CONFIG_BIRDSONG_BATTERY_REPORT_INT));

  return 0;
};

SYS_INIT(birdsong_battery_init, APPLICATION, CONFIG_BIRDSONG_PWRMGMT_INIT_PRIO);