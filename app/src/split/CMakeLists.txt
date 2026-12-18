# Copyright (c) 2022 The ZMK Contributors
# SPDX-License-Identifier: MIT

if (CONFIG_BIRDSONG_SPLIT_BLE)
    add_subdirectory(bluetooth)
endif()

if (CONFIG_BIRDSONG_SPLIT_WIRED)
    add_subdirectory(wired)
endif()

if (CONFIG_BIRDSONG_SPLIT_ROLE_CENTRAL)
    target_sources(app PRIVATE central.c)
    zephyr_linker_sources(SECTIONS ../../include/linker/birdsong-split-transport-central.ld)
else()
    target_sources(app PRIVATE peripheral.c)
    zephyr_linker_sources(SECTIONS ../../include/linker/birdsong-split-transport-peripheral.ld)
endif()