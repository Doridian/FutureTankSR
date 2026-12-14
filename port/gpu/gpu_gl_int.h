/* FutureTankSR: the GL renderer's insides (gpu_gl.c), shared with the wide
 * picture (gl_wide.c).  Not an interface: only port/gpu's GL files include
 * it. */
#ifndef PORT_GPU_GL_INT_H
#define PORT_GPU_GL_INT_H

#include "gl_api.h"

#include "gpu_gl.h"

#define VW PSXGPU_VRAM_W
#define VH PSXGPU_VRAM_H
#define BLK 16                    /* the dirty blocks, native pixels */
#define BW (VW / BLK)             /* 64: a row of blocks is one uint64_t */
#define BH (VH / BLK)
#define MAX_VERTS 49152           /* a batch, in vertices (triangles x 3) */
#define MAX_SEMI 4096             /* semi-transparent primitives' shapes a batch checks against */
#define GRID_CELL 32              /* their grid's cells, native pixels */
#define GRID_W (VW / GRID_CELL)
#define GRID_H (VH / GRID_CELL)

/* one vertex of a triangle; everything but the position is the triangle's */
typedef struct {
    float x, y;                   /* native position (the offset added) */
    float z;                      /* the primitive's place in the drawing order (the depth test) */
    float mv;                     /* --interpolate's kept frames: its corner's slot in the moves + 1 (0: none;
                                     a line's corner 0, c1[3] the weight of its corner 1: psxgl_keep_draw) */
    float cx, cy;                 /* the plane's origin: the core vertex */
    uint8_t c0[4];                /* the plane at the core: u, v, r, g */
    uint8_t c1[4];                /* b, flags, the precise path's flags, a line's corner 1's weight (mv) */
    int32_t dx[4];                /* d/dx of u, v, r, g: 12 fraction bits */
    int32_t dy[4];
    int32_t db[2];                /* db/dx, db/dy */
    uint16_t tex[4];              /* tpage_x | depth << 12, tpage_y, clut_x, clut_y */
    uint8_t tw[4];                /* texture window: mask x, y, offset x, y (units of 8) */
    float pu[3], pv[3], pw[3];    /* perspective (EF_PERSP): u w, v w and w at the core, d/dx, d/dy */
    uint8_t uvb[4];               /* the triangle's u min, u max, v min, v max (EF_PERSP, EF_FILTER, EF_SHARP, EF_XBR; EF_VEC: the image's) */
    int32_t rb[2];                /* EF_REPL: the atlas pixel of the page's texel (0, 0) (gl_pack.c) */
    uint16_t rbox[4];             /* the replacement's pixels in the atlas, inclusive */
    uint16_t rk[4];               /* its scale k, atlas layer, semi-transparency bit (0 the texel's, 1 set,
                                     2 clear), coverage blended (bit 0: 1) or cut at half (0) | the CLUT
                                     relation's row + 1 << 1 (0: none, gl_pack.c's rel_make) */
} GlVtx;

/* GlVtx.c1[2]: the precise path's flags (gl_precise.c) */
enum {
    EF_PERSP = 1 << 0,            /* texture coordinates from pu, pv / pw */
    EF_FILTER = 1 << 1,           /* bilinear, after the CLUT */
    EF_SHARP = 1 << 2,            /* the 2D art: sharp bilinear (gl_pack.c) */
    EF_XBR = 1 << 3,              /* the 2D art: xBR */
    EF_REPL = 1 << 4,             /* a resource pack's replacement (rb, rbox, rk) */
    EF_VEC = 1 << 5,              /* --hd-hud: a traced image (gl_hud.c: rb, rbox, rk[0] its scale k, uvb its texels) */
};

/* what gl_pack.c (or gl_hud.c) adds to a polygon's triangles (gl_pack.c's psxgl__pack_prim) */
typedef struct GlExtra {
    int ef;                       /* EF_SHARP, EF_XBR, EF_REPL, EF_VEC */
    int semi;                     /* batched as a semi-transparent one (part-covered pixels) */
    uint8_t uvb[4];
    int32_t rb[2];
    uint16_t rbox[4];
    uint16_t rk[4];
} GlExtra;

typedef struct {
    int x0, y0, x1, y1;           /* inclusive */
} Box;

/* a semi-transparent primitive's shape in a batch: its box, and when it is
   a triangle its corners (what the overlap test checks against) */
typedef struct {
    Box b;
    float x[3], y[3];
    int tri;
    unsigned seen;                /* the test that saw it last */
} GlSemi;

/* a batch of triangles for one image (port/gpu/README.md, "The GL
   renderer": a batch ends at a change of drawing area or mask check, a
   primitive overlapping an earlier semi-transparent one, or when full) */
