# Copyright (c) 2026 the birdsong project
# SPDX-License-Identifier: EUPL-1.2

if(CONFIG_BIRDSONG_PRIMARY)
    target_sources(app PRIVATE behavior_caps_word.c)
    target_sources(app PRIVATE behavior_key_press.c)
    target_sources(app PRIVATE behavior_key_repeat.c)
    target_sources(app PRIVATE behavior_mod_morph.c)
    target_sources(app PRIVATE behavior_momentary_layer.c)
    target_sources(app PRIVATE behavior_none.c)
    target_sources(app PRIVATE behavior_outputs.c)
    target_sources(app PRIVATE behavior_toggle_layer.c)
    target_sources(app PRIVATE behavior_to_layer.c)
    target_sources(app PRIVATE behavior_transparent.c)
    target_sources_ifdef(CONFIG_BIRDSONG_BLE app PRIVATE behavior_bt.c)
    target_sources_ifdef(CONFIG_BIRDSONG_BEHAVIOR_HOLD_TAP app PRIVATE behavior_hold_tap.c)
    target_sources_ifdef(CONFIG_BIRDSONG_BEHAVIOR_INPUT_TWO_AXIS app PRIVATE behavior_input_two_axis.c)
    target_sources_ifdef(CONFIG_BIRDSONG_BEHAVIOR_KEY_TOGGLE app PRIVATE behavior_key_toggle.c)
    target_sources_ifdef(CONFIG_BIRDSONG_BEHAVIOR_MACRO app PRIVATE behavior_macro.c)
    target_sources_ifdef(CONFIG_BIRDSONG_BEHAVIOR_MOUSE_KEY_PRESS app PRIVATE behavior_mouse_key_press.c)
    target_sources_ifdef(CONFIG_BIRDSONG_BEHAVIOR_SENSOR_ROTATE app PRIVATE behavior_sensor_rotate.c)
    target_sources_ifdef(CONFIG_BIRDSONG_BEHAVIOR_SENSOR_ROTATE_VAR app PRIVATE behavior_sensor_rotate_var.c)
    target_sources_ifdef(CONFIG_BIRDSONG_BEHAVIOR_SENSOR_ROTATE_COMMON app PRIVATE behavior_sensor_rotate_common.c)
    target_sources_ifdef(CONFIG_BIRDSONG_BEHAVIOR_STICKY_KEY app PRIVATE behavior_sticky_key.c)
    target_sources_ifdef(CONFIG_BIRDSONG_BEHAVIOR_TAP_DANCE app PRIVATE behavior_tap_dance.c)
endif() # CONFIG_BIRDSONG_PRIMARY

target_sources_ifdef(CONFIG_BIRDSONG_PWRMGMT app PRIVATE behavior_pwr_ctrl.c)
target_sources_ifdef(CONFIG_BIRDSONG_RGB_UNDERGLOW app PRIVATE behavior_rgb_underglow.c)
