# FutureTankSR: the MDEC, libpress and the .STR demuxer
# (port/mdec/README.md).  A part of the port's build (port/CMakeLists.txt
# adds it), or built on its own for its tests: cmake -S port/mdec -B
# build/mdec && cmake --build build/mdec && ctest --test-dir build/mdec
cmake_minimum_required(VERSION 3.16)
project(psx_mdec C)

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

# the hardware and the CPU's side of it, nothing of the game: the MDEC,
# DecDCTvlc's decoder, the .STR demuxer
add_library(psx_mdec_core STATIC mdec.c vlc.c str.c)
target_include_directories(psx_mdec_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
find_library(PSX_MDEC_LIBM m)
if(PSX_MDEC_LIBM)
    target_link_libraries(psx_mdec_core PUBLIC ${PSX_MDEC_LIBM})
endif()

# libpress over it, with the game's headers
add_library(psx_mdec STATIC libpress.c)
target_include_directories(psx_mdec PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${SR_ROOT}/include)
target_link_libraries(psx_mdec PUBLIC psx_mdec_core)

# disc-free tests: the MDEC's arithmetic, DecDCTvlc and the demuxer on
# synthetic data, libpress's transfers
add_executable(test_mdec tests/test_mdec.c)
target_link_libraries(test_mdec PRIVATE psx_mdec)
add_test(NAME psx_mdec COMMAND test_mdec)
