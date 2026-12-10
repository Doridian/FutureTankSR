#!/usr/bin/env bash
# First-draft C for one function:  tools/m2c.sh <function> [m2c args]
#
# Finds the function's .s under asm/nonmatchings/ (it must be INCLUDE_ASM in
# a C file, so that splat wrote it there: tools/c_stub.py starts one; or
# the copy tools/permute.sh kept) and runs m2c on it for GCC on the PS1,
# with include/ as context: every header under include/, preprocessed
# with -DM2CTX (build/m2c_ctx.h), so that calls, globals and structs come
# out typed.  Pass m2c's own flags after the name: --valid-syntax,
# --globals=none, --no-casts, ...
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
FN=${1:?usage: $0 <function> [m2c args]}
shift
ASM=$(find "$ROOT/asm/nonmatchings" "$ROOT/build/permuter/asm" -name "$FN.s" 2>/dev/null | head -1 || true)
if [ -z "$ASM" ]; then
    echo "no $FN.s under asm/nonmatchings (not INCLUDE_ASM in a C file, or not extracted)" >&2
    exit 1
fi
cd "$ROOT"
VERSION=$(cat .version 2>/dev/null || echo us)
mkdir -p build
CTX=build/m2c_ctx.h
{
    echo '#include "common.h"'
    find include -name '*.h' ! -name common.h | sort | sed 's|^include/\(.*\)$|#include "\1"|'
} > build/m2c_ctx.c
cpp -P -undef -nostdinc -I include -I src -DM2CTX "-DVERSION_$(echo "$VERSION" | tr a-z A-Z)=1" \
    build/m2c_ctx.c > "$CTX"
exec .env/bin/python3 tools/m2c/m2c.py --target mipsel-gcc-c --context "$CTX" "$@" "$ASM"
