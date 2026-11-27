# Bring-up app for the display (2004A LCD or SSD1306 OLED, -DDISPLAY_BACKEND=lcd2004|oled).
# Not part of the product: it reuses the product's display overlay and HAL, without PCNT.
cmake_minimum_required(VERSION 3.20.0)
set(FIRMWARE_DIR ${CMAKE_CURRENT_LIST_DIR}/../..)
include(${FIRMWARE_DIR}/cmake/display_backend.cmake)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(lcd_check)

target_include_directories(app PRIVATE ${FIRMWARE_DIR}/src/hal)
target_sources(app PRIVATE
    src/main.c
    ${FIRMWARE_DIR}/src/hal/hal_shadow.c
    ${DISPLAY_HAL_SOURCE})
