# birdsong keyboard firmware application
# 
# Based on ZMK, which was released under the MIT license
# and can be found at https://github.com/zmkfirmware/zmk
# ZMK is Copyright (c) The ZMK Contributors
#
# Copyright (c) 2026 the birdsong team
# SPDX-License-Identifier: EUPL-1.2

target_sources_ifdef(CONFIG_BIRDSONG_INDICATOR_LEDS app PRIVATE indicator_leds.c)
