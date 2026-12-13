/*
 * Copyright (c) 2024 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#define ZMK_BEHAVIOR_OMIT(_name)                                                                   \
    !(defined(BIRDSONG_BEHAVIORS_KEEP_##_name) ||                                                       \
      (defined(BIRDSONG_BEHAVIORS_KEEP_ALL) && !defined(BIRDSONG_BEHAVIORS_OMIT_##_name)))