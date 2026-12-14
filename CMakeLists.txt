cmake_minimum_required(VERSION 3.16)

set(COMPONENTS
    main
    idf_hals
    bmp280
    button_input
    display_gfx
    thermometer_app
    thermometer_ui
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(bmp280_thermometer)
