#!/bin/sh
# lab313ru/psx_psyq_signatures, pinned: every object of every Psy-Q release's
# libraries (2.6 to 4.7) as its .text bytes, relocated bytes masked, with the
# offsets of the symbols it defines.  tools/libmatch.py matches them against
# the executable (docs/LIBRARIES.md).  They are derived from Sony's libraries,
# so they go in tools/psyq_sigs/ (ignored by git), not the repo.
set -eu
cd "$(dirname "$0")"
COMMIT=e9e46e7e133ef275a79bfce650924f98edb086bc
d=psyq_sigs
[ -f "$d/.commit" ] && [ "$(cat "$d/.commit")" = "$COMMIT" ] && exit 0
rm -rf "$d"
mkdir -p "$d"
curl -fsSL "https://codeload.github.com/lab313ru/psx_psyq_signatures/tar.gz/$COMMIT" \
    | tar -xz -C "$d" --strip-components=1 --wildcards '*/[0-9]*/*.json'
echo "$COMMIT" > "$d/.commit"
