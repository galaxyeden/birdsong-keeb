# Copyright (c) 2026 eden ariel and ember ana
# SPDX-License-Identifier: EUPL-1.2

zephyr_library_amend()
zephyr_library_sources_ifdef(CONFIG_CHARGER_BQ25186_BIRDSONG bq25186_birdsong.c)
