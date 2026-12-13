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

/* A resource pack's replacement for a polygon (docs/PORT.md "Resource
   packs"; port/gpu/texpack.c's psxpack_soft): it stands in for the texels,
   each texel (u, v) of the texture page the replacement's (u + ox, v + oy):
   the average of its pixels, premultiplied RGBA8, its alpha cut at half,
   its colour as it is under its coverage, rounded to 5 bits; through the
   relation (an any-CLUT replacement under another CLUT than its reference
   image's) the texel's colour now plus gain times the replacement's
   difference from the reference's.  The semi-transparency bit: the texel's
   (stp 0), set (1) or clear (2). */
typedef struct PsxSoftRepl {
    const uint8_t *px;           /* w x h texels */
    int w, h;
    int ox, oy;
    int stp;
    int rel;
    float gain;
    const uint8_t *ref;          /* rel: the reference image, premultiplied RGBA8, w x h */
} PsxSoftRepl;

typedef struct PsxSoft PsxSoft;

/* what the software renderer tells a resource pack and asks of it */
typedef struct PsxSoftPack {
    void *ctx;
    /* VRAM's x, y, w, h written by an upload of data (written into s
       already: the pack may draw its replacement over it) */
    void (*upload)(void *ctx, PsxSoft *s, int x, int y, int w, int h, const uint16_t *data);
    /* written by a fill or a copy */
    void (*vram)(void *ctx, int x, int y, int w, int h);
    /* drawn into by a primitive (inclusive, inside VRAM) */
    void (*drawn)(void *ctx, int x0, int y0, int x1, int y1);
    /* the replacement of a textured polygon with state st and texels
       umin..umax, vmin..vmax: 1 and *out, or 0 */
    int (*find)(void *ctx, const PsxDrawState *st, int umin, int umax, int vmin, int vmax, PsxSoftRepl *out);
} PsxSoftPack;

struct PsxSoft {
    uint16_t vram[PSXGPU_VRAM_H * PSXGPU_VRAM_W]; /* rows of 1024 halfwords */
    PsxDisplay disp;
    uint64_t pixels;             /* pixels written, for statistics */
    const PsxSoftPack *pack;     /* a resource pack's (psxsoft_set_pack), or NULL */
    const PsxSoftRepl *repl;     /* (the polygon being drawn's replacement) */
    uint64_t repl_prims;         /* polygons drawn from a replacement */
};

/* VRAM all zero (as at power-on, near enough), the display GP1(00)'s */
void psxsoft_init(PsxSoft *s);
/* the PsxRenderer that draws into s */
PsxRenderer psxsoft_renderer(PsxSoft *s);
/* a resource pack's hooks (NULL: none, the GPU's texels) */
void psxsoft_set_pack(PsxSoft *s, const PsxSoftPack *pack);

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
