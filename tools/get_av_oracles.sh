#!/bin/sh
# Fetch the emulators' MDECs and XA-ADPCM decoders that port/mdec's and
# port/xa's checks compare against (tools/src/mdec_check.c,
# tools/src/mdec_oracle.c, tools/src/xa_oracle.c): source only, compiled
# into the test tools alone, never part of the port, nothing committed.
#
#   Mednafen 1.32.1 (GPLv2+): src/psx/mdec.cpp (its MDEC, checked against
#   the hardware) and src/psx/cdc.cpp (the CD controller: its XA-ADPCM
#   decoder and its 44100 Hz resampler).
#   Mednafen's GPU (src/psx/gpu*.cpp, gpu_common.inc): its rasterizer, for
#   tools/src/gpu_oracle.c, which draws an emulator's recorded GPU input
#   with it beside port/gpu's software renderer (the frames PCSX-ReARMed's
#   GPU plugin and the port draw differently, docs/PORT.md).
#   PCSX-ReARMed (libretro's, tag r26l, GPLv2+): libpcsxcore/mdec.c, the
#   MDEC of the emulator the other checks run (tools/get_psx_core.sh),
#   whose uploads `make mdec-check` compares with.
#
# The same sha256-pinned tarballs as tools/get_gte_oracles.sh and
# tools/get_psx_core.sh (reused when they are there).  Output:
# build/tools/av_oracles/{mednafen,pcsx}/.  Needs: curl, tar, xz.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
B=$ROOT/build/tools/av_oracles
mkdir -p "$B"

fetch() { # url file sha256
    if [ ! -f "$2" ]; then
        curl -sSL "$1" -o "$2.part"
        mv "$2.part" "$2"
    fi
    echo "$3  $2" | sha256sum --check --quiet
}

TAG=r26l
PCSX_SHA256=982f01698b65598814ae86a461c4e6377fcdc7ce80e50a4656247dee1bb6f848
PCSX_TGZ=$ROOT/build/tools/pcsx_rearmed/$TAG.tar.gz
[ -f "$PCSX_TGZ" ] || PCSX_TGZ=$ROOT/build/tools/gte_oracles/$TAG.tar.gz
[ -f "$PCSX_TGZ" ] || PCSX_TGZ=$B/$TAG.tar.gz
fetch "https://codeload.github.com/libretro/pcsx_rearmed/tar.gz/refs/tags/$TAG" "$PCSX_TGZ" "$PCSX_SHA256"
rm -rf "$B/pcsx"
mkdir -p "$B/pcsx"
tar xzf "$PCSX_TGZ" -C "$B/pcsx" --strip-components=1 \
    "pcsx_rearmed-$TAG/libpcsxcore/mdec.c" "pcsx_rearmed-$TAG/COPYING"

MED=mednafen-1.32.1
MED_SHA256=de7eb94ab66212ae7758376524368a8ab208234b33796625ca630547dbc83832
MED_TXZ=$ROOT/build/tools/gte_oracles/$MED.tar.xz
[ -f "$MED_TXZ" ] || MED_TXZ=$B/$MED.tar.xz
fetch "https://mednafen.github.io/releases/files/$MED.tar.xz" "$MED_TXZ" "$MED_SHA256"
rm -rf "$B/mednafen"
mkdir -p "$B/mednafen"
tar xJf "$MED_TXZ" -C "$B/mednafen" --strip-components=1 \
    mednafen/src/psx/mdec.cpp mednafen/src/psx/FastFIFO.h mednafen/src/psx/cdc.cpp mednafen/COPYING \
    mednafen/src/psx/gpu.cpp mednafen/src/psx/gpu.h mednafen/src/psx/gpu_common.inc \
    mednafen/src/psx/gpu_polygon.cpp mednafen/src/psx/gpu_line.cpp mednafen/src/psx/gpu_sprite.cpp

# The GPU's commands alone (tools/src/gpu_oracle_mednafen.cpp): gpu.cpp
# without its video output, timing and save states (the parts that need
# the rest of Mednafen), as gpu_core.cpp; gpu_*.cpp are compiled as they are.
G=$B/mednafen/src/psx/gpu.cpp
{
    echo '#include "psx.h"'
    echo '#include "gpu.h"'
    sed -n '/^namespace MDFN_IEN_PSX/,/^void GPU_Kill/p' "$G" | sed '$d'
    sed -n '/^static INLINE void InvalidateTexCache/,/^void GPU_ResetTS/p' "$G" | sed '$d'
    sed -n '/^\/\/ Special RAM write mode/,/^uint32 GPU_ReadDMA/p' "$G" | sed '$d'
    echo 'uint32 GPU_ReadDMA(void) { return ReadData(); }'
    echo 'void GPU_InvalidateCache(void) { InvalidateCache(); }'
    echo '}'
} > "$B/mednafen/src/psx/gpu_core.cpp"
grep -q 'static void ProcessFIFO' "$B/mednafen/src/psx/gpu_core.cpp"

# The CD controller's XA pieces alone (tools/src/xa_oracle_mednafen.cpp
# compiles them in a class of its own): the resampler's table, the
# decoder, the sector's unpacking, the 44100 Hz output.
C=$B/mednafen/src/psx/cdc.cpp
{
    sed -n '/^static const int16 CDADPCMImpulse/,/^};/p' "$C"
    sed -n '/^void PS_CDC::ReadAudioBuffer/,/^}/p' "$C"
    sed -n '/^void PS_CDC::GetCDAudio/,/^}/p' "$C"
    sed -n '/^struct XA_Subheader/,/^#define XA_CODING_STEREO/p' "$C"
    sed -n '/^static void DecodeXAADPCM/,/^}/p' "$C"
    sed -n '/^void PS_CDC::XA_ProcessSector/,/^}/p' "$C"
} > "$B/mednafen/cdc_xa.inc"
grep -q 'PS_CDC::XA_ProcessSector' "$B/mednafen/cdc_xa.inc"

test -f "$B/pcsx/libpcsxcore/mdec.c" && test -f "$B/mednafen/src/psx/mdec.cpp"
touch "$B/mednafen/src/psx/mdec.cpp" "$B/mednafen/src/psx/gpu_core.cpp" # newer than this script: make fetches once
echo "$B"