typedef struct GlBatch {
    GlVtx *v;
    int nv;
    int abr, mask_check, semi;    /* its semi-transparency mode, mask check, any semi prims */
    Box clip;
    GlSemi *semis;                /* MAX_SEMI */
    int nsemi;
    Box su;                       /* their boxes' union (pass 2's copy) */
    /* the semi-transparent shapes by grid cell: lists of nodes (cell_gen
       not gen: empty) */
    int32_t cell[GRID_W * GRID_H];
    unsigned cell_gen[GRID_W * GRID_H];
    unsigned gen, seen;
    int32_t *node_next, *node_semi;
    int nnode, cap_node;
    int open;
    int hi;                       /* the target's batch (its blocks get dirty) */
} GlBatch;

/* what a batch is drawn into */
typedef struct GlDest {
    GLuint fbo;                   /* drawn into: the multisampled one, or the image's */
    GLuint tex;                   /* the image, when fbo is its (0: multisampled) */
    GLuint copy_fbo, copy_tex;    /* pass 2's copy of it, the image's size */
    int pw, ph;                   /* its size in pixels */
    int dox, doy;                 /* where native (0, 0) of the dithering's pattern is */
    int *ms_dirty;                /* set when drawn into a multisampled one */
} GlDest;

/* --interpolate's kept frames (psxgl_keep_frame): each frame's batches as
   they were drawn, their vertices left in buffers on the GPU, drawn again
   for an in-between image with each corner moved (psxgl_keep_draw) */
#define KEEPS 4
#define KEEP_CHUNK (16 << 20)     /* a buffer's bytes: a full batch (MAX_VERTS) fits */
enum { KEEP_BATCH, KEEP_FILL, KEEP_ZCLEAR };
typedef struct {
    uint8_t kind;
    int8_t dest;                  /* KEEP_BATCH: -1 the target, else the wide picture's screen */
    unsigned serial;              /* that screen's (psxgl__wide_screen_of) */
    int chunk, first, count;      /* its vertices: a buffer's */
    Box clip, su;
    int abr, mask_check, semi;
    int x, y, w, h;               /* KEEP_FILL */
    uint16_t color;
} GlKeepOp;
typedef struct {
    GLuint buf, vao;
} GlKeepChunk;
typedef struct {
    GlKeepOp *ops;
    int nops, cap;
    GlKeepChunk *chunks;
    int nchunks, chunk_cap;
    int cur;                      /* the buffer written now, and its bytes written */
    size_t used;
    int ok;                       /* whole: nothing lost since it began */
    uint8_t *semi;                /* by a primitive's first slot: blended in pass 2 (psxgl_keep_semi) */
    int semi_n, semi_cap;
} GlKeep;

typedef struct GlWide GlWide;
typedef struct GlPack GlPack;
typedef struct GlHud GlHud;

struct PsxGl {
    int es;                       /* an ES 3.0 context (GLSL ES 3.00) */
    int tex_barrier;              /* glTextureBarrier (GL 4.5, ARB_ or NV_texture_barrier): pass 2 reads the image */
    int scale, max_scale, msaa, dither_opt;
    int hw, hh;                   /* hi's size */

    GLuint vram_tex, vram_fbo;
    GLuint hi_tex, hi_fbo;        /* the target (resolved, with msaa) */
    GLuint ms_rb, ms_fbo;         /* msaa: what is drawn into */
    int ms_dirty;                 /* drawn into ms since the last resolve */
    GLuint tmp_tex, tmp_fbo;      /* VRAM-to-VRAM copies' buffer at native size, R16UI */
    GLuint thi_tex, thi_fbo;      /* and at hi's, RGB10_A2 */
    GLuint out_tex, out_fbo;      /* the display, RGBA8 */
    int out_w, out_h;

    GLuint prog_draw, prog_down, prog_up, prog_disp, prog_copy, prog_fillu, prog_fillf;
    GLint u_draw_mask_check, u_draw_scale, u_draw_vscale, u_draw_size, u_draw_pass, u_draw_abr, u_draw_dither,
        u_draw_dorg;
    GLint u_down_scale, u_up_scale, u_up_size;
    GLint u_disp_scale, u_disp_org, u_disp_mode, u_disp_size, u_disp_xpad;
    GLint u_copy_off, u_copy_size;
    GLuint vao, vbo, qvao, qvbo;

    GlBatch hb;                   /* the target's batch */
    uint32_t zcount;              /* primitives so far, for GlVtx.z (the depth buffers cleared when it wraps) */
    float zcur;

