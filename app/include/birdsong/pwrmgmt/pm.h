/*
 * Copyright (c) 2026 eden ariel and ember ana
 * birdsong power management headers
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#pragma once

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
    int64_t                     last_battery_update;
    enum birdsong_pwr_indicator indicator;
    enum birdsong_pwr_state     state;
    struct sensor_value         bat_voltage;
    uint32_t                    mv;
    uint8_t                     bat_percent;
    bool                        pg;
    bool                        eepy;
    bool                        sys_idle;
};

int mv_to_lion_percent(int mv);
int birdsong_awake(void);
int birdsong_pwroff(void);
int birdsong_reboop(void);
int birdsong_booploader(void);
int birdsong_get_battery_mv(void);
int birdsong_get_battery_percent(void);
int birdsong_report_vbus(bool vbus);
int birdsong_pwrmgmt_start_battery_updates(void);
int birdsong_send_bas_update(void);
