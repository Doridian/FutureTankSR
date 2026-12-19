# FutureTankSR, a port of Steel Reign (Chantemar Creations / Sony, 1997)
# built from this decompilation.  See docs/PORT.md.
#
# Reads the version's extract and build (make VERSION=us extract && make
# VERSION=us: port/tools/exe_data.py reads the link's symbols and the
# executable) or, without them, the snapshot of what it reads there
# (port/snapshot/<v>, PORT_SNAPSHOT; docs/PORT.md, "The snapshot"):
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
    # (WebAssembly: Release, as DWARF limits what wasm-opt does)
    if(EMSCRIPTEN)
        set(CMAKE_BUILD_TYPE Release CACHE STRING "the build type" FORCE)
    else()
        set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "the build type" FORCE)
    endif()
endif()

set(PORT_VERSION us CACHE STRING "the version to build: us or eu")
set_property(CACHE PORT_VERSION PROPERTY STRINGS us eu)
if(NOT PORT_VERSION MATCHES "^(us|eu)$")
    message(FATAL_ERROR "PORT_VERSION is us or eu, not ${PORT_VERSION}")
endif()
string(TOUPPER "VERSION_${PORT_VERSION}" PORT_VERSION_DEFINE)
option(PORT_SDL "a window and input (SDL2); off: headless only" ON)
# WebAssembly (emcmake cmake ...; docs/PORT.md, "WebAssembly"): node, headless
# for the tests (node's files, no SDL), or web, the page (port/web/shell.html:
# SDL2's canvas, WebGL 2, the disc and the cards in the browser's storage)
# The page's TypeScript (port/web/*.ts, host/web_lib.ts and audio_lib.ts,
# net/web/rtc_web.ts; docs/PORT.md, "WebAssembly"): tsc, installed once with
# `npm ci` in the repository's root
macro(port_find_tsc)
    find_program(PORT_TSC tsc HINTS ${CMAKE_CURRENT_SOURCE_DIR}/../node_modules/.bin
        DOC "The TypeScript compiler (npm ci in the repository's root)")
    if(NOT PORT_TSC)
        message(FATAL_ERROR "The page's TypeScript needs tsc: run `npm ci` in the repository's root "
            "(${CMAKE_CURRENT_SOURCE_DIR}/..), then configure again")
    endif()
endmacro()
if(EMSCRIPTEN)
    set(PORT_WASM_TARGET node CACHE STRING "the WebAssembly build's host: node or web")
    set_property(CACHE PORT_WASM_TARGET PROPERTY STRINGS node web)
    if(NOT PORT_WASM_TARGET MATCHES "^(node|web)$")
        message(FATAL_ERROR "PORT_WASM_TARGET is node or web, not ${PORT_WASM_TARGET}")
    endif()
    if(PORT_WASM_TARGET STREQUAL "node")
        set(PORT_SDL OFF CACHE BOOL "" FORCE)
    else()
        set(PORT_SDL ON CACHE BOOL "" FORCE)
    endif()
endif()
option(PORT_GL "the OpenGL renderer (--renderer gl: libepoxy, macOS's framework, with PORT_SDL)" ON)
# SDL2 and libepoxy linked into the executable, which is then one file (the
# default on Windows, where there is no system SDL2: docs/PORT.md, "Windows")
option(PORT_STATIC "SDL2 and libepoxy linked statically" ${WIN32})
# the release, a tag's name (v1.2.3), for --help (CI: on a tag; docs/PORT.md,
# "Packages")
set(PORT_RELEASE "" CACHE STRING "the release's tag (v1.2.3), or empty")
if(PORT_RELEASE AND NOT PORT_RELEASE MATCHES "^v[0-9][0-9A-Za-z.+-]*$")
    message(FATAL_ERROR "PORT_RELEASE is a tag's name (v1.2.3), not ${PORT_RELEASE}")
endif()
option(PORT_SANITIZE "AddressSanitizer and UndefinedBehaviorSanitizer, for the game and the host" OFF)
option(PORT_STATE_SECTIONS "the game's variables in sections of their own, for --state-log (port/host/state.c)" OFF)
option(PORT_ROLLBACK "the game on a fiber, snapshots of its state and the libraries' (port/host/rollback.c; WebAssembly: with Asyncify)" OFF)

