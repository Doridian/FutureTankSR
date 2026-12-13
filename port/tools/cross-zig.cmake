# The port cross-compiled with zig cc (docs/PORT.md, "Cross builds"): a
# static executable for another host, headless (no SDL or OpenGL: the
# target's SDL2 and libepoxy aren't here), that qemu-user or wine runs
# here.  The targets' own files set PORT_ZIG_TARGET (zig's triple) and
# PORT_QEMU, and include this (cross-win64.cmake, cross-aarch64.cmake,
# cross-macos.cmake):
#   cmake -S port -B build/port-win64 -G Ninja -DCMAKE_TOOLCHAIN_FILE=$PWD/port/tools/cross-win64.cmake
#   cmake --build build/port-win64
# zig is $ZIG, zig on the PATH, or ~/.local/opt/zig/zig (ziglang.org's
# tarball unpacked: no root, no sysroot, zig carries the targets' libc).
# exe_data.py and game_vars.py read the C through the host's clang
# (PORT_AST_CLANG; zig cc is clang, but CMake keeps it as two words), as
# the host's C: the generated C is the same for each of these targets as
# for Linux x86-64 (LP64's layouts are theirs, and the game's C has none
# that Windows' 4-byte long changes).  From Fuse64's
# port/tools/cross-zig.cmake (the same author's, AGPL-3.0).
set(CMAKE_SYSTEM_NAME Linux)
if(NOT PORT_ZIG)
    if(DEFINED ENV{ZIG})
        set(PORT_ZIG $ENV{ZIG})
    else()
        find_program(PORT_ZIG zig HINTS $ENV{HOME}/.local/opt/zig NO_CACHE)
    endif()
    if(NOT PORT_ZIG)
        message(FATAL_ERROR "no zig: set ZIG=/path/to/zig, or unpack ziglang.org's tarball as ~/.local/opt/zig")
    endif()
    set(PORT_ZIG ${PORT_ZIG} CACHE FILEPATH "zig, whose cc cross-compiles the port")
endif()
if(NOT PORT_AST_CLANG)
    find_program(PORT_AST_CLANG_FOUND clang NO_CACHE)
    if(NOT PORT_AST_CLANG_FOUND)
        message(FATAL_ERROR "no clang on the PATH: exe_data.py reads the C through the host's clang")
    endif()
    set(PORT_AST_CLANG ${PORT_AST_CLANG_FOUND} CACHE FILEPATH "the clang exe_data.py reads the C with")
endif()
# (PORT_AST_ZIG: the host's C read by zig's own clang with the target's
# musl headers, where the host clang's (a distribution's glibc for x86-64)
# don't parse for the target: big-endian Arm, PowerPC.  `zig clang`, not
# `zig cc`, whose -fsyntax-only fails on the cache; the include path is
# zig cc's for the target.  A one-word wrapper, as exe_data.py and
# game_vars.py run one program)
if(PORT_AST_ZIG AND NOT PORT_AST_HOST_CLANG)
    execute_process(COMMAND ${PORT_ZIG} cc -target ${PORT_ZIG_TARGET} -E -v -x c /dev/null
        OUTPUT_QUIET ERROR_VARIABLE _zig_v RESULT_VARIABLE _zig_rc)
    if(NOT _zig_rc EQUAL 0)
        message(FATAL_ERROR "zig cc -target ${PORT_ZIG_TARGET} -E -v failed")
    endif()
    string(REGEX REPLACE ".*#include <...> search starts here:\n(.*)\nEnd of search list.*" "\\1" _zig_inc "${_zig_v}")
    string(REGEX REPLACE "\n? +" " -isystem " _zig_inc "${_zig_inc}")
    set(_zig_cc ${CMAKE_BINARY_DIR}/zig-ast-cc)
    file(WRITE ${_zig_cc} "#!/bin/sh\nexec '${PORT_ZIG}' clang -nostdinc ${_zig_inc} \"$@\"\n")
    file(CHMOD ${_zig_cc} PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE)
    set(PORT_AST_HOST_CLANG ${_zig_cc} CACHE FILEPATH "the clang that reads the C as the host's")
endif()
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES PORT_ZIG PORT_ZIG_TARGET)
set(CMAKE_C_COMPILER ${PORT_ZIG} cc)
# (zig cc turns UBSan's traps on where no -O is given)
set(CMAKE_C_FLAGS_INIT -fno-sanitize=undefined)
set(CMAKE_C_COMPILER_TARGET ${PORT_ZIG_TARGET})
set(PORT_SDL OFF CACHE BOOL "a window and input (SDL2)")
set(PORT_GL OFF CACHE BOOL "the OpenGL renderer")
if(PORT_QEMU)
    set(CMAKE_CROSSCOMPILING_EMULATOR ${PORT_QEMU} CACHE STRING "what runs the target's programs here")
endif()
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
# (no library or package of the host's: libm is in zig's libc, and the
# host's SDL2, libepoxy and pkg-config files aren't the target's.  With
# PORT_TARGET_ROOT, the target's own, there: docs/PORT.md, "Windows", has
# MSYS2's SDL2 and libepoxy so, with -DPORT_SDL=ON -DPORT_GL=ON and
# $PKG_CONFIG_LIBDIR and $PKG_CONFIG_SYSROOT_DIR set for them)
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES PORT_TARGET_ROOT)
if(PORT_TARGET_ROOT)
    set(CMAKE_FIND_ROOT_PATH ${PORT_TARGET_ROOT})
else()
    set(CMAKE_FIND_ROOT_PATH ${CMAKE_CURRENT_LIST_DIR}/no-target-root)
    set(ENV{PKG_CONFIG_LIBDIR} ${CMAKE_CURRENT_LIST_DIR}/no-target-root)
endif()
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
