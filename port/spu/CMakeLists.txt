# FutureTankSR: the SPU, libspu and libsnd (port/spu/README.md).  A part of
# the port's build (port/CMakeLists.txt adds it), or built on its own for
# its tests: cmake -S port/spu -B build/spu && cmake --build build/spu &&
# ctest --test-dir build/spu
cmake_minimum_required(VERSION 3.16)
project(psx_spu C)

set(SR_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)

# on its own: the port's definitions (the top-level build sets its own)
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

find_library(MATH_LIBRARY m)

# the SPU itself, nothing of the game
add_library(psx_spu_core STATIC spu.c resample.c)
target_include_directories(psx_spu_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
if(MATH_LIBRARY)
    target_link_libraries(psx_spu_core PUBLIC ${MATH_LIBRARY})
endif()

# libspu and libsnd over it, with the game's headers
add_library(psx_spu STATIC libspu.c libsnd.c)
target_include_directories(psx_spu PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${SR_ROOT}/include)
target_link_libraries(psx_spu PUBLIC psx_spu_core)

# the replay test's tool: an emulator's recording (tools/src/psx_run.c,
# $PSX_RUN_SPULOG) against the SPU (make spu-check)
add_executable(spu_replay tools/spu_replay.c)
target_link_libraries(spu_replay PRIVATE psx_spu_core)

# the library replay test's: the game's calls from a recording made again
# through libsnd and libspu (make snd-check)
add_executable(snd_replay tools/snd_replay.c)
target_link_libraries(snd_replay PRIVATE psx_spu)

# disc-free tests: the Gaussian table, decoding, key-on, an envelope,
# registers, libspu's initialisation
add_executable(test_spu tests/test_spu.c)
target_link_libraries(test_spu PRIVATE psx_spu)
add_test(NAME psx_spu COMMAND test_spu)