    uint64_t dirty[BH];           /* blocks of hi newer than vram */
    uint32_t wserial[BH][BW];     /* each block's last write (wcount then) */
    uint32_t wcount;
    struct GlText *text;          /* --hd-text's atlas, or NULL */
    struct GlPack *pack;          /* resource packs and the 2D filter (gl_pack.c) */
    struct GlHud *hud;            /* --hd-hud's traced images (gl_hud.c) */
    unsigned dirty_gen;           /* changes when a block gets dirty */

    PsxDisplay disp;
    uint32_t *rgba;
    size_t rgba_cap;
    uint16_t *rowbuf;
    size_t rowbuf_cap;
    PsxGlStats st;

    GlWide *wide;                 /* the wide picture (gl_wide.c), NULL when off */
    int wide_only;                /* primitives drawn into the wide picture alone */
    double aspect;                /* psxgl_set_aspect's (0: off) */
    PsxGlEnhance enh;             /* psxgl_set_enhance's */
    GLint u_draw_true, u_disp_true;

    /* --interpolate's in-between images (psxgl_twin_begin): a second target
       drawn into in place of the first, and the state put back after */
    int twin;                     /* drawing into the twin */
    int tw_skip_hi;               /* and the wide picture's screen is shown: the 4:3 twin not drawn into */
    GLuint tw_hi_tex, tw_hi_fbo, tw_ms_rb, tw_ms_fbo;
    int tw_w, tw_h, tw_msaa;
    int tw_ms_dirty;
    GLuint prog_twin;
    GlKeep keep[KEEPS];
    int keep_cur;                 /* the kept frame batches go into (-1: none) */
    float mv_base;                /* the primitive's first slot + 1 (0: none), its corners' GlVtx.mv */
    /* the moves' records (psxgl_keep_records), RGBA32F, rows of 1024 texels:
       [0] the slots' (a texel each), [1] the vertices' (three each) */
    GLuint mv_tex[2];
    int mv_rows[2];               /* the textures' rows */
    int mv_cap[2];                /* the buffers' rows */
    float *mv_buf[2];
    float mv_world[4 * 12];       /* the views' maps for the held vertices: a mat3 by columns, then a vec3 */
    GLint u_draw_move, u_draw_t, u_draw_wa, u_draw_wb;
    uint64_t tw_dirty[BH];
    unsigned tw_dirty_gen;
    PsxDisplay tw_disp;
};

/* quads for the copy programs (native or hi positions) */
typedef struct {
    float v[6 * 2 * 64];
    int n;
} Quads;

/* gpu_gl.c's, for gl_wide.c */
GLuint psxgl__link(PsxGl *gl, const char *vs, const char *fs);
/* the fragment shader from n pieces, in order */
GLuint psxgl__link_parts(PsxGl *gl, const char *vs, const char *const *fs, int n);
extern const char *psxgl__vs_quad;
void psxgl__make_target(GLuint *tex, GLuint *fbo, GLenum fmt, int w, int h);
void psxgl__free_target(GLuint *tex, GLuint *fbo);
/* a multisampled renderbuffer and its framebuffer of w x h, n samples; 0 if it can't be had */
int psxgl__make_ms(GLuint *rb, GLuint *fbo, int n, int w, int h);
void psxgl__quad_add(Quads *q, float x0, float y0, float x1, float y1);
void psxgl__quads_draw(PsxGl *gl, Quads *q);
void psxgl__set_vsize(GLuint prog, float w, float h);
void psxgl__flush_batch(PsxGl *gl, GlBatch *b, const GlDest *d);
/* a batch's arrays (0: no memory), and freed */
int psxgl__batch_init(GlBatch *b);
void psxgl__batch_free(GlBatch *b);
/* a framebuffer primitives are drawn into deleted (its depth buffer with it) */
void psxgl__delete_fbo(GLuint *fbo);
void psxgl__resolve(PsxGl *gl);
/* a primitive's triangles into a batch, as for the target (the texture
   already brought down) */
void psxgl__poly_into(PsxGl *gl, GlBatch *b, const PsxPrim *p);
void psxgl__line_into(PsxGl *gl, GlBatch *b, const PsxPrim *p);
void psxgl__rect_into(PsxGl *gl, GlBatch *b, const PsxPrim *p);
/* the display into out (sized *wp x *hp) as gpu_gl.c draws it, at x pad
   pixels in (out's size w + 2 pad); 0 when the display is empty */
int psxgl__display_into(PsxGl *gl, int pad, int *wp, int *hp);
/* out (RGBA8, filtered) made w x h, bound and cleared to black */
void psxgl__out_begin(PsxGl *gl, int w, int h);

/* gl_precise.c's, for gpu_gl.c: the precise hint a polygon is drawn with
   (NULL: none; --interpolate's moved ones always, the precise path's above
   scale 1 with an option on) */
