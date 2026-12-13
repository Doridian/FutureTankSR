# The port for 32-bit x86 Linux (i386, ILP32) by zig cc: a static musl
# executable, headless, that an x86-64 Linux kernel runs as it is (or
# qemu-i386), the native 32-bit host besides wasm32 (docs/PORT.md,
# "Big-endian and 32-bit hosts").  exe_data.py and game_vars.py read the C
# as i386's (PORT_AST_TARGET), whose layouts (4-byte pointers) are the
# executable's.
#   cmake -S port -B build/port-i386 -G Ninja -DCMAKE_TOOLCHAIN_FILE=$PWD/port/tools/cross-i386.cmake
#   cmake --build build/port-i386
#   build/port-i386/futuretanksr --headless --hash ... DISC.cue
set(CMAKE_SYSTEM_PROCESSOR i686)
set(PORT_ZIG_TARGET x86-linux-musl)
set(PORT_AST_TARGET i386-linux-musl CACHE STRING "the host's triple for exe_data.py's layouts")
set(PORT_QEMU qemu-i386)
include(${CMAKE_CURRENT_LIST_DIR}/cross-zig.cmake)
