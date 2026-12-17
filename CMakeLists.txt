cmake_minimum_required(VERSION 3.22)

project(earthbound-native
    VERSION 0.1.0
    DESCRIPTION "Clean-room native runtime and pixel-art presentation prototype for EarthBound"
    LANGUAGES C CXX
)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(FATAL_ERROR
        "In-source builds are forbidden (ADR-0003). "
        "Use a separate build directory or 'cmake --preset <name>'."
    )
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(EBN_WARNINGS_AS_ERRORS "Treat compiler warnings as errors on project targets" OFF)
option(EBN_ENABLE_SANITIZERS "Enable ASan/UBSan on GCC/Clang/AppleClang targets" OFF)

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")
include(CompilerWarnings)
include(Sanitizers)
include(CTest)

find_package(SDL3 CONFIG REQUIRED)

add_subdirectory(src)

if(BUILD_TESTING)
    find_package(Catch2 3 CONFIG REQUIRED)
    add_subdirectory(tests/cpp)
endif()
