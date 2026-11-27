# Selects the display backend. Include it before find_package(Zephyr) and after
# setting FIRMWARE_DIR. Pick the backend with: west build ... -DDISPLAY_BACKEND=oled
#   lcd2004 (default): 2004A character LCD, HD44780 + PCF8574T backpack
#   oled:              0.96" SSD1306 OLED, 128x64, I2C
# Sets DISPLAY_HAL_SOURCE for target_sources().
set(DISPLAY_BACKEND "lcd2004" CACHE STRING "Display backend: lcd2004 or oled")

if(DISPLAY_BACKEND STREQUAL "lcd2004")
    set(DISPLAY_OVERLAY ${FIRMWARE_DIR}/dts/lcd2004_i2c.overlay)
    set(DISPLAY_CONF ${FIRMWARE_DIR}/conf/display_lcd2004.conf)
    set(DISPLAY_HAL_SOURCE ${FIRMWARE_DIR}/src/hal/hal_display_zephyr.c)
elseif(DISPLAY_BACKEND STREQUAL "oled")
    set(DISPLAY_OVERLAY ${FIRMWARE_DIR}/dts/oled_ssd1306_i2c.overlay)
    set(DISPLAY_CONF ${FIRMWARE_DIR}/conf/display_oled.conf)
    set(DISPLAY_HAL_SOURCE ${FIRMWARE_DIR}/src/hal/hal_display_oled_zephyr.c)
else()
    message(FATAL_ERROR "DISPLAY_BACKEND must be 'lcd2004' or 'oled', got '${DISPLAY_BACKEND}'")
endif()

list(APPEND EXTRA_DTC_OVERLAY_FILE ${DISPLAY_OVERLAY})
list(APPEND EXTRA_CONF_FILE ${DISPLAY_CONF})
