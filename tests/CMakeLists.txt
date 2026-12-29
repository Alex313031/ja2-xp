include_directories(${PROJECT_SOURCE_DIR}/src/SGP)

add_executable(test_format test_format.c ../src/SGP/Compat.c)
target_link_libraries(test_format PRIVATE ja2_flags ${JA2_SDL2})
add_test(NAME format COMMAND test_format)

add_executable(test_realfile test_realfile.c ../src/SGP/RealFile.c ../src/SGP/Compat.c)
target_include_directories(test_realfile PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(test_realfile PRIVATE ja2_flags ${JA2_SDL2})
add_test(NAME realfile COMMAND test_realfile ${CMAKE_CURRENT_BINARY_DIR}/realfile_data)

add_executable(test_stored_structs test_stored_structs.c ../src/StoredStructs.c)
target_link_libraries(test_stored_structs PRIVATE ja2_common)
add_test(NAME stored_structs COMMAND test_stored_structs)

add_executable(test_mixer test_mixer.c ../src/SGP/Compat.c)
target_link_libraries(test_mixer PRIVATE ja2_common)
add_test(NAME mixer COMMAND test_mixer)

# Library for the automatic game tests, see tests/game/README.md.
# It replaces functions of the shared SDL2. Not part of a normal build: cmake --build <folder> --target ja2driver
if(UNIX AND NOT APPLE AND NOT JA2_STATIC_SDL)
    add_library(ja2driver SHARED EXCLUDE_FROM_ALL game/driver.c)
    target_include_directories(ja2driver PRIVATE ${SDL2_INCLUDE_DIRS})
    target_compile_options(ja2driver PRIVATE -g -Wall)
    target_link_libraries(ja2driver PRIVATE SDL2::SDL2 ${CMAKE_DL_LIBS})
    set_target_properties(ja2driver PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
endif()
