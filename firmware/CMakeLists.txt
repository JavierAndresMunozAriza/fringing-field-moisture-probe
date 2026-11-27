cmake_minimum_required(VERSION 3.20.0)
set(FIRMWARE_DIR ${CMAKE_CURRENT_LIST_DIR})
include(${FIRMWARE_DIR}/cmake/display_backend.cmake)
include(${FIRMWARE_DIR}/cmake/osc_sim.cmake)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(fringing_field_probe)

target_include_directories(app PRIVATE
    src/core
    src/calibration
    src/hal
    src/ui
    src/sim)
target_sources(app PRIVATE
    src/main.c
    src/core/core.c
    src/calibration/calibration.c
    src/hal/hal_zephyr.c
    src/hal/hal_shadow.c
    ${DISPLAY_HAL_SOURCE}
    src/ui/ui_screen.c
    src/ui/csv_line.c
    ${OSC_SIM_SOURCES})
