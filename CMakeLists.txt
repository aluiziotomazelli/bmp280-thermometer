cmake_minimum_required(VERSION 3.16)

set(COMPONENTS
    main
    idf_hals
    bmp280
    display_gfx
    thermometer_app
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(bmp280_thermometer)
