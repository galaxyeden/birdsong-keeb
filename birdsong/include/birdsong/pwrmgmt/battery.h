/*
 * Copyright (c) 2027 eden ariel and ember ana
 * birdsong battery monitoring headers
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

// clang-format Language: C

#pragma once

uint8_t mv_to_lion_percent(int mv);
void birdsong_battery_checkin(void);
int birdsong_send_bas_update(void);
int birdsong_pwrmgmt_start_battery_updates(void);