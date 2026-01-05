# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)
set(EXTRA_CONF_FILE local.conf)
#find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
#project(app LANGUAGES C)

#target_sources(app PRIVATE src/main.c)
#cmake_minimum_required(VERSION 3.20.0)
  
   find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
   project(mqtt_publisher)
  
   FILE(GLOB app_sources src/*.c)
  target_sources(app PRIVATE ${app_sources})
  include(${ZEPHYR_BASE}/samples/net/common/common.cmake)
