# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(hello_world_ddr)

# Move the large array in main.c to DDR
#zephyr_code_relocate(FILES src/main.c LOCATION DRAM_BSS)
#zephyr_code_relocate(FILES src/main.c LOCATION DRAM_DATA)
#zephyr_code_relocate(FILES src/main.c LOCATION BTCM_TEXT)
#zephyr_code_relocate(FILES src/main.c LOCATION RAM_TEXT)
zephyr_code_relocate(FILES src/main.c FILTER ".*\\.fucn1" LOCATION SRAMKB_TEXT)
zephyr_code_relocate(FILES src/main.c FILTER ".*\\.fucn2" LOCATION SRAMKB_TEXT)
zephyr_code_relocate(FILES src/main.c FILTER ".*\\.fucn3" LOCATION SRAMKB_TEXT)

target_sources(app PRIVATE src/main.c)

