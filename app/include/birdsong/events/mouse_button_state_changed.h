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

// clang-format Language: C

#pragma once

#include <birdsong/events/event_manager.h>
#include <birdsong/input/mousey.h>
#include <birdsong/sys/hid.h>

struct birdsong_mouse_button_state_changed {
  birdsong_mouse_button_t buttons;
  bool                    state;
  int64_t                 timestamp;
};

BIRDSONG_EVENT_DECLARE(birdsong_mouse_button_state_changed);

static inline int raise_birdsong_mouse_button_state_changed_from_encoded(
    uint32_t encoded, bool pressed, int64_t timestamp) {
  return raise_birdsong_mouse_button_state_changed(
      (struct birdsong_mouse_button_state_changed){
          .buttons   = BIRDSONG_HID_USAGE_ID(encoded),
          .state     = pressed,
          .timestamp = timestamp});
}
