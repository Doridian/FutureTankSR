# FutureTankSR, a port of Steel Reign (Chantemar Creations / Sony, 1997)
# built from this decompilation.  See docs/PORT.md.
#
# Needs the version's extract and build (make VERSION=us extract && make
# VERSION=us: port/tools/exe_data.py reads the link's symbols and the
# executable), then
#   cmake -S port -B build/port -G Ninja -DCMAKE_C_COMPILER=clang
#   cmake --build build/port
#   build/port/futuretanksr "disc/us/Steel Reign (USA).cue"
#
# The game's C (src/), the port's Psy-Q libraries (port/psyq, port/gte,
# port/gpu) and the host (port/host) are compiled as ordinary C by the
# host's compiler, in the host's byte order and pointer size, into one
# program.
cmake_minimum_required(VERSION 3.20)
project(futuretanksr C)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "the build type" FORCE)
endif()

set(PORT_VERSION us CACHE STRING "the version to build: us or eu")
set_property(CACHE PORT_VERSION PROPERTY STRINGS us eu)
if(NOT PORT_VERSION MATCHES "^(us|eu)$")
    message(FATAL_ERROR "PORT_VERSION is us or eu, not ${PORT_VERSION}")
endif()
string(TOUPPER "VERSION_${PORT_VERSION}" PORT_VERSION_DEFINE)
option(PORT_SDL "a window and input (SDL2); off: headless only" ON)
option(PORT_GL "the OpenGL renderer (--renderer gl: libepoxy, with PORT_SDL)" ON)
option(PORT_SANITIZE "AddressSanitizer and UndefinedBehaviorSanitizer, for the game and the host" OFF)
option(PORT_STATE_SECTIONS "the game's variables in sections of their own, for --state-log (port/host/state.c)" OFF)

