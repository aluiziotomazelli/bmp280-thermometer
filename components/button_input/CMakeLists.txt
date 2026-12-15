idf_component_register(
    SRCS
        "src/button_click_detector.cpp"
        "src/gpio_button_input.cpp"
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
