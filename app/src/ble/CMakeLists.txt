# Copyright (c) 2026 the birdsong project
# SPDX-License-Identifier: EUPL-1.2

# only include BLE logic for primary, split/accessory BLE handled in split code
if(CONFIG_BIRDSONG_PRIMARY)
    target_sources(app PRIVATE ble.c)
    target_sources(app PRIVATE ble_hid.c)
endif() # CONFIG_BIRDSONG_PRIMARY

target_sources_ifdef(CONFIG_BIRDSONG_BLE_NRF53_NET_WATCHDOG app PRIVATE ble_nrf53_watchdog.c)
target_sources_ifdef(CONFIG_BT_STM32WBA app PRIVATE stm32wba_cmds.c)