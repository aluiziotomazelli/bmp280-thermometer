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
        "test_rolling_extremes.cpp"
        "test_history_aggregator.cpp"
        "test_nvs_history_store.cpp"
        "test_pressure_reducer.cpp"
        "test_thermometer_app.cpp"
        "test_button_click_detector.cpp"
        "test_gpio_button_input.cpp"
        "test_framebuffer_graphics_context.cpp"
        "test_hal_display_ssd1306.cpp"
        "test_display_gfx_interfaces.cpp"
        "test_screen_mode_cycler.cpp"
        "test_measurement_formatter.cpp"
        "test_ui_controller.cpp"
        "test_screen_presenter.cpp"
        "test_temperature_screen_renderer.cpp"
        "test_pressure_screen_renderer.cpp"
        "test_combined_screen_renderer.cpp"
    INCLUDE_DIRS
        "."
    REQUIRES
        gtest
        idf_hals
        bmp280
        button_input
        display_gfx
        thermometer_ui
        thermometer_app
        WHOLE_ARCHIVE
)

if(IDF_TARGET STREQUAL "linux")
    target_compile_options(${COMPONENT_LIB} PUBLIC --coverage)
    target_link_options(${COMPONENT_LIB} PUBLIC --coverage)
endif()
