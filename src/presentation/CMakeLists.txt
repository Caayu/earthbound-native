add_library(ebn_presentation STATIC
    bitmap_font.cpp
    bitmap_font.hpp
    demo_scene.cpp
    demo_scene.hpp
    framebuffer.cpp
    framebuffer.hpp
    viewport.cpp
    viewport.hpp
)

target_link_libraries(ebn_presentation
    PUBLIC
        ebn_core
)

ebn_set_project_warnings(ebn_presentation ${EBN_WARNINGS_AS_ERRORS})
ebn_enable_sanitizers(ebn_presentation ${EBN_ENABLE_SANITIZERS})
