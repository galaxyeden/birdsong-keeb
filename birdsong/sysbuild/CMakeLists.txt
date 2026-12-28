# birdsong keyboard sysbuild configuration
# 
# Copyright (c) 2026 the birdsong team
# SPDX-License-Identifier: EUPL-1.2

set(BIRDSONG_SYSBUILD true)
set(mcuboot_SHIELD "")

list(APPEND BOARD_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../)

find_package(Sysbuild REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(sysbuild LANGUAGES)