/*
 * birdsong keyboard power controls
 * Copyright (c) 2026 the birdsong team
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#pragma once

#define RST_CMD     0
#define HWRST_CMD   1
#define BOOP_CMD    2
#define PWROFF_CMD  3
#define SHIP_CMD    4

struct behavior_pwr_ctrl_config {
  int type;
};