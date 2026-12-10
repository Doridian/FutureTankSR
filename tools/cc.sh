#!/usr/bin/env bash
# The Makefile's C pipeline as one command, for the permuter and other
# tools:  tools/cc.sh [-I.. -D.. -O.. --maspsx=FLAG ..] in.c -o out.o
#
# cpp | cc1 (GCC 2.7.2, -G8, -O2 unless an -O is given) | maspsx
# (--aspsx-version=2.56 --expand-div -G8 --use-comm-section --macro-inc,
# plus any --maspsx=FLAG) | as.  Keep in step with the Makefile's CPPFLAGS,
# CFLAGS, MASPSX_FLAGS and ASFLAGS.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
cppflags=() opt=-O2 maspsx=() in= out=
while [ $# -gt 0 ]; do
    case "$1" in
        -I*|-D*|-U*) cppflags+=("$1") ;;
        -O*|-g) opt=$1 ;;
        --maspsx=*) maspsx+=("${1#--maspsx=}") ;;
        -o) out=$2; shift ;;
        *) in=$1 ;;
    esac
    shift
done
[ -n "$in" ] && [ -n "$out" ] || { echo "usage: $0 [flags] in.c -o out.o" >&2; exit 2; }
cd "$ROOT"
cpp -P -undef -nostdinc -I include -I src "${cppflags[@]}" "$in" \
    | tools/gcc/2.7.2/cc1 -quiet -G8 "$opt" -o - \
    | .env/bin/python3 tools/maspsx/maspsx.py --aspsx-version=2.56 --expand-div -G8 \
        --use-comm-section --macro-inc "${maspsx[@]}" \
    | mips-linux-gnu-as -EL -march=r3000 -mtune=r3000 -mabi=32 -no-pad-sections -G0 -I include -o "$out"
