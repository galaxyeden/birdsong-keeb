/*
 * Copyright (c) 2026 eden ariel and ember ana
 * birdsong fireflies fx engine
 *
 * SPDX-License-Identifier: EUPL-1.2
 */
// clang-format Language: C

#pragma once

enum firefly_effect {
  FIREFLIES_STATIC,
  FIREFLIES_RAINBOW,
  FIREFLIES_DOSIDO,
  FIREFLIES_SPACESHIP,
  FIREFLIES_KEY_SYNC,
  FIREFLIES_GAN_EDEN,
  FIREFLIES_RIVER,
  FIREFLIES_TWINKLE,
  FIREFLIES_MASHUP,
  FIREFLIES_STARS,
  FIREFLIES_DREAMER,
  FIREFLIES_EFFECT_COUNT,
};

int fireflies_fx_generate_single_frame(void);
int fireflies_fx_engine_state(bool en);