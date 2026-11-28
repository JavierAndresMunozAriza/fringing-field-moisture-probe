# Diagnostic app: tells whether GPIO4 (probe) and GPIO5 (reference) are oscillating,
# stuck high, stuck low or floating. Not part of the product.
cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(gpio_check)

target_sources(app PRIVATE src/main.c)
