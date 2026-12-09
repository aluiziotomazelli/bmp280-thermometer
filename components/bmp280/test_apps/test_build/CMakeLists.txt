cmake_minimum_required(VERSION 3.16)

# Points to the repository components directory so both bmp280 and idf_hals
# are discovered without duplicating their sources here.
set(EXTRA_COMPONENT_DIRS "../../..")

set(COMPONENTS
    main
    bmp280
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(test_build)
