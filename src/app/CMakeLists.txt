add_executable(earthbound-native
    main.cpp
)

target_link_libraries(earthbound-native
    PRIVATE
        ebn_core
        ebn_presentation
        ebn_platform
        ebn_snes
)

ebn_set_project_warnings(earthbound-native ${EBN_WARNINGS_AS_ERRORS})
ebn_enable_sanitizers(earthbound-native ${EBN_ENABLE_SANITIZERS})

if(WIN32)
    add_custom_command(TARGET earthbound-native POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3>
            $<TARGET_FILE_DIR:earthbound-native>
        COMMENT "Copying SDL3 runtime DLL next to earthbound-native.exe"
    )
endif()
