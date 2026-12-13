/*
 * Mednafen's GPU (src/psx/gpu*.cpp, fetched by tools/get_av_oracles.sh,
 * test-only; gpu_core.cpp is gpu.cpp's commands without its video output)
 * behind a C interface, for tools/src/gpu_oracle.c.  It is fed GP0 and GP1
 * words as they were recorded; its timing is left out (every command is
 * drawn as it arrives: the time it has to draw is kept ample).
 */
#include "psx.h"
#include "gpu.h"

namespace MDFN_IEN_PSX {
void GPU_InvalidateCache(void);
}
using namespace MDFN_IEN_PSX;

extern "C" {

void med_gpu_init(int pal) {
    GPU_Init(pal != 0);
    GPU_Power();
    GPU.DrawTimeAvail = 1 << 30;
}

void med_gpu_gp0(uint32_t w) {
    GPU.DrawTimeAvail = 1 << 30;
    GPU_Write(0, 0, w);
}

void med_gpu_gp1(uint32_t w) {
    GPU_Write(0, 4, w);
}

uint32_t med_gpu_read(void) {
    return GPU_ReadDMA();
}

uint16_t *med_gpu_vram(void) {
    return &GPU.GPURAM[0][0];
}

/* after VRAM was set from outside: the CLUT and texture caches forgotten */
void med_gpu_vram_changed(void) {
    GPU_InvalidateCache();
}

}
