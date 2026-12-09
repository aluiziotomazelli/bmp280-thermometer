idf_component_register(
    SRCS
        "main.cpp"
        "test_build_smoke.cpp"
        "test_hal_timer.cpp"
        "test_hal_sys_rom.cpp"
        "test_hal_freertos.cpp"
        "test_hal_i2c.cpp"
        "test_hal_gpio.cpp"
        "test_bmp280_calibration.cpp"
        "test_bmp280_compensator.cpp"
        "test_bmp280_sensor.cpp"
    INCLUDE_DIRS
        "."
    REQUIRES
        gtest
        idf_hals
        bmp280
        WHOLE_ARCHIVE
)

if(IDF_TARGET STREQUAL "linux")
    target_compile_options(${COMPONENT_LIB} PUBLIC --coverage)
    target_link_options(${COMPONENT_LIB} PUBLIC --coverage)
endif()
