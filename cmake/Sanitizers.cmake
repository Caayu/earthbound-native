# Optional AddressSanitizer and UndefinedBehaviorSanitizer flags (ADR-0003).

function(ebn_enable_sanitizers target_name enable_sanitizers)
    if(NOT enable_sanitizers)
        return()
    endif()

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang" AND NOT MSVC)
        set(_san_flags -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_compile_options(${target_name} PRIVATE ${_san_flags})
        target_link_options(${target_name} PRIVATE -fsanitize=address,undefined)
    else()
        message(STATUS "EBN_ENABLE_SANITIZERS is only enabled automatically for GCC/Clang/AppleClang (target '${target_name}').")
    endif()
endfunction()
