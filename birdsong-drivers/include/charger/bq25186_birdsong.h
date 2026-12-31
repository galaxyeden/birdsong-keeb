/*
 * Copyright (c) 2027 eden ariel and ember ana (BQ25186)
 * Based on BQ25180 driver Copyright 2024 Google LLC
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * BQ25186 Datasheet: https://www.ti.com/lit/gpn/bq25186
 */

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/charger.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/init.h>
#include <zephyr/input/input.h>
#include <zephyr/input/input_hid.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>


#define BQ25186_I2C_ADDR                        0x6a

#define BQ25186_STAT0                           0x00
#define BQ25186_STAT1                           0x01
#define BQ25186_FLAG0                           0x02
#define BQ25186_VBAT_CTRL                       0x03
#define BQ25186_ICHG_CTRL                       0x04
#define BQ25186_CHARGECTRL0                     0x05
#define BQ25186_CHARGECTRL1                     0x06
#define BQ25186_IC_CTRL                         0x07
#define BQ25186_TMR_ILIM                        0x08
#define BQ25186_SHIP_RST                        0x09
#define BQ25186_SYS_REG                         0x0a
#define BQ25186_TS_CONTROL                      0x0b
#define BQ25186_MASK_ID                         0x0c

#define BQ25186_STAT0_CHG_STAT_MASK             GENMASK(6, 5)
#define BQ25186_STAT0_CHG_STAT_NOT_CHARGING     0x00
#define BQ25186_STAT0_CHG_STAT_CONSTANT_CURRENT 0x01
#define BQ25186_STAT0_CHG_STAT_CONSTANT_VOLTAGE 0x02
#define BQ25186_STAT0_CHG_STAT_DONE             0x03
#define BQ25186_STAT0_VIN_PGOOD_STAT            BIT(0)
#define BQ25186_VBAT_MSK                        GENMASK(6, 0)
#define BQ25186_ICHG_CHG_DIS                    BIT(7)
#define BQ25186_ICHG_MSK                        GENMASK(6, 0)
#define BQ25186_IC_CTRL_VRCH_100                0x00
#define BQ25186_IC_CTRL_VRCH_200                BIT(5)
#define BQ25186_IC_CTRL_VRCH_MSK                BIT(5)
#define BQ25186_CHARGECTRL1_IBAT_OCP_MASK       GENMASK(7, 6)
#define BQ25186_CHARGECTRL1_BUVLO_MASK          GENMASK(5, 3)
#define BQ25186_CHARGECTRL1_CHG_STATUS_INT_MASK BIT(2)
#define BQ25186_CHARGECTRL1_ILIM_INT_MASK       BIT(1)
#define BQ25186_CHARGECTRL1_VINDPM_INT_MASK     BIT(0)
#define BQ25186_VLOWV_SEL_2_8                   BIT(6)
#define BQ25186_VLOWV_SEL_3_0                   0x00
#define BQ25186_VLOWV_SEL_MSK                   BIT(6)
#define BQ25186_WATCHDOG_SEL_1_MSK              GENMASK(1, 0)
#define BQ25186_WATCHDOG_DISABLE                0x03
#define BQ25186_DEVICE_ID_MSK                   GENMASK(3, 0)
#define BQ25186_DEVICE_ID                       0x01
#define BQ25186_TMR_ILIM_MR_LPRESS_MASK         GENMASK(7, 6)
#define BQ25186_TMR_ILIM_MR_RESET_VIN_MASK      BIT(5)
#define BQ25186_TMR_ILIM_AUTOWAKE_MASK          GENMASK(4, 3)
#define BQ25186_TMR_ILIM_ILIM_MASK              GENMASK(2, 0)
#define BQ25186_SHIP_RST_EN_RST_SHIP_MSK        GENMASK(6, 5)
#define BQ25186_SHIP_RST_EN_RST_SHIP_ADAPTER    0x20
#define BQ25186_SHIP_RST_EN_RST_SHIP_BUTTON     BIT(6)
#define BQ25186_SHIP_RST_EN_RST_SHIP_BTNPOS     6
#define BQ25186_SYS_REG_CTRL_MASK               GENMASK(7, 5)
#define BQ25186_SYS_REG_PG_LEVEL_MASK           BIT(4)
#define BQ25186_MASK_ID_TS_INT_MASK             BIT(7)
#define BQ25186_MASK_ID_TREG_INT_MASK           BIT(6)
#define BQ25186_MASK_ID_BAT_INT_MASK            BIT(5)
#define BQ25186_MASK_ID_PG_INT_MASK             BIT(4)

/* Charging current limits */
#define BQ25186_CURRENT_MIN_MA                  5
#define BQ25186_CURRENT_MAX_MA                  1000
#define BQ25186_VOLTAGE_MIN_MV                  3500
#define BQ25186_VOLTAGE_MAX_MV                  4650
#define BQ25186_FACTOR_VBAT_TO_MV               10

struct bq25186_config {
  struct i2c_dt_spec  i2c;
  struct gpio_dt_spec power_good_gpio;
  struct gpio_dt_spec interrupt_gpio;
  uint32_t            initial_current_microamp;
  uint32_t            max_voltage_microvolt;
  uint32_t            recharge_voltage_microvolt;
  uint32_t            precharge_threshold_voltage_microvolt;
  uint8_t             regulator_vsys;
  bool                powergood_active_low;
  uint8_t             input_current_limit;
  uint8_t             button_long_press_time;
  uint8_t             battery_discharge_limit;
  uint8_t             battery_undervoltage_lockout;
  bool                mask_charging_status_interrupt;
  bool                mask_ilim_fault_interrupt;
  bool                mask_vindpm_interrupt;
};

struct bq25186_device_status {
  bool     config_completed;
  uint8_t  last_int_stat0;
  uint8_t  last_int_stat1;
  uint64_t last_int_time;
  bool     pg;
};

void bq25186_interrupt_handler(const struct device*  dev,
                               struct gpio_callback* cb, uint32_t pins);
