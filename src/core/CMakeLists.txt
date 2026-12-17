add_library(ebn_core STATIC
    clock.cpp
    clock.hpp
    cpu.hpp
    series.cpp
    series.hpp
    types.hpp
)

ebn_translate(ebn_core ../../programs/series.txt)

target_include_directories(ebn_core
    PUBLIC
        "${PROJECT_SOURCE_DIR}/src"
)

target_compile_features(ebn_core PUBLIC cxx_std_20)
ebn_set_project_warnings(ebn_core ${EBN_WARNINGS_AS_ERRORS})
ebn_enable_sanitizers(ebn_core ${EBN_ENABLE_SANITIZERS})
