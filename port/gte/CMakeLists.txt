# The GTE in C (port/gte/README.md): the static library psx_gte, which the
# port's top-level CMakeLists.txt adds with add_subdirectory(gte).
cmake_minimum_required(VERSION 3.16)
project(psx_gte C)

add_library(psx_gte STATIC
    gte.c
)
target_include_directories(psx_gte PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
set_target_properties(psx_gte PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON)
