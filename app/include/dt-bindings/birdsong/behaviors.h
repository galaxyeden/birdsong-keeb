/*
 * birdsong project keyboard firmware
 * Copyright (c) 2026 eden ariel and the birdsong team
 *
 * Based on ZMK, which was released under the MIT license
 * and can be found at https://github.com/zmkfirmware/zmk
 * and is Copyright (c) The ZMK Contributors
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#define BIRDSONG_BEHAVIOR_OMIT(_name)                                                                   \
    !(defined(BIRDSONG_BEHAVIORS_KEEP_##_name) ||                                                       \
      (defined(BIRDSONG_BEHAVIORS_KEEP_ALL) && !defined(BIRDSONG_BEHAVIORS_OMIT_##_name)))