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
#include "texpack.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct PsxGl PsxGl;

typedef struct PsxGlOptions {
    int scale;   /* internal resolution, times native (1..8; clamped to what the GL can hold) */
    int msaa;    /* samples (0 or 1: none); only at scales above 1 is it worth it */
    int dither;  /* -1: the GPU's dithering at scale 1, none above; 0 never; 1 always */
} PsxGlOptions;

/* A polygon of the 3D world, with its precise vertices (from the GTE's
   precise path: port/host/precise.c), a hint in PsxPrim.hint's chain
   (gpu.h's PsxHint, magic PSXGL_PRECISE_MAGIC).  Above scale 1 and as
   psxgl_set_enhance() says: with subpixel, its coverage and planes come
   from the integer vertices moved by (dx, dy) (sub-pixel: each within a
   pixel); with perspective and w[] given, its texture coordinates are
   interpolated perspective-correctly; with a filter, its texels are
   filtered.  --interpolate's in-between pictures (port/host/interp.c)
   move a polygon's vertices with one too (moved: at any scale, whatever
   the options), its offsets the move plus the precise path's.  The hint
   is read when the primitive is drawn (it needn't outlive the renderer's
   polygon call). */
#define PSXGL_PRECISE_MAGIC 0x56585350u /* "PSXV" */
typedef struct PsxGlPrecise {
    PsxHint h;
    float dx[4], dy[4];   /* added to the integer vertices (v[].x, v[].y) */
    float w[4];           /* each vertex's 1 / depth (any common scale, > 0), or w[0] 0: none */
    uint8_t world;        /* from the GTE's precise path: the enhancements apply */
    uint8_t moved;        /* the offsets include --interpolate's move */
} PsxGlPrecise;

/* the PlayStation's artefacts optional (docs/PORT.md, "The precise GTE
   path"), all above scale 1 only: scale 1 stays the GPU's rules */
enum { PSXGL_FILTER_NEAREST = 0, PSXGL_FILTER_BILINEAR = 1 };
typedef struct PsxGlEnhance {
    int subpixel;     /* the precise hints' sub-pixel vertices */
    int perspective;  /* their perspective-correct texture coordinates */
    int filter;       /* PSXGL_FILTER_*: their texels (after the CLUT, in the texture window) */
    int true_color;   /* gouraud shading and texture modulation in full precision (not cut
                         to 5 bits a component), every primitive but rectangles and glyphs */
} PsxGlEnhance;
void psxgl_set_enhance(PsxGl *gl, const PsxGlEnhance *e);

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
/* the draw call's world (psxgl_wide_begin's) and psxgl_wide_only's, as
   they are now (--interpolate records them with each primitive) */
void psxgl_wide_state(const PsxGl *gl, int *world, int *only);
/* the columns each side of a picture `w` native pixels wide at the aspect */
int psxgl_wide_off(const PsxGl *gl, int w);

/* A character of a bitmap font, passed in PsxPrim.hint (--hd-text,
   gl_text.c): a textured quad whose texture rectangle is one character's
   cell.  With text on (psxgl_text_set) and above scale 1, the quad is drawn
   from that font's outline glyph instead of its texels, with the
   primitive's colour and semi-transparency.  The hint must stay valid
   while the renderer may keep it (a static table: the host's hdtext.c). */
