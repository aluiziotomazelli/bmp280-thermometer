idf_component_register(
    SRCS
        "main.cpp"
        "composition_root.cpp"
    INCLUDE_DIRS "."
    REQUIRES
        idf_hals
        bmp280
        button_input
        display_gfx
        thermometer_app
        thermometer_ui
)