get_filename_component(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
set(GEN ${CMAKE_CURRENT_BINARY_DIR}/gen)
file(MAKE_DIRECTORY ${GEN}/tu)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

if(NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "the port needs clang (port/tools/exe_data.py reads the C through clang's AST)")
endif()
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8 AND NOT EMSCRIPTEN)
    message(WARNING "a host with ${CMAKE_SIZEOF_VOID_P}-byte pointers: the port is written for 64-bit (LP64) hosts first")
endif()

# what exe_data.py reads: the extract (asm/, assets/, build/<v>/: one version
# at a time) and the PlayStation build's link, or the snapshot of what it
# reads there (port/snapshot/<v>: the link's symbols and facts about the
# executable's bytes, none of them; docs/PORT.md, "The snapshot").  AUTO:
# the extract when the tree is extracted and built for this version, else
# the snapshot.
set(PORT_SNAPSHOT AUTO CACHE STRING "build from port/snapshot/<v> in place of the extract: AUTO, ON or OFF")
set_property(CACHE PORT_SNAPSHOT PROPERTY STRINGS AUTO ON OFF)
if(NOT PORT_SNAPSHOT MATCHES "^(AUTO|ON|OFF)$")
    message(FATAL_ERROR "PORT_SNAPSHOT is AUTO, ON or OFF, not ${PORT_SNAPSHOT}")
endif()
set(EXTRACTED "")
if(EXISTS ${ROOT}/.version)
    file(READ ${ROOT}/.version EXTRACTED)
    string(STRIP "${EXTRACTED}" EXTRACTED)
endif()
set(PSX_ELF ${ROOT}/build/${PORT_VERSION}/sr.${PORT_VERSION}.elf)
set(SNAPSHOT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/snapshot/${PORT_VERSION})
set(USE_SNAPSHOT ${PORT_SNAPSHOT})
if(PORT_SNAPSHOT STREQUAL "AUTO")
    if(EXTRACTED STREQUAL PORT_VERSION AND EXISTS ${PSX_ELF})
        set(USE_SNAPSHOT OFF)
    else()
        set(USE_SNAPSHOT ON)
    endif()
endif()
if(USE_SNAPSHOT)
    if(NOT EXISTS ${SNAPSHOT_DIR}/symbols.txt OR NOT EXISTS ${SNAPSHOT_DIR}/exe.json)
        message(FATAL_ERROR "no snapshot in ${SNAPSHOT_DIR}: make VERSION=${PORT_VERSION} extract && make "
            "VERSION=${PORT_VERSION} first (or make VERSION=${PORT_VERSION} port-snapshot)")
    endif()
    message(STATUS "the executable's data: from the snapshot (port/snapshot/${PORT_VERSION})")
    set(EXE_DATA_INPUT --snapshot ${SNAPSHOT_DIR} --strict)
    set(EXE_DATA_DEPENDS ${SNAPSHOT_DIR}/symbols.txt ${SNAPSHOT_DIR}/exe.json)
else()
    if(NOT EXTRACTED)
        message(FATAL_ERROR "no extract: make VERSION=${PORT_VERSION} extract && make VERSION=${PORT_VERSION} first")
    endif()
    if(NOT EXTRACTED STREQUAL PORT_VERSION)
        message(FATAL_ERROR "the tree is extracted for ${EXTRACTED}, not ${PORT_VERSION}")
    endif()
    if(NOT EXISTS ${PSX_ELF})
        message(FATAL_ERROR "no ${PSX_ELF}: make VERSION=${PORT_VERSION} first (the port takes where the "
            "executable has its data from the link)")
    endif()
    message(STATUS "the executable's data: from the extract and build/${PORT_VERSION}")
    find_program(NM NAMES llvm-nm nm REQUIRED)
    set(EXE_DATA_INPUT --nm ${NM})
    set(EXE_DATA_DEPENDS ${PSX_ELF})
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
# (the clang that reads the C: the compiler, unless a cross toolchain names
# the host's and the target's triple, port/tools/cross-zig.cmake)
set(PORT_AST_CLANG ${CMAKE_C_COMPILER} CACHE FILEPATH "the clang exe_data.py reads the C with")
set(PORT_AST_TARGET "" CACHE STRING "the host's triple for exe_data.py's layouts, when it isn't PORT_AST_CLANG's default")
set(PORT_AST_HOST_CLANG "" CACHE FILEPATH "the clang that reads the C as the host's, when it isn't PORT_AST_CLANG (the target's libc headers)")
set(EXE_DATA_TARGET)
if(PORT_AST_TARGET)
    set(EXE_DATA_TARGET --host-target ${PORT_AST_TARGET})
