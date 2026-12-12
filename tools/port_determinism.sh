#!/bin/sh
# Is the port deterministic (docs/PORT.md, "Determinism")?  Runs it RUNS
# times for each setting, at once, with the address space randomised as the
# system has it (ASLR on: every run lays out its heap, stack and libraries
# elsewhere), headless with an input script, and compares every frame's
# picture hash (--hash) and the sound (--wav): every run of a setting must
# give the same files.  The settings: the software renderer, and the GL
# renderer at scale 2, 16:9, no in-between images (where it has no GL, the
# port falls back to the software renderer and the check still holds).
# The GL runs have two of radeonsi's ways off (AMD_DEBUG=nodcc,nooptvariant;
# RADV_DEBUG=nodcc for zink on RADV; other drivers ignore them), each of
# which made an RX 7900 XTX draw a frame differently now and then, at a
# different frame each run, with or without ASLR (docs/PORT.md,
# "Determinism"): delta colour compression (a 2x2-native-pixel tile of a
# target sampled as it was before the last draws into it), and the
# optimised shader variants it compiles in the background (the precise
# path's floating point a bit apart from the first variant's, so a frame
# drawn before the variant is ready differs by a unit here and there).
#
# usage: tools/port_determinism.sh EXE CUE INPUT FRAMES RUNS DIR
set -e
[ $# -eq 6 ] || { echo "usage: $0 EXE CUE INPUT FRAMES RUNS DIR" >&2; exit 2; }
EXE=$1 CUE=$2 INPUT=$3 FRAMES=$4 RUNS=$5 DIR=$6
if [ "$(cat /proc/sys/kernel/randomize_va_space 2>/dev/null || echo 2)" = 0 ]; then
    echo "port-determinism: ASLR is off on this system (randomize_va_space 0): the runs share their addresses" >&2
fi
mkdir -p "$DIR"
rm -f "${DIR:?}"/*.hash "${DIR:?}"/*.wav "${DIR:?}"/*.log
set -- soft "--renderer soft" gl "--renderer gl --scale 2 --aspect 16:9 --no-interpolate"
export AMD_DEBUG RADV_DEBUG
pids=
while [ $# -gt 0 ]; do
    name=$1 flags=$2
    shift 2
    i=1
    while [ "$i" -le "$RUNS" ]; do
        if [ "$name" = gl ]; then AMD_DEBUG=nodcc,nooptvariant RADV_DEBUG=nodcc; else AMD_DEBUG= RADV_DEBUG=; fi
        # (flags split on purpose)
        # shellcheck disable=SC2086
        nice -n 10 "$EXE" --headless --no-sound --frames "$FRAMES" --hash --input "$INPUT" $flags \
            --wav "$DIR/$name.$i.wav" "$CUE" >"$DIR/$name.$i.hash" 2>"$DIR/$name.$i.log" &
        pids="$pids $!"
        i=$((i + 1))
    done
done
fail=0
for p in $pids; do
    wait "$p" || fail=1
done
[ $fail -eq 0 ] || { echo "port-determinism: a run failed ($DIR/*.log)" >&2; exit 1; }
for name in soft gl; do
    i=2
    while [ "$i" -le "$RUNS" ]; do
        for ext in hash wav; do
            if ! cmp -s "$DIR/$name.1.$ext" "$DIR/$name.$i.$ext"; then
                echo "port-determinism: $name: run $i's $ext differs from run 1's" >&2
                [ $ext = hash ] && diff "$DIR/$name.1.hash" "$DIR/$name.$i.hash" | head -n 6 >&2
                fail=1
            fi
        done
        i=$((i + 1))
    done
    echo "port-determinism: $name: $RUNS runs, $(grep -c '^[0-9]' "$DIR/$name.1.hash") frames," \
        "last $(tail -n 1 "$DIR/$name.1.hash")"
done
[ $fail -eq 0 ] && echo "port-determinism: every run the same"
exit $fail
