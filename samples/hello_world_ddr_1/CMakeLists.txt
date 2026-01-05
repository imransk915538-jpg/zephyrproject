# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(hello_world_ddr)

# Move the large array in main.c to DDR
zephyr_code_relocate(FILES src/main.c LOCATION BTCM)
#zephyr_code_relocate(FILES src/main.c LOCATION DRAM_DATA)
# Relocate foo() to DDR_TEXT


target_sources(app PRIVATE src/main.c)

