# The port for 64-bit Arm Linux (aarch64) by zig cc, from an x86-64 one: a
# static musl executable, headless, that qemu-aarch64 runs (docs/PORT.md,
# "Cross builds"; CI's arm64 AppImage is built natively on an arm64 runner).
#   cmake -S port -B build/port-aarch64 -G Ninja -DCMAKE_TOOLCHAIN_FILE=$PWD/port/tools/cross-aarch64.cmake
#   cmake --build build/port-aarch64
#   qemu-aarch64 build/port-aarch64/futuretanksr --headless --hash ... DISC.cue
set(CMAKE_SYSTEM_PROCESSOR aarch64)
set(PORT_ZIG_TARGET aarch64-linux-musl)
set(PORT_AST_TARGET aarch64-linux-gnu)
set(PORT_QEMU qemu-aarch64)
include(${CMAKE_CURRENT_LIST_DIR}/cross-zig.cmake)
