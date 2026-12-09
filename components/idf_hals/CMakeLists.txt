set(idf_hals_common_srcs
    "src/hal_timer.cpp"
    "src/hal_sys_rom.cpp"
    "src/hal_freertos.cpp"
    "src/hal_i2c.cpp"
)

if(IDF_TARGET STREQUAL "linux")
    idf_component_register(
        SRCS
            ${idf_hals_common_srcs}
        INCLUDE_DIRS
            "include"
            "include/interfaces"
        REQUIRES
            esp_timer
            esp_rom
            freertos
    )
    target_compile_options(${COMPONENT_LIB} PRIVATE --coverage)
    target_link_options(${COMPONENT_LIB} PRIVATE --coverage)
else()
    idf_component_register(
        SRCS
            ${idf_hals_common_srcs}
            "src/hal_gpio.cpp"
            "src/hal_nvs.cpp"
        INCLUDE_DIRS
            "include"
            "include/interfaces"
        REQUIRES
            esp_timer
            esp_rom
            freertos
            esp_driver_i2c
            esp_driver_gpio
            nvs_flash
    )
endif()
