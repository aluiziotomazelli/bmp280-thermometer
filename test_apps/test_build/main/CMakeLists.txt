idf_component_register(
    SRCS "main.cpp"
    INCLUDE_DIRS "."
    REQUIRES
        idf_hals
        bmp280
        thermometer_app
)
