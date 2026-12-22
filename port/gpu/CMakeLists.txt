# FutureTankSR: the GPU and libgpu (port/gpu/README.md).  A part of the
# port's build (port/CMakeLists.txt adds it), or built on its own for its
# tests: cmake -S port/gpu -B build/gpu && cmake --build build/gpu &&
# ctest --test-dir build/gpu
cmake_minimum_required(VERSION 3.16)
project(psx_gpu C)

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

# the GPU itself: front end and software renderer, nothing of the game
add_library(psx_gpu_core STATIC gpu.c gpu_soft.c prof.c texpack.c)
target_include_directories(psx_gpu_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
if(WIN32 AND NOT CMAKE_C_COMPILER_TARGET MATCHES "windows-gnu$")
    # prof.c's clock_gettime is winpthreads' on MinGW (not zig's: its own
    # runtime has it), for the tests and tools as for the port
    target_link_libraries(psx_gpu_core PUBLIC -l:libwinpthread.a)
endif()

# libgpu over it, with the game's headers
add_library(psx_gpu STATIC libgpu.c)
target_include_directories(psx_gpu PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${SR_ROOT}/include)
target_link_libraries(psx_gpu PUBLIC psx_gpu_core)
# primitives are reached through P_TAG and the game's own types alike, as
# the PlayStation code always did: the port needs this for all of its C
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(psx_gpu PUBLIC -fno-strict-aliasing)
endif()

# the replay test's tool: an emulator's recording (tools/src/psx_run.c,
# $PSX_RUN_GPULOG) against the software renderer
add_executable(gpu_replay tools/gpu_replay.c)
target_link_libraries(gpu_replay PRIVATE psx_gpu_core)

# the GL renderer (gpu_gl.h): OpenGL 3.3 core / ES 3.0 (gl_api.h), and its
# check against the software renderer (gl_replay, make gl-check), which
# takes its offscreen context from SDL2.  Its functions: libepoxy's; on
# macOS OpenGL.framework's own (4.1 core, no libepoxy); in WebAssembly
# WebGL 2's through emscripten's GLES3 headers.  None with PORT_GL off (the
# cross builds: port/tools/cross-zig.cmake)
set(GL_SRCS gpu_gl.c gl_wide.c gl_precise.c gl_text.c text_fit.c gl_pack.c gl_hud.c hud_trace.c)
if(DEFINED PORT_GL AND NOT PORT_GL)
    # (no GL renderer)
elseif(EMSCRIPTEN)
    add_library(psx_gpu_gl STATIC ${GL_SRCS})
    target_include_directories(psx_gpu_gl PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(psx_gpu_gl PUBLIC psx_gpu_core m)
elseif(APPLE)
    add_library(psx_gpu_gl STATIC ${GL_SRCS})
    target_include_directories(psx_gpu_gl PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_definitions(psx_gpu_gl PUBLIC GL_SILENCE_DEPRECATION)
    target_link_libraries(psx_gpu_gl PUBLIC psx_gpu_core "-framework OpenGL")
else()
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(EPOXY IMPORTED_TARGET epoxy)
        pkg_check_modules(GLR_SDL2 IMPORTED_TARGET sdl2)
    endif()
    if(EPOXY_FOUND)
        # (gl_text.c, text_fit.c: --hd-text, with port/third_party/stb's stb_truetype)
        add_library(psx_gpu_gl STATIC ${GL_SRCS})
        target_include_directories(psx_gpu_gl PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
        if(PORT_STATIC)
            # libepoxy's static library, linked in (PORT_STATIC, port/CMakeLists.txt;
            # its declarations extern, not dllimport)
            find_library(EPOXY_STATIC_LIBRARY NAMES libepoxy.a HINTS ${EPOXY_LIBRARY_DIRS} REQUIRED)
            target_include_directories(psx_gpu_gl PUBLIC ${EPOXY_INCLUDE_DIRS})
            target_compile_definitions(psx_gpu_gl PUBLIC EPOXY_PUBLIC=extern)
            target_link_libraries(psx_gpu_gl PUBLIC psx_gpu_core ${EPOXY_STATIC_LIBRARY} m)
        else()
            target_link_libraries(psx_gpu_gl PUBLIC psx_gpu_core PkgConfig::EPOXY m)
        endif()
        if(GLR_SDL2_FOUND AND NOT WIN32)
            add_executable(gl_replay tools/gl_replay.c)
            target_link_libraries(gl_replay PRIVATE psx_gpu_gl PkgConfig::GLR_SDL2)
            # a screen's copy at every scale (skipped without OpenGL)
            add_executable(test_gl_copy tests/test_gl_copy.c)
            target_link_libraries(test_gl_copy PRIVATE psx_gpu_gl PkgConfig::GLR_SDL2)
            add_test(NAME psx_gl_copy COMMAND test_gl_copy)
            set_tests_properties(psx_gl_copy PROPERTIES SKIP_RETURN_CODE 77)
        endif()
    endif()
endif()

# disc-free tests: the rasteriser's rules and libgpu's ordering tables
add_executable(test_gpu tests/test_gpu.c)
target_link_libraries(test_gpu PRIVATE psx_gpu)
add_test(NAME psx_gpu COMMAND test_gpu)
# (WebAssembly: a stack as large as Linux's, for the test's picture; the
# default 64 KiB overruns into the data)
if(EMSCRIPTEN)
    target_link_options(test_gpu PRIVATE -sSTACK_SIZE=8MB)
endif()
