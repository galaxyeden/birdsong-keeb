# Copyright (c) 2026 eden ariel and ember ana
# SPDX-License-Identifier: EUPL-1.2

zephyr_library_amend()
zephyr_library_sources_ifdef(CONFIG_LED_LP5814_BIRDSONG lp5814_birdsong.c)
