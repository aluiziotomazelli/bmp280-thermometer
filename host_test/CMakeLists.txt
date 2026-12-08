cmake_minimum_required(VERSION 3.16)
project(bmp280_thermometer_host_tests NONE)

include(CTest)

add_test(NAME test_thermometer COMMAND ../test_thermometer/build/test_thermometer.elf)

add_custom_target(build_all_tests
    COMMAND idf.py -C ../test_thermometer build
    COMMENT "Building all host test projects"
)

add_custom_target(run_all_tests
    COMMAND ${CMAKE_COMMAND} --build . --target build_all_tests
    COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMENT "Build and run all host tests"
)