endif()
set(GAME_VARS_CLANG ${PORT_AST_CLANG})
if(PORT_AST_HOST_CLANG)
    list(APPEND EXE_DATA_TARGET --host-clang ${PORT_AST_HOST_CLANG})
    set(GAME_VARS_CLANG ${PORT_AST_HOST_CLANG})
endif()
# (macOS: the SDK CMake gives its own compiles, for the clang exe_data.py runs)
set(EXE_DATA_ENV)
if(APPLE AND IS_ABSOLUTE "${CMAKE_OSX_SYSROOT}")
    set(EXE_DATA_ENV ${CMAKE_COMMAND} -E env SDKROOT=${CMAKE_OSX_SYSROOT})
endif()
add_custom_command(
    OUTPUT ${GAME_TUS} ${GEN}/exe_fill.c ${GEN}/byteorder.c ${GEN}/digest.c ${GEN}/port_aliases.h
    COMMAND ${EXE_DATA_ENV} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/exe_data.py --root ${ROOT}
        --version ${PORT_VERSION} --gen ${GEN} --clang ${PORT_AST_CLANG} ${EXE_DATA_TARGET} ${EXE_DATA_INPUT}
        --port-include ${CMAKE_CURRENT_SOURCE_DIR}/include --port-include ${CMAKE_CURRENT_SOURCE_DIR}/gte
    DEPENDS ${GAME_SRCS} ${GAME_HEADERS} ${EXE_DATA_DEPENDS} ${CMAKE_CURRENT_SOURCE_DIR}/tools/exe_data.py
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
    # (alignment too: the game's heap, D_8010304C, hands out 8-byte-aligned blocks on
    # the port, game/heap.h's heap_words_pc)
    list(APPEND PORT_C_FLAGS -fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()
if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86|i[3-6]86|AMD64" AND NOT EMSCRIPTEN)
    list(APPEND PORT_C_FLAGS -msse2 -mfpmath=sse)
endif()

# the game's C: as written for GCC 2.7.2 (gnu89), its near misses' C too
# (NON_MATCHING: functionally the same as their asm), warnings for what a
# host must not get wrong (pointers as integers, a missing prototype)
# each through gen/vars/<object>.c, which adds the table of every variable
# it defines (port/tools/game_vars.py: the host takes and gives back the
# game's whole state, port/host/gamevars.c)
set(GAME_VARS_TUS)
# (the clang exe_data.py reads the C with, and its target: above)
set(GAME_VARS_TARGET)
if(PORT_AST_TARGET)
    set(GAME_VARS_TARGET --flag=--target=${PORT_AST_TARGET})
endif()
foreach(tu ${GAME_TUS})
    get_filename_component(name ${tu} NAME)
    list(APPEND GAME_VARS_TUS ${GEN}/vars/${name})
endforeach()
add_custom_command(
    OUTPUT ${GAME_VARS_TUS} ${GEN}/game_vars.c
    COMMAND ${EXE_DATA_ENV} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/game_vars.py --gen ${GEN}
        --clang ${GAME_VARS_CLANG} ${GAME_VARS_TARGET} --flag=-std=gnu89 --flag=-fsigned-char --flag=-DTARGET_PC
        --flag=-D${PORT_VERSION_DEFINE}=1 --flag=-DNON_MATCHING --flag=-DPORT_ALIASES
        --flag=-I${ROOT}/include --flag=-I${CMAKE_CURRENT_SOURCE_DIR}/include
        --flag=-I${CMAKE_CURRENT_SOURCE_DIR}/gte --flag=-include --flag=${GEN}/port_aliases.h
        ${GAME_TUS}
    DEPENDS ${GAME_TUS} ${GEN}/port_aliases.h ${CMAKE_CURRENT_SOURCE_DIR}/tools/game_vars.py
    COMMENT "port/tools/game_vars.py: the game's variables"
    VERBATIM)
add_library(sr_game OBJECT ${GAME_VARS_TUS})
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
# rollback's build: the libraries' variables in sections of their own
# (port/include/lib_sections.h; libgpu.c, not the renderers: what is only
# drawn isn't the game's state)
if(PORT_ROLLBACK)
    # (and their heap, an arena there: port/psyq/lib_heap.c)
    add_library(sr_lib_heap STATIC psyq/lib_heap.c)
    target_compile_definitions(sr_lib_heap PRIVATE PORT_ROLLBACK)
    foreach(t sr_psyq psx_gte psx_gpu psx_spu psx_spu_core psx_mdec psx_mdec_core psx_xa)
        target_compile_options(${t} PRIVATE "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/include/lib_sections.h")
        target_compile_definitions(${t} PRIVATE PORT_ROLLBACK)
        target_link_libraries(${t} PUBLIC sr_lib_heap)
    endforeach()
    # (WebAssembly's backend ignores the pragma: tools/wasm_sections.py gives
    # each of its variables the section, through LLVM's IR)
    if(EMSCRIPTEN)
        foreach(t sr_lib_heap sr_psyq psx_gte psx_gpu psx_spu psx_spu_core psx_mdec psx_mdec_core psx_xa)
            set_target_properties(${t} PROPERTIES C_COMPILER_LAUNCHER
                "${Python3_EXECUTABLE};${CMAKE_CURRENT_SOURCE_DIR}/tools/wasm_sections.py")
        endforeach()
    endif()
endif()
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
    host/cards.c host/menu.c host/discfind.c host/wide.c host/state.c host/intro.c host/distance.c host/gamevars.c host/hdtext.c host/hdhud.c
    host/interp.c host/precise.c host/byteorder.c host/digest.c host/views.c host/netplay.c host/rollback.c host/rb_ctx.c
    ${GEN}/hdtext_font.c
    net/session.c net/json.c net/rtc.c net/nice_detach.c
    host/pack.c host/pack_zip.c host/pack_yaml.c host/pack_stb.c host/mods.c
    ${GEN}/exe_fill.c ${GEN}/byteorder.c ${GEN}/digest.c ${GEN}/game_vars.c
    $<TARGET_OBJECTS:sr_game>)
target_compile_definitions(futuretanksr PRIVATE ${PORT_DEFS})
if(PORT_ROLLBACK)
    target_compile_definitions(futuretanksr PRIVATE PORT_ROLLBACK)
endif()
target_include_directories(futuretanksr PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/host ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/gte ${CMAKE_CURRENT_SOURCE_DIR}/gpu ${CMAKE_CURRENT_SOURCE_DIR}/spu)
target_compile_options(futuretanksr PRIVATE -std=gnu11 ${PORT_C_FLAGS} -Wall -Wextra -Wno-unused-parameter)
# hdtext.c and hdhud.c read the game's fonts and images through the game's headers
set_source_files_properties(host/hdtext.c host/hdhud.c host/interp.c host/precise.c PROPERTIES INCLUDE_DIRECTORIES ${ROOT}/include)
# distance.c calls the game's drawing functions, with its names for parts of others
set_source_files_properties(host/distance.c host/views.c host/netplay.c PROPERTIES INCLUDE_DIRECTORIES ${ROOT}/include
    COMPILE_OPTIONS "-include;${GEN}/port_aliases.h" OBJECT_DEPENDS ${GEN}/port_aliases.h)
# the game's C and the libraries call each other both ways (Apple's ld
# searches every archive again by itself, and has no --start-group)
if(APPLE)
    target_link_libraries(futuretanksr PRIVATE sr_psyq ${PSYQ_LIBS})
else()
    target_link_libraries(futuretanksr PRIVATE -Wl,--start-group sr_psyq ${PSYQ_LIBS} -Wl,--end-group)
endif()
if(PORT_RELEASE)
    set_property(SOURCE host/main.c APPEND PROPERTY COMPILE_DEFINITIONS PORT_RELEASE_NAME="${PORT_RELEASE}")
endif()
if(WIN32)
    # Windows (docs/PORT.md, "Windows"): host/win32.c (the console, the
    # card's replacement, the data directory); one file, nothing of MinGW's
    # runtime as a DLL (clock_gettime and nanosleep are winpthreads',
    # linked in); no link time in the headers, so a build is the same file
    # every time
    target_sources(futuretanksr PRIVATE host/win32.c)
    target_link_options(futuretanksr PRIVATE -static)
    if(NOT CMAKE_C_COMPILER_TARGET MATCHES "windows-gnu$")
        # (not zig's: its MinGW has them in its own runtime, and its linker
        # no --no-insert-timestamp)
        target_link_options(futuretanksr PRIVATE -Wl,--no-insert-timestamp)
        target_link_libraries(futuretanksr PRIVATE -l:libwinpthread.a)
    endif()
    target_link_libraries(futuretanksr PRIVATE comdlg32)
endif()
# the port's run against an emulator's, frame by frame (make port-check,
# port/tools/port_check.c)
add_executable(port_check tools/port_check.c)
target_link_libraries(port_check PRIVATE psx_gpu_core)

if(PORT_SDL)
    target_compile_definitions(futuretanksr PRIVATE PORT_HAVE_SDL)
    if(EMSCRIPTEN)
        # (emscripten's SDL2 port: -sUSE_SDL=2, below)
    else()
        find_package(SDL2 REQUIRED)
        if(PORT_STATIC)
            if(NOT TARGET SDL2::SDL2-static)
                message(FATAL_ERROR "PORT_STATIC needs SDL2's static library (SDL2::SDL2-static)")
            endif()
            target_link_libraries(futuretanksr PRIVATE SDL2::SDL2-static)
        elseif(TARGET SDL2::SDL2)
            target_link_libraries(futuretanksr PRIVATE SDL2::SDL2)
        else()
            target_include_directories(futuretanksr PRIVATE ${SDL2_INCLUDE_DIRS})
            target_link_libraries(futuretanksr PRIVATE ${SDL2_LIBRARIES})
        endif()
    endif()
    # the GL renderer (port/gpu/gpu_gl.c), its context from SDL
    if(PORT_GL)
        if(NOT TARGET psx_gpu_gl)
            message(FATAL_ERROR "PORT_GL needs libepoxy (pkg-config epoxy; on macOS the system's OpenGL); -DPORT_GL=OFF builds without it")
        endif()
        target_compile_definitions(futuretanksr PRIVATE PORT_HAVE_GL)
        target_link_libraries(futuretanksr PRIVATE psx_gpu_gl)
    endif()
endif()

# ---- WebAssembly (docs/PORT.md, "WebAssembly") ----
if(EMSCRIPTEN)
    # host/web.c: the page's side (the disc from the browser's storage, the
    # frame's wait for the display, the cards synced to IndexedDB).  -O2 at
    # the link too: without it emcc runs no wasm-opt.  The game is one
    # blocking loop (VSync waits for the next vertical blank): in the page
    # Asyncify unwinds it at each wait to give the browser its turn; under
    # node nothing waits, and it is left out (PORT_ASYNCIFY).
    target_sources(futuretanksr PRIVATE host/web.c)
    # (rollback's fiber is Emscripten's, on Asyncify: node's build too)
    if(PORT_WASM_TARGET STREQUAL "web" OR PORT_ROLLBACK)
        set(PORT_ASYNCIFY_DEFAULT ON)
    else()
        set(PORT_ASYNCIFY_DEFAULT OFF)
    endif()
    option(PORT_ASYNCIFY "WebAssembly: the loop unwound at each wait (Asyncify; the page needs it)"
        ${PORT_ASYNCIFY_DEFAULT})
    target_link_options(futuretanksr PRIVATE -O2 -sINITIAL_MEMORY=64MB -sALLOW_MEMORY_GROWTH=1
        -sSTACK_SIZE=8MB --profiling-funcs)
    if(PORT_ROLLBACK AND NOT PORT_ASYNCIFY)
        message(FATAL_ERROR "PORT_ROLLBACK on WebAssembly runs the game on Emscripten's fibers: PORT_ASYNCIFY=ON")
    endif()
    if(PORT_ASYNCIFY)
        # (Binaryen's inlining of one-caller functions capped, as DozerEncore
        # does: an unwind walks every frame on the stack.  No remove list:
        # the instrumentation costs 5% under node, docs/PORT.md)
        target_compile_definitions(futuretanksr PRIVATE PORT_HAVE_ASYNCIFY)
        target_link_options(futuretanksr PRIVATE -sASYNCIFY -sASYNCIFY_STACK_SIZE=65536
            -sBINARYEN_EXTRA_PASSES=--one-caller-inline-max-function-size=200)
    endif()
    if(PORT_WASM_TARGET STREQUAL "node")
        target_link_options(futuretanksr PRIVATE -sNODERAWFS=1 -sEXIT_RUNTIME=1 -sENVIRONMENT=node)
        set_target_properties(futuretanksr PROPERTIES SUFFIX ".js")
    else()
        # the page's script is TypeScript (port/web/*.ts, in tsconfig.json's
        # order): tsc compiles it into the build folder and
        # web/inline_script.cmake puts it into shell.html, the page emcc gets
        port_find_tsc()
        set(PORT_WEB_TS emscripten.d.ts page.ts keys.ts touch.ts disc.ts storage.ts net.ts game.ts)
        set(PORT_WEB_JS_DIR ${CMAKE_CURRENT_BINARY_DIR}/web-js)
        set(PORT_WEB_TS_SRC "")
        set(PORT_WEB_JS "")
        foreach(ts IN LISTS PORT_WEB_TS)
            list(APPEND PORT_WEB_TS_SRC ${CMAKE_CURRENT_SOURCE_DIR}/web/${ts})
            if(NOT ts MATCHES "\\.d\\.ts$")
                string(REGEX REPLACE "\\.ts$" ".js" js ${ts})
                list(APPEND PORT_WEB_JS ${PORT_WEB_JS_DIR}/${js})
            endif()
        endforeach()
        set(PORT_WEB_SHELL ${CMAKE_CURRENT_BINARY_DIR}/web/shell.html)
        add_custom_command(OUTPUT ${PORT_WEB_JS}
            COMMAND ${PORT_TSC} -p ${CMAKE_CURRENT_SOURCE_DIR}/web/tsconfig.json --outDir ${PORT_WEB_JS_DIR}
            DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/web/tsconfig.json ${PORT_WEB_TS_SRC}
            COMMENT "Compiling the page's script (TypeScript)"
            VERBATIM)
        string(REPLACE ";" "$<SEMICOLON>" scripts "${PORT_WEB_JS}")
        add_custom_command(OUTPUT ${PORT_WEB_SHELL}
            COMMAND ${CMAKE_COMMAND} -DSHELL=${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html -DOUT=${PORT_WEB_SHELL}
                "-DSCRIPTS=${scripts}" -P ${CMAKE_CURRENT_SOURCE_DIR}/web/inline_script.cmake
            DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html ${CMAKE_CURRENT_SOURCE_DIR}/web/inline_script.cmake
                ${PORT_WEB_JS}
            COMMENT "The page: shell.html with its script"
            VERBATIM)
        add_custom_target(futuretanksr_web_shell DEPENDS ${PORT_WEB_SHELL})
        add_dependencies(futuretanksr futuretanksr_web_shell)
        # the page's side of host/web.c and host/audio.c (the functions they
        # declare without a body): TypeScript too, host/web_lib.ts and
        # audio_lib.ts, which tsc compiles into the build folder for emcc's
        # --js-library (web_read_fetch and web_wait are __async: Asyncify's)
        set(PORT_HOST_JS_DIR ${CMAKE_CURRENT_BINARY_DIR}/host-js)
        set(PORT_HOST_JS ${PORT_HOST_JS_DIR}/web_lib.js ${PORT_HOST_JS_DIR}/audio_lib.js)
        add_custom_command(OUTPUT ${PORT_HOST_JS}
            COMMAND ${PORT_TSC} -p ${CMAKE_CURRENT_SOURCE_DIR}/host/tsconfig.json --outDir ${PORT_HOST_JS_DIR}
            DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/host/tsconfig.json ${CMAKE_CURRENT_SOURCE_DIR}/host/host_lib.d.ts
                ${CMAKE_CURRENT_SOURCE_DIR}/host/web_lib.ts ${CMAKE_CURRENT_SOURCE_DIR}/host/audio_lib.ts
                ${CMAKE_CURRENT_SOURCE_DIR}/net/web/emscripten_lib.d.ts ${CMAKE_CURRENT_SOURCE_DIR}/web/emscripten.d.ts
            COMMENT "Compiling host/web_lib.ts and audio_lib.ts (TypeScript)"
            VERBATIM)
        add_custom_target(futuretanksr_host_js DEPENDS ${PORT_HOST_JS})
        add_dependencies(futuretanksr futuretanksr_host_js)
        foreach(js IN LISTS PORT_HOST_JS)
            target_link_options(futuretanksr PRIVATE --js-library=${js})
        endforeach()
        set_property(TARGET futuretanksr APPEND PROPERTY LINK_DEPENDS ${PORT_HOST_JS})
        # the page: main() once the disc is there (shell.html), SDL2's canvas,
        # keyboard, game controllers and WebAudio; WebGL 2 (OpenGL ES 3.0,
        # GLSL ES 3.00: the GL renderer's ES path)
        target_compile_definitions(futuretanksr PRIVATE PORT_WASM_WEB)
        target_compile_options(futuretanksr PRIVATE -sUSE_SDL=2)
        target_link_options(futuretanksr PRIVATE -sUSE_SDL=2 -sENVIRONMENT=web -lidbfs.js -sFORCE_FILESYSTEM
            -sINVOKE_RUN=0 -sEXIT_RUNTIME=0 -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2
            -sEXPORTED_RUNTIME_METHODS=callMain,FS,IDBFS,ENV
            --shell-file ${PORT_WEB_SHELL})
        # futuretanksr-<v>.html, .js, .wasm: the page loads the module of
        # the disc's version, so both versions' sit beside one page
        # (docs/PORT.md, "WebAssembly")
        set_target_properties(futuretanksr PROPERTIES SUFFIX ".html" OUTPUT_NAME futuretanksr-${PORT_VERSION})
        set_property(TARGET futuretanksr APPEND PROPERTY LINK_DEPENDS ${PORT_WEB_SHELL})
    endif()
endif()

# ---- the online match's transport (docs/NETPLAY.md; Fuse64's) ----
# WebRTC data channels and the signaling server's websocket through
# libdatachannel (MPL-2.0; NOTICES.md).  AUTO: the system's if CMake finds
# it (its LibDataChannel package: -DCMAKE_PREFIX_PATH=...), else none
# (--netplay then says so); ON: the system's or an error; FETCH: its tag
# PORT_LIBDATACHANNEL_TAG built static into the executable (needs git and
# a C++ compiler; libjuice, usrsctp and OpenSSL's libcrypto/libssl from the
# system); OFF: none.  On the page the browser's WebRTC behind
# libdatachannel's C API (net/web).
set(PORT_NETPLAY AUTO CACHE STRING "the online match's transport (libdatachannel): AUTO, ON, FETCH or OFF")
set_property(CACHE PORT_NETPLAY PROPERTY STRINGS AUTO ON FETCH OFF)
set(PORT_LIBDATACHANNEL_TAG v0.24.1 CACHE STRING "PORT_NETPLAY=FETCH's libdatachannel tag")
set(PORT_NETPLAY_RTC OFF CACHE INTERNAL "whether the build has the online match's transport")
if(NOT EMSCRIPTEN AND PORT_NETPLAY MATCHES "^(AUTO|ON)$")
    find_package(LibDataChannel CONFIG QUIET)
    if(TARGET LibDataChannel::LibDataChannel)
        target_link_libraries(futuretanksr PRIVATE LibDataChannel::LibDataChannel)
        target_compile_definitions(futuretanksr PRIVATE PORT_HAVE_RTC)
        set(PORT_NETPLAY_RTC ON CACHE INTERNAL "")
        message(STATUS "netplay: libdatachannel ${LibDataChannel_VERSION} (the system's)")
        # a system libdatachannel may be built with libnice, whose detach
        # its ICE transport's destructor gets wrong (net/nice_detach.c): the
        # executable's nice_agent_attach_recv, exported, comes first
        if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
            target_compile_definitions(futuretanksr PRIVATE PORT_NICE_DETACH_FIX)
            target_link_options(futuretanksr PRIVATE -Wl,--export-dynamic-symbol=nice_agent_attach_recv)
            target_link_libraries(futuretanksr PRIVATE ${CMAKE_DL_LIBS})
        endif()
    elseif(PORT_NETPLAY STREQUAL "ON")
        message(FATAL_ERROR "PORT_NETPLAY=ON: no libdatachannel (its CMake package LibDataChannel); PORT_NETPLAY=FETCH builds it")
    else()
        message(STATUS "netplay: no libdatachannel, no transport (PORT_NETPLAY=FETCH builds it)")
    endif()
elseif(EMSCRIPTEN AND (PORT_NETPLAY STREQUAL "ON" OR (PORT_WASM_TARGET STREQUAL "web" AND PORT_NETPLAY MATCHES "^(AUTO|FETCH)$")))
    target_sources(futuretanksr PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/net/web/rtc_web.c)
    target_include_directories(futuretanksr PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/net/web)
    target_compile_definitions(futuretanksr PRIVATE PORT_HAVE_RTC)
    # (TypeScript: tsc's rtc_web.js, from the build folder, is the --js-library)
    port_find_tsc()
    set(PORT_RTC_JS ${CMAKE_CURRENT_BINARY_DIR}/rtc-js/rtc_web.js)
    add_custom_command(OUTPUT ${PORT_RTC_JS}
        COMMAND ${PORT_TSC} -p ${CMAKE_CURRENT_SOURCE_DIR}/net/web/tsconfig.json --outDir ${CMAKE_CURRENT_BINARY_DIR}/rtc-js
        DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/net/web/tsconfig.json ${CMAKE_CURRENT_SOURCE_DIR}/net/web/emscripten_lib.d.ts
            ${CMAKE_CURRENT_SOURCE_DIR}/net/web/rtcw.d.ts ${CMAKE_CURRENT_SOURCE_DIR}/net/web/rtc_web.ts
        COMMENT "Compiling net/web/rtc_web.ts (TypeScript)"
        VERBATIM)
    add_custom_target(futuretanksr_rtc_web DEPENDS ${PORT_RTC_JS})
    add_dependencies(futuretanksr futuretanksr_rtc_web)
    target_link_options(futuretanksr PRIVATE --js-library=${PORT_RTC_JS})
    set_property(TARGET futuretanksr APPEND PROPERTY LINK_DEPENDS ${PORT_RTC_JS})
    set(PORT_NETPLAY_RTC ON CACHE INTERNAL "")
    message(STATUS "netplay: the browser's WebRTC (net/web)")
elseif(NOT EMSCRIPTEN AND PORT_NETPLAY STREQUAL "FETCH")
    enable_language(CXX)
    include(FetchContent)
    set(NO_MEDIA ON CACHE BOOL "" FORCE)
    set(NO_EXAMPLES ON CACHE BOOL "" FORCE)
    set(NO_TESTS ON CACHE BOOL "" FORCE)
    set(NO_WEBSOCKET OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(libdatachannel
        GIT_REPOSITORY https://github.com/paullouisageneau/libdatachannel.git
        GIT_TAG ${PORT_LIBDATACHANNEL_TAG}
        GIT_SHALLOW TRUE
        GIT_SUBMODULES deps/libjuice deps/usrsctp deps/plog
        EXCLUDE_FROM_ALL)
    FetchContent_MakeAvailable(libdatachannel)
    # (v0.24.1's configuration.cpp uses std::transform without <algorithm>)
    target_compile_options(datachannel-static PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-includealgorithm>)
    target_link_libraries(futuretanksr PRIVATE datachannel-static)
    target_compile_definitions(futuretanksr PRIVATE PORT_HAVE_RTC)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        include(CheckLinkerFlag)
        check_linker_flag(CXX -static-libstdc++ PORT_STATIC_LIBSTDCXX)
        if(PORT_STATIC_LIBSTDCXX)
            target_link_options(futuretanksr PRIVATE -static-libstdc++)
        endif()
    elseif(WIN32)
        target_link_libraries(futuretanksr PRIVATE ws2_32 crypt32 bcrypt iphlpapi)
    endif()
    # a TURN server for trying --net-ice turn: and --net-relay here (libjuice's
    # own; docs/NETPLAY.md, "Internet play"), built only when asked for
    if(NOT WIN32)
        add_executable(futuretanksr_turn EXCLUDE_FROM_ALL tools/turn_server.c)
        target_link_libraries(futuretanksr_turn PRIVATE LibJuice::LibJuiceStatic)
    endif()
    # the licenses a package carries with it (NOTICES.md): BUILD/licenses
    # (OpenSSL's is the package's own: CI copies it there)
    foreach(lic libdatachannel:LICENSE libjuice:deps/libjuice/LICENSE usrsctp:deps/usrsctp/LICENSE.md
            plog:deps/plog/LICENSE)
        string(REPLACE ":" ";" lic ${lic})
        list(GET lic 0 name)
        list(GET lic 1 file)
        get_filename_component(ext ${file} EXT)
        configure_file(${libdatachannel_SOURCE_DIR}/${file} ${CMAKE_BINARY_DIR}/licenses/${name}-LICENSE${ext} COPYONLY)
    endforeach()
    set(PORT_NETPLAY_RTC ON CACHE INTERNAL "")
    message(STATUS "netplay: libdatachannel ${PORT_LIBDATACHANNEL_TAG}, built here")
endif()
