#!/bin/sh
# Build the PlayStation emulator that tools/src/psx_run.c drives:
# libretro's PCSX-ReARMed, tag r26l, its source tarball sha256-pinned, into
# build/tools/pcsx_rearmed/ (nothing of it is committed).
#
# Built without a dynarec (DYNAREC=0: the interpreter).  Two small
# additions, so tools/shift_check.py can compare more than the CPU's RAM:
# retro_get_memory_data() also returns the GPU's VRAM
# (RETRO_MEMORY_VIDEO_RAM, 1 MiB) and the SPU's RAM (id 0x5350, 512 KiB).
# And tools/pcsx_gpulog.patch: a recorder of the words the GPU is fed
# (srcheck_set_gpu_log(), off unless set) and srcheck_gpu_sync()/
# srcheck_gpu_state(), for psx_run's $PSX_RUN_GPULOG (port/gpu's replay
# test).  And tools/pcsx_spulog.patch: the same for the SPU (dfsound), the
# register writes, DMA transfers and CD audio it is fed with their cycle
# stamps (srcheck_set_spu_log()), its sample clock (srcheck_spu_cycles())
# and srcheck_spu_config() for the options a recording runs with, for
# psx_run's $PSX_RUN_SPULOG (port/spu's replay test); dfsound's registers.c
# and dma.c are turned from CRLF to LF first, for the patch.  It also has
# a hook on the instructions the interpreter runs in a range
# (srcheck_set_pc_hook()), for $PSX_RUN_SPULOG_CALLS and $PSX_RUN_TRACE
# (the calls the port's --timing follows, docs/PORT.md).  None of it
# changes what the core does when the recorders are off.
#
# Needs: curl, a C compiler, make.  Output:
# build/tools/pcsx_rearmed/{pcsx_rearmed_libretro.so,libretro.h}.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
B=$ROOT/build/tools/pcsx_rearmed
TAG=r26l
URL=https://codeload.github.com/libretro/pcsx_rearmed/tar.gz/refs/tags/$TAG
SHA256=982f01698b65598814ae86a461c4e6377fcdc7ce80e50a4656247dee1bb6f848
mkdir -p "$B"
cd "$B"
if [ ! -f "$TAG.tar.gz" ]; then
    curl -sSL "$URL" -o "$TAG.tar.gz.part"
    mv "$TAG.tar.gz.part" "$TAG.tar.gz"
fi
echo "$SHA256  $TAG.tar.gz" | sha256sum --check --quiet
rm -rf src
mkdir src
tar xzf "$TAG.tar.gz" -C src --strip-components=1
S=$B/src
patch -s -p1 -d "$S" <"$ROOT/tools/pcsx_gpulog.patch"
sed -i 's/\r$//' "$S/plugins/dfsound/registers.c" "$S/plugins/dfsound/dma.c"
patch -s -p1 -d "$S" <"$ROOT/tools/pcsx_spulog.patch"
cat >> "$S/plugins/gpulib/gpu.c" <<'EOC'

void *srcheck_vram(void) { return gpu.vram; }
EOC
cat >> "$S/plugins/dfsound/spu.c" <<'EOC'

void *srcheck_spu_ram(void) { return spu.spuMemC; }
EOC
sed -i 's|^void \*retro_get_memory_data(unsigned id)$|void *srcheck_vram(void);\
void *srcheck_spu_ram(void);\
&|' "$S/frontend/libretro.c"
sed -i 's|^      return psxRegs.ptrs.psxM;$|&\
   else if (id == RETRO_MEMORY_VIDEO_RAM)\
      return srcheck_vram();\
   else if (id == 0x5350)\
      return srcheck_spu_ram();|' "$S/frontend/libretro.c"
sed -i 's|^      return 0x200000;$|&\
   else if (id == RETRO_MEMORY_VIDEO_RAM)\
      return 1024 * 512 * 2;\
   else if (id == 0x5350)\
      return 512 * 1024;|' "$S/frontend/libretro.c"
test "$(grep -c 'srcheck_\|0x5350' "$S/frontend/libretro.c")" = 6
make -C "$S" -f Makefile.libretro DYNAREC=0 -j"$(nproc)" >"$B/build.log" 2>&1 || { tail -20 "$B/build.log"; exit 1; }
cp "$S/pcsx_rearmed_libretro.so" "$S/deps/libretro-common/include/libretro.h" "$B/"
echo "$B/pcsx_rearmed_libretro.so"
