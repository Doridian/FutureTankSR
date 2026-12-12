/* FutureTankSR: the software renderer, the GPU's rules exactly (gpu.h). */
#ifndef PORT_GPU_SOFT_H
#define PORT_GPU_SOFT_H

#include "gpu.h"

#ifdef __cplusplus
extern "C" {
#endif

/* the largest picture psxsoft_display_rgba() writes */
#define PSXGPU_DISPLAY_MAX_W 640
#define PSXGPU_DISPLAY_MAX_H 512

typedef struct PsxSoft {
    uint16_t vram[PSXGPU_VRAM_H * PSXGPU_VRAM_W]; /* rows of 1024 halfwords */
    PsxDisplay disp;
    uint64_t pixels;             /* pixels written, for statistics */
} PsxSoft;

/* VRAM all zero (as at power-on, near enough), the display GP1(00)'s */
void psxsoft_init(PsxSoft *s);
/* the PsxRenderer that draws into s */
PsxRenderer psxsoft_renderer(PsxSoft *s);

/* The displayed picture: the display area at the display mode's width and
   the vertical range's height (psxgpu_display_size()), 15-bit or 24-bit, as
   RGBA (bytes R, G, B, 0xFF), rows of *w pixels.  out holds at least
   PSXGPU_DISPLAY_MAX_W * PSXGPU_DISPLAY_MAX_H pixels.  A disabled display
   is black.  Returns 0 when there is nothing (zero width or height). */
int psxsoft_display_rgba(const PsxSoft *s, uint32_t *out, int *w, int *h);

static inline uint16_t *psxsoft_vram_at(PsxSoft *s, int x, int y) {
    return &s->vram[(y & (PSXGPU_VRAM_H - 1)) * PSXGPU_VRAM_W + (x & (PSXGPU_VRAM_W - 1))];
}

#ifdef __cplusplus
}
#endif

#endif /* PORT_GPU_SOFT_H */
