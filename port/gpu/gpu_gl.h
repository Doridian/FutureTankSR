/* FutureTankSR: the accelerated renderer, OpenGL 3.3 core or OpenGL ES 3.0
 * (WebGL 2), a PsxRenderer like the software one (gpu.h, port/gpu/README.md,
 * "The GL renderer").
 *
 * VRAM is two images on the graphics card: the native one (1024x512, 16 bits
 * a pixel, the texture every primitive samples its texels and CLUTs from)
 * and a colour target at the internal resolution (scale times native) that
 * stands for all of VRAM and that the primitives are drawn into.  The
 * target is always current; the native image is brought up to date from it
 * where it was drawn (16x16 blocks) before anything reads it: a texture or
 * a CLUT, a VRAM-to-CPU or VRAM-to-VRAM transfer.  Transfers to VRAM and
 * fills write both.  At scale 1 with dithering the drawing follows the
 * software renderer's rules (the same plane equations, in integers);
 * gl-check measures what differs.
 *
 * The caller owns the GL context: everything here must be called with it
 * current.  Nothing here depends on SDL, the game or libgpu.
 */
#ifndef PORT_GPU_GL_H
#define PORT_GPU_GL_H

#include <stdint.h>

#include "gpu.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct PsxGl PsxGl;

typedef struct PsxGlOptions {
    int scale;   /* internal resolution, times native (1..8; clamped to what the GL can hold) */
    int msaa;    /* samples (0 or 1: none); only at scales above 1 is it worth it */
    int dither;  /* -1: the GPU's dithering at scale 1, none above; 0 never; 1 always */
} PsxGlOptions;

/* Precise vertices for a primitive (sub-pixel, from the GTE), passed in
   PsxPrim.hint: the first field must be PSXGL_PRECISE_MAGIC.  When a
   polygon's hint is one, its coverage and plane come from these instead of
   the integer vertices (already offset by the drawing offset, as v[].x).
   Nothing produces them yet. */
#define PSXGL_PRECISE_MAGIC 0x56585350u /* "PSXV" */
typedef struct PsxGlPrecise {
    uint32_t magic;
    float x[4], y[4];
} PsxGlPrecise;

/* A character of a bitmap font, passed in PsxPrim.hint (--hd-text,
   gl_text.c): a textured quad whose texture rectangle is one character's
   cell.  With text on (psxgl_text_set) and above scale 1, the quad is drawn
   from that font's outline glyph instead of its texels, with the
   primitive's colour and semi-transparency.  The hint must stay valid
   while the renderer may keep it (a static table: the host's hdtext.c). */
#define PSXGL_GLYPH_MAGIC 0x54585350u /* "PSXT" */
typedef struct PsxGlGlyph {
    uint32_t magic;
    uint8_t font;                /* which font (0..PSXGL_TEXT_FONTS-1) */
    uint8_t ch;                  /* the character (ASCII) */
    uint8_t cell_w, cell_h;      /* its cell, texels */
} PsxGlGlyph;

#define PSXGL_TEXT_FONTS 4

/* A drop shadow drawn into a bitmap font's glyphs: its texels are the
   glyph's of an intensity (the largest of the 5-bit components) up to
   `level`, the ink's outline moved dx, dy texels.  The outline glyph gets
   one too, in that texel's colour. */
typedef struct PsxGlTextShadow {
    int dx, dy, level;
} PsxGlTextShadow;

/* --hd-text: the outline font (TrueType/OpenType, its bytes kept by the
   caller) the glyphs of font `font` are drawn from, and the shadow its
   bitmap glyphs have (NULL: none); ttf NULL turns that font's replacement
   off.  Returns 0 if the font can't be read. */
int psxgl_text_set(PsxGl *gl, int font, const unsigned char *ttf, const PsxGlTextShadow *shadow);

typedef struct PsxGlStats {
    uint64_t prims, tris, draws, batches;
    uint64_t sync_blocks;        /* 16x16 blocks brought down from the target to the native image */
    uint64_t sync_events;        /* times a draw, read or copy needed that */
    uint64_t uploads, fills, reads, copies;
    uint64_t flush_overlap, flush_state, flush_texture, flush_vram, flush_full;
    uint64_t glyphs;             /* characters drawn from an outline font (--hd-text) */
} PsxGlStats;

/* Creates the renderer in the current context (GL 3.3 core or ES 3.0:
   the GLSL is chosen from the context).  VRAM is zero.  NULL, with a message
   on stderr, if the context can't do it. */
PsxGl *psxgl_create(const PsxGlOptions *o);
void psxgl_destroy(PsxGl *gl);
PsxRenderer psxgl_renderer(PsxGl *gl);

/* the internal resolution: VRAM is kept, brought to the new size */
void psxgl_set_scale(PsxGl *gl, int scale);
int psxgl_scale(const PsxGl *gl);
int psxgl_max_scale(const PsxGl *gl);

/* draws what is queued */
void psxgl_flush(PsxGl *gl);

/* The displayed picture (the last `display` state) at the internal
   resolution: the display area times the scale (24-bit displays at
   native), *w by *h.  psxgl_present draws it into the framebuffer fb
   (0: the window's) at x, y, w, h (GL window coordinates), filtered, the
   right way up; the rest of fb is left alone.  psxgl_display_rgba reads it
   into memory: bytes R, G, B, 0xFF, rows top first; the buffer is the
   renderer's, valid until the next call.  0 when the display is empty. */
int psxgl_display_size(const PsxGl *gl, int *w, int *h);
void psxgl_present(PsxGl *gl, unsigned fb, int x, int y, int w, int h);
const uint32_t *psxgl_display_rgba(PsxGl *gl, int *w, int *h);

const PsxGlStats *psxgl_stats(const PsxGl *gl);

/* when VRAM's x, y, w, h (wrapping) was last written (a count that grows
   with every draw, transfer, fill and copy): what was read from there is
   still current while this stays the same */
uint32_t psxgl_vram_serial(const PsxGl *gl, int x, int y, int w, int h);

/* In-between images (FutureTankSR's --interpolate, port/host/interp.c).
   psxgl_twin_begin() starts drawing into a second target, the twin, a copy
   of the target's VRAM area x, y, w, h (native pixels) as it is, and shows
   the display from disp_x, disp_y; every primitive and fill then goes into
   the twin, VRAM transfers and copies are dropped, textures are read from
   the native image as it is.  psxgl_present() and psxgl_display_rgba()
   show the twin until psxgl_twin_end(), which puts the target, its dirty
   blocks and the display back as they were: VRAM is never changed. */
void psxgl_twin_begin(PsxGl *gl, int x, int y, int w, int h, int disp_x, int disp_y);
void psxgl_twin_end(PsxGl *gl);
int psxgl_twin_active(const PsxGl *gl);

#ifdef __cplusplus
}
#endif

#endif /* PORT_GPU_GL_H */
