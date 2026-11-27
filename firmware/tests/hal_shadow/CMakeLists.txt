cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(hal_shadow_host_tests)

target_include_directories(app PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../../src/hal)
target_sources(app PRIVATE
    src/test_hal_shadow.c
    ${CMAKE_CURRENT_LIST_DIR}/../../src/hal/hal_shadow.c)
