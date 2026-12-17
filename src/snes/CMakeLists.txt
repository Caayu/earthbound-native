set(lake_dir "${CMAKE_CURRENT_BINARY_DIR}/lakesnes")
set(modules apu cart cpu dma dsp input ppu snes spc statehandler)
set(sources)
foreach(module IN LISTS modules)
    list(APPEND sources "${lake_dir}/${module}.c" "${lake_dir}/${module}.h")
endforeach()
set(prepare "${PROJECT_SOURCE_DIR}/tools/prepare_lakesnes.py")
add_custom_command(
    OUTPUT ${sources} "${lake_dir}/LICENSE.txt"
    COMMAND Python3::Interpreter "${prepare}" "${lake_dir}" ${modules}
    DEPENDS "${prepare}"
    COMMENT "Verifying and preparing LakeSnes 9db90b8 (ADR-0008)"
    VERBATIM
)
add_library(lakesnes STATIC ${sources})
target_compile_features(lakesnes PRIVATE c_std_11)
target_include_directories(lakesnes SYSTEM PUBLIC "${lake_dir}")
target_include_directories(lakesnes PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

add_library(ebn_snes STATIC runtime.cpp)
target_link_libraries(ebn_snes PUBLIC ebn_presentation PRIVATE lakesnes)
ebn_set_project_warnings(ebn_snes ${EBN_WARNINGS_AS_ERRORS})
ebn_enable_sanitizers(ebn_snes ${EBN_ENABLE_SANITIZERS})
