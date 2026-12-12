/* FutureTankSR: what the host (port/host) needs from the GPU (port/gpu,
   library psx_gpu; until it is built port/psyq/stub_gpu.c): the picture
   the display shows.  libgpu's API itself (DrawOTag, LoadImage, PutDispEnv,
   ...) is include/psyq/libgpu.h's, with the port's primitives' tags
   (OT_TAG: a host pointer and the length, the end of a list NULL). */
#ifndef PSX_GPU_HOST_H
#define PSX_GPU_HOST_H

#include <stdint.h>

/* the GPU's state from the start (ResetGraph's): VRAM black */
void port_gpu_init(void);

/* VRAM, 1024 x 512 halfwords (15-bit colour, the mask bit on top) */
const uint16_t *port_gpu_vram(void);

/* the display area: where in VRAM (x, y), its size in pixels (w, h: the
   DISPENV's disp, the width as the GPU's horizontal resolution makes it),
   24-bit colour or not, the display on (SetDispMask) or blanked */
typedef struct PortGpuDisplay {
    int x, y, w, h;
    int rgb24;
    int enabled;
} PortGpuDisplay;
void port_gpu_display(PortGpuDisplay *d);

#endif /* PSX_GPU_HOST_H */
