# FutureTankSR: the CD's audio, XA-ADPCM and CD-DA, as the CD controller
# hands it to the SPU (port/xa/README.md).  A part of the port's build
# (port/CMakeLists.txt adds it), or built on its own for its tests:
# cmake -S port/xa -B build/xa && cmake --build build/xa && ctest --test-dir build/xa
cmake_minimum_required(VERSION 3.16)
project(psx_xa C)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CMAKE_C_STANDARD 11)
    set(CMAKE_C_STANDARD_REQUIRED ON)
    if(NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE RelWithDebInfo)
    endif()
    add_compile_definitions(TARGET_PC VERSION_US=1)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-Wall -Wextra)
    endif()
    enable_testing()
endif()

# the hardware alone, nothing of the game or of libcd
add_library(psx_xa STATIC xa.c)
target_include_directories(psx_xa PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
find_library(MATH_LIBRARY m)
if(MATH_LIBRARY)
    target_link_libraries(psx_xa PUBLIC ${MATH_LIBRARY}) # (the high-quality resampler's tables)
endif()

# disc-free tests: the decoder, the resampler, CD-DA
add_executable(test_xa tests/test_xa.c)
target_link_libraries(test_xa PRIVATE psx_xa)
add_test(NAME psx_xa COMMAND test_xa)
