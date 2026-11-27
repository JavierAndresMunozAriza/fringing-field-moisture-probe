# Optional oscillator simulation for the bench test (no 74HC14 needed).
# Include before find_package(Zephyr), after setting FIRMWARE_DIR.
#   west build ... -- -DOSC_SIM=ON
# Sets OSC_SIM_SOURCES for target_sources().
option(OSC_SIM "Simulate the oscillators with LEDC PWM (jumpers GPIO6->GPIO4, GPIO7->GPIO5)" OFF)

if(OSC_SIM)
    list(APPEND EXTRA_DTC_OVERLAY_FILE ${FIRMWARE_DIR}/dts/sim_oscillators.overlay)
    list(APPEND EXTRA_CONF_FILE ${FIRMWARE_DIR}/conf/osc_sim.conf)
    set(OSC_SIM_SOURCES
        ${FIRMWARE_DIR}/src/hal/hal_sim_osc.c
        ${FIRMWARE_DIR}/src/sim/sim_profile.c)
else()
    set(OSC_SIM_SOURCES "")
endif()
