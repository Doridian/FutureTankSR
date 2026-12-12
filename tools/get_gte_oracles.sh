#!/bin/sh
# Fetch the two emulators' GTEs that tools/src/gte_oracle.c checks the
# port's GTE (port/gte/) against: source only, nothing built here, nothing
# of it committed.
#
#   PCSX-ReARMed (libretro's, tag r26l, the tarball tools/get_psx_core.sh
#   uses, GPLv2+): libpcsxcore/gte.c and the headers it needs.
#   Mednafen 1.32.1 (GPLv2+): src/psx/gte.cpp, whose GTE is checked
#   against the hardware's test results.
#
# Both sha256-pinned.  Output: build/tools/gte_oracles/{pcsx,mednafen}/.
# Needs: curl, tar, xz.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
B=$ROOT/build/tools/gte_oracles
mkdir -p "$B"

fetch() { # url file sha256
    if [ ! -f "$2" ]; then
        curl -sSL "$1" -o "$2.part"
        mv "$2.part" "$2"
    fi
    echo "$3  $2" | sha256sum --check --quiet
}

# PCSX-ReARMed: the shift check's tarball when it is already there
TAG=r26l
PCSX_SHA256=982f01698b65598814ae86a461c4e6377fcdc7ce80e50a4656247dee1bb6f848
PCSX_TGZ=$ROOT/build/tools/pcsx_rearmed/$TAG.tar.gz
[ -f "$PCSX_TGZ" ] || PCSX_TGZ=$B/$TAG.tar.gz
fetch "https://codeload.github.com/libretro/pcsx_rearmed/tar.gz/refs/tags/$TAG" "$PCSX_TGZ" "$PCSX_SHA256"
rm -rf "$B/pcsx"
mkdir -p "$B/pcsx"
tar xzf "$PCSX_TGZ" -C "$B/pcsx" --strip-components=1 \
    "pcsx_rearmed-$TAG/libpcsxcore" "pcsx_rearmed-$TAG/include" "pcsx_rearmed-$TAG/COPYING"

MED=mednafen-1.32.1
MED_SHA256=de7eb94ab66212ae7758376524368a8ab208234b33796625ca630547dbc83832
fetch "https://mednafen.github.io/releases/files/$MED.tar.xz" "$B/$MED.tar.xz" "$MED_SHA256"
rm -rf "$B/mednafen"
mkdir -p "$B/mednafen"
tar xJf "$B/$MED.tar.xz" -C "$B/mednafen" --strip-components=1 \
    mednafen/src/psx/gte.cpp mednafen/COPYING

test -f "$B/pcsx/libpcsxcore/gte.c" && test -f "$B/mednafen/src/psx/gte.cpp"
touch "$B/pcsx/libpcsxcore/gte.c" # newer than this script: make fetches once
echo "$B"
