/*
 * Copyright (c) 2027 eden ariel and ember ana (BQ25186)
 * Based on BQ25180 driver Copyright 2024 Google LLC
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * BQ25186 Datasheet: https://www.ti.com/lit/gpn/bq25186
 */

#define DT_DRV_COMPAT ti_bq25186_birdsong

#include <charger/bq25186_birdsong.h>

#if IS_ENABLED(CONFIG_BIRDSONG_KEEB)
#include <birdsong/pwrmgmt/battery.h>
#include <birdsong/pwrmgmt/pm.h>
#endif  // IS_ENABLED(CONFIG_BIRDSONG_KEEB)

LOG_MODULE_REGISTER(bq25186, CONFIG_CHARGER_LOG_LEVEL);

static struct gpio_callback bq25186_int_cb_data;

struct bq25186_device_status bq25186_stat = {
    .config_completed = false,
    .last_int_stat0   = 0,
    .last_int_stat1   = 0,
    .last_int_time    = 0,
    .pg               = false,
};
struct bq25186_device_status*     chg_stat = &bq25186_stat;
static const struct device* const chgdev = DEVICE_DT_GET(DT_NODELABEL(bq25186));
static const struct device*       chgi2c =
    DEVICE_DT_GET(DT_PARENT(DT_NODELABEL(bq25186)));

#if IS_ENABLED(CONFIG_BIRDSONG_PWRMGMT)
extern struct birdsong_pwr_stats* bird_pwr;
extern struct k_work_q *birdsong_main_work_q;

int birdsong_charger_ship(bool set) {
  int ret;
  ret = i2c_reg_update_byte(chgi2c, BQ25186_I2C_ADDR, BQ25186_SHIP_RST,
                            BQ25186_SHIP_RST_EN_RST_SHIP_MSK,
                            set << BQ25186_SHIP_RST_EN_RST_SHIP_BTNPOS);
  if (ret < 0) {
    LOG_WRN("failed to set ship mode, err %d", ret);
  };
  return ret;
};
#endif  // IS_ENABLED(CONFIG_BIRDSONG_PWRMGMT)

static void bq25186_interrupt_work_handler(struct k_work* work) {
  int ret;
  ret = i2c_reg_read_byte(chgi2c, BQ25186_I2C_ADDR, BQ25186_STAT1,
                          &bq25186_stat.last_int_stat1);
  if (ret < 0) {
    LOG_ERR("unable to read stat1, err: %d", ret);
  };
  ret = i2c_reg_read_byte(chgi2c, BQ25186_I2C_ADDR, BQ25186_STAT0,
                          &bq25186_stat.last_int_stat0);
  if (ret < 0) {
    LOG_ERR("unable to read stat0, err: %d", ret);
  };
  LOG_ERR("received %d on bq25186", chg_stat->last_int_stat1);
  if (chg_stat->last_int_stat1 & 0x01) {
    LOG_INF("wake2 time reached");
    ret = input_report_key(chgdev, INPUT_KEY_COFFEE, 1);
    if (ret < 0) {
      LOG_ERR("unable to send coffee report, err: %d", ret);
    } else {
      input_sync(chgdev);
      k_msleep(2);
      input_report_key(chgdev, INPUT_KEY_COFFEE, 0);
      input_sync(chgdev);
    };
  } else if ((chg_stat->last_int_stat1 & 0x02) >> 1) {
    LOG_INF("wake1 time reached");
    ret = input_report_key(chgdev, INPUT_KEY_SLEEP, 1);
    if (ret < 0) {
      LOG_ERR("unable to send sleep report, err: %d", ret);
    } else {
      input_sync(chgdev);
      k_msleep(2);
      input_report_key(chgdev, INPUT_KEY_SLEEP, 0);
      input_sync(chgdev);
    };
  } else {
    LOG_INF("other interrupt");
    ret = input_report_key(chgdev, INPUT_KEY_SYSRQ, 1);
    if (ret < 0) {
      LOG_ERR("unable to send sysrq report, err: %d", ret);
    } else {
      input_sync(chgdev);
      k_msleep(2);
      input_report_key(chgdev, INPUT_KEY_SYSRQ, 0);
      input_sync(chgdev);
    };
  };
  if ((chg_stat->last_int_stat0 & BQ25186_STAT0_VIN_PGOOD_STAT) == 0x00) {
    if (chg_stat->pg) {
      chg_stat->pg = false;
#if IS_ENABLED(CONFIG_BIRDSONG_CHARGER_PG)
      ret = birdsong_report_vbus(false);
      if (ret < 0) {
        LOG_ERR("unable to report VBUS status, err: %d", ret);
      };
      LOG_INF("reported vbus to birdsong at %d", chg_stat->pg);
#endif  // IS_ENABLED(CONFIG_BIRDSONG_CHARGER_PG)
    };
  } else {
    if (!chg_stat->pg) {
      chg_stat->pg = true;
#if IS_ENABLED(CONFIG_BIRDSONG_CHARGER_PG)
      ret = birdsong_report_vbus(true);
      if (ret < 0) {
        LOG_ERR("unable to report VBUS status, err: %d", ret);
      };
      LOG_INF("reported vbus to birdsong at %d", chg_stat->pg);
#endif  // IS_ENABLED(CONFIG_BIRDSONG_CHARGER_PG)
    };
  };
#if IS_ENABLED(CONFIG_BIRDSONG_BATTERY)
  birdsong_battery_checkin();
#endif  // IS_ENABLED(CONFIG_BIRDSONG_BATTERY)
};

