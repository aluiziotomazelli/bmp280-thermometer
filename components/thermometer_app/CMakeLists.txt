idf_component_register(
    SRCS
        "src/history_aggregator.cpp"
        "src/nvs_history_store.cpp"
        "src/pressure_reducer.cpp"
        "src/thermometer_app.cpp"
    INCLUDE_DIRS
        "include"
        "include/interfaces"
        "include/mocks"
    REQUIRES
        idf_hals
        bmp280
)

if(IDF_TARGET STREQUAL "linux")
    target_compile_options(${COMPONENT_LIB} PRIVATE --coverage)
    target_link_options(${COMPONENT_LIB} PRIVATE --coverage)
endif()
