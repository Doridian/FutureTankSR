# The GTE in C (port/gte/README.md): the static library psx_gte, which the
# port's top-level CMakeLists.txt adds with add_subdirectory(gte).
#   gte.c         the GTE (gte.h)
#   gte_macros.c  include/psyq/gte.h's macros as port_gte_* functions over
#                 the port's one GTE (gte_macros.h)
#   libgte.c      Psy-Q's LIBGTE functions the game calls (psyq/libgte.h,
#                 libgte_port.h)
#   gte_precise.c the precise path beside it, for rendering: the projections
#                 in floating point, the screen FIFO followed (gte_precise.h)
# Its checks are tools-side (make gte-check: tools/src/gte_oracle.c,
# tools/src/equiv_libgte.c, tools/src/gte_macros_check.c), not built here.
cmake_minimum_required(VERSION 3.16)
project(psx_gte C)

add_library(psx_gte STATIC
    gte.c
    gte_macros.c
    libgte.c
    gte_precise.c
)
target_include_directories(psx_gte
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include
)
set_target_properties(psx_gte PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON)
if(NOT MSVC)
    target_link_libraries(psx_gte PUBLIC m)
endif()
