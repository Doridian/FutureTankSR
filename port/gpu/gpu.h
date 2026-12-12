/* FutureTankSR: the PlayStation's GPU, split as the port's two back ends
 * need it (port/gpu/README.md).
 *
 * The front end (gpu.c) takes what the GPU takes, GP0 and GP1 words,
 * assembles the commands and keeps the GPU's state (the E1-E6 settings, the
 * display registers), and hands each command, decoded and with all the state
 * it is drawn with, to a renderer: a PsxRenderer, a table of callbacks.
 * The renderer owns VRAM: transfers to, from and inside it go through the
 * table too, so a back end on a 3D API can keep VRAM on the graphics card.
 *
 * The software renderer (gpu_soft.c, gpu_soft.h) is the reference: it draws
 * by the hardware's rules, as psx-spx (problemkaputt.de/psx-spx.htm, "GPU")
 * describes them and, for the sub-pixel details psx-spx leaves open, as
 * Mednafen's and DuckStation's measurements of the hardware do.  It is
 * checked against an emulator's VRAM (port/gpu/tools/gpu_replay.c).
 *
 * Nothing here depends on the game or on libgpu.  Host byte order is
 * assumed little-endian where words are split into halfwords.
 */
#ifndef PORT_GPU_H
#define PORT_GPU_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PSXGPU_VRAM_W 1024
#define PSXGPU_VRAM_H 512

/* ------------------------------------------------------------------ */
/* what the front end hands the renderer */

/* The state a primitive is drawn with: E1-E6 as they were (a textured
   polygon's texpage already applied), and the primitive's CLUT. */
typedef struct PsxDrawState {
    uint16_t tpage_x, tpage_y;   /* texture page base, in halfwords */
    uint8_t tex_depth;           /* 0 4-bit, 1 8-bit, 2 15-bit (3 is 2) */
    uint8_t abr;                 /* semi-transparency mode: 0 B/2+F/2, 1 B+F, 2 B-F, 3 B+F/4 */
    uint8_t dither;              /* E1 bit 9 */
    uint8_t draw_to_display;     /* E1 bit 10 */
    uint8_t rect_flip_x, rect_flip_y; /* E1 bits 12, 13 */
    uint16_t clut_x, clut_y;     /* the primitive's CLUT, in halfwords */
    uint8_t tw_mask_x, tw_mask_y, tw_ofs_x, tw_ofs_y; /* E2, in units of 8 */
    int16_t clip_x0, clip_y0, clip_x1, clip_y1;       /* E3/E4, inclusive */
    int16_t ofs_x, ofs_y;        /* E5, already added to the vertices */
    uint16_t mask_set;           /* 0x8000 when E6 bit 0 */
    uint16_t mask_check;         /* 0x8000 when E6 bit 1 */
} PsxDrawState;

typedef struct PsxVertex {
    int32_t x, y;                /* drawing offset added */
    uint8_t r, g, b;
    uint8_t u, v;
} PsxVertex;

enum {
    PSXPRIM_SHADED = 1 << 0,     /* gouraud (else every vertex has v[0]'s colour) */
    PSXPRIM_TEXTURED = 1 << 1,
    PSXPRIM_RAW = 1 << 2,        /* texture not modulated by the colour */
    PSXPRIM_SEMI = 1 << 3,       /* semi-transparent */
};

/* The host's hints (PsxPrim.hint) are a chain: each kind is a structure
   that starts with a PsxHint, its magic saying which kind it is, `next` the
   next hint of the same primitive (or NULL).  So several feeders (the wide
   picture's HUD sides, sub-pixel vertices, a glyph...) can each hang theirs
   on one primitive; a renderer takes the kinds it knows (psxhint_find). */
typedef struct PsxHint {
    uint32_t magic;
    const struct PsxHint *next;
} PsxHint;

static inline const void *psxhint_find(const void *hint, uint32_t magic) {
    const PsxHint *h;
    for (h = (const PsxHint *)hint; h; h = h->next)
        if (h->magic == magic)
            return h;
    return NULL;
}

/* A polygon (3 or 4 vertices: a quad is drawn as v0-v1-v2 then v1-v2-v3),
   a line segment (2: a polyline comes as its segments), or a rectangle (1:
   its top-left, with w and h). */
