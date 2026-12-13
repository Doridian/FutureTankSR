# The port for macOS (Apple silicon, arm64) by zig cc, from Linux: a check
# of the macOS build without a Mac (docs/PORT.md, "macOS").  zig carries
# macOS's libc headers and libSystem's stubs, so the headless executable
# links, a Mach-O that disc_free_check.py scans; it can't run here.  No SDL
# or OpenGL (they need Apple's frameworks): CI's macos job builds the app on
# a Mac.  -DPORT_ZIG_TARGET=x86_64-macos.11.0 for an Intel Mac's.
#   cmake -S port -B build/port-macos -G Ninja -DCMAKE_TOOLCHAIN_FILE=$PWD/port/tools/cross-macos.cmake
#   cmake --build build/port-macos
if(NOT PORT_ZIG_TARGET)
    set(PORT_ZIG_TARGET aarch64-macos.11.0)
endif()
if(PORT_ZIG_TARGET MATCHES "^x86_64")
    set(CMAKE_SYSTEM_PROCESSOR x86_64)
    set(PORT_AST_TARGET x86_64-apple-macos11)
else()
    set(CMAKE_SYSTEM_PROCESSOR arm64)
    set(PORT_AST_TARGET arm64-apple-macos11)
endif()
set(PORT_QEMU "")
include(${CMAKE_CURRENT_LIST_DIR}/cross-zig.cmake)
set(CMAKE_SYSTEM_NAME Darwin)
# (zig is the SDK: no -isysroot, no -arch, no xcrun)
set(CMAKE_OSX_SYSROOT "" CACHE PATH "")
set(CMAKE_OSX_ARCHITECTURES "" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "" CACHE STRING "")
# (the archives LLVM's: binutils' ranlib garbles Mach-O objects' index)
find_program(PORT_LLVM_AR llvm-ar REQUIRED)
find_program(PORT_LLVM_RANLIB llvm-ranlib REQUIRED)
set(CMAKE_AR ${PORT_LLVM_AR} CACHE FILEPATH "")
set(CMAKE_RANLIB ${PORT_LLVM_RANLIB} CACHE FILEPATH "")