get_filename_component(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
set(GEN ${CMAKE_CURRENT_BINARY_DIR}/gen)
file(MAKE_DIRECTORY ${GEN}/tu)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

if(NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "the port needs clang (port/tools/exe_data.py reads the C through clang's AST)")
endif()
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(WARNING "a host with ${CMAKE_SIZEOF_VOID_P}-byte pointers: the port is written for 64-bit (LP64) hosts first")
endif()

# the extract this build reads (asm/, assets/, build/<v>/: one version at a time)
if(NOT EXISTS ${ROOT}/.version)
    message(FATAL_ERROR "no extract: make VERSION=${PORT_VERSION} extract && make VERSION=${PORT_VERSION} first")
endif()
file(READ ${ROOT}/.version EXTRACTED)
string(STRIP "${EXTRACTED}" EXTRACTED)
if(NOT EXTRACTED STREQUAL PORT_VERSION)
    message(FATAL_ERROR "the tree is extracted for ${EXTRACTED}, not ${PORT_VERSION}")
endif()
set(PSX_ELF ${ROOT}/build/${PORT_VERSION}/sr.${PORT_VERSION}.elf)
if(NOT EXISTS ${PSX_ELF})
    message(FATAL_ERROR "no ${PSX_ELF}: make VERSION=${PORT_VERSION} first (the port takes where the "
        "executable has its data from the link)")
endif()

# ---- the game's C: each src/<object>.c through gen/tu/<object>.c, which
# adds the executable's data the C declares and no C defines yet, and the
# table of where its bytes are (docs/PORT.md, "The executable's data") ----
file(GLOB GAME_SRCS CONFIGURE_DEPENDS ${ROOT}/src/*.c)
file(GLOB_RECURSE GAME_HEADERS CONFIGURE_DEPENDS ${ROOT}/include/*.h)
set(GAME_TUS)
foreach(src ${GAME_SRCS})
    get_filename_component(name ${src} NAME)
    list(APPEND GAME_TUS ${GEN}/tu/${name})
endforeach()
find_program(NM NAMES llvm-nm nm REQUIRED)
add_custom_command(
    OUTPUT ${GAME_TUS} ${GEN}/exe_fill.c ${GEN}/port_aliases.h
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/exe_data.py --root ${ROOT}
        --version ${PORT_VERSION} --gen ${GEN} --clang ${CMAKE_C_COMPILER} --nm ${NM}
        --port-include ${CMAKE_CURRENT_SOURCE_DIR}/include --port-include ${CMAKE_CURRENT_SOURCE_DIR}/gte
    DEPENDS ${GAME_SRCS} ${GAME_HEADERS} ${PSX_ELF} ${CMAKE_CURRENT_SOURCE_DIR}/tools/exe_data.py
        ${CMAKE_CURRENT_SOURCE_DIR}/gte/gte_macros.h
    COMMENT "port/tools/exe_data.py: the executable's data the C declares"
    VERBATIM)

# for everything: the version, the host's C
set(PORT_DEFS TARGET_PC ${PORT_VERSION_DEFINE}=1 PORT_VERSION_NAME="${PORT_VERSION}")
# (locals start zeroed; PORT_AUTO_VAR_INIT=pattern shows whether anything reads one unset)
set(PORT_AUTO_VAR_INIT zero CACHE STRING "-ftrivial-auto-var-init=: zero, pattern or uninitialized")
set(PORT_C_FLAGS -fsigned-char -fno-strict-aliasing -fwrapv -ffp-contract=off -fno-common
    -ftrivial-auto-var-init=${PORT_AUTO_VAR_INIT})
if(PORT_SANITIZE)
    # (not alignment: the game's heap, D_8010304C, hands out 4-byte-aligned words, as
    # on the PlayStation, and x86-64 and WebAssembly read those fine)
    list(APPEND PORT_C_FLAGS -fsanitize=address,undefined -fno-sanitize=alignment -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()
if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86|i[3-6]86|AMD64")
    list(APPEND PORT_C_FLAGS -msse2 -mfpmath=sse)
endif()

# the game's C: as written for GCC 2.7.2 (gnu89), its near misses' C too
# (NON_MATCHING: functionally the same as their asm), warnings for what a
# host must not get wrong (pointers as integers, a missing prototype)
add_library(sr_game OBJECT ${GAME_TUS})
target_compile_definitions(sr_game PRIVATE ${PORT_DEFS} NON_MATCHING PORT_ALIASES)
target_include_directories(sr_game PRIVATE ${ROOT}/include ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/gte)
target_compile_options(sr_game PRIVATE -std=gnu89 ${PORT_C_FLAGS} -include ${GEN}/port_aliases.h
    -Wall -Wno-unused -Wno-missing-braces -Wno-uninitialized -Wno-sometimes-uninitialized
    -Wno-parentheses -Wno-pointer-sign -Wno-incompatible-pointer-types-discards-qualifiers
    -Wno-deprecated-non-prototype -Wno-visibility -Wno-tautological-compare -Wno-array-bounds
    -Wno-return-type
    -Werror=incompatible-pointer-types -Werror=int-conversion -Werror=implicit-function-declaration
    -Werror=pointer-to-int-cast -Werror=int-to-pointer-cast
    -Wno-error=incompatible-pointer-types-discards-qualifiers)
# --state-log's build: the game's variables apart from the host's (their
# layout differs from the default build's)
if(PORT_STATE_SECTIONS)
    target_compile_options(sr_game PRIVATE "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/include/game_sections.h")
endif()

# ---- the Psy-Q libraries the game calls (port/psyq, port/gte, port/gpu) ----
# the headers they need (include/, port/include, the version): sr_psyq_headers
add_library(sr_psyq_headers INTERFACE)
target_compile_definitions(sr_psyq_headers INTERFACE ${PORT_DEFS})
target_include_directories(sr_psyq_headers INTERFACE ${ROOT}/include ${CMAKE_CURRENT_SOURCE_DIR}/include)
set(PSYQ_SRCS
    psyq/libapi.c psyq/libetc.c psyq/libcd.c psyq/libcd_stream.c psyq/libcard.c psyq/bu.c
    psyq/libc.c psyq/unnamed.c)
set(PSYQ_LIBS)
# the GTE, its macros' functions and LIBGTE (port/gte/README.md)
add_subdirectory(gte)
target_link_libraries(psx_gte PUBLIC sr_psyq_headers)
list(APPEND PSYQ_LIBS psx_gte)
# the GPU and libgpu (port/gpu/README.md): the software renderer, the
# host's picture (libgpu_port.h)
add_subdirectory(gpu)
target_link_libraries(psx_gpu PUBLIC sr_psyq_headers)
list(APPEND PSYQ_LIBS psx_gpu)
# the SPU, libspu and libsnd (port/spu/README.md)
add_subdirectory(spu)
target_link_libraries(psx_spu PUBLIC sr_psyq_headers)
list(APPEND PSYQ_LIBS psx_spu)
# the MDEC, libpress and the .STR demuxer (port/mdec/README.md)
add_subdirectory(mdec)
target_link_libraries(psx_mdec PUBLIC sr_psyq_headers)
list(APPEND PSYQ_LIBS psx_mdec)
# the CD's audio, XA-ADPCM and CD-DA (port/xa/README.md)
add_subdirectory(xa)
list(APPEND PSYQ_LIBS psx_xa)
add_library(sr_psyq STATIC ${PSYQ_SRCS})
# libcd's drive and ring: the demuxer, the CD audio
target_link_libraries(sr_psyq PUBLIC sr_psyq_headers psx_mdec_core psx_xa)
target_compile_options(sr_psyq PRIVATE -std=gnu11 ${PORT_C_FLAGS} -Wall -Wextra -Wno-unused-parameter)

# ---- the host ----
# --hd-text's built-in font (host/hdtext.c; SIL OFL 1.1, port/fonts/OFL.txt,
# docs/FONTS.md)
set(HDTEXT_FONT ${CMAKE_CURRENT_SOURCE_DIR}/fonts/Rajdhani-Bold.ttf)
add_custom_command(OUTPUT ${GEN}/hdtext_font.c
    COMMAND ${CMAKE_COMMAND} -DIN=${HDTEXT_FONT} -DOUT=${GEN}/hdtext_font.c
            -DNAME=hdtext_builtin_ttf -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/embed.cmake
    DEPENDS ${HDTEXT_FONT} ${CMAKE_CURRENT_SOURCE_DIR}/tools/embed.cmake
    COMMENT "port/tools/embed.cmake: --hd-text's font"
    VERBATIM)
add_executable(futuretanksr
    host/main.c host/disc.c host/exefill.c host/video.c host/video_gl.c host/input.c host/audio.c host/timing.c
    host/cards.c host/wide.c host/state.c host/hdtext.c host/interp.c ${GEN}/hdtext_font.c
    ${GEN}/exe_fill.c
    $<TARGET_OBJECTS:sr_game>)
target_compile_definitions(futuretanksr PRIVATE ${PORT_DEFS})
target_include_directories(futuretanksr PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/host ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/gte ${CMAKE_CURRENT_SOURCE_DIR}/gpu ${CMAKE_CURRENT_SOURCE_DIR}/spu)
target_compile_options(futuretanksr PRIVATE -std=gnu11 ${PORT_C_FLAGS} -Wall -Wextra -Wno-unused-parameter)
# hdtext.c reads the game's font tables through the game's headers
set_source_files_properties(host/hdtext.c host/interp.c PROPERTIES INCLUDE_DIRECTORIES ${ROOT}/include)
# the game's C and the libraries call each other both ways
target_link_libraries(futuretanksr PRIVATE -Wl,--start-group sr_psyq ${PSYQ_LIBS} -Wl,--end-group)
# the port's run against an emulator's, frame by frame (make port-check,
# port/tools/port_check.c)
add_executable(port_check tools/port_check.c)
target_link_libraries(port_check PRIVATE psx_gpu_core)

if(PORT_SDL)
    find_package(SDL2 REQUIRED)
    target_compile_definitions(futuretanksr PRIVATE PORT_HAVE_SDL)
    if(TARGET SDL2::SDL2)
        target_link_libraries(futuretanksr PRIVATE SDL2::SDL2)
    else()
        target_include_directories(futuretanksr PRIVATE ${SDL2_INCLUDE_DIRS})
        target_link_libraries(futuretanksr PRIVATE ${SDL2_LIBRARIES})
    endif()
    # the GL renderer (port/gpu/gpu_gl.c), its context from SDL
    if(PORT_GL)
        if(NOT TARGET psx_gpu_gl)
            message(FATAL_ERROR "PORT_GL needs libepoxy (pkg-config epoxy); -DPORT_GL=OFF builds without it")
        endif()
        target_compile_definitions(futuretanksr PRIVATE PORT_HAVE_GL)
        target_link_libraries(futuretanksr PRIVATE psx_gpu_gl)
    endif()
endif()