K_WORK_DELAYABLE_DEFINE(bq25186_interrupt_work, bq25186_interrupt_work_handler);

static void bq25186_interrupt_pg_update_work_handler(struct k_work* work) {
  int ret;
  chg_stat->last_int_time = k_uptime_get();
  ret = i2c_reg_read_byte(chgi2c, BQ25186_I2C_ADDR, BQ25186_STAT0,
                          &bq25186_stat.last_int_stat0);
  if (ret < 0) {
    LOG_ERR("unable to read stat0, err: %d", ret);
  };
  if ((chg_stat->last_int_stat0 & BQ25186_STAT0_VIN_PGOOD_STAT) == 0x00) {
    chg_stat->pg = false;
  } else {
    chg_stat->pg = true;
  };
#if IS_ENABLED(CONFIG_BIRDSONG_PWRMGMT)
  bird_pwr->pg = chg_stat->pg;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_PWRMGMT)
#if IS_ENABLED(CONFIG_BIRDSONG_CHARGER_PG)
  ret = birdsong_report_vbus(chg_stat->pg);
  if (ret < 0) {
    LOG_ERR("unable to report VBUS status, err: %d", ret);
  };
  LOG_INF("reported vbus to birdsong at %d", chg_stat->pg);
#endif  // IS_ENABLED(CONFIG_BIRDSONG_CHARGER_PG)
};

K_WORK_DELAYABLE_DEFINE(bq25186_interrupt_pg_update_work,
                        bq25186_interrupt_pg_update_work_handler);

void bq25186_interrupt_handler(const struct device*  dev,
                               struct gpio_callback* cb, uint32_t pins) {
#if IS_ENABLED(CONFIG_BIRDSONG_PWRMGMT)
  k_work_schedule_for_queue(birdsong_main_work_q, &bq25186_interrupt_pg_update_work, K_MSEC(36));
  k_work_schedule_for_queue(birdsong_main_work_q, &bq25186_interrupt_work, K_MSEC(2200));
#else
  k_work_schedule(&bq25186_interrupt_pg_update_work, K_MSEC(36));
  k_work_schedule(&bq25186_interrupt_work, K_MSEC(2200));
#endif // IS_ENABLED(CONFIG_BIRDSONG_PWRMGMT)
}

/*
 * For ICHG <= 35mA = ICHGCODE + 5mA
 * For ICHG > 35mA = 40 + ((ICHGCODE-31)*10)mA.
 * Maximum programmable current = 1000mA
 *
 * Return: value between 0 and 127, negative on error.
 */
static int bq25186_ma_to_ichg(uint32_t current_ma, uint8_t* ichg) {
  if (!IN_RANGE(current_ma, BQ25186_CURRENT_MIN_MA, BQ25186_CURRENT_MAX_MA)) {
    LOG_WRN(
        "charging current out of range: %dmA, "
        "clamping to the nearest limit",
        current_ma);
  }
  current_ma =
      CLAMP(current_ma, BQ25186_CURRENT_MIN_MA, BQ25186_CURRENT_MAX_MA);

  if (current_ma <= 35) {
    *ichg = current_ma - 5;
    return 0;
  }

  *ichg = (current_ma - 40) / 10 + 31;

  return 0;
}

static uint32_t bq25186_ichg_to_ma(uint8_t ichg) {
  ichg &= BQ25186_ICHG_MSK;

  if (ichg <= 30) {
    return (ichg + 5);
  }

  return (ichg - 31) * 10 + 40;
}