typedef struct PsxPrim {
    uint8_t op;                  /* the GP0 command byte */
    uint8_t flags;               /* PSXPRIM_* */
    uint8_t nverts;
    uint16_t w, h;               /* rectangles */
    PsxVertex v[4];
    PsxDrawState st;
    /* the host's hints for this primitive, or NULL: whatever the feeder set
       with psxgpu_set_hint() (libgpu's DrawOTag hook: a chain of PsxHints,
       above).  The software renderer ignores it. */
    const void *hint;
} PsxPrim;

/* the display's registers (GP1), and GPUSTAT's display bits */
typedef struct PsxDisplay {
    int x, y;                    /* display area start in VRAM (GP1(05)) */
    int x1, x2, y1, y2;          /* display ranges (GP1(06), GP1(07)) */
    int mode;                    /* GP1(08) bits 0-6 */
    int off;                     /* GP1(03) bit 0 */
} PsxDisplay;

/* picture size of a display state: the mode's width (256/320/368/512/640),
   the vertical range's height (doubled interlaced) */
void psxgpu_display_size(const PsxDisplay *d, int *w, int *h);

/* The renderer.  Every callback may be NULL (then nothing happens; a NULL
   vram_read reads zeros).  The VRAM callbacks take the rectangle already
   cut to the GPU's sizes (w 1..1024, h 1..512) and wrap at VRAM's edges. */
typedef struct PsxRenderer {
    void *ctx;
    void (*polygon)(void *ctx, const PsxPrim *p);
    void (*line)(void *ctx, const PsxPrim *p);
    void (*rect)(void *ctx, const PsxPrim *p);
    /* GP0(02): x a multiple of 16, w rounded up to 16; no clip, no mask */
    void (*fill)(void *ctx, int x, int y, int w, int h, uint16_t color);
    /* GP0(A0): w*h halfwords, rows of w, with E6's mask settings */
    void (*vram_write)(void *ctx, int x, int y, int w, int h, const uint16_t *data,
                       uint16_t mask_set, uint16_t mask_check);
    /* GP0(C0) */
    void (*vram_read)(void *ctx, int x, int y, int w, int h, uint16_t *out);
    /* GP0(80) */
    void (*vram_copy)(void *ctx, int sx, int sy, int dx, int dy, int w, int h,
                      uint16_t mask_set, uint16_t mask_check);
    /* the display registers changed */
    void (*display)(void *ctx, const PsxDisplay *d);
} PsxRenderer;

/* ------------------------------------------------------------------ */
/* the front end */

typedef struct PsxGpu {
    PsxRenderer r;

    /* GP0's state (E1-E6) */
    PsxDrawState st;
    uint32_t e1, e2, e3, e4, e5, e6; /* the last words, for GP1(10) */

    /* command assembly */
    uint32_t cmd[16];
    int cmd_len, cmd_need;
    int poly_line;               /* in a polyline: 1 + the segments drawn */
    /* CPU-to-VRAM (1) or VRAM-to-CPU (2) transfer in progress */
    int xfer;
    int xfer_x, xfer_y, xfer_w, xfer_h;
    size_t xfer_pos, xfer_size;  /* in halfwords */
    uint16_t *xfer_buf;          /* the whole rectangle */
    uint32_t read_latch;         /* GPUREAD outside a transfer */

    /* GP1's state */
    uint32_t status;             /* GPUSTAT's state bits */
    PsxDisplay disp;

    const void *hint;
    uint64_t prims;              /* primitives decoded, for statistics */
} PsxGpu;

/* GP1(00)'s state; the renderer's VRAM is the renderer's business.
   psxgpu_free() before initialising a PsxGpu again. */
void psxgpu_init(PsxGpu *g, const PsxRenderer *r);
void psxgpu_free(PsxGpu *g);
void psxgpu_reset(PsxGpu *g);

/* a word written to GP0 (0x1F801810) or DMA'd in channel 2 */
void psxgpu_gp0(PsxGpu *g, uint32_t word);
void psxgpu_gp0_words(PsxGpu *g, const uint32_t *words, size_t n);
/* a word written to GP1 (0x1F801814) */
void psxgpu_gp1(PsxGpu *g, uint32_t word);
/* GPUREAD: VRAM-to-CPU data during a transfer, else the last GP1(10) answer */
uint32_t psxgpu_read(PsxGpu *g);
/* GPUSTAT, with the GPU always ready (it draws as it is fed) */
uint32_t psxgpu_status(const PsxGpu *g);
/* the hint the next primitives carry (PsxPrim.hint), until changed */
static inline void psxgpu_set_hint(PsxGpu *g, const void *hint) { g->hint = hint; }

#ifdef __cplusplus
}
#endif

#endif /* PORT_GPU_H */
