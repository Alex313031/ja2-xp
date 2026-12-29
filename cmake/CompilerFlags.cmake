# Compiler settings shared by all modules, as interface target "ja2_flags".
add_library(ja2_flags INTERFACE)

target_compile_options(ja2_flags INTERFACE
    # Behave like the compiler the game was written for:
    -fsigned-char           # plain char is signed (it is unsigned on ARM)
    -fwrapv                 # signed integers wrap around on overflow
    -fno-strict-aliasing    # memory is accessed through different pointer types
    -ffp-contract=off       # same float results on CPUs with fused multiply-add

    # These are always bugs, especially on 64-bit systems:
    -Werror=implicit-function-declaration
    -Werror=implicit-int
    -Werror=incompatible-pointer-types
    -Werror=int-conversion
    -Werror=int-to-pointer-cast
    -Werror=pointer-to-int-cast
    -Werror=return-type
)

option(JA2_SANITIZE "Build with address and undefined behaviour sanitizers" OFF)
if(JA2_SANITIZE)
    target_compile_options(ja2_flags INTERFACE
        -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(ja2_flags INTERFACE -fsanitize=address,undefined)
endif()
