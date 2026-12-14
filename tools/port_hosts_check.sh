#!/bin/sh
# The port on other hosts (docs/PORT.md, "Big-endian and 32-bit hosts"):
#
#   tools/port_hosts_check.sh EXE VERSION DISC.cue SCRIPT FRAMES OUTDIR HOST...
#
# EXE is this host's port (x86-64, little-endian, 64-bit).  For each HOST
# (s390x: big-endian, 64-bit, run under qemu-s390x; i386: 32-bit, run here),
# the port is cross-built with zig cc (port/tools/cross-HOST.cmake) into
# build/port-HOST (build/port-HOST-eu for eu), then both run SCRIPT for
# FRAMES frames, headless, with the software renderer: each frame's picture
# hash and the digest of the game's variables (--digest-log, port/host/digest.c)
# and the sound (--wav) must be the same as EXE's.
set -e
exe=$1 version=$2 cue=$3 script=$4 frames=$5 out=$6
shift 6
mkdir -p "$out"
# absolute: the cross-builds run tools from inside their build directories
export TMPDIR="$(cd "${TMPDIR:-$out}" && pwd)"
run() { # run NAME [RUNNER] EXE
    name=$1
    shift
    nice -n 10 "$@" --headless -q --renderer soft --frames "$frames" --input "$script" \
        --digest-log "$out/$name.digest" --wav "$out/$name.wav" "$cue" 2>"$out/$name.log"
}
run native "$exe"
status=0
for host in "$@"; do
    dir=build/port-$host
    [ "$version" = eu ] && dir=$dir-eu
    toolchain=$(pwd)/port/tools/cross-$host.cmake
    [ -f "$toolchain" ] || { echo "$host: no $toolchain"; exit 1; }
    test -f "$dir/CMakeCache.txt" || cmake -S port -B "$dir" -G Ninja -DCMAKE_TOOLCHAIN_FILE="$toolchain" \
        -DPORT_VERSION="$version" >/dev/null
    nice -n 10 cmake --build "$dir" >/dev/null
    qemu=$(sed -n 's/^set(PORT_QEMU \(.*\))$/\1/p' "$toolchain")
    case "$host" in i386|x86) qemu= ;; esac  # (runs here)
    # shellcheck disable=SC2086
    run "$host" $qemu "$dir/futuretanksr"
    first=$(paste -d' ' "$out/native.digest" "$out/$host.digest" | awk '$1 != $4 || $2 != $5 || $3 != $6 { print $1; exit }')
    n=$(wc -l <"$out/$host.digest")
    if [ "$n" -ne "$frames" ] || [ -n "$first" ]; then
        echo "$host: the pictures or the game's variables differ from frame ${first:-$n} (of $frames)"
        status=1
    elif ! cmp -s "$out/native.wav" "$out/$host.wav"; then
        echo "$host: the sound differs"
        status=1
    else
        echo "$host: $frames frames, every picture, the game's variables and the sound the same ($(sha1sum <"$out/$host.digest" | cut -c1-8))"
    fi
done
exit $status
