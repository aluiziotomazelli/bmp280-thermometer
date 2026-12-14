idf_component_register(
    SRCS
        "src/screen_mode_cycler.cpp"
        "src/measurement_formatter.cpp"
        "src/ui_controller.cpp"
        "src/screen_presenter.cpp"
        "src/temperature_screen_renderer.cpp"
        "src/pressure_screen_renderer.cpp"
        "src/combined_screen_renderer.cpp"
    INCLUDE_DIRS
        "include"
        "include/interfaces"
        "include/mocks"
    REQUIRES
        display_gfx
)

if(IDF_TARGET STREQUAL "linux")
    target_compile_options(${COMPONENT_LIB} PUBLIC --coverage)
    target_link_options(${COMPONENT_LIB} PUBLIC --coverage)
endif()
