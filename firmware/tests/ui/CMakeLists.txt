cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(ui_host_tests)

target_include_directories(app PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../../src/ui)
target_sources(app PRIVATE
    src/test_ui.c
    ${CMAKE_CURRENT_LIST_DIR}/../../src/ui/ui_screen.c)
