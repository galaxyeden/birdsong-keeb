/*
 * Copyright (c) 2026 eden ariel and ember ana
 * birdsong fireflies api commands
 *
 * SPDX-License-Identifier: EUPL-1.2
 */
// clang-format Language: C

#include "fireflies.h"

int enable_fireflies(void);
int disable_fireflies(void);

int fireflies_bri_inc(void);
int fireflies_bri_dec(void);
int fireflies_bri_set(int);

int fireflies_hue_inc(void);
int fireflies_hue_dec(void);
int fireflies_hue_set(int);

int fireflies_speed_inc(void);
int fireflies_speed_dec(void);
int fireflies_speed_set(int);

int fireflies_fx_next(void);
int fireflies_fx_prev(void);
int fireflies_fx_set(enum firefly_effect);