static int bq25186_mv_to_vbatreg(const struct bq25186_config* cfg,
                                 uint32_t voltage_mv, uint8_t* vbat) {
  if (!IN_RANGE(voltage_mv, BQ25186_VOLTAGE_MIN_MV,
                cfg->max_voltage_microvolt)) {
    LOG_WRN(
        "charging voltage out of range: %dmV, "
        "clamping to the nearest limit",
        voltage_mv);
  }
  voltage_mv =
      CLAMP(voltage_mv, BQ25186_VOLTAGE_MIN_MV, cfg->max_voltage_microvolt);

  *vbat = (voltage_mv - BQ25186_VOLTAGE_MIN_MV) / BQ25186_FACTOR_VBAT_TO_MV;

  return 0;
}

static uint32_t bq25186_vbatreg_to_mv(uint8_t vbat) {
  vbat &= BQ25186_VBAT_MSK;

  return (vbat * BQ25186_FACTOR_VBAT_TO_MV) + BQ25186_VOLTAGE_MIN_MV;
}

static int bq25186_charge_enable(const struct device* dev, const bool enable) {
  const struct bq25186_config* cfg   = dev->config;
  uint8_t                      value = enable ? 0 : BQ25186_ICHG_CHG_DIS;
  int                          ret;

  ret = i2c_reg_update_byte_dt(&cfg->i2c, BQ25186_ICHG_CTRL,
                               BQ25186_ICHG_CHG_DIS, value);
  if (ret < 0) {
    return ret;
  }
  return 0;
}

static int bq25186_set_charge_current(const struct device* dev,
                                      uint32_t const_charge_current_ua) {
  const struct bq25186_config* cfg = dev->config;
  uint8_t                      val;
  int                          ret;

  ret = bq25186_ma_to_ichg(const_charge_current_ua / 1000, &val);
  if (ret < 0) {
    return ret;
  }

  ret = i2c_reg_update_byte_dt(&cfg->i2c, BQ25186_ICHG_CTRL, BQ25186_ICHG_MSK,
                               val);
  if (ret < 0) {
    return ret;
  }

  return 0;
}

static int bq25186_get_charge_current(const struct device* dev,
                                      uint32_t* const_charge_current_ua) {
  const struct bq25186_config* cfg = dev->config;
  uint8_t                      val;
  int                          ret;

  ret = i2c_reg_read_byte_dt(&cfg->i2c, BQ25186_ICHG_CTRL, &val);
  if (ret < 0) {
    return ret;
  }

  *const_charge_current_ua = bq25186_ichg_to_ma(val) * 1000;

  return 0;
}

static int bq25186_set_charge_voltage(const struct device* dev,
                                      uint32_t const_charge_voltage_uv) {
  const struct bq25186_config* cfg = dev->config;
  uint8_t                      val;
  int                          ret;

  ret = bq25186_mv_to_vbatreg(cfg, const_charge_voltage_uv / 1000, &val);
  if (ret < 0) {
    return ret;
  }

  ret = i2c_reg_update_byte_dt(&cfg->i2c, BQ25186_VBAT_CTRL, BQ25186_VBAT_MSK,
                               val);
  if (ret < 0) {
    return ret;
  }

  return 0;
}

static int bq25186_get_charge_voltage(const struct device* dev,
                                      uint32_t* const_charge_voltage_uv) {
  const struct bq25186_config* cfg = dev->config;
  uint8_t                      val;
  int                          ret;

  ret = i2c_reg_read_byte_dt(&cfg->i2c, BQ25186_VBAT_CTRL, &val);
  if (ret < 0) {
    return ret;
  }

  *const_charge_voltage_uv = bq25186_vbatreg_to_mv(val) * 1000;

  return 0;
}

static int bq25186_get_online(const struct device* dev,
                              enum charger_online* online) {
  const struct bq25186_config* cfg = dev->config;
  uint8_t                      val;
  int                          ret;

  ret = i2c_reg_read_byte_dt(&cfg->i2c, BQ25186_STAT0, &val);
  if (ret < 0) {
    return ret;
  }

  if ((val & BQ25186_STAT0_VIN_PGOOD_STAT) != 0x00) {
    *online = CHARGER_ONLINE_FIXED;
  } else {
    *online = CHARGER_ONLINE_OFFLINE;
  }

  return 0;
}

static int bq25186_get_status(const struct device* dev,
                              enum charger_status* status) {
  const struct bq25186_config* cfg = dev->config;
  uint8_t                      stat0;
  uint8_t                      ichg_ctrl;
  int                          ret;

  ret = i2c_reg_read_byte_dt(&cfg->i2c, BQ25186_STAT0, &stat0);
  if (ret < 0) {
    return ret;
  }

  if ((stat0 & BQ25186_STAT0_VIN_PGOOD_STAT) == 0x00) {
    *status = CHARGER_STATUS_DISCHARGING;
    return 0;
  }

  ret = i2c_reg_read_byte_dt(&cfg->i2c, BQ25186_ICHG_CTRL, &ichg_ctrl);
  if (ret < 0) {
    return ret;
  }

  if ((ichg_ctrl & BQ25186_ICHG_CHG_DIS) != 0x00) {
    *status = CHARGER_STATUS_NOT_CHARGING;
    return 0;
  }

  switch (FIELD_GET(BQ25186_STAT0_CHG_STAT_MASK, stat0)) {
    case BQ25186_STAT0_CHG_STAT_NOT_CHARGING:
      *status = CHARGER_STATUS_NOT_CHARGING;
      break;
    case BQ25186_STAT0_CHG_STAT_CONSTANT_CURRENT:
    case BQ25186_STAT0_CHG_STAT_CONSTANT_VOLTAGE:
      *status = CHARGER_STATUS_CHARGING;
      break;
    case BQ25186_STAT0_CHG_STAT_DONE:
      *status = CHARGER_STATUS_FULL;
      break;
  }

  return 0;
}

static int bq25186_get_prop(const struct device* dev, charger_prop_t prop,
                            union charger_propval* val) {
  switch (prop) {
    case CHARGER_PROP_ONLINE:
      return bq25186_get_online(dev, &val->online);
    case CHARGER_PROP_STATUS:
      return bq25186_get_status(dev, &val->status);
    case CHARGER_PROP_CONSTANT_CHARGE_CURRENT_UA:
      return bq25186_get_charge_current(dev, &val->const_charge_current_ua);
    case CHARGER_PROP_CONSTANT_CHARGE_VOLTAGE_UV:
      return bq25186_get_charge_voltage(dev, &val->const_charge_voltage_uv);
    default:
      return -ENOTSUP;
  }
}

static int bq25186_set_prop(const struct device* dev, charger_prop_t prop,
                            const union charger_propval* val) {
  switch (prop) {
    case CHARGER_PROP_CONSTANT_CHARGE_CURRENT_UA:
      return bq25186_set_charge_current(dev, val->const_charge_current_ua);
    case CHARGER_PROP_CONSTANT_CHARGE_VOLTAGE_UV:
      return bq25186_set_charge_voltage(dev, val->const_charge_voltage_uv);
    default:
      return -ENOTSUP;
  }
}

static DEVICE_API(charger, bq25186_api) = {
    .get_property  = bq25186_get_prop,
    .set_property  = bq25186_set_prop,
    .charge_enable = bq25186_charge_enable,
};

