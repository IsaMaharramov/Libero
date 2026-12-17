cmake_minimum_required(VERSION 3.26)

option(LIBERO_BUILD_TESTS "Build the unit tests" OFF)
option(LIBERO_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer, with GCC or Clang" OFF)
if(LIBERO_BUILD_TESTS)
    list(APPEND VCPKG_MANIFEST_FEATURES tests)
endif()

# The version is kept in vcpkg.json only, so a release changes it in one place.
# Editing the file configures again, so no build keeps an old version number.
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg.json" manifest)
string(JSON manifest_version GET "${manifest}" version)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS vcpkg.json)

# The oldest macOS the app runs on. It cannot go below 13.3, from which macOS has
# the to_chars that std::format writes doubles with. The macOS triplet in
# cmake/triplets builds the dependencies for the same version.
set(CMAKE_OSX_DEPLOYMENT_TARGET 14.0 CACHE STRING "Oldest macOS to run on")

project(liberoscroller
    VERSION ${manifest_version}
    DESCRIPTION "Hands-free scrolling with eye gestures"
    HOMEPAGE_URL "https://github.com/IsaMaharramov/Libero"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The face detector in objdetect runs on dnn, without which it fails only at run time.
find_package(OpenCV REQUIRED COMPONENTS core imgproc objdetect dnn videoio highgui face)

add_library(libero_options INTERFACE)
if(MSVC)
    target_compile_options(libero_options INTERFACE /W4 /permissive- /utf-8)
else()
    # Designated initializers leave the other fields at their defaults on purpose.
    target_compile_options(libero_options INTERFACE -Wall -Wextra -Wpedantic -Wno-missing-field-initializers)
endif()

if(LIBERO_SANITIZE)
    if(MSVC)
        message(FATAL_ERROR "LIBERO_SANITIZE needs GCC or Clang.")
    endif()
    # Undefined behaviour stops the program as a memory error does, so a test
    # that runs into it fails.
    set(sanitizers -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    target_compile_options(libero_options INTERFACE ${sanitizers})
    target_link_options(libero_options INTERFACE ${sanitizers})
endif()

add_subdirectory(src)

if(LIBERO_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# A download has to carry OpenCV with it, which only a build with vcpkg's can.
if(VCPKG_TOOLCHAIN)
    include(cmake/packaging.cmake)
endif()
