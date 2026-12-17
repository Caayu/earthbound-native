cmake_minimum_required(VERSION 3.22)

project(earthbound-native
    VERSION 0.2.0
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
find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)

function(ebn_translate target listing)
    get_filename_component(name "${listing}" NAME_WE)
    set(output "${CMAKE_CURRENT_BINARY_DIR}/${name}.generated.cpp")
    set(tool "${PROJECT_SOURCE_DIR}/tools/translate.py")
    set(input "${CMAKE_CURRENT_SOURCE_DIR}/${listing}")
    add_custom_command(
        OUTPUT "${output}"
        COMMAND Python3::Interpreter "${tool}" "${input}" "${output}"
        DEPENDS "${tool}" "${input}"
        COMMENT "Translating 65C816 program ${name} to C++20"
        VERBATIM
    )
    target_sources(${target} PRIVATE "${output}")
endfunction()

add_subdirectory(src)

if(BUILD_TESTING)
    find_package(Catch2 3 CONFIG REQUIRED)
    add_subdirectory(tests/cpp)
endif()