static int bq25186_init(const struct device* dev) {
  chg_stat->config_completed       = false;
  const struct bq25186_config* cfg = dev->config;
  uint8_t                      val;
  int                          ret;

  ret = i2c_reg_read_byte_dt(&cfg->i2c, BQ25186_MASK_ID, &val);
  if (ret < 0) {
    return ret;
  }

  val &= BQ25186_DEVICE_ID_MSK;
  if (val != BQ25186_DEVICE_ID) {
    LOG_ERR("Invalid device id: %02x", val);
    return -EINVAL;
  }

  /* Disable the watchdog */
  ret = i2c_reg_update_byte_dt(&cfg->i2c, BQ25186_IC_CTRL,
                               BQ25186_WATCHDOG_SEL_1_MSK,
                               BQ25186_WATCHDOG_DISABLE);
  if (ret < 0) {
    LOG_ERR("Couldn't disable i2c watchdog, %d)", ret);
    return ret;
  }

  ret = i2c_reg_update_byte_dt(&cfg->i2c, BQ25186_CHARGECTRL1,
                               BQ25186_CHARGECTRL1_IBAT_OCP_MASK,
                               cfg->battery_discharge_limit << 6);
  if (ret < 0) {
    LOG_ERR("Couldn't set battery discharge limit, %d)", ret);
    return ret;
  }
  ret = i2c_reg_update_byte_dt(&cfg->i2c, BQ25186_CHARGECTRL1,
                               BQ25186_CHARGECTRL1_BUVLO_MASK,
                               cfg->battery_undervoltage_lockout << 3);
  if (ret < 0) {
    LOG_ERR("Couldn't set battery uvlo threshold, %d)", ret);
    return ret;
  }
  ret = i2c_reg_update_byte_dt(&cfg->i2c, BQ25186_SYS_REG,
                               BQ25186_SYS_REG_PG_LEVEL_MASK, 0x01 << 4);
  if (ret < 0) {
    LOG_ERR("Couldn't set pg logic open drain, %d)", ret);
    return ret;
  }
  ret = i2c_reg_update_byte_dt(&cfg->i2c, BQ25186_SYS_REG,
                               BQ25186_SYS_REG_CTRL_MASK,
                               cfg->regulator_vsys << 5);
  if (ret < 0) {
    LOG_ERR("Couldn't set the target VSYS regulation voltage, %d)", ret);
    return ret;
  }

  ret = i2c_reg_update_byte_dt(&cfg->i2c, BQ25186_TMR_ILIM,
                               BQ25186_TMR_ILIM_MR_LPRESS_MASK,
                               cfg->button_long_press_time << 6);
  if (ret < 0) {
    LOG_ERR("Couldn't set charge current limit, %d)", ret);
    return ret;
  }

  ret = i2c_reg_update_byte_dt(&cfg->i2c, BQ25186_TMR_ILIM,
                               BQ25186_TMR_ILIM_AUTOWAKE_MASK, 0x00 << 3);
  if (ret < 0) {
    LOG_ERR("Couldn't set autowake timer, %d)", ret);
    return ret;
  }

  ret = i2c_reg_update_byte_dt(&cfg->i2c, BQ25186_TMR_ILIM,
                               BQ25186_TMR_ILIM_ILIM_MASK,
                               cfg->input_current_limit);
  if (ret < 0) {
    LOG_ERR("Couldn't set charge current limit, %d)", ret);
    return ret;
  }

  ret = bq25186_set_charge_voltage(dev, cfg->max_voltage_microvolt);
  if (ret < 0) {
    LOG_ERR("Couldn't set the target battery voltage, %d)", ret);
    return ret;
  }

  if (cfg->recharge_voltage_microvolt > 0) {
    if ((cfg->max_voltage_microvolt - cfg->recharge_voltage_microvolt) >
        100000) {
      val = BQ25186_IC_CTRL_VRCH_200;
    } else {
      val = BQ25186_IC_CTRL_VRCH_100;
    }

    ret = i2c_reg_update_byte_dt(&cfg->i2c, BQ25186_IC_CTRL,
                                 BQ25186_IC_CTRL_VRCH_MSK, val);
    if (ret < 0) {
      return ret;
    }
  }

  /* Precharge threshold voltage */
  if (cfg->precharge_threshold_voltage_microvolt <= 2800000) {
    val = BQ25186_VLOWV_SEL_2_8;
  } else {
    val = BQ25186_VLOWV_SEL_3_0;
  }

  ret = i2c_reg_update_byte_dt(&cfg->i2c, BQ25186_IC_CTRL,
                               BQ25186_VLOWV_SEL_MSK, val << 6);
  if (ret < 0) {
    return ret;
  }

  if (cfg->initial_current_microamp > 0) {
    ret = bq25186_set_charge_current(dev, cfg->initial_current_microamp);
    if (ret < 0) {
      return ret;
    }
  }

  /* interrupt configuration */
  ret = i2c_reg_update_byte_dt(&cfg->i2c, BQ25186_CHARGECTRL1,
                               BQ25186_CHARGECTRL1_CHG_STATUS_INT_MASK,
                               0x00 << 2);
  if (ret < 0) {
    LOG_ERR("Couldn't set charging status interrupt mask, %d)", ret);
    return ret;
  }

  ret = i2c_reg_update_byte_dt(&cfg->i2c, BQ25186_CHARGECTRL1,
                               BQ25186_CHARGECTRL1_ILIM_INT_MASK, 0x01 << 1);
  if (ret < 0) {
    LOG_ERR("Couldn't set ilim fault interrupt mask, %d)", ret);
    return ret;
  }

  ret = i2c_reg_update_byte_dt(&cfg->i2c, BQ25186_CHARGECTRL1,
                               BQ25186_CHARGECTRL1_VINDPM_INT_MASK, 0x01);
  if (ret < 0) {
    LOG_ERR("Couldn't set vindpm interrupt mask, %d)", ret);
    return ret;
  }

  ret = i2c_reg_update_byte_dt(&cfg->i2c, BQ25186_MASK_ID,
                               BQ25186_MASK_ID_TS_INT_MASK, 0x0 << 7);
  if (ret < 0) {
    LOG_ERR("Couldn't set ts interrupt mask, %d)", ret);
    return ret;
  }

  ret = i2c_reg_update_byte_dt(&cfg->i2c, BQ25186_MASK_ID,
                               BQ25186_MASK_ID_BAT_INT_MASK, 0x01 << 5);
  if (ret < 0) {
    LOG_ERR("Couldn't set bat interrupt mask, %d)", ret);
    return ret;
  }

  if (!gpio_is_ready_dt(&cfg->interrupt_gpio)) {
    LOG_ERR("err: interrupt gpio is not ready\n");
    return -ENODEV;
  }

  ret = gpio_pin_configure_dt(&cfg->interrupt_gpio, GPIO_INPUT);
  if (ret < 0) {
    LOG_ERR("err: bq25186 failed to configure interrupt gpio pin as input");
    return ret;
  }

  ret = gpio_pin_interrupt_configure_dt(&cfg->interrupt_gpio,
                                        GPIO_INT_EDGE_TO_ACTIVE);
  if (ret < 0) {
    LOG_ERR("err: bq25186 failed to set interrupt on gpio pin");
    return ret;
  }

  gpio_init_callback(&bq25186_int_cb_data, bq25186_interrupt_handler,
                     BIT(cfg->interrupt_gpio.pin));
  gpio_add_callback_dt(&cfg->interrupt_gpio, &bq25186_int_cb_data);
  ret = i2c_reg_read_byte(chgi2c, BQ25186_I2C_ADDR, BQ25186_STAT1,
                          &chg_stat->last_int_stat1);
  if (ret < 0) {
    LOG_ERR("failed to read to clear stat1");
    return ret;
  }
  ret = i2c_reg_read_byte(chgi2c, BQ25186_I2C_ADDR, BQ25186_STAT0,
                          &bq25186_stat.last_int_stat0);
  if (ret < 0) {
    LOG_ERR("unable to read stat0, err: %d", ret);
  };
  if (chg_stat->last_int_stat0 & 0x01) {
    chg_stat->pg = true;
  } else
    chg_stat->pg = false;
#if IS_ENABLED(CONFIG_BIRDSONG_PWRMGMT)
  bird_pwr->pg = chg_stat->pg;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_PWRMGMT)
  chg_stat->config_completed = true;
  LOG_INF("bq25186 successfully configured");
  return 0;
}

