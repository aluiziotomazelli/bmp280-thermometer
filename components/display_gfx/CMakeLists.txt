set(srcs
    "src/framebuffer_graphics_context.cpp"
    "src/hal_display_ssd1306.cpp")

if(IDF_TARGET STREQUAL "linux")
    idf_component_register(
        SRCS ${srcs}
        INCLUDE_DIRS "include" "include/interfaces" "include/fonts" "include/mocks")
else()
    idf_component_register(
        SRCS ${srcs}
        INCLUDE_DIRS "include" "include/interfaces" "include/fonts" "include/mocks"
        REQUIRES esp_lcd esp_driver_i2c)
endif()

if(IDF_TARGET STREQUAL "linux")
    target_compile_options(${COMPONENT_LIB} PUBLIC --coverage)
    target_link_options(${COMPONENT_LIB} PUBLIC --coverage)
endif()
