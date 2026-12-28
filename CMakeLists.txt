cmake_minimum_required(VERSION 3.16)
project(getac_mpmd_orientation VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(mpmd_orientation
    src/orientation.cpp
    src/iio_reader.cpp
    src/posture.cpp
)
target_include_directories(mpmd_orientation PUBLIC include)
target_compile_options(mpmd_orientation PRIVATE -Wall -Wextra -Wpedantic)

add_executable(mpmd-sensors tools/sensors.cpp)
target_link_libraries(mpmd-sensors PRIVATE mpmd_orientation)
target_compile_options(mpmd-sensors PRIVATE -Wall -Wextra -Wpedantic)

add_executable(mpmd tools/mpmd.cpp)
target_link_libraries(mpmd PRIVATE mpmd_orientation)
target_compile_options(mpmd PRIVATE -Wall -Wextra -Wpedantic)

add_executable(mpmd-orientation-test tests/test_orientation.cpp)
target_link_libraries(mpmd-orientation-test PRIVATE mpmd_orientation)

add_executable(mpmd-iio-reader-test tests/test_iio_reader.cpp)
target_link_libraries(mpmd-iio-reader-test PRIVATE mpmd_orientation)

add_executable(mpmd-posture-test tests/test_posture.cpp)
target_link_libraries(mpmd-posture-test PRIVATE mpmd_orientation)

enable_testing()
add_test(NAME orientation COMMAND mpmd-orientation-test)
add_test(NAME iio-reader COMMAND mpmd-iio-reader-test)
add_test(NAME posture COMMAND mpmd-posture-test)
