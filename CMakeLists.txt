cmake_minimum_required(VERSION 3.26)

option(LIBERO_BUILD_TESTS "Build the unit tests" OFF)
if(LIBERO_BUILD_TESTS)
    list(APPEND VCPKG_MANIFEST_FEATURES tests)
endif()

project(liberoscroller
    VERSION 3.0.0
    DESCRIPTION "Hands-free scrolling with eye gestures"
    HOMEPAGE_URL "https://github.com/IsaMaharramov/Libero"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenCV REQUIRED COMPONENTS core imgproc objdetect videoio highgui face)

add_library(libero_options INTERFACE)
if(MSVC)
    target_compile_options(libero_options INTERFACE /W4 /permissive- /utf-8)
else()
    target_compile_options(libero_options INTERFACE -Wall -Wextra -Wpedantic)
endif()

add_subdirectory(src)

if(LIBERO_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

include(cmake/packaging.cmake)
