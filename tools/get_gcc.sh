#!/bin/sh
# The compilers Psy-Q shipped (its cc1psx is a GCC), as decompals/old-gcc
# builds them, into tools/gcc/<version>/.  2.7.2 built Steel Reign
# (docs/DECOMPILING.md, "The compiler"); the others are kept for comparing.
set -eu
cd "$(dirname "$0")"
RELEASE=0.17
for v in 2.6.3 2.7.2 2.8.1; do
    d=gcc/$v
    [ -x "$d/cc1" ] && continue
    mkdir -p "$d"
    curl -fsSL "https://github.com/decompals/old-gcc/releases/download/$RELEASE/gcc-$v-psx.tar.gz" | tar -xz -C "$d"
done
