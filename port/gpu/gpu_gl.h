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

/* Precise vertices for a primitive (sub-pixel, from the GTE), a hint in
   PsxPrim.hint's chain (gpu.h's PsxHint, magic PSXGL_PRECISE_MAGIC).  When
   a polygon has one, its coverage and plane come from these instead of the
   integer vertices (already offset by the drawing offset, as v[].x).
   Nothing produces them yet. */
#define PSXGL_PRECISE_MAGIC 0x56585350u /* "PSXV" */
typedef struct PsxGlPrecise {
    PsxHint h;
    float x[4], y[4];
} PsxGlPrecise;

/* ---- the wide picture (widescreen: gl_wide.c, port/gpu/README.md "The
   wide picture") ----

   The game draws its 4:3 frame into VRAM as ever (the target, and VRAM,
   stay exactly what they were).  Besides, each "screen" (a drawing area as
   wide and as high as the display, at the display's column: the two
   buffers the game flips) has a wide image, `off` native columns wider on
   each side, that every primitive drawn into the screen is drawn into too,
   moved by off.  In a draw call begun with world set (psxgl_wide_begin)
   the primitives drawn with the whole screen as their drawing area are
   clipped at the wide image's edges instead, so the game's own projection
   goes on into the sides; a rectangle of the 2D spanning the screen from
   edge to edge is widened to the wide edges; a primitive with a
   PsxGlWideHint moves by side * off (the HUD at the sides).  Fills,
   uploads and copies into a screen are mirrored into its wide image (a
   fill as wide as the screen fills its sides too; an upload touching the
   screen's edge blacks out the side beyond it, in its rows: full-screen
   pictures and movies are pillarboxed).  The display shows the wide image
   of the screen it shows when that screen's last draw call was a world
   one, else the 4:3 picture in the middle, black at the sides. */
#define PSXGL_WIDE_MAGIC 0x45444957u /* "WIDE" */
typedef struct PsxGlWideHint {
    PsxHint h;
    int side;  /* -1: moved off columns left, 1: right, 0: not moved */
} PsxGlWideHint;

/* the picture's shape (width over height, as shown: 4:3 is 1.333...); 0 or
   anything up to 4:3 turns the wide picture off (the default) */
void psxgl_set_aspect(PsxGl *gl, double aspect);
double psxgl_aspect(const PsxGl *gl);
/* a draw call's start (world: the game's 3D view is in it) and end */
void psxgl_wide_begin(PsxGl *gl, int world);
void psxgl_wide_end(PsxGl *gl);
/* the polygons drawn from now on (on: 1) go into the wide picture alone,
   past the 4:3 screen (the host's sky columns), not the target */
void psxgl_wide_only(PsxGl *gl, int on);
/* the columns each side of a picture `w` native pixels wide at the aspect */
int psxgl_wide_off(const PsxGl *gl, int w);

typedef struct PsxGlStats {
    uint64_t prims, tris, draws, batches;
    uint64_t sync_blocks;        /* 16x16 blocks brought down from the target to the native image */
    uint64_t sync_events;        /* times a draw, read or copy needed that */
    uint64_t uploads, fills, reads, copies;
    uint64_t flush_overlap, flush_state, flush_texture, flush_vram, flush_full;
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

#ifdef __cplusplus
}
#endif

#endif /* PORT_GPU_GL_H */
