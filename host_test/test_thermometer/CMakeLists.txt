cmake_minimum_required(VERSION 3.16)

list(APPEND EXTRA_COMPONENT_DIRS
    "../gtest"
    "../../components/idf_hals"
    "../../components/bmp280"
    "../../components/button_input"
    "../../components/display_gfx"
    "../../components/thermometer_ui"
    "../../components/thermometer_app"
)

set(COMPONENTS
    "main"
    "gtest"
    "idf_hals"
    "bmp280"
    "button_input"
    "display_gfx"
    "thermometer_ui"
    "thermometer_app"
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

project(test_thermometer)

set(EXTRACT_PATTERNS_test_thermometer
    "*/components/*/src/*"
)

set(REMOVE_PATTERNS_test_thermometer
    "*/components/*/include/*"
    "*host_test/*"
    "*build/*"
)

include("../coverage_common.cmake")
setup_gtest_coverage(test_thermometer test_thermometer.elf)
