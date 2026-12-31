/*
 * Copyright (c) 2027 eden ariel and ember ana
 * birdsong power management headers
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

// clang-format Language: C

#pragma once

#include <zephyr/drivers/sensor.h>
#include "activity.h"
#include "states.h"

enum birdsong_pwr_indicator {
  BATTERY_EMPTY,
  BATTERY_1_4,
  BATTERY_2_4,
  BATTERY_3_4,
  BATTERY_4_4,
  CONNECTED_CHARGING,
  CONNECTED_CHARGED,
  BATTERY_ERROR,
  PWR_INDICATOR_COUNT,
};

struct birdsong_pwr_stats {
  int64_t                      last_act_time;
  int64_t                      last_battery_update;
  enum birdsong_pwr_indicator  indicator;
  enum birdsong_pwr_state      pwr_state;
  enum birdsong_activity_state act_state;
  struct sensor_value          bat_voltage;
  uint32_t                     mv;
  uint8_t                      bat_percent;
  bool                         pg;
  bool                         eepy;
  enum birdsong_ble_mode       ble_mode;
};

int birdsong_awake(void);
int birdsong_pwroff(void);
int birdsong_reboop(void);
int birdsong_booploader(void);
int birdsong_get_battery_mv(void);
int birdsong_get_battery_percent(void);
int birdsong_report_vbus(bool vbus);
int birdsong_charger_ship(bool set);