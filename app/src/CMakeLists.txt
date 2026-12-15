# Copyright (c) 2026 the birdsong project
# SPDX-License-Identifier: EUPL-1.2

add_subdirectory("behaviors")
add_subdirectory("birds_input")
add_subdirectory("ble")
add_subdirectory("display")
add_subdirectory("events")
add_subdirectory("indicators")
add_subdirectory("input")
add_subdirectory("pointing")
add_subdirectory("pwrmgmt")
add_subdirectory("settings")
add_subdirectory("shell")
add_subdirectory("split")
add_subdirectory("sys")
add_subdirectory("usb")

target_sources(app PRIVATE "main.c")