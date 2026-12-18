# Copyright (c) 2025 The ZMK Contributors
# SPDX-License-Identifier: MIT

target_sources_ifdef(CONFIG_BIRDSONG_INDICATOR_LEDS app PRIVATE indicator_leds.c)
