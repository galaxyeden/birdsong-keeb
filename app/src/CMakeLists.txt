# Copyright (c) 2026 the birdsong project
# SPDX-License-Identifier: EUPL-1.2

add_subdirectory("behaviors")
add_subdirectory("events")
add_subdirectory("input")
add_subdirectory("sys")

add_subdirectory_ifdef(CONFIG_BIRDSONG_BLE "ble")
add_subdirectory_ifdef(CONFIG_BIRDSONG_DISPLAY "display")
add_subdirectory_ifdef(CONFIG_BIRDSONG_HID_INDICATORS "indicators")
add_subdirectory_ifdef(CONFIG_BIRDSONG_MOUSEY "mousey")
add_subdirectory_ifdef(CONFIG_BIRDSONG_PWRMGMT "pwrmgmt")
add_subdirectory_ifdef(CONFIG_BIRDSONG_SETTINGS "settings")
add_subdirectory_ifdef(CONFIG_BIRDSONG_SHELL "shell")
add_subdirectory_ifdef(CONFIG_BIRDSONG_SPLIT "split")
add_subdirectory_ifdef(CONFIG_BIRDSONG_USB "usb")

target_sources(app PRIVATE "main.c")