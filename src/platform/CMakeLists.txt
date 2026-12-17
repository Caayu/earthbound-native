add_library(ebn_platform STATIC
    host.cpp
    host.hpp
)

target_link_libraries(ebn_platform
    PUBLIC
        ebn_core
        ebn_presentation
    PRIVATE
        SDL3::SDL3
)

ebn_set_project_warnings(ebn_platform ${EBN_WARNINGS_AS_ERRORS})
ebn_enable_sanitizers(ebn_platform ${EBN_ENABLE_SANITIZERS})