const PsxGlPrecise *psxgl__precise(const PsxGl *gl, const PsxPrim *p);
/* a textured triangle's perspective planes and flags into t (its core at
   t->cx, t->cy), from its polygon's hint pr: x, y its vertices' positions,
   u, v their texture coordinates, w their 1 / depth */
void psxgl__precise_tri(const PsxGl *gl, GlVtx *t, const PsxGlPrecise *pr, const float x[3], const float y[3],
                        const int u[3], const int v[3], const float w[3]);
/* the true colour's uniform (u_true) for the programs that have it */
int psxgl__true_color(const PsxGl *gl);

/* gl_pack.c's, for gpu_gl.c */
extern const char *const psxgl__fs_pack[2]; /* the draw program's functions for EF_SHARP, EF_XBR, EF_REPL */
int psxgl__pack_create(PsxGl *gl);
void psxgl__pack_free(PsxGl *gl);
void psxgl__pack_bind(PsxGl *gl);       /* the atlas to its unit (4), before a batch is drawn */
/* a textured polygon's extras (0: none); uv its u, v range */
int psxgl__pack_prim(PsxGl *gl, const PsxPrim *p, int umin, int umax, int vmin, int vmax, GlExtra *ex);
/* VRAM changed: an upload (data, before sync_up), a fill, a copy's destination */
void psxgl__pack_upload(PsxGl *gl, int x, int y, int w, int h, const uint16_t *data);
void psxgl__pack_vram(PsxGl *gl, int x, int y, int w, int h);
/* the target's box drawn into (mark_dirty) */
void psxgl__pack_drawn(PsxGl *gl, int x0, int y0, int x1, int y1);
/* an upload's piece x, y, w, h into the target from a replacement or with
   the 2D filter: 1 if done (else gpu_gl.c's sync_up) */
int psxgl__pack_up(PsxGl *gl, int x, int y, int w, int h);

/* gl_hud.c's, for gpu_gl.c */
int psxgl__hud_create(PsxGl *gl);
void psxgl__hud_free(PsxGl *gl);
int psxgl__hud_on(const PsxGl *gl);
void psxgl__hud_bind(PsxGl *gl);        /* the atlas to its unit (6), before a batch is drawn */
/* the image a textured polygon with an image hint shows, traced at k
   pixels a texel: its extras (EF_VEC) into ex; 0: draw its texels */
int psxgl__hud_image(PsxGl *gl, const PsxPrim *p, const PsxGlHud *hint, int k, GlExtra *ex);
/* VRAM changed (after PsxGl's serials of it were stepped): an upload, a
   fill; a copy, before (after 0) and after (1) its serials were stepped */
void psxgl__hud_upload(PsxGl *gl, int x, int y, int w, int h, const uint16_t *data);
void psxgl__hud_fill(PsxGl *gl, int x, int y, int w, int h, uint16_t color);
void psxgl__hud_copy(PsxGl *gl, int sx, int sy, int dx, int dy, int w, int h, int after);

/* gl_wide.c's, for gpu_gl.c */
void psxgl__wide_free(PsxGl *gl);
void psxgl__wide_prim(PsxGl *gl, const PsxPrim *p, int kind); /* kind: 0 polygon, 1 line, 2 rectangle */
void psxgl__wide_flush(PsxGl *gl);
void psxgl__wide_fill(PsxGl *gl, int x, int y, int w, int h, uint16_t color);
void psxgl__wide_mirror(PsxGl *gl, int x, int y, int w, int h, int upload); /* hi's rectangle into the screens */
void psxgl__wide_rescale(PsxGl *gl);
/* the display, wide: 1 if done (out as render_display leaves it) */
int psxgl__wide_display(PsxGl *gl, int *wp, int *hp);
int psxgl__wide_display_size(const PsxGl *gl, int *w, int *h);
/* psxgl_twin_begin's (begin 1) and end's: the screens in x, y, w, h get a
   twin image drawn into in place of theirs, the others none (nothing is
   drawn into them), and no screen is made or freed until the end */
int psxgl__wide_twin(PsxGl *gl, int begin, int x, int y, int w, int h);
/* the screen whose batch b is (its index, and its serial: changed when it
   is made again), -1 none; screen i's destination for a kept batch: 1, or
   0 when it isn't twinned, 2 when it is gone or was made again since
   (serial 0: any), -1 past the last screen */
int psxgl__wide_screen_of(const PsxGl *gl, const GlBatch *b, unsigned *serial);
int psxgl__wide_dest(PsxGl *gl, int i, unsigned serial, GlDest *d);

#endif /* PORT_GPU_GL_INT_H */
