idf_component_register(
    SRCS
        "src/bmp280_calibration.cpp"
        "src/bmp280_compensator.cpp"
        "src/bmp280_sensor.cpp"
    INCLUDE_DIRS
        "include"
        "include/interfaces"
        "include/mocks"
    REQUIRES
        idf_hals
)

if(IDF_TARGET STREQUAL "linux")
    target_compile_options(${COMPONENT_LIB} PRIVATE --coverage)
    target_link_options(${COMPONENT_LIB} PRIVATE --coverage)
endif()
