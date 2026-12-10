#!/bin/sh
# The compilers Psy-Q shipped (its cc1psx is a GCC), as decompals/old-gcc
# builds them, into tools/gcc/<version>/.  Which one built Steel Reign is
# phase 3's question (docs/ROADMAP.md); these are the candidates for a game
# of 1997 whose libraries are from late 1996 (docs/LAYOUT.md, "The libraries").
set -eu
cd "$(dirname "$0")"
RELEASE=0.17
for v in 2.6.3 2.7.2 2.8.1; do
    d=gcc/$v
    [ -x "$d/cc1" ] && continue
    mkdir -p "$d"
    curl -fsSL "https://github.com/decompals/old-gcc/releases/download/$RELEASE/gcc-$v-psx.tar.gz" | tar -xz -C "$d"
done
