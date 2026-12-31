# Copyright (c) 2026 the birdsong team
# SPDX-License-Identifier: EUPL-1.2

zephyr_library_amend()
zephyr_library_sources_ifdef(CONFIG_SENSOR_NRF_BATTERY_VDDH battery_nrf_vddh.c)