# The port for big-endian 64-bit Arm Linux (aarch64_be) by zig cc: a static
# musl executable, headless, that qemu-aarch64_be runs, the big-endian host
# (docs/PORT.md, "Big-endian and 32-bit hosts").  LP64 as x86-64, so only
# the byte order differs.
#   cmake -S port -B build/port-be -G Ninja -DCMAKE_TOOLCHAIN_FILE=$PWD/port/tools/cross-aarch64be.cmake
#   cmake --build build/port-be
#   qemu-aarch64_be build/port-be/futuretanksr --headless --hash ... DISC.cue
set(CMAKE_SYSTEM_PROCESSOR aarch64_be)
set(PORT_ZIG_TARGET aarch64_be-linux-musl)
set(PORT_AST_TARGET aarch64_be-linux-musl CACHE STRING "the host's triple for exe_data.py's layouts")
set(PORT_AST_ZIG ON)
set(PORT_QEMU qemu-aarch64_be)
include(${CMAKE_CURRENT_LIST_DIR}/cross-zig.cmake)
