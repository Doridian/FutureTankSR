# The port for 64-bit Windows (x86-64; MinGW-w64's runtime as zig carries
# it) by zig cc, from Linux: a static, headless futuretanksr.exe that wine
# runs (docs/PORT.md, "Windows"; CI's windows job builds the package, with
# SDL2 and OpenGL, on Windows itself).  LLP64: long is 4 bytes, pointers 8.
#   cmake -S port -B build/port-win64 -G Ninja -DCMAKE_TOOLCHAIN_FILE=$PWD/port/tools/cross-win64.cmake
#   cmake --build build/port-win64
#   wine build/port-win64/futuretanksr.exe --headless --hash ... DISC.cue
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(PORT_ZIG_TARGET x86_64-windows-gnu)
set(PORT_AST_TARGET x86_64-w64-windows-gnu)
set(PORT_QEMU wine)
include(${CMAKE_CURRENT_LIST_DIR}/cross-zig.cmake)
set(CMAKE_SYSTEM_NAME Windows)
