idf_component_register(
    SRCS
        "src/screen_mode_cycler.cpp"
        "src/measurement_formatter.cpp"
    INCLUDE_DIRS
        "include"
)

if(IDF_TARGET STREQUAL "linux")
    target_compile_options(${COMPONENT_LIB} PUBLIC --coverage)
    target_link_options(${COMPONENT_LIB} PUBLIC --coverage)
endif()
