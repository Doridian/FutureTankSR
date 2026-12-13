# The port cross-compiled with zig cc (docs/PORT.md, "Cross builds"): a
# static executable for another host, headless (no SDL or OpenGL: the
# target's SDL2 and libepoxy aren't here), that qemu-user or wine runs
# here.  The targets' own files set PORT_ZIG_TARGET (zig's triple),
# PORT_AST_TARGET (clang's, for exe_data.py's layouts) and PORT_QEMU, and
# include this (cross-win64.cmake, cross-aarch64.cmake, cross-macos.cmake):
#   cmake -S port -B build/port-win64 -G Ninja -DCMAKE_TOOLCHAIN_FILE=$PWD/port/tools/cross-win64.cmake
#   cmake --build build/port-win64
# zig is $ZIG, zig on the PATH, or ~/.local/opt/zig/zig (ziglang.org's
# tarball unpacked: no root, no sysroot, zig carries the targets' libc).
# exe_data.py reads the C through the host's clang (PORT_AST_CLANG) with
# the target's triple (its --host-target): zig cc is clang, but CMake keeps
# it as two words.  From Fuse64's port/tools/cross-zig.cmake (the same
# author's, AGPL-3.0).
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
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES PORT_ZIG PORT_ZIG_TARGET)
set(CMAKE_C_COMPILER ${PORT_ZIG} cc)
# (zig cc turns UBSan's traps on where no -O is given)
set(CMAKE_C_FLAGS_INIT -fno-sanitize=undefined)
set(CMAKE_C_COMPILER_TARGET ${PORT_ZIG_TARGET})
set(PORT_SDL OFF CACHE BOOL "a window and input (SDL2)")
set(PORT_GL OFF CACHE BOOL "the OpenGL renderer")
set(PORT_AST_TARGET ${PORT_AST_TARGET} CACHE STRING "the target's triple, for exe_data.py's layouts")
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
