include_directories(${PROJECT_SOURCE_DIR}/Standard_Gaming_Platform)

add_executable(test_format test_format.c ../Standard_Gaming_Platform/Compat.c)
target_link_libraries(test_format PRIVATE ja2_flags SDL2::SDL2)
add_test(NAME format COMMAND test_format)
