# libsmacker by Greg Kennedy, LGPL 2.1 or later, unchanged
add_library(smacker STATIC smacker.c)
target_include_directories(smacker PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
