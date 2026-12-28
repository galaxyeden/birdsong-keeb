# birdsong keyboard firmware application
# 
# Based on ZMK, which was released under the MIT license
# and can be found at https://github.com/zmkfirmware/zmk
# ZMK is Copyright (c) The ZMK Contributors
#
# Copyright (c) 2026 the birdsong team
# SPDX-License-Identifier: EUPL-1.2

cmake_minimum_required(VERSION 3.28.0)

set(CONFIG_APPLICATION_DEFINED_SYSCALL true)

set(ZEPHYR_BOARD_ALIASES "boards/aliases.cmake")
set(SNIPPET_ROOT "${CMAKE_CURRENT_SOURCE_DIR}")

# append to BOARD_ROOT boards/post_boards_shields.cmake is included below
# and keymap can be found
list(APPEND BOARD_ROOT ${CMAKE_CURRENT_SOURCE_DIR})

list(APPEND EXTRA_ZEPHYR_MODULES "${CMAKE_CURRENT_SOURCE_DIR}/../birdsong-drivers")

# Find Zephyr in phases so custom keymap devicetree files can be added
find_package(Zephyr REQUIRED COMPONENTS zephyr_default:shields HINTS ../zephyr)

# load keymap from shield
foreach(root ${BOARD_ROOT})
  if (EXISTS ${root}/boards/post_boards_shields.cmake)
    include(${root}/boards/post_boards_shields.cmake)
  endif()
endforeach()

# resuming contents of zephyr/cmake/modules/zephyr_default.cmake
list(FIND zephyr_cmake_modules shields birdsong_shields_module_index)
math(EXPR birdsong_shields_module_index "${birdsong_shields_module_index} + 1")
list(SUBLIST zephyr_cmake_modules ${birdsong_shields_module_index} -1 birdsong_remainingzephyr_modules)

foreach(module IN LISTS birdsong_remainingzephyr_modules)
  string(CONFIGURE "${module}" module)
  string(CONFIGURE "${module}" module)
  include(${module})

  if(NOT "${module}" MATCHES ";")
    if(COMMAND ${module}_init)
      cmake_language(CALL ${module}_init)
    endif()
  endif()
endforeach()

include(kernel)

project(birdsong)

# This check prevents Nordic nRF headers from conflicting with keymap names
if(CONFIG_SOC_FAMILY_NORDIC_NRF)
  set(birdsong_nrf_binding_includes ${DTS_INCLUDE_FILES})
  list(FILTER birdsong_nrf_binding_includes INCLUDE REGEX "/dt-bindings/.*\.h$")
  list(FILTER birdsong_nrf_binding_includes INCLUDE REGEX "^${ZEPHYR_BASE}/")
  set(birdsong_include_flag $<TARGET_PROPERTY:compiler,include_file>$<SEMICOLON>)
  set(birdsong_nrf_binding_opts "")
  if(birdsong_nrf_binding_includes)
    set(birdsong_nrf_binding_opts
        "${birdsong_include_flag}$<JOIN:${birdsong_nrf_binding_includes},;${birdsong_include_flag}>")
  endif() # (birdsong_nrf_binding_includes)
  set_source_files_properties(
    ${ZEPHYR_BASE}/soc/nordic/validate_binding_headers.c
    DIRECTORY ${ZEPHYR_BASE}/soc/nordic
    PROPERTIES COMPILE_OPTIONS "${birdsong_nrf_binding_opts}"
  )
endif() # (CONFIG_SOC_FAMILY_NORDIC_NRF)

zephyr_linker_sources(SECTIONS include/linker/birdsong-behaviors.ld)
zephyr_linker_sources(RODATA include/linker/birdsong-events.ld)

if(CONFIG_BIRDSONG_BEHAVIOR_LOCAL_IDS)
  zephyr_linker_sources(DATA_SECTIONS include/linker/birdsong-behavior-local-id-map.ld)
endif()

zephyr_syscall_header(${APPLICATION_SOURCE_DIR}/include/drivers/behavior.h)
zephyr_syscall_header(${APPLICATION_SOURCE_DIR}/include/drivers/input_processor.h)

# Exported to all Zephyr libraries so out-of-tree module drivers can include birdsong headers
zephyr_include_directories(include)

add_subdirectory("src")

zephyr_cc_option(-Wfatal-errors)
