cmake_minimum_required(VERSION 3.21)
project(ja2-cealed LANGUAGES C)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --- Options, mapped to the defines of the original source ---

set(JA2_LANGUAGES ENGLISH GERMAN RUSSIAN DUTCH POLISH FRENCH ITALIAN)
set(JA2_LANGUAGE ENGLISH CACHE STRING "Game language, must match the game data")
set_property(CACHE JA2_LANGUAGE PROPERTY STRINGS ${JA2_LANGUAGES})
if(NOT JA2_LANGUAGE IN_LIST JA2_LANGUAGES)
    message(FATAL_ERROR "JA2_LANGUAGE must be one of: ${JA2_LANGUAGES}")
endif()

option(JA2_DEMO     "Build the demo version" OFF)
option(JA2_DEMO_ADS "Show the advertisements of the demo" OFF)
option(JA2_BETA     "Beta version features" OFF)
option(JA2_TEST     "Test version features, includes beta and editor" OFF)
option(JA2_EDITOR   "Include the map editor" OFF)
if(JA2_DEMO_ADS AND NOT JA2_DEMO)
    message(FATAL_ERROR "JA2_DEMO_ADS needs JA2_DEMO")
endif()

include(cmake/CompilerFlags.cmake)
find_package(SDL2 REQUIRED CONFIG)

add_subdirectory(third_party/libsmacker)

add_library(ja2_common INTERFACE)
target_link_libraries(ja2_common INTERFACE ja2_flags SDL2::SDL2 smacker)
target_compile_definitions(ja2_common INTERFACE
    JA2
    CALLBACKTIMER
    # The original always builds with these, they select the "* All.h" headers
    PRECOMPILEDHEADERS
    JA2_PRECOMPILED_HEADERS
    NO_ZLIB_COMPRESSION
    $<$<CONFIG:Debug>:FORCE_ASSERTS_ON>
    ${JA2_LANGUAGE}
    $<$<BOOL:${JA2_DEMO}>:JA2DEMO>
    $<$<BOOL:${JA2_DEMO_ADS}>:JA2DEMOADS>
    $<$<BOOL:${JA2_BETA}>:JA2BETAVERSION>
    $<$<BOOL:${JA2_TEST}>:JA2TESTVERSION>
    $<$<BOOL:${JA2_EDITOR}>:JA2EDITOR>
)
target_include_directories(ja2_common INTERFACE
    Standard_Gaming_Platform
    ja2/Build
    ja2/Build/TileEngine
    ja2/Build/Tactical
    ja2/Build/Utils
    ja2/Build/TacticalAI
    ja2/Build/Editor
    ja2/Build/Strategic
    ja2/Build/Laptop
)

# One object library per project file of the original source. The modules
# depend on each other in circles, so normal static libraries do not work.
set(JA2_MODULES "" CACHE INTERNAL "")
function(ja2_add_module name)
    add_library(ja2_${name} OBJECT ${ARGN})
    # A few original files end in an upper case .C, which would mean C++
    set_source_files_properties(${ARGN} PROPERTIES LANGUAGE C)
    target_link_libraries(ja2_${name} PUBLIC ja2_common)
    set(JA2_MODULES ${JA2_MODULES} ja2_${name} CACHE INTERNAL "")
endfunction()

add_subdirectory(Standard_Gaming_Platform)
add_subdirectory(ja2/Build)
add_subdirectory(ja2/Build/Tactical)
add_subdirectory(ja2/Build/Strategic)
add_subdirectory(ja2/Build/TileEngine)
add_subdirectory(ja2/Build/Laptop)
add_subdirectory(ja2/Build/Editor)
add_subdirectory(ja2/Build/Utils)
add_subdirectory(ja2/Build/TacticalAI)

add_executable(ja2 WIN32)
set_target_properties(ja2 PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
target_link_libraries(ja2 PRIVATE ${JA2_MODULES})
if(WIN32)
    enable_language(RC)
    target_sources(ja2 PRIVATE ja2/Build/Res/ja2.rc)   # icon and version
    target_link_libraries(ja2 PRIVATE SDL2::SDL2main)
else()
    target_link_libraries(ja2 PRIVATE m)
endif()

# --- Tests, run with "ctest" ---

enable_testing()
add_subdirectory(tests)
