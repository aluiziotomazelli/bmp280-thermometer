cmake_minimum_required(VERSION 3.16)

set(EXTRA_COMPONENT_DIRS "../../..")

set(COMPONENTS
    main
    thermometer_app
    idf_hals
    unity
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(test_thermometer_history_on_target)
