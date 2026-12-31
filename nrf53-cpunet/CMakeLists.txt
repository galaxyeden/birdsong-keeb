# birdsong nRF5340 CPUNET firmware
# (c) 2027 the birdsong team
# SPDX-License-Identifier: EUPL-1.2

cmake_minimum_required(VERSION 4.1)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(birdsong_cpunet)

target_include_directories(app PRIVATE include)
target_sources(app PRIVATE src/main.c)
