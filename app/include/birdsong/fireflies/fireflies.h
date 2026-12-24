/*
 * Copyright (c) 2026 the birdsong team
 * birdsong fireflies led subsystem
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

// clang-format Language: C

#pragma once

#include <stdint.h>

// this section defines status flags
#define FIREFLIES_ENABLED_BIT         BIT(0)
#define FIREFLIES_FX_ENABLED_BIT      BIT(1)
#define FIREFLIES_ALARM_ACT_BIT       BIT(2)
#define FIREFLIES_BLE_PAIRING_PROFILE GENMASK(3, 5)

enum firefly_alarm {
  FIREFLIES_BLE_PAIRING,
  FIREFLIES_CAPS_LOCKED,
  FIREFLIES_BATTERY_FULL,
  FIREFLIES_BATTERY_ERR,
  FIREFLIES_BATTERY_CRIT,
  FIREFLIES_ALERT_COUNT,
};

enum firefly_effect {
  FIREFLIES_STATIC,
  FIREFLIES_RAINBOW,
  FIREFLIES_DOSIDO,
  FIREFLIES_SPACESHIP,
  FIREFLIES_SYNC,
  FIREFLIES_GAN_EDEN,
  FIREFLIES_RIVER,
  FIREFLIES_TWINKLE,
  FIREFLIES_MASHUP,
  FIREFLIES_STARS,
  FIREFLIES_DREAMER,
  FIREFLIES_EFFECT_COUNT,
};

enum fireflies_alert_level {
  FIREFLIES_ALERT_LVL_CRIT,
  FIREFLIES_ALERT_LVL_NORMIE,
  FIREFLIES_ALERT_LVL_DBG,
  FIREFLIES_ALERT_LVL_COUNT,
};

struct fireflies_settings {
  int                        width;
  int                        height;
  int64_t                    last_frame_painted;
  enum firefly_effect        running_fx;
  int                        fx_speed;
  int                        sys_bri;
  int                        sys_hue;
  int                        sys_chroma;
  enum fireflies_alert_level alert_lvl;
};