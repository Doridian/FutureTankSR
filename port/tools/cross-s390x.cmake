# The port for big-endian 64-bit Linux on IBM Z (s390x) by zig cc: a static
# musl executable, headless, that qemu-s390x runs, the big-endian host
# (docs/PORT.md, "Big-endian and 32-bit hosts").  LP64 as x86-64, so only
# the byte order differs.  (Big-endian aarch64 was tried first: zig's
# clang vectorises psx_mdec_default_idct's loop into NEON loads that come
# out wrong there, under qemu-aarch64_be at least; s390x's LLVM back end
# is the big-endian one in wide use.)
#   cmake -S port -B build/port-s390x -G Ninja -DCMAKE_TOOLCHAIN_FILE=$PWD/port/tools/cross-s390x.cmake
#   cmake --build build/port-s390x
#   qemu-s390x build/port-s390x/futuretanksr --headless --hash ... DISC.cue
set(CMAKE_SYSTEM_PROCESSOR s390x)
set(PORT_ZIG_TARGET s390x-linux-musl)
set(PORT_AST_TARGET s390x-linux-musl CACHE STRING "the host's triple for exe_data.py's layouts")
set(PORT_AST_ZIG ON)
set(PORT_QEMU qemu-s390x)
include(${CMAKE_CURRENT_LIST_DIR}/cross-zig.cmake)