#define CHARGER_BQ25186_INIT(inst)                                            \
  static const struct bq25186_config bq25186_config_##inst = {                \
      .i2c            = I2C_DT_SPEC_INST_GET(inst),                           \
      .interrupt_gpio = GPIO_DT_SPEC_INST_GET(inst, stat_interrupt_gpios),    \
      .initial_current_microamp =                                             \
          DT_INST_PROP(inst, constant_charge_current_max_microamp),           \
      .max_voltage_microvolt =                                                \
          DT_INST_PROP(inst, constant_charge_voltage_max_microvolt),          \
      .recharge_voltage_microvolt =                                           \
          DT_INST_PROP_OR(inst, re_charge_voltage_microvolt, 0),              \
      .precharge_threshold_voltage_microvolt =                                \
          DT_INST_PROP(inst, precharge_voltage_threshold_microvolt),          \
      .regulator_vsys = DT_INST_PROP_OR(inst, regulator_vsys, 0x2),           \
      .battery_undervoltage_lockout =                                         \
          DT_INST_PROP_OR(inst, battery_undervoltage_lockout, 0x2),           \
      .input_current_limit     = DT_INST_PROP(inst, input_current_limit),     \
      .battery_discharge_limit = DT_INST_PROP(inst, battery_discharge_limit), \
      .button_long_press_time  = DT_INST_PROP(inst, button_long_press_time)}; \
                                                                              \
  DEVICE_DT_INST_DEFINE(inst, bq25186_init, NULL, NULL,                       \
                        &bq25186_config_##inst, POST_KERNEL,                  \
                        CONFIG_BQ25186_BIRDSONG_INIT_PRIO, &bq25186_api);

DT_INST_FOREACH_STATUS_OKAY(CHARGER_BQ25186_INIT)

//       .power_good_gpio = GPIO_DT_SPEC_INST_GET_OR(inst, power_good_gpios,
//       NULL),
