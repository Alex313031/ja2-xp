# Compiler settings shared by all modules, as interface target "ja2_flags".
add_library(ja2_flags INTERFACE)

target_compile_options(ja2_flags INTERFACE
    # Behave like the compiler the game was written for:
    -fsigned-char           # plain char is signed (it is unsigned on ARM)
    -fwrapv                 # signed integers wrap around on overflow
    -fno-strict-aliasing    # memory is accessed through different pointer types
    -fshort-wchar           # wchar_t has 2 bytes like on Windows. The game mixes it
                            # with UINT16 everywhere. The wide character functions of
                            # the C library must not be used, see Compat.h
    -fno-builtin-wcslen     # Clang replaces the loop in SGPwcslen by a call of wcslen,
                            # which expects 4 bytes
    # With 2 bytes the wchar.h of Apple forbids the names of all wide character functions,
    # also for the ones in Compat.h. This skips its content
    $<$<PLATFORM_ID:Darwin>:-D_WCHAR_H_>
    -ffp-contract=off       # same float results on CPUs with fused multiply-add
    "-fmacro-prefix-map=${CMAKE_SOURCE_DIR}/=" # short file names in assert messages

    # These are always bugs, especially on 64-bit systems:
    -Werror=implicit-function-declaration
    -Werror=implicit-int
    -Werror=incompatible-pointer-types
    -Werror=int-conversion
    -Werror=int-to-pointer-cast
    -Werror=pointer-to-int-cast
    -Werror=return-type
    -Werror=sizeof-pointer-div      # lengthof() of a pointer
    -Werror=sizeof-array-argument   # lengthof() of an array parameter

    # Calls that do not match the called function, only Clang finds them. They
    # work by luck on PCs, but not on the Web:
    $<$<C_COMPILER_ID:Clang,AppleClang>:-Werror=deprecated-non-prototype>
)

option(JA2_SANITIZE "Build with address and undefined behaviour sanitizers" OFF)
if(JA2_SANITIZE)
    target_compile_options(ja2_flags INTERFACE
        -fsanitize=address,undefined -fno-omit-frame-pointer
        # The game calls functions through pointers with another return type. This
        # only fails on the Web
        $<$<C_COMPILER_ID:Clang,AppleClang>:-fno-sanitize=function>)
    target_link_options(ja2_flags INTERFACE -fsanitize=address,undefined)
endif()
