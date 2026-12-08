cmake_minimum_required(VERSION 3.16)

set(COMPONENTS
    main
    idf_hals
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(bmp280_thermometer)
