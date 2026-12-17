include(Catch)

add_executable(ebn_unit_tests
    test_coordinates.cpp
    test_cpu.cpp
    test_demo_scene.cpp
    test_snes.cpp
    test_timing.cpp
    test_viewport.cpp
)

ebn_translate(ebn_unit_tests add.txt)
ebn_translate(ebn_unit_tests branch.txt)
ebn_translate(ebn_unit_tests spin.txt)

target_link_libraries(ebn_unit_tests
    PRIVATE
        ebn_core
        ebn_presentation
        ebn_snes
        Catch2::Catch2WithMain
)

ebn_set_project_warnings(ebn_unit_tests ${EBN_WARNINGS_AS_ERRORS})
ebn_enable_sanitizers(ebn_unit_tests ${EBN_ENABLE_SANITIZERS})

catch_discover_tests(ebn_unit_tests
    DISCOVERY_MODE PRE_TEST
)

add_executable(ebn_host_tests
    test_window_host.cpp
)

target_link_libraries(ebn_host_tests
    PRIVATE
        ebn_core
        ebn_presentation
        ebn_platform
        Catch2::Catch2WithMain
)

ebn_set_project_warnings(ebn_host_tests ${EBN_WARNINGS_AS_ERRORS})
ebn_enable_sanitizers(ebn_host_tests ${EBN_ENABLE_SANITIZERS})

if(WIN32)
    add_custom_command(TARGET ebn_host_tests POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3>
            $<TARGET_FILE_DIR:ebn_host_tests>
        COMMENT "Copying SDL3 runtime DLL next to ebn_host_tests.exe"
    )
endif()

add_test(NAME ebn_host_tests COMMAND ebn_host_tests)
add_test(NAME native_demo COMMAND earthbound-native --scene native --max-frames 2 --no-vsync)
add_test(NAME native_benchmark COMMAND earthbound-native --benchmark-native)
add_test(NAME snes_player COMMAND Python3::Interpreter
    "${PROJECT_SOURCE_DIR}/tests/snes_player.py" $<TARGET_FILE:earthbound-native>)
set_tests_properties(snes_player PROPERTIES TIMEOUT 45
    ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy")
set_tests_properties(native_demo native_benchmark PROPERTIES TIMEOUT 20)
set_tests_properties(ebn_host_tests native_demo PROPERTIES
    ENVIRONMENT "SDL_VIDEODRIVER=dummy"
)
