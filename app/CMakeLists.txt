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
set(ZEPHYR_EXTRA_MODULES "${ZMK_EXTRA_MODULES};${CMAKE_CURRENT_SOURCE_DIR}/keymap-module")
set(SNIPPET_ROOT "${CMAKE_CURRENT_SOURCE_DIR}")

# Find Zephyr in phases so custom keymap devicetree files can be added
find_package(Zephyr REQUIRED COMPONENTS zephyr_default:shields HINTS ../zephyr)

# ZMK customizations
foreach(root ${BOARD_ROOT})
  if (EXISTS ${root}/boards/post_boards_shields.cmake)
    include(${root}/boards/post_boards_shields.cmake)
  endif()
endforeach()

# Resuming contents of zephyr/cmake/modules/zephyr_default.cmake
list(FIND zephyr_cmake_modules shields zmk_shields_module_index)
math(EXPR zmk_shields_module_index "${zmk_shields_module_index} + 1")
list(SUBLIST zephyr_cmake_modules ${zmk_shields_module_index} -1 zmk_remaining_zephyr_modules)
foreach(module IN LISTS zmk_remaining_zephyr_modules)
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

project(zmk)

# This check prevents Nordic nRF headers from conflicting with keymap names
if(CONFIG_SOC_FAMILY_NORDIC_NRF)
  set(zmk_nrf_binding_includes ${DTS_INCLUDE_FILES})
  list(FILTER zmk_nrf_binding_includes INCLUDE REGEX "/dt-bindings/.*\.h$")
  list(FILTER zmk_nrf_binding_includes INCLUDE REGEX "^${ZEPHYR_BASE}/")
  set(zmk_include_flag $<TARGET_PROPERTY:compiler,include_file>$<SEMICOLON>)
  set(zmk_nrf_binding_opts "")
  if(zmk_nrf_binding_includes)
    set(zmk_nrf_binding_opts
        "${zmk_include_flag}$<JOIN:${zmk_nrf_binding_includes},;${zmk_include_flag}>")
  endif() # (zmk_nrf_binding_includes)
  set_source_files_properties(
    ${ZEPHYR_BASE}/soc/nordic/validate_binding_headers.c
    DIRECTORY ${ZEPHYR_BASE}/soc/nordic
    PROPERTIES COMPILE_OPTIONS "${zmk_nrf_binding_opts}"
  )
endif() # (CONFIG_SOC_FAMILY_NORDIC_NRF)

zephyr_linker_sources(SECTIONS include/linker/zmk-behaviors.ld)
zephyr_linker_sources(RODATA include/linker/zmk-events.ld)

if(CONFIG_BIRDSONG_BEHAVIOR_LOCAL_IDS)
  zephyr_linker_sources(DATA_SECTIONS include/linker/zmk-behavior-local-id-map.ld)
endif()

zephyr_syscall_header(${APPLICATION_SOURCE_DIR}/include/drivers/behavior.h)
zephyr_syscall_header(${APPLICATION_SOURCE_DIR}/include/drivers/input_processor.h)

# Add your source file to the "app" target. This must come after
# find_package(Zephyr) which defines the target.
target_include_directories(app PRIVATE include)
add_subdirectory("src")

zephyr_cc_option(-Wfatal-errors)
