cmake_minimum_required(VERSION 3.16)

list(APPEND EXTRA_COMPONENT_DIRS
    "../gtest"
    "../../components/idf_hals"
)

set(COMPONENTS
    "main"
    "gtest"
    "idf_hals"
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