#define PSXGL_GLYPH_MAGIC 0x54585350u /* "PSXT" */
typedef struct PsxGlGlyph {
    PsxHint h;                   /* PSXGL_GLYPH_MAGIC */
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

/* ---- the HUD's line art (--hd-hud: gl_hud.c, hud_trace.c; docs/PORT.md
   "The HUD's line art") ----

   A primitive of the HUD, passed in PsxPrim.hint.  With the HUD on
   (psxgl_set_hud) and above scale 1:
   - PSXGL_HUD_IMAGE: a textured polygon that shows one image whole, its
     texels (u0, v0) to (u0 + tw - 1, v0 + th - 1) of its texture page (4- or
     8-bit), drawn from the image traced into vector outlines (each colour's
     shape, the staircases straightened and the curves rounded) at the
     pixels its texels become on the screen, each pixel's colour its CLUT
     entry's as the polygon is drawn, the outline's edge anti-aliased; the
     primitive's colour, shading and semi-transparency as ever.  The hint
     must stay valid while the renderer may keep it (a static table's);
   - PSXGL_HUD_SHAPE: a flat polygon (a convex one, of one colour) or a
     line, its edges anti-aliased at the target's resolution (a line one
     native pixel wide, as the GPU draws it), the rest as ever. */
#define PSXGL_HUD_MAGIC 0x44554850u /* "PHUD" */
enum { PSXGL_HUD_IMAGE = 1, PSXGL_HUD_SHAPE = 2 };
typedef struct PsxGlHud {
    PsxHint h;                   /* PSXGL_HUD_MAGIC */
    uint8_t kind;                /* PSXGL_HUD_* */
    uint8_t u0, v0;              /* PSXGL_HUD_IMAGE: its texels, tw x th from u0, v0 */
    uint16_t tw, th;
} PsxGlHud;
/* on (1) or off (0, the default) */
void psxgl_set_hud(PsxGl *gl, int on);

/* ---- resource packs and the 2D art's filter (gl_pack.c, port/gpu/README.md
   "Resource packs"; docs/PORT.md "Resource packs") ----

   A texture is named by its content as the game uploaded it: each upload
   (LoadImage: a TIM's image, a whole texture page, a full-screen picture)
   is a record of VRAM, hashed (FNV-1a 64 of its halfwords, row by row,
   seeded with its size).  A textured polygon whose texels (its u, v range
   in its texture page) lie inside one record samples that texture:
     t4-<texels>-<clut>   4-bit, through the CLUT (FNV-1a 64 of its 16 entries)
     t8-<texels>-<clut>   8-bit (256 entries)
     t4-<texels>, t8-...  the same image under any CLUT (looked up second)
     t15-<texels>         15-bit, and a picture uploaded into the display
   (16 hex digits each), its texel (u, v) the record's texel (u + ox, v + oy)
   where ox, oy is the texture page's corner within the record.  A
   replacement is straight RGBA8, k times as wide and high as the record's
   texels (a whole k >= 1); the polygons that sample the texture sample it
   instead (above scale 1 bilinear, at scale 1 each texel the average of
   its k x k pixels; alpha is coverage: 0 transparent,
   as the GPU's texel 0x0000 is, part-covered pixels blended over what is
   there; the semi-transparency bit from the original texel, or every
   texel's when the original's are all set or all clear), and an upload of
   a t15 picture is drawn into the target from it. */
typedef PsxPackHost PsxGlPackHost; /* (texpack.h) */
/* replace: draw the host's replacements (at scale 1, each texel the
   average of its pixels: texpack.h's psxpack_avg); dump: record what is
   sampled, for psxgl_pack_dump() */
void psxgl_pack_set(PsxGl *gl, const PsxGlPackHost *host, int replace, int dump);
/* every texture seen so far (with new texels since the last call) to the
   host's dump() */
void psxgl_pack_dump(PsxGl *gl);

/* the 2D art above scale 1: textured quads drawn square to the screen with
   no GTE behind them (the HUD, the menus, the pictures) and the uploads
   shown as they are (pictures, the movies), scaled by nearest texel (the
   GPU's), sharp bilinear (whole texels to the largest whole scale, then
   bilinear: the default) or xBR (level 1, edges along diagonals smoothed) */
enum { PSXGL_2D_NEAREST = 0, PSXGL_2D_SHARP = 1, PSXGL_2D_XBR = 2 };
void psxgl_set_2d_filter(PsxGl *gl, int filter);

typedef struct PsxGlStats {
    uint64_t prims, tris, draws, batches;
    uint64_t sync_blocks;        /* 16x16 blocks brought down from the target to the native image */
    uint64_t sync_events;        /* times a draw, read or copy needed that */
    uint64_t uploads, fills, reads, copies;
    uint64_t flush_overlap, flush_state, flush_texture, flush_vram, flush_full;
    uint64_t glyphs;             /* characters drawn from an outline font (--hd-text) */
    uint64_t pack_tris;          /* triangles drawn from a resource pack's replacement */
    uint64_t pack_uploads;       /* uploads drawn from one */
    uint64_t pack_textures;      /* replacements loaded */
    uint64_t pack_rels;          /* CLUT relations made (any-CLUT replacements under another CLUT) */
    uint64_t pack_unnamed[5];    /* --dump-textures: textured polygons no upload names, over VRAM drawn into,
                                    across two or more uploads, under an upload under 4x4, inside an upload
                                    changed since otherwise, outside every upload */
    uint64_t tris_2d;            /* triangles of the 2D art filtered (--2d-filter sharp, xbr) */
    uint64_t hud_traced;         /* --hd-hud: images traced */
    uint64_t hud_tris;           /* triangles drawn from a traced image */
    uint64_t hud_shapes;         /* flat polygons and lines anti-aliased */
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

/* The kept frames: an in-between image drawn from the frame's own batches,
   kept on the GPU as they were drawn, with each primitive's corners moved
   in the vertex shader (port/gpu/README.md, "Kept frames").
   psxgl_keep_frame() says which kept frame (slot 0-3, -1 none) what is
   drawn from now on goes into, the one before's batches drawn first; reset:
   it starts again.  psxgl_keep_prim() gives the next primitive's first slot
   in the moves (a polygon's corner k takes slot + k, a line's corners slot
   and slot + 1; -1 none: never moved).  The moves are worked out in the
   vertex shader from records, set once for a pair of frames and used by
   each image between them: psxgl_keep_records() has room for nslots
   slots' records (4 floats each: the corner's vertex record, -1 none; its
   kind | 4 whole pixels | its corner << 3 | its primitive's corners << 5,
   kind 0 not moved, 1 by its vertex, else by the others', 2 a sprite's
   corner by its centre's vertex; the precise path's offset to add, or the
   sprite's corner's offset from its centre) and nverts vertices' (12
   floats: the camera-space position in the frame shown, the projection's
   H, in the next, OFX, then OFY and its view + 1 where the world holds it
   still: where it was is then the view's map's), interp.c's rules;
   psxgl_keep_upload() gives them to the GPU with the four views' maps
   (world: 12 floats each, a 3x3 matrix by columns and a vector, from the
   next frame's camera space to the shown one's).  psxgl_keep_semi() says
   which of kept frame slot's primitives (by their first slots) are blended
   in a second pass, whose copies the moves must stay inside of: an array
   of *n flags.  Inside the twin, psxgl_keep_draw() draws the
   kept frame moved to t (reach: the largest move, which the semi-
   transparent batches' copies are grown by); 0 when it can't (a frame not
   kept whole: a screen made again since, no room).  psxgl_keep_drop()
   forgets every kept frame. */
void psxgl_keep_frame(PsxGl *gl, int slot, int reset);
void psxgl_keep_prim(PsxGl *gl, int slot);
int psxgl_keep_ok(const PsxGl *gl, int slot);
int psxgl_keep_records(PsxGl *gl, int nslots, int nverts, float **slots, float **verts);
void psxgl_keep_upload(PsxGl *gl, int nslots, int nverts, const float *world);
const uint8_t *psxgl_keep_semi(const PsxGl *gl, int slot, int *n);
int psxgl_keep_draw(PsxGl *gl, int slot, float t, float reach);
void psxgl_keep_drop(PsxGl *gl);

#ifdef __cplusplus
}
#endif

#endif /* PORT_GPU_GL_H */
