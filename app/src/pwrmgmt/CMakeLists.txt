# Copyright (c) 2026 the birdsong project
# SPDX-License-Identifier: EUPL-1.2

target_sources(app PRIVATE activity.c)
target_sources(app PRIVATE states.c)

target_sources_ifdef(CONFIG_BIRDSONG_PWRMGMT app PRIVATE pm.c)
target_sources_ifdef(CONFIG_BIRDSONG_BATTERY app PRIVATE battery.c)
# target_sources_ifdef(CONFIG_SOC_NRF5340_CPUAPP app PRIVATE states_nrf5340.c)
# target_sources_ifdef(CONFIG_SOC_SERIES_STM32WBAX app PRIVATE states_stm32wba.c)