/* FutureTankSR: --interpolate, in-between images between the game's
 * frames (docs/PORT.md, "Frame rate").  The model is DozerEncore's
 * --interpolate (its docs/PORT.md, "`--interpolate`: in-between frames"):
 * the game runs as it does, and the renderer draws extra pictures between
 * two of its frames by moving each frame's vertices part of the way from
 * where the frame before had them.
 *
 * Steel Reign projects every vertex of its world on the GTE (RTPS, RTPT),
 * and nearly always stores the screen position straight into the
 * primitive (gte_stsxy3_gt4(prim) ...).  So:
 *
 * - The GTE's watcher (port/gte/gte_watch.h) records, for each vertex
 *   projected, where it is in the camera's space (TR + R V, kept in floating
 *   point), the projection (H, OFX, OFY), where V came from (the SVECTOR's
 *   address, and how many times that address was projected before in this
 *   frame: the vertex's name from one frame to the next) and which camera
 *   view was the GTE's (259C4 tells, port_view()), and where its screen
 *   position was stored (an address in a primitive, or a temporary).
 * - libgpu's primitive watcher says which primitive the renderer gets
 *   next, so each recorded polygon's corners find the vertex that made them:
 *   by the address of the corner's word (and its value still the vertex's),
 *   else by the value (a position copied from a temporary: the beams).
 * - The renderer wrapper records each frame's primitives (the frame: what
 *   is drawn into one display buffer between two flips of the display).
 *
 * The in-between image at t (0 the displayed frame, 1 the next, already
 * drawn in the other buffer) replays the next frame's primitives into the
 * GL renderer's twin target, each vertex moved to where the camera-space
 * position lerp(previous, next, t) projects.  The previous position is the
 * same vertex's in the displayed frame (by name), or, for a vertex with no
 * name (the terrain's, built on the stack each frame) or none there, where
 * the displayed frame's view puts the next one's world position: the world
 * holds still.  Billboards (a sprite's corners are its projected centre
 * plus a size) move with the vertex their centre is and scale with its
 * depth.  A vertex that moved more than a quarter of its distance is a
 * different one (a cut, something that appeared): it stays where the next
 * frame has it, and when most do, the frame isn't interpolated at all.
 * The 2D overlay stays as the next frame draws it.
 *
 * None of this changes the game: the watchers only look, and the in-between
 * images are drawn into the twin, which leaves VRAM as it was.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"

#include "host.h"
#include "prof.h"
#include "interp.h"
#include "precise.h"
#include "libgpu_port.h"
#include "gte_watch.h"
#include "gte_macros.h"

int interp_on = -1;
int interp_fps;
int interp_debug;
int interp_replay;

#ifdef PORT_HAVE_GL
#include "gpu_gl.h"

/* ------------------------------------------------------------------ */
/* hash maps: 64-bit keys (never 0) to int32, stamped with a generation */

typedef struct {
    uint64_t k;
    int32_t v;
    uint32_t gen;
} MapSlot;

typedef struct {
    MapSlot *s;           /* (a slot's key, value and stamp side by side: one miss a probe) */
    uint32_t cap, cur;
    int local;            /* keys that are addresses: a 64-byte line's words in neighbouring slots */
} Map;

static void map_init(Map *m, uint32_t cap) {
    m->s = calloc(cap, sizeof *m->s);
    if (!m->s)
        port_fatal("interpolate: out of memory\n");
    m->cap = cap;
    m->cur = 1;
}

static void map_clear(Map *m) {
    if (!m->cap)
        map_init(m, 1 << 16);
    if (++m->cur == 0) {
        for (uint32_t i = 0; i < m->cap; i++)
            m->s[i].gen = 0;
        m->cur = 1;
    }
}

static uint32_t mix(uint64_t k) {
    k ^= k >> 33;
    k *= 0xff51afd7ed558ccdull;
    k ^= k >> 33;
    return (uint32_t) k;
}

/* key's slot, or the empty one it would go in; NULL when the map is full
   (full maps keep what they have: a frame that big isn't interpolated well
   anyway) */
static MapSlot *map_slot(const Map *m, uint64_t key) {
    /* (local: a primitive's corners, stored and looked up together, touch
       a cache line or two rather than one each; cap is 1 << 16) */
    uint32_t i = m->local ? ((uint32_t) (((key >> 6) * 0x9E3779B97F4A7C15ull) >> (64 - 16 + 4)) << 4) |
                                (uint32_t) ((key >> 2) & 15)
                          : mix(key) & (m->cap - 1);
    for (uint32_t n = 0; n < m->cap / 2; n++, i = (i + 1) & (m->cap - 1)) {
        MapSlot *s = &m->s[i];
        if (s->gen != m->cur || s->k == key)
            return s;
    }
    return NULL;
}

static void map_put(Map *m, uint64_t key, int32_t v) {
    MapSlot *s = map_slot(m, key);
    if (s) {
        s->gen = m->cur;
        s->k = key;
        s->v = v;
    }
}

static int32_t map_get(const Map *m, uint64_t key) {
    if (!m->cap)
        return -1;
    const MapSlot *s = map_slot(m, key);
    return s && s->gen == m->cur ? s->v : -1;
}

/* ------------------------------------------------------------------ */
/* what the GTE projected */

typedef struct {
    double c[3];          /* in the camera's space: TR + R V / 4096 */
    const void *src;      /* where V came from (NULL: not an SVECTOR in memory, or on the stack) */
    float ofx, ofy;       /* the projection: OFX and OFY in pixels (and H below) */
    int32_t ofxr, ofyr;   /* OFX and OFY as the GTE has them (16.16) */
    uint32_t n;           /* how many projections of src came before in the build */
    uint32_t sxy;         /* its screen position, as stored */
    uint32_t gsxy;        /* as the GTE made it (GSXY_NONE: proj_gte's to work out) */
    int32_t prev, next;   /* the vertices of src's projections before and after it (n - 1, n + 1), -1 none;
                             the first's prev is -2 - the last's (new_vtx) */
    uint16_t h;
    int16_t view;         /* the view (port_view) the vertex was projected under, -1 none */
    uint8_t stored;       /* its screen position was stored */
    uint8_t used;         /* a primitive's corner is it */
    uint8_t world;        /* projected with the view's own matrix: V is a point of the world */
} Vtx;

typedef struct {
    double m[3][3];       /* the view's matrix (with the screen's scale in it) */
    double t[3];
    double inv[3][3];     /* its inverse */
    int ok;
} View;

#define MAX_VIEWS 4

/* a recorded primitive (what the kept frame's slots need of it first, in
   its first cache line with p's op, flags and nverts: keep_records' pass) */
enum { R_POLY, R_LINE, R_RECT, R_FILL };
typedef struct {
    uint8_t kind;
    /* its hints (p.hint's chain, gpu.h) by kind, the chain itself gone by
       the time it is drawn again: the wide picture's side, the glyph (a
       static table's: hdtext.c), the HUD's image or shape (hdhud.c's, static too) */
    int8_t side;
    uint8_t world, wide_only; /* the wide picture's draw call (psxgl_wide_state) */
    /* its corners' first slot in the kept frame's moves (psxgl_keep_prim;
       -1: none, drawn by the renderer in a way the moves can't follow) */
    int32_t slot;
    int32_t vtx[4];       /* the frame's Vtx of each corner, -1 none */
    const PsxGlGlyph *glyph;
    const PsxGlHud *hud;
    PsxPrim p;
    int fx, fy, fw, fh;   /* a fill */
    uint16_t fcolor;
    /* the precise path's hint (port/host/precise.c), kept: its offsets are
       added to the move, its depths kept (pre.world 0: none) */
    PsxGlPrecise pre;
} RPrim;

/* a frame: what is drawn into one buffer (a drawing area) between flips */
typedef struct {
    int used;
    int x0, y0, x1, y1;   /* the drawing area (inclusive) */
    uint64_t seq;         /* when it started */
    uint32_t disp_serial; /* the display's flips when it last drew */
    int complete;         /* its last primitives' vertices are in */
    int vram_op;          /* a transfer into it: not to be replayed */
    uint32_t shown;       /* the vertical blank its picture was first shown at (0: not yet) */
    int step;             /* the game's step to the next frame (port_interp_step; 0: not told) */
    int nslots;           /* its primitives' slots in the kept frame (gpu_gl.h, psxgl_keep_frame) */
    RPrim *prims;
    int np, cap;
    Vtx *vtx;
    int nv, vcap;
    View views[MAX_VIEWS];
    int nviews;
    Map names;            /* (src, n, view) to vtx, made when first needed (names_make) */
    int names_made;
    /* the names as the recorder left them: src to its first projection's
       vertex (the build's b_count, kept when the frame has one build with
       vertices and it was never full), the others along Vtx.next and prev */
    Map counts;
    int counts_ok, counts_off, builds;
    int32_t *stored;      /* its vertices stored, in the order they first were */
    int nstored, scap;
    int32_t *spr;         /* its primitives that are or may become sprites (sprite()) */
    int nspr, sprcap;
    Map values;           /* SXY to the last vtx stored with it, not used by a corner */
    int values_made;
} Frame;

#define MAX_FRAMES 4
static Frame frames[MAX_FRAMES];
static Frame *recording;      /* the frame the last primitive went into */
static Frame *keeping;        /* the frame the GL renderer keeps the batches of */
static uint64_t seq;
static uint32_t disp_serial;
static PsxDisplay disp;

/* the frame being built on the GTE (between two DrawOTags) */
static Vtx *bv;
static int bnv, bvcap;
static View bviews[MAX_VIEWS];
static int bnviews;
static Map b_addr;            /* where a screen position was stored, to its vtx */
static Map b_value;           /* a screen position, to the last vtx stored with it */
static Map b_count;           /* src to its first projection's vertex */
static int b_full;            /* b_count had no room for a src */
static int b_named;           /* the build's vertices with a src */
static int32_t *b_stored;     /* the build's vertices stored, in the order they first were */
static int b_nstored, b_scap;
static int32_t fifo[3] = {-1, -1, -1}; /* SXY0-SXY2's vertices */
static const void *vsrc[3];   /* where V0-V2 came from */
static int pending_from = -1; /* the first primitive of `recording` whose vtx are the build's */

static PsxRenderer inner;
static PsxGl *glr;
static int attached;
static int rec_on;            /* recording (host_interp_vblank's want: in-between images may be drawn) */
static const void *cur_prim;  /* the primitive libgpu sends next (its tag) */
static const char *stack_ref;

static struct {
    uint64_t images, cuts, none, frames_2d;
    uint64_t verts, by_name, by_world, too_far, unknown, mismatch, clamped;
    uint64_t billboards, prims_moved, prims, stepped;
    uint64_t kept, keep_failed;
} st;

static int keyable(const void *src) {
    const char *p = src;
    if (!p)
        return 0;
    if (p >= (const char *) port_scratchpad && p < (const char *) (port_scratchpad + 0x100))
        return 0;
    if (p <= stack_ref + 65536 && p >= stack_ref - (64 << 20)) /* the C stack */
        return 0;
    return 1;
}

static void w_load(int slot, const void *src) {
    vsrc[slot] = keyable(src) ? src : NULL;
}

#define GSXY_NONE 0x7FFF7FFFu /* (no screen position the GTE makes: its SX and SY are -0x400..0x3FF) */

/* new_vtx's last projection: the GTE's registers as they were, and what
   was made of them (ok 0: none; port_view and the build's end drop it) */
static struct {
    struct {
        int16_t m[9];
        int32_t t[3];
        int32_t ofx, ofy;
        uint16_t h;
    } raw;
    double r[9], t[3];
    float ofx, ofy;
    int nviews;
    uint8_t world;
    int ok;
} pc;

static int32_t new_vtx(const PsxGte *g, int i) {
    if (bnv == bvcap) {
        bvcap = bvcap ? bvcap * 2 : 4096;
        bv = realloc(bv, (size_t) bvcap * sizeof *bv);
        if (!bv)
            port_fatal("interpolate: out of memory\n");
    }
    Vtx *x = &bv[bnv];
    /* the GTE's matrix, translation and projection, and whether they are
       the view's own, worked out again only when they change (most
       vertices come in runs of a model's, under one) */
    if (!pc.ok || pc.nviews != bnviews || memcmp(pc.raw.m, g->mtx[0], sizeof pc.raw.m) ||
        memcmp(pc.raw.t, g->vec[0], sizeof pc.raw.t) || pc.raw.ofx != g->ofx || pc.raw.ofy != g->ofy ||
        pc.raw.h != g->h) {
        memcpy(pc.raw.m, g->mtx[0], sizeof pc.raw.m);
        memcpy(pc.raw.t, g->vec[0], sizeof pc.raw.t);
        pc.raw.ofx = g->ofx, pc.raw.ofy = g->ofy, pc.raw.h = g->h;
        for (int k = 0; k < 9; k++)
            pc.r[k] = g->mtx[0][k];
        for (int k = 0; k < 3; k++)
            pc.t[k] = (double) g->vec[0][k];
        pc.ofx = (float) (g->ofx / 65536.0);
        pc.ofy = (float) (g->ofy / 65536.0);
        pc.nviews = bnviews;
        pc.world = 0;
        if (bnviews > 0) {
            const View *w = &bviews[bnviews - 1];
            int same = 1;
            for (int k = 0; k < 9 && same; k++)
                same = w->m[k / 3][k % 3] == pc.r[k];
            for (int k = 0; k < 3 && same; k++)
                same = w->t[k] == pc.t[k];
            pc.world = (uint8_t) same;
        }
        pc.ok = 1;
    }
    const int16_t *v = g->v[i];
    for (int k = 0; k < 3; k++) {
        double s = pc.r[k * 3] * v[0] + pc.r[k * 3 + 1] * v[1] + pc.r[k * 3 + 2] * v[2];
        x->c[k] = pc.t[k] + s / 4096.0;
    }
    x->ofx = pc.ofx;
    x->ofy = pc.ofy;
    x->h = pc.raw.h;
    x->ofxr = pc.raw.ofx;
    x->ofyr = pc.raw.ofy;
    x->src = vsrc[i];
    x->n = 0;
    x->prev = x->next = -1;
    if (x->src) {
        /* its name: how many projections of src came before, the last of
           them its prev (b_count has src's first, whose prev is -2 - the
           last's) */
        MapSlot *s = map_slot(&b_count, (uint64_t) (uintptr_t) x->src);
        b_named++;
        if (!s) {
            b_full = 1;
        } else if (s->gen != b_count.cur) {
            s->gen = b_count.cur;
            s->k = (uint64_t) (uintptr_t) x->src;
            s->v = bnv;
            x->prev = -2 - bnv;
        } else {
            Vtx *f = &bv[s->v];
            int32_t last = -2 - f->prev;
            x->prev = last;
            bv[last].next = bnv;
            x->n = bv[last].n + 1;
            f->prev = -2 - bnv;
            b_full |= x->n >= 4096; /* (names_make's keys could meet: n above the address's bits) */
        }
    }
    x->view = (int16_t) (bnviews - 1);
    x->world = pc.world;
    x->stored = x->used = 0;
    x->sxy = 0;
    x->gsxy = GSXY_NONE;
    return bnv++;
}

static void w_rtp(const PsxGte *g, int n) {
    static int points;
    if (++points == 32) { /* (a point in the game's work, every few models: main.c's) */
        points = 0;
        host_frame_point();
    }
    if (n == 1) {
        fifo[0] = fifo[1];
        fifo[1] = fifo[2];
        fifo[2] = new_vtx(g, 0);
    } else {
        for (int i = 0; i < 3; i++)
            fifo[i] = new_vtx(g, i);
    }
}

static void w_store(void *dst, unsigned reg) {
    if (reg < 12 || reg > 14 || fifo[reg - 12] < 0)
        return;
    int32_t i = fifo[reg - 12];
    Vtx *x = &bv[i];
    uint32_t v;
    memcpy(&v, dst, 4);
    x->sxy = v;
    if (!x->stored) {
        if (b_nstored == b_scap) {
            b_scap = b_scap ? b_scap * 2 : 4096;
            b_stored = realloc(b_stored, (size_t) b_scap * sizeof *b_stored);
            if (!b_stored)
                port_fatal("interpolate: out of memory\n");
        }
        b_stored[b_nstored++] = i;
        x->stored = 1;
    }
    map_put(&b_addr, (uint64_t) (uintptr_t) dst, i);
    map_put(&b_value, (uint64_t) v | (1ull << 40), i);
}

/* the projections as the GTE made them, for the check that a stored
   position is its vertex's (pair_prep's): proj_gte's, worked out from the
   same registers, but where a sum overflowed its 44 bits (FLAG's MAC1-3),
   which the camera-space position doesn't */
static void w_rtp_done(const PsxGte *g, int n) {
    int ovf = (g->flag & 0x7E000000u) != 0;
    for (int i = 3 - n; i < 3; i++)
        if (fifo[i] >= 0)
            bv[fifo[i]].gsxy = ovf ? GSXY_NONE : (uint32_t) (uint16_t) g->sxy[i][0] | (uint32_t) (uint16_t) g->sxy[i][1] << 16;
}

static const PortGteWatch watch = {w_load, w_rtp, w_store, w_rtp_done};

/* with the precise path on, one watcher for both (its own taken off while
   this records): the camera-space positions new_vtx makes are the ones
   its projections start from (TR + R V / 4096 is exact in a double either
   way), so each vertex is transformed once and each event is one call */
static void wb_rtp(const PsxGte *g, int n) {
    w_rtp(g, n);
    double c[3][3];
    if (n == 1) {
        memcpy(c[0], bv[fifo[2]].c, sizeof c[0]);
    } else {
        for (int i = 0; i < 3; i++)
            memcpy(c[i], bv[fifo[i]].c, sizeof c[i]);
    }
    host_precise_rtp_c(g, n, (const double (*)[3]) c);
}

static void wb_store(void *dst, unsigned reg) {
    w_store(dst, reg);
    host_precise_store(dst, reg);
}

static const PortGteWatch watch_both = {w_load, wb_rtp, wb_store, w_rtp_done};
static const PortGteWatch *watching; /* the watcher added (watch or watch_both) */

void port_view(const void *view) {
    const MATRIX *m = view;
    if (!rec_on || bnviews == MAX_VIEWS)
        return;
    View *w = &bviews[bnviews++];
    pc.ok = 0;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++)
            w->m[i][j] = m->m[i][j];
        w->t[i] = m->t[i];
    }
    double (*a)[3] = w->m;
    double det = a[0][0] * (a[1][1] * a[2][2] - a[1][2] * a[2][1]) - a[0][1] * (a[1][0] * a[2][2] - a[1][2] * a[2][0]) +
                 a[0][2] * (a[1][0] * a[2][1] - a[1][1] * a[2][0]);
    w->ok = fabs(det) > 1e-6;
    if (w->ok) {
        w->inv[0][0] = (a[1][1] * a[2][2] - a[1][2] * a[2][1]) / det;
        w->inv[0][1] = (a[0][2] * a[2][1] - a[0][1] * a[2][2]) / det;
        w->inv[0][2] = (a[0][1] * a[1][2] - a[0][2] * a[1][1]) / det;
        w->inv[1][0] = (a[1][2] * a[2][0] - a[1][0] * a[2][2]) / det;
        w->inv[1][1] = (a[0][0] * a[2][2] - a[0][2] * a[2][0]) / det;
        w->inv[1][2] = (a[0][2] * a[1][0] - a[0][0] * a[1][2]) / det;
        w->inv[2][0] = (a[1][0] * a[2][1] - a[1][1] * a[2][0]) / det;
        w->inv[2][1] = (a[0][1] * a[2][0] - a[0][0] * a[2][1]) / det;
        w->inv[2][2] = (a[0][0] * a[1][1] - a[0][1] * a[1][0]) / det;
    }
}

/* the build's vertices to the frame being recorded, the build started again
   (the end of a DrawOTag: what the GTE did since was for the next frame) */
static void build_done(void) {
    Frame *f = recording;
    if (f && pending_from >= 0) {
        int off = f->nv;
        if (!off) { /* (the frame's first: the build's buffers become its own) */
            Vtx *t = f->vtx;
            int c = f->vcap;
            f->vtx = bv, f->vcap = bvcap;
            bv = t, bvcap = c;
        } else {
            if (f->nv + bnv > f->vcap) {
                f->vcap = f->nv + bnv + 1024;
                f->vtx = realloc(f->vtx, (size_t) f->vcap * sizeof *f->vtx);
                if (!f->vtx)
                    port_fatal("interpolate: out of memory\n");
            }
            if (bnv)
                memcpy(f->vtx + off, bv, (size_t) bnv * sizeof *bv);
        }
        for (int i = 0; (off || f->nviews) && i < bnv; i++) {
            Vtx *x = &f->vtx[off + i];
            if (x->view >= 0)
                x->view = (int16_t) (x->view + f->nviews);
            if (x->next >= 0)
                x->next += off;
            if (x->prev >= 0)
                x->prev += off;
            else if (x->prev < -1)
                x->prev -= off;
        }
        if (!off && !f->nstored) {
            int32_t *t = f->stored;
            int c = f->scap;
            f->stored = b_stored, f->scap = b_scap, f->nstored = b_nstored;
            b_stored = t, b_scap = c;
        } else {
            if (f->nstored + b_nstored > f->scap) {
                f->scap = f->nstored + b_nstored + 1024;
                f->stored = realloc(f->stored, (size_t) f->scap * sizeof *f->stored);
                if (!f->stored)
                    port_fatal("interpolate: out of memory\n");
            }
            for (int i = 0; i < b_nstored; i++)
                f->stored[f->nstored++] = b_stored[i] + off;
        }
        /* the build's names kept for the frame (a frame of one build with
           vertices: (src, n) is then one vertex; names_make's map, made of
           fewer than half its room's keys, would have had room for each) */
        if (bnv && !f->builds++ && !b_full && b_named < (int) (b_count.cap / 2)) {
            Map m = f->counts;
            f->counts = b_count;
            b_count = m;
            b_count.local = 1;
            f->counts_ok = 1;
            f->counts_off = off;
        } else if (bnv) {
            f->counts_ok = 0;
        }
        for (int i = 0; i < bnviews && f->nviews < MAX_VIEWS; i++)
            f->views[f->nviews++] = bviews[i];
        for (int i = pending_from; off && i < f->np; i++)
            for (int k = 0; k < 4; k++)
                if (f->prims[i].vtx[k] >= 0)
                    f->prims[i].vtx[k] += off;
        f->nv += bnv;
        f->complete = 1;
    }
    pending_from = -1;
    bnv = 0;
    bnviews = 0;
    pc.ok = 0;
    fifo[0] = fifo[1] = fifo[2] = -1;
    map_clear(&b_addr);
    map_clear(&b_value);
    map_clear(&b_count);
    b_full = b_named = b_nstored = 0;
}

static void w_prim(const void *prim) {
    if (!prim) {
        build_done();
        cur_prim = NULL;
        return;
    }
    cur_prim = prim;
}

/* ------------------------------------------------------------------ */
/* the frames */

static int step_told;          /* port_interp_step's, not yet given to a frame */
static uint32_t step_vblank;    /* when */

void port_interp_step(int step) {
    step_told = step > 0 ? step : 0;
    step_vblank = port_vblanks;
}

/* a sprite: a quad with none of its corners found (prim_move's billboard) */
static int sprite(const RPrim *r) {
    if (r->kind != R_POLY || r->p.nverts != 4 || r->glyph)
        return 0;
    for (int k = 0; k < 4; k++)
        if (r->vtx[k] >= 0)
            return 0;
    return 1;
}

/* f's primitive i noted if it is a sprite (its corners are only ever lost
   after, so the list holds every one) */
static void spr_note(Frame *f, int i) {
    if (!sprite(&f->prims[i]))
        return;
    if (f->nspr == f->sprcap) {
        f->sprcap = f->sprcap ? f->sprcap * 2 : 256;
        f->spr = realloc(f->spr, (size_t) f->sprcap * sizeof *f->spr);
        if (!f->spr)
            port_fatal("interpolate: out of memory\n");
    }
    f->spr[f->nspr++] = i;
}

static Frame *frame_for(int x0, int y0, int x1, int y1) {
    Frame *f = NULL, *old = NULL;
    int reset = 0;
    for (int i = 0; i < MAX_FRAMES; i++) {
        Frame *g = &frames[i];
        if (g->used && g->x0 == x0 && g->y0 == y0 && g->x1 == x1 && g->y1 == y1) {
            f = g;
            break;
        }
        if (!old || !g->used || (old->used && g->seq < old->seq))
            old = g;
    }
    if (!f) {
        f = old;
        f->used = 1;
        f->x0 = x0, f->y0 = y0, f->x1 = x1, f->y1 = y1;
        f->disp_serial = disp_serial - 1;
    }
    if (f->disp_serial != disp_serial) { /* the first since a flip: a new frame */
        f->np = 0;
        f->nv = 0;
        f->nviews = 0;
        f->names_made = f->values_made = 0;
        f->counts_ok = f->builds = 0;
        f->nstored = f->nspr = 0;
        f->vram_op = 0;
        f->complete = 0;
        f->shown = 0;
        f->nslots = 0;
        reset = 1;
        /* (the step set just before the flip that started this frame, in
           the same iteration of the mission loop: the time from this
           frame's simulation to the next one's) */
        f->step = step_told && port_vblanks - step_vblank <= 1 ? step_told : 0;
        step_told = 0;
        f->seq = ++seq;
        f->disp_serial = disp_serial;
        if (recording == f)
            pending_from = -1;
    }
    if (recording != f) {
        /* (what the last frame drew since its vertices came in loses them) */
        if (recording && pending_from >= 0)
            for (int i = pending_from; i < recording->np; i++) {
                RPrim *r = &recording->prims[i];
                int was = sprite(r);
                r->vtx[0] = r->vtx[1] = r->vtx[2] = r->vtx[3] = -1;
                if (!was)
                    spr_note(recording, i);
            }
        recording = f;
        pending_from = -1;
    }
    if (glr && (reset || keeping != f)) {
        psxgl_keep_frame(glr, (int) (f - frames), reset);
        keeping = f;
    }
    return f;
}

static void note_hints(RPrim *r, const PsxPrim *p) {
    const PsxGlWideHint *w = psxhint_find(p->hint, PSXGL_WIDE_MAGIC);
    int world = 0, only = 0;
    r->side = (int8_t) (w ? w->side : 0);
    r->glyph = psxhint_find(p->hint, PSXGL_GLYPH_MAGIC);
    r->hud = psxhint_find(p->hint, PSXGL_HUD_MAGIC);
    const PsxGlPrecise *pre = psxhint_find(p->hint, PSXGL_PRECISE_MAGIC);
    if (pre && pre->world && !pre->moved)
        r->pre = *pre;
    else
        r->pre.world = 0;
    if (glr)
        psxgl_wide_state(glr, &world, &only);
    r->world = (uint8_t) world;
    r->wide_only = (uint8_t) only;
    r->p.hint = NULL;
}

static RPrim *add(Frame *f) {
    if (f->np == f->cap) {
        f->cap = f->cap ? f->cap * 2 : 1024;
        f->prims = realloc(f->prims, (size_t) f->cap * sizeof *f->prims);
        if (!f->prims)
            port_fatal("interpolate: out of memory\n");
    }
    if (pending_from < 0)
        pending_from = f->np;
    f->complete = 0;
    RPrim *r = &f->prims[f->np++];
    r->vtx[0] = r->vtx[1] = r->vtx[2] = r->vtx[3] = -1;
    return r;
}

/* the build's vertex each corner of p is (the primitive libgpu sent: its
   words after the tag, as OTTag's layout has them) */
static void find_vertices(RPrim *r, const PsxPrim *p, int line) {
    const unsigned char *prim = cur_prim;
    cur_prim = NULL;
    if (!prim || !bnv)
        return;
    const unsigned char *w = prim + sizeof(OTTag);
    if (w[3] != p->op)
        return;
    int shaded = (p->op & 0x10) != 0, tex = !line && (p->op & 0x04) != 0;
    int32_t ks[4];
    int by_addr = 0, by_value = 0;
    for (int i = 0; i < p->nverts; i++) {
        const unsigned char *a = w + 4 * (1 + i * (1 + tex) + (shaded ? i : 0));
        uint32_t v;
        memcpy(&v, a, 4);
        int32_t k = map_get(&b_addr, (uint64_t) (uintptr_t) a);
        if (k >= 0 && bv[k].sxy == v) {
            by_addr++;
        } else {
            k = map_get(&b_value, (uint64_t) v | (1ull << 40));
            by_value += k >= 0;
        }
        ks[i] = k;
    }
    /* one corner of a polygon found by its value alone, none by where it
       was stored: a sprite's corner (its centre plus a size, made on the
       CPU) that happens to be some vertex's position, not that vertex
       (moved with it, the sprite would be torn; as a billboard below, it
       moves with its centre) */
    if (!line && by_addr == 0 && by_value == 1)
        return;
    for (int i = 0; i < p->nverts; i++) {
        if (ks[i] >= 0) {
            bv[ks[i]].used = 1;
            r->vtx[i] = ks[i];
        }
    }
}

static void r_polygon(void *ctx, const PsxPrim *p) {
    Frame *f = frame_for(p->st.clip_x0, p->st.clip_y0, p->st.clip_x1, p->st.clip_y1);
    RPrim *r = add(f);
    r->kind = R_POLY;
    r->p = *p;
    note_hints(r, p);
    find_vertices(r, p, 0);
    spr_note(f, (int) (r - f->prims));
    r->slot = f->nslots;
    f->nslots += 4;
    if (glr)
        psxgl_keep_prim(glr, r->slot);
    inner.polygon(inner.ctx, p);
}

static void r_line(void *ctx, const PsxPrim *p) {
    Frame *f = frame_for(p->st.clip_x0, p->st.clip_y0, p->st.clip_x1, p->st.clip_y1);
    RPrim *r = add(f);
    r->kind = R_LINE;
    r->p = *p;
    note_hints(r, p);
    find_vertices(r, p, 1);
    r->slot = f->nslots;
    f->nslots += 2;
    if (glr)
        psxgl_keep_prim(glr, r->slot);
    inner.line(inner.ctx, p);
}

static void r_rect(void *ctx, const PsxPrim *p) {
    Frame *f = frame_for(p->st.clip_x0, p->st.clip_y0, p->st.clip_x1, p->st.clip_y1);
    RPrim *r = add(f);
    r->kind = R_RECT;
    r->p = *p;
    note_hints(r, p);
    r->slot = -1;
    cur_prim = NULL;
    if (glr)
        psxgl_keep_prim(glr, -1);
    inner.rect(inner.ctx, p);
}

/* the frame whose area holds x, y */
static Frame *frame_at(int x, int y) {
    Frame *best = NULL;
    for (int i = 0; i < MAX_FRAMES; i++) {
        Frame *g = &frames[i];
        if (g->used && x >= g->x0 && x <= g->x1 && y >= g->y0 && y <= g->y1 && (!best || g->seq > best->seq))
            best = g;
    }
    return best;
}

static void r_fill(void *ctx, int x, int y, int w, int h, uint16_t color) {
    Frame *g = frame_at(x, y);
    Frame *f = g ? frame_for(g->x0, g->y0, g->x1, g->y1) : frame_for(x, y, x + w - 1, y + h - 1);
    RPrim *r = add(f);
    r->kind = R_FILL;
    r->side = 0, r->glyph = NULL, r->hud = NULL, r->world = r->wide_only = 0, r->pre.world = 0;
    r->slot = -1;
    r->fx = x, r->fy = y, r->fw = w, r->fh = h, r->fcolor = color;
    cur_prim = NULL;
    inner.fill(inner.ctx, x, y, w, h, color);
}

static void vram_into(int x, int y, int w, int h) {
    for (int i = 0; i < MAX_FRAMES; i++) {
        Frame *g = &frames[i];
        if (g->used && x <= g->x1 && g->x0 <= x + w - 1 && y <= g->y1 && g->y0 <= y + h - 1)
            g->vram_op = 1;
    }
}

static void r_vram_write(void *ctx, int x, int y, int w, int h, const uint16_t *data, uint16_t ms, uint16_t mc) {
    vram_into(x, y, w, h);
    inner.vram_write(inner.ctx, x, y, w, h, data, ms, mc);
}

static void r_vram_read(void *ctx, int x, int y, int w, int h, uint16_t *out) {
    inner.vram_read(inner.ctx, x, y, w, h, out);
}

static void r_vram_copy(void *ctx, int sx, int sy, int dx, int dy, int w, int h, uint16_t ms, uint16_t mc) {
    vram_into(dx, dy, w, h);
    inner.vram_copy(inner.ctx, sx, sy, dx, dy, w, h, ms, mc);
}

static void r_display(void *ctx, const PsxDisplay *d) {
    if (d->x != disp.x || d->y != disp.y)
        disp_serial++;
    disp = *d;
    inner.display(inner.ctx, d);
}

/* the recorder timed (--bench: prof.h) */
static void p_polygon(void *ctx, const PsxPrim *p) {
    if (!rec_on) {
        inner.polygon(inner.ctx, p);
        return;
    }
    prof_enter(PROF_INTERP_REC);
    r_polygon(ctx, p);
    prof_leave();
}
static void p_line(void *ctx, const PsxPrim *p) {
    if (!rec_on) {
        inner.line(inner.ctx, p);
        return;
    }
    prof_enter(PROF_INTERP_REC);
    r_line(ctx, p);
    prof_leave();
}
static void p_rect(void *ctx, const PsxPrim *p) {
    if (!rec_on) {
        inner.rect(inner.ctx, p);
        return;
    }
    prof_enter(PROF_INTERP_REC);
    r_rect(ctx, p);
    prof_leave();
}
static void p_fill(void *ctx, int x, int y, int w, int h, uint16_t color) {
    if (!rec_on) {
        inner.fill(inner.ctx, x, y, w, h, color);
        return;
    }
    prof_enter(PROF_INTERP_REC);
    r_fill(ctx, x, y, w, h, color);
    prof_leave();
}

PsxRenderer host_interp_wrap(PsxRenderer r, void *gl) {
    char here;
    inner = r;
    glr = gl;
    stack_ref = &here;
    attached = 1;
    b_addr.local = b_count.local = 1;
    map_clear(&b_addr);
    map_clear(&b_value);
    map_clear(&b_count);
    b_full = b_named = b_nstored = 0;
    if (getenv("PORT_INTERP_DEBUG"))
        interp_debug = 1;
    PsxRenderer w = {NULL, p_polygon, p_line, p_rect, p_fill, r_vram_write, r_vram_read, r_vram_copy, r_display};
    return w;
}

int host_interp_active(void) { return attached; }
int host_interp_recording(void) { return rec_on; }
uint32_t host_interp_flips(void) { return disp_serial; }

/* ------------------------------------------------------------------ */
/* the in-between image */

/* the displayed frame (its area holds the display's start) */
static Frame *displayed(void) {
    return frame_at(disp.x, disp.y);
}

/* a vertex's name as the names' key: its SVECTOR's address (a model's
   vertices side by side in the map, as in memory), the projections of it
   before and the view above the address's bits */
static uint64_t name_key(const Vtx *x) {
    return (uint64_t) (uintptr_t) x->src ^ ((uint64_t) x->n << 48) ^ ((uint64_t) (x->view + 1) << 60);
}

static void names_make(Frame *f) {
    if (f->names_made)
        return;
    f->names.local = 1;
    map_clear(&f->names);
    for (int i = 0; i < f->nv; i++) {
        const Vtx *x = &f->vtx[i];
        if (x->src)
            map_put(&f->names, name_key(x), i);
    }
    f->names_made = 1;
}

/* the vertex of d named as n's vertex i (x) is (names_make's map's,
   checked), NULL none.  Where d kept the recorder's names, (src, n) is one
   vertex of d: first the one as far from i as the last found was from
   its own (the game draws its models in the same order frame after frame,
   so the two frames' vertices mostly go side by side: a pass along both,
   no look in a map), else src's first projection and along the next ones.
   Else from the map, made then */
static int32_t name_shift; /* the last found's index in d less its own in n */

static const Vtx *name_find(Frame *d, const Vtx *x, int i) {
    if (d->counts_ok) {
        int32_t k = i + name_shift;
        if (k >= 0 && k < d->nv && d->vtx[k].src == x->src && d->vtx[k].n == x->n)
            return d->vtx[k].view == x->view ? &d->vtx[k] : NULL;
        if (x->n <= 64) {
            const MapSlot *s = map_slot(&d->counts, (uint64_t) (uintptr_t) x->src);
            if (!s || s->gen != d->counts.cur)
                return NULL;
            k = s->v + d->counts_off;
            while (k >= 0 && d->vtx[k].n < x->n)
                k = d->vtx[k].next;
            if (k < 0 || d->vtx[k].n != x->n)
                return NULL;
            name_shift = k - i;
            return d->vtx[k].view == x->view ? &d->vtx[k] : NULL;
        }
    }
    names_make(d);
    int32_t k = map_get(&d->names, name_key(x));
    if (k < 0)
        return NULL;
    const Vtx *o = &d->vtx[k];
    return o->src == x->src && o->n == x->n && o->view == x->view ? o : NULL;
}

static void values_make(Frame *f) {
    if (f->values_made)
        return;
    map_clear(&f->values);
    for (int i = 0; i < f->nv; i++)
        if (f->vtx[i].stored && !f->vtx[i].used)
            map_put(&f->values, (uint64_t) f->vtx[i].sxy | (1ull << 40), i);
    f->values_made = 1;
}

static void apply(const View *w, const double a[3], double out[3]) {
    for (int i = 0; i < 3; i++)
        out[i] = w->m[i][0] * a[0] + w->m[i][1] * a[1] + w->m[i][2] * a[2] + w->t[i];
}

static void unapply(const View *w, const double c[3], double out[3]) {
    double d[3] = {c[0] - w->t[0], c[1] - w->t[1], c[2] - w->t[2]};
    for (int i = 0; i < 3; i++)
        out[i] = w->inv[i][0] * d[0] + w->inv[i][1] * d[1] + w->inv[i][2] * d[2];
}

/* per vertex of the next frame: how far its screen position moves at t,
   and its depth then over its depth in the next frame */
typedef struct {
    float dx, dy, scale;
    int ok;
} Move;
static Move *mv;
static int mvcap;

static int moved_far(const double a[3], const double b[3]) {
    double d2 = (a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]);
    double r2 = b[0] * b[0] + b[1] * b[1] + b[2] * b[2];
    /* (plainly not, without the roots: (r / 4 + 32)^2 is at least r^2 / 16 + 32^2) */
    if (d2 < (r2 * 0.0625 + 1024.0) * 0.999)
        return 0;
    return sqrt(d2) > sqrt(r2) * 0.25 + 32.0;
}

/* where the GTE puts camera-space c with x's projection, in floating point:
   IR1, IR2 saturated to 16 bits, SZ3 to 0..0xFFFF, H/SZ3 at most 0x1FFFF/0x10000
   (the divide's overflow), the screen position to -0x400..0x3FF */
static int proj(const Vtx *x, const double c[3], double *sx, double *sy) {
    int clamped = c[0] < -32768 || c[0] > 32767 || c[1] < -32768 || c[1] > 32767 || c[2] * 2 <= x->h;
    double X = c[0] < -32768 ? -32768 : c[0] > 32767 ? 32767 : c[0];
    double Y = c[1] < -32768 ? -32768 : c[1] > 32767 ? 32767 : c[1];
    double z = c[2] < 0 ? 0 : c[2] > 65535 ? 65535 : c[2];
    double q = z * 2 > x->h ? x->h / z : 131071.0 / 65536.0;
    *sx = x->ofx + X * q;
    *sy = x->ofy + Y * q;
    clamped |= *sx <= -1024 || *sx >= 1023 || *sy <= -1024 || *sy >= 1023;
    *sx = *sx < -1024 ? -1024 : *sx > 1023 ? 1023 : *sx;
    *sy = *sy < -1024 ? -1024 : *sy > 1023 ? 1023 : *sy;
    return clamped;
}

/* proj's clamped, without its divide where the screen's edges are plainly
   away: ofx + X h / z against -1024 and 1023 as X h + ofx z against their
   z times, z > 0 (proj's own within 1 of an edge, a 1 / z of a pixel,
   where its roundings could decide: those here are under 1e-5, X h and
   ofx z each under 2^31) */
static int proj_clamped(const Vtx *x, const double c[3]) {
    if (c[0] < -32768 || c[0] > 32767 || c[1] < -32768 || c[1] > 32767 || c[2] * 2 <= x->h)
        return 1;
    double z = c[2] > 65535 ? 65535 : c[2];
    double ux = c[0] * x->h + x->ofx * z, uy = c[1] * x->h + x->ofy * z;
    double lo = -1024 * z, hi = 1023 * z;
    if (ux > lo + 1 && ux < hi - 1 && uy > lo + 1 && uy < hi - 1)
        return 0;
    if (ux < lo - 1 || ux > hi + 1 || uy < lo - 1 || uy > hi + 1)
        return 1;
    double px, py;
    return proj(x, c, &px, &py);
}

/* where the GTE put camera-space c with x's projection, as it does it: IR1,
   IR2 and SZ3 the whole parts (MAC >> 12), saturated, its divider's
   quotient (gte.c's, the reciprocal table's), MAC0's top half saturated.
   The floating-point model above (proj) is off from it by the whole parts
   alone: up to several pixels near the eye, where a unit of SZ3 is a large
   part of it (about one stored position in seven over mission1, which the
   check against it took for positions the CPU had made) */
static void proj_gte(const Vtx *x, const double c[3], int *sx, int *sy) {
    double X = floor(c[0]), Y = floor(c[1]), Z = floor(c[2]);
    int64_t ix = X < -32768 ? -32768 : X > 32767 ? 32767 : (int64_t) X;
    int64_t iy = Y < -32768 ? -32768 : Y > 32767 ? 32767 : (int64_t) Y;
    uint16_t z = (uint16_t) (Z < 0 ? 0 : Z > 65535 ? 65535 : Z);
    int ovf;
    int64_t q = psx_gte_divide((uint16_t) x->h, z, &ovf);
    int64_t mx = ((int64_t) x->ofxr + ix * q) >> 16, my = ((int64_t) x->ofyr + iy * q) >> 16;
    *sx = (int) (mx < -1024 ? -1024 : mx > 1023 ? 1023 : mx);
    *sy = (int) (my < -1024 ? -1024 : my > 1023 ? 1023 : my);
}

/* The pair of frames the image is between (the displayed one, the next):
   what doesn't depend on t, worked out once for all its images.  For each
   vertex of the next frame, how it is known where it was in the displayed
   one, and where (previous()); whether the pair is a cut; the counts its
   images add (st's); and for the kept frame, the vertices' records
   (psxgl_keep_records).  (Apart, and only what's needed written: a pass
   over a frame's vertices is its memory's) */
enum { P_NONE = -1, P_LOST, P_WORLD, P_NAME, P_HELD }; /* P_HELD: P_WORLD, not worked out yet */
static int8_t *pv_how;    /* previous()'s (P_NONE: not stored, not as projected, clamped) */
static double (*pv_p)[3]; /* where it was (camera space): P_WORLD's and P_NAME's */
static int pvcap;
static int32_t *vrec;     /* a vertex's record in the kept frame's (-1 none) */

/* the world held still under view v, as one map from the next frame's
   camera space to the displayed one's: p = A c + b (unapply, then apply,
   which previous() does as they are).  The distance it moves c is at most
   |A - I| |c| + |b|, so beyond rmin from the eye no vertex moves too far
   (moved_far: a quarter of |c|, plus 32) */
typedef struct {
    double a[3][3], b[3];
    double rmin2;
    int ok, fast;
} Hold;
static Hold hold[MAX_VIEWS];

static void hold_make(const Frame *d, const Frame *n) {
    for (int v = 0; v < MAX_VIEWS; v++) {
        Hold *h = &hold[v];
        h->ok = v < n->nviews && v < d->nviews && n->views[v].ok;
        h->fast = 0;
        if (!h->ok)
            continue;
        const View *dv = &d->views[v], *nv = &n->views[v];
        double e = 0, bn = 0;
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                h->a[i][j] = dv->m[i][0] * nv->inv[0][j] + dv->m[i][1] * nv->inv[1][j] + dv->m[i][2] * nv->inv[2][j];
                double r = h->a[i][j] - (i == j);
                e += r * r;
            }
        }
        for (int i = 0; i < 3; i++) {
            h->b[i] = dv->t[i] - (h->a[i][0] * nv->t[0] + h->a[i][1] * nv->t[1] + h->a[i][2] * nv->t[2]);
            bn += h->b[i] * h->b[i];
        }
        /* (with room for the doubles' rounding of either way of working it out) */
        e = sqrt(e) + 1e-9, bn = sqrt(bn) + 1e-3;
        if (e < 0.24) {
            double rmin = bn > 32 ? (bn - 32) / (0.25 - e) : 0;
            h->rmin2 = rmin * rmin * (1 + 1e-9) + 1e-3;
            h->fast = 1;
        }
    }
}

/* where vertex i was in the displayed frame (camera space, pv_p[i]):
   P_NAME if known by its name, P_WORLD by the world held still, P_LOST not
   known; P_HELD where the world holds it still and it can't have moved too
   far, its position worked out when needed (held_p) */
static int previous(Frame *d, Frame *n, const Vtx *x, int i) {
    if (x->src && !x->world) {
        const Vtx *o = name_find(d, x, i);
        if (o && !moved_far(o->c, x->c)) {
            memcpy(pv_p[i], o->c, sizeof o->c);
            st.by_name++;
            return P_NAME;
        }
    }
    if (x->view >= 0 && x->view < MAX_VIEWS && hold[x->view].ok) {
        const Hold *h = &hold[x->view];
        if (h->fast && x->c[0] * x->c[0] + x->c[1] * x->c[1] + x->c[2] * x->c[2] >= h->rmin2) {
            st.by_world++;
            return P_HELD;
        }
        double w[3];
        unapply(&n->views[x->view], x->c, w);
        apply(&d->views[x->view], w, pv_p[i]);
        if (!moved_far(pv_p[i], x->c)) {
            st.by_world++;
            return P_WORLD;
        }
        st.too_far++;
        return P_LOST;
    }
    st.unknown++;
    return P_LOST;
}

/* a held vertex's position, as previous() works it out */
static void held_p(const Frame *d, const Frame *n, int i) {
    if (pv_how[i] == P_HELD) {
        const Vtx *x = &n->vtx[i];
        double w[3];
        unapply(&n->views[x->view], x->c, w);
        apply(&d->views[x->view], w, pv_p[i]);
        pv_how[i] = P_WORLD;
    }
}

static struct {
    const Frame *d, *n;
    uint64_t dseq, nseq;
    int dnv, nnv, nnp;
    int tried;            /* the vertices tried, -1 a cut */
    uint64_t verts, by_name, by_world, too_far, unknown, mismatch, clamped;
    /* the kept frame's records: the vertices' (pair_prep), the slots' (keep_records) */
    int vrecs, nrec, kept;
    float *vs;
    float reach;
    uint64_t prims, prims_moved, billboards;
} pair;

/* A sprite's centre (prim_move's billboards) is looked for among the values
   of the vertices stored and not used (values_make's map) at its four
   corners' mean and the eight beside it.  For the kept frame, only those
   values are kept (want: each the last such vertex stored with it, -1
   none), in the same pass as the rest */
static Map want;

static const int8_t near9[9][2] = {{0, 0}, {-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {1, -1}, {-1, 1}, {1, 1}};

/* sprite r's centre's value e (0-8) */
static uint64_t sprite_key(const RPrim *r, int e, float *cxf, float *cyf) {
    const PsxPrim *p = &r->p;
    int cx2 = 0, cy2 = 0;
    for (int k = 0; k < 4; k++)
        cx2 += p->v[k].x - p->st.ofs_x, cy2 += p->v[k].y - p->st.ofs_y;
    int cx = (int) floorf(cx2 / 4.0f + 0.5f) + near9[e][0], cy = (int) floorf(cy2 / 4.0f + 0.5f) + near9[e][1];
    *cxf = cx2 / 4.0f, *cyf = cy2 / 4.0f;
    return (uint64_t) ((uint16_t) cx | (uint32_t) (uint16_t) cy << 16) | (1ull << 40);
}

/* want's values, for n's sprites; 0 when there are none.  want_bits: a
   filter of them, so that most vertices aren't looked for in the map */
static uint64_t want_bits[256];

static uint32_t want_bit(uint32_t sxy) {
    return (sxy * 0x9E3779B1u) >> (32 - 14);
}

static int want_make(const Frame *n) {
    int ns = 0;
    for (int j = 0; j < n->nspr; j++)
        ns += sprite(&n->prims[n->spr[j]]);
    if (!ns)
        return 0;
    uint32_t cap = 1024;
    while (cap < (uint32_t) ns * 9 * 4)
        cap *= 2;
    if (want.cap < cap) {
        free(want.s);
        memset(&want, 0, sizeof want);
        map_init(&want, cap);
    }
    map_clear(&want);
    memset(want_bits, 0, sizeof want_bits);
    for (int j = 0; j < n->nspr; j++) {
        const RPrim *r = &n->prims[n->spr[j]];
        if (!sprite(r))
            continue;
        float cxf, cyf;
        for (int e = 0; e < 9; e++) {
            uint64_t key = sprite_key(r, e, &cxf, &cyf);
            uint32_t b = want_bit((uint32_t) key);
            want_bits[b >> 6] |= 1ull << (b & 63);
            map_put(&want, key, -1);
        }
    }
    return 1;
}

/* vertex i's record for the kept frame (pair.vs's, the next): where it was
   (or, held, its view's map's), the projection, where it is */
static void vrec_make(const Frame *n, int i) {
    const Vtx *x = &n->vtx[i];
    int how = pv_how[i];
    float *o = pair.vs + 12 * pair.nrec;
    vrec[i] = pair.nrec++;
    for (int k = 0; k < 3; k++)
        o[k] = how == P_HELD ? 0.0f : (float) pv_p[i][k], o[4 + k] = (float) x->c[k];
    o[3] = x->h, o[7] = x->ofx, o[8] = x->ofy;
    o[9] = how == P_HELD ? (float) (x->view + 1) : 0.0f;
    o[10] = o[11] = 0;
}

/* recs: the vertices' records for the kept frame too (0: no room, the image
   is replayed).  Only the vertices stored are looked at (the others are
   P_NONE), and only the ones a primitive's corner is get their records
   here: a sprite's centre gets its own when keep_records finds it */
static int pair_prep(Frame *d, Frame *n, int recs) {
    if (pair.d == d && pair.n == n && pair.dseq == d->seq && pair.nseq == n->seq && pair.dnv == d->nv &&
        pair.nnv == n->nv && pair.nnp == n->np && (pair.vrecs || !recs))
        return pair.tried;
    float *ss = NULL, *vs = NULL;
    if (recs && !psxgl_keep_records(glr, n->nslots, n->nv, &ss, &vs))
        recs = 0;
    if (n->nv > pvcap) {
        pvcap = n->nv + 1024;
        pv_how = realloc(pv_how, (size_t) pvcap * sizeof *pv_how);
        pv_p = realloc(pv_p, (size_t) pvcap * sizeof *pv_p);
        vrec = realloc(vrec, (size_t) pvcap * sizeof *vrec);
        if (!pv_how || !pv_p || !vrec)
            port_fatal("interpolate: out of memory\n");
    }
    if (!d->counts_ok)
        names_make(d);
    name_shift = 0;
    hold_make(d, n);
    int sprites = recs && want_make(n);
    pair.vs = vs, pair.nrec = 0;
    /* (the counts as the images add them: st's own put back after) */
    uint64_t s0[7] = {st.verts, st.by_name, st.by_world, st.too_far, st.unknown, st.mismatch, st.clamped};
    int tried = 0, failed = 0, named = 0, unnamed = 0;
    memset(pv_how, P_NONE, (size_t) n->nv);
    for (int j = 0; j < n->nstored; j++) {
        int i = n->stored[j];
        const Vtx *x = &n->vtx[i];
        vrec[i] = -1;
        if (sprites && !x->used) { /* (values_make's map, as far as the sprites look in it: the last such vertex) */
            uint32_t b = want_bit(x->sxy);
            if ((want_bits[b >> 6] >> (b & 63)) & 1) {
                MapSlot *w = map_slot(&want, (uint64_t) x->sxy | (1ull << 40));
                if (w && w->gen == want.cur && w->v < i)
                    w->v = i;
            }
        }
        int as = x->gsxy == x->sxy;
        if (x->gsxy == GSXY_NONE) {
            int16_t sx = (int16_t) x->sxy, sy = (int16_t) (x->sxy >> 16);
            int gx, gy;
            proj_gte(x, x->c, &gx, &gy);
            as = gx == sx && gy == sy;
        }
        if (!as) { /* (not this projection) */
            st.mismatch++;
            continue;
        }
        /* where the GTE's clamps have it (too near, too far out), its
           corners go with the primitive's others */
        if (proj_clamped(x, x->c)) {
            st.clamped++;
            continue;
        }
        tried++;
        st.verts++;
        int how = previous(d, n, x, i);
        if (x->src && !x->world) {
            named++;
            unnamed += how != P_NAME;
        }
        pv_how[i] = (int8_t) how;
        failed += how == P_LOST;
        if (how != P_LOST && recs && x->used)
            vrec_make(n, i);
    }
    uint64_t s1[7] = {st.verts, st.by_name, st.by_world, st.too_far, st.unknown, st.mismatch, st.clamped};
    pair.verts = s1[0] - s0[0], pair.by_name = s1[1] - s0[1], pair.by_world = s1[2] - s0[2];
    pair.too_far = s1[3] - s0[3], pair.unknown = s1[4] - s0[4], pair.mismatch = s1[5] - s0[5];
    pair.clamped = s1[6] - s0[6];
    st.verts = s0[0], st.by_name = s0[1], st.by_world = s0[2], st.too_far = s0[3], st.unknown = s0[4];
    st.mismatch = s0[5], st.clamped = s0[6];
    pair.d = d, pair.n = n, pair.dseq = d->seq, pair.nseq = n->seq;
    pair.dnv = d->nv, pair.nnv = n->nv, pair.nnp = n->np;
    pair.vrecs = recs;
    pair.kept = 0;
    /* a cut: most vertices lost, or many, with many of the models' not
       found by their names (a camera's snap: mission1's frames 2892 and
       7250, 47% and 50% lost, half the models' vertices; the most of a
       frame that isn't, 39% and 11%) */
    if (tried >= 16 && (failed * 2 > tried || (failed * 5 > tried * 2 && named >= 16 && unnamed * 5 > named * 2)))
        tried = -1;
    pair.tried = tried;
    return tried;
}

/* an image's counts of its pair's vertices */
static void pair_count(void) {
    st.verts += pair.verts, st.by_name += pair.by_name, st.by_world += pair.by_world;
    st.too_far += pair.too_far, st.unknown += pair.unknown, st.mismatch += pair.mismatch;
    st.clamped += pair.clamped;
}

/* the replay's moves at t (pair_prep's pair) */
static void move_vertices(Frame *d, Frame *n, double t) {
    if (n->nv > mvcap) {
        mvcap = n->nv + 1024;
        mv = realloc(mv, (size_t) mvcap * sizeof *mv);
        if (!mv)
            port_fatal("interpolate: out of memory\n");
    }
    for (int i = 0; i < n->nv; i++) {
        const Vtx *x = &n->vtx[i];
        Move *m = &mv[i];
        m->ok = 0;
        if (pv_how[i] <= P_LOST)
            continue;
        held_p(d, n, i);
        const double *p = pv_p[i];
        double c[3], px, py, qx, qy;
        for (int k = 0; k < 3; k++)
            c[k] = p[k] + (x->c[k] - p[k]) * t;
        if (proj(x, c, &qx, &qy)) {
            st.clamped++;
            continue;
        }
        proj(x, x->c, &px, &py);
        m->dx = (float) (qx - px);
        m->dy = (float) (qy - py);
        double zn = x->c[2];
        m->scale = c[2] > 1.0 && zn > 1.0 ? (float) (zn / c[2]) : 1.0f;
        m->ok = 1;
    }
}

static PsxGlPrecise *prec;
static PsxGlWideHint *whint;
static int preccap;

/* q made a moved hint: the precise path's offsets and depths, if r had
   them, the move to be added */
static PsxGlPrecise *moved_hint(PsxGlPrecise *q, const RPrim *r) {
    if (r->pre.world)
        *q = r->pre;
    else
        memset(q, 0, sizeof *q);
    q->moved = 1;
    return q;
}

/* r's hints again, after `first` (a precise one, or NULL) */
static const void *hints(int i, const RPrim *r, PsxGlPrecise *first) {
    const void *chain = r->glyph ? (const void *) r->glyph : (const void *) r->hud;
    if (r->side) {
        PsxGlWideHint *w = &whint[i];
        w->h.magic = PSXGL_WIDE_MAGIC;
        w->h.next = chain;
        w->side = r->side;
        chain = w;
    }
    if (first) {
        first->h.magic = PSXGL_PRECISE_MAGIC;
        first->h.next = chain;
        chain = first;
    }
    return chain;
}

/* how the next frame's primitive i moves at the image's t: 0 not at all;
   1 by a moved hint (moved_hint's: the precise path's offsets, if it had
   them, plus add[k]); 2 its integer corners by lrintf(add[k]) (lines,
   glyphs) */
static int prim_move(Frame *n, int i, const RPrim *r, float addx[4], float addy[4]) {
    const PsxPrim *p = &r->p;
    float dx[4] = {0}, dy[4] = {0};
    int nok = 0, any = 0;
    float sdx = 0, sdy = 0;
    (void) i;
    for (int k = 0; k < p->nverts; k++) {
        if (r->vtx[k] < 0)
            continue;
        any = 1;
        const Move *m = &mv[r->vtx[k]];
        if (m->ok) {
            dx[k] = m->dx, dy[k] = m->dy;
            sdx += m->dx, sdy += m->dy;
            nok++;
        }
    }
    if (nok && nok < p->nverts) { /* the corners not known go with the others */
        for (int k = 0; k < p->nverts; k++)
            if (r->vtx[k] < 0 || !mv[r->vtx[k]].ok)
                dx[k] = sdx / nok, dy[k] = sdy / nok;
    }
    if (!any && r->kind == R_POLY && p->nverts == 4 && !r->glyph) {
        /* a billboard: its centre a vertex projected and stored apart */
        int cx2 = 0, cy2 = 0;
        for (int k = 0; k < 4; k++)
            cx2 += p->v[k].x - p->st.ofs_x, cy2 += p->v[k].y - p->st.ofs_y;
        static const int8_t near[9][2] = {{0, 0}, {-1, 0}, {1, 0}, {0, -1}, {0, 1},
                                          {-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
        int found = -1;
        for (int e = 0; e < 9 && found < 0; e++) {
            int cx = (int) floorf(cx2 / 4.0f + 0.5f) + near[e][0], cy = (int) floorf(cy2 / 4.0f + 0.5f) + near[e][1];
            found = map_get(&n->values, (uint64_t) ((uint16_t) cx | (uint32_t) (uint16_t) cy << 16) | (1ull << 40));
        }
        if (found >= 0 && mv[found].ok) {
            const Move *m = &mv[found];
            float cxf = cx2 / 4.0f, cyf = cy2 / 4.0f;
            for (int k = 0; k < 4; k++) {
                float ox = p->v[k].x - p->st.ofs_x - cxf, oy = p->v[k].y - p->st.ofs_y - cyf;
                addx[k] = cxf + p->st.ofs_x + m->dx + ox * m->scale - p->v[k].x;
                addy[k] = cyf + p->st.ofs_y + m->dy + oy * m->scale - p->v[k].y;
            }
            st.billboards++;
            st.prims_moved++;
            return 1;
        }
        return 0;
    }
    if (!nok)
        return 0;
    st.prims_moved++;
    for (int k = 0; k < p->nverts; k++)
        addx[k] = dx[k], addy[k] = dy[k];
    return r->kind == R_POLY && !r->glyph ? 1 : 2;
}

/* the next frame's primitives, moved, into the twin */
static void replay(Frame *n) {
    if (n->np > preccap) {
        preccap = n->np + 1024;
        prec = realloc(prec, (size_t) preccap * sizeof *prec);
        whint = realloc(whint, (size_t) preccap * sizeof *whint);
        if (!prec || !whint)
            port_fatal("interpolate: out of memory\n");
    }
    values_make(n);
    int world = -1, only = -1;
    for (int i = 0; i < n->np; i++) {
        const RPrim *r = &n->prims[i];
        PsxPrim p;
        st.prims++;
        if (r->kind != R_FILL && (r->world != world || r->wide_only != only)) {
            if (r->world != world)
                psxgl_wide_begin(glr, r->world);
            psxgl_wide_only(glr, r->wide_only);
            world = r->world, only = r->wide_only;
        }
        switch (r->kind) {
        case R_FILL:
            inner.fill(inner.ctx, r->fx, r->fy, r->fw, r->fh, r->fcolor);
            continue;
        case R_RECT:
            p = r->p;
            p.hint = hints(i, r, NULL);
            inner.rect(inner.ctx, &p);
            continue;
        default:
            break;
        }
        p = r->p;
        PsxGlPrecise *pq = NULL;
        float ax[4], ay[4];
        int how = prim_move(n, i, r, ax, ay);
        if (how == 1) {
            pq = moved_hint(&prec[i], r);
            for (int k = 0; k < p.nverts; k++) {
                pq->dx[k] += ax[k];
                pq->dy[k] += ay[k];
            }
        } else if (how == 2) {
            for (int k = 0; k < p.nverts; k++) {
                p.v[k].x += (int32_t) lrintf(ax[k]);
                p.v[k].y += (int32_t) lrintf(ay[k]);
            }
        }
        if (!pq && r->pre.world) { /* not moved: the precise path's as it was */
            pq = &prec[i];
            *pq = r->pre;
        }
        p.hint = hints(i, r, pq);
        if (r->kind == R_POLY)
            inner.polygon(inner.ctx, &p);
        else
            inner.line(inner.ctx, &p);
    }
}

/* The kept frame's slots' records (gpu_gl.h, psxgl_keep_records), for the
   pair (pair_prep's, which made the vertices'): each corner's vertex and
   how its primitive moves, by the replay's rules (prim_move's), so that
   the vertex shader moves each corner as the replay would at any t: a
   corner whose vertex is clamped at t by its primitive's others, a
   sprite's by its centre, lines' and glyphs' by whole pixels, the precise
   path's offsets at scale 1.  pair.reach: the farthest a corner of a
   primitive the kept frame blends (psxgl_keep_semi) can move, which the
   batches' copies are grown by */

/* the farthest vertex i's projection can move at any t: it goes along a
   line from where it was to where it is (the screen's width where it was
   behind the eye) */
static double vreach(const Frame *d, const Frame *n, int i) {
    const Vtx *x = &n->vtx[i];
    held_p(d, n, i);
    const double *p = pv_p[i];
    if (p[2] * 2 <= x->h || p[2] > 65535 || x->c[2] > 65535)
        return 2048;
    double sx = x->ofx + p[0] * x->h / p[2], sy = x->ofy + p[1] * x->h / p[2], nx, ny;
    proj(x, x->c, &nx, &ny);
    return fmax(fabs(sx - nx), fabs(sy - ny));
}

static int keep_records(Frame *d, Frame *n, int slot) {
    if (pair.kept)
        return 1;
    float *ss, *vs;
    if (!pair.vrecs || !psxgl_keep_records(glr, n->nslots, n->nv, &ss, &vs) || vs != pair.vs)
        return 0;
    int nsemi;
    const uint8_t *semi = psxgl_keep_semi(glr, slot, &nsemi);
    int scale1 = psxgl_scale(glr) == 1;
    double far = 0;
    pair.prims = pair.prims_moved = pair.billboards = 0;
    for (int i = 0; i < n->np; i++) {
        const RPrim *r = &n->prims[i];
        pair.prims++;
        if ((r->kind != R_POLY && r->kind != R_LINE) || r->slot < 0)
            continue;
        const PsxPrim *p = &r->p;
        float *q = ss + 4 * r->slot;
        int nk = r->kind == R_LINE ? 2 : 4, any = 0, some = 0;
        int blended = r->slot < nsemi && semi[r->slot];
        for (int k = 0; k < nk; k++)
            q[4 * k] = -1, q[4 * k + 1] = q[4 * k + 2] = q[4 * k + 3] = 0;
        for (int k = 0; k < p->nverts; k++)
            if (r->vtx[k] >= 0) {
                any = 1;
                some |= pv_how[r->vtx[k]] > P_LOST;
            }
        if (!any && sprite(r)) {
            /* a billboard: its centre a vertex projected and stored apart */
            int found = -1;
            float cxf = 0, cyf = 0;
            for (int e = 0; e < 9 && found < 0; e++)
                found = map_get(&want, sprite_key(r, e, &cxf, &cyf));
            if (found < 0 || pv_how[found] <= P_LOST)
                continue;
            if (vrec[found] < 0)
                vrec_make(n, found);
            double ext = 0;
            for (int k = 0; k < 4; k++) {
                float ox = p->v[k].x - p->st.ofs_x - cxf, oy = p->v[k].y - p->st.ofs_y - cyf;
                q[4 * k] = (float) vrec[found];
                q[4 * k + 1] = (float) (2 | k << 3 | 4 << 5);
                q[4 * k + 2] = ox, q[4 * k + 3] = oy;
                ext = fmax(ext, fmax(fabsf(ox), fabsf(oy)));
            }
            if (blended) {
                /* (its size scales by c.z over the depth at t, which goes
                   from where it was to where it is) */
                const Vtx *x = &n->vtx[found];
                double rc = vreach(d, n, found);
                double z0 = fmin(pv_p[found][2], x->c[2]), z1 = fmax(pv_p[found][2], x->c[2]);
                double ds = z0 > 1.0 ? fmax(x->c[2] / z0 - 1.0, 1.0 - x->c[2] / z1) : 2048;
                far = fmax(far, rc + ext * ds);
            }
            pair.prims_moved++, pair.billboards++;
            continue;
        }
        if (!some)
            continue;
        int whole = r->kind == R_LINE || r->glyph;
        for (int k = 0; k < p->nverts && k < nk; k++) {
            int32_t v = r->vtx[k];
            q[4 * k] = v >= 0 ? (float) vrec[v] : -1.0f;
            q[4 * k + 1] = (float) (1 | whole << 2 | k << 3 | p->nverts << 5);
            /* (at scale 1 the frame drew it at its integers, the replay with
               the precise path's offsets too) */
            if (!whole && scale1 && r->pre.world)
                q[4 * k + 2] = r->pre.dx[k], q[4 * k + 3] = r->pre.dy[k];
            if (blended && v >= 0 && vrec[v] >= 0)
                far = fmax(far, vreach(d, n, v));
        }
        pair.prims_moved++;
    }
    /* the views' maps, for the held vertices */
    float w[MAX_VIEWS][12];
    for (int v = 0; v < MAX_VIEWS; v++)
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++)
                w[v][j * 3 + i] = hold[v].ok ? (float) hold[v].a[i][j] : (i == j); /* (by columns) */
            w[v][9 + i] = hold[v].ok ? (float) hold[v].b[i] : 0.0f;
        }
    psxgl_keep_upload(glr, n->nslots, pair.nrec, &w[0][0]);
    pair.reach = (float) fmin(far + 1.0, 4096.0);
    pair.kept = 1;
    return 1;
}

/* each frame's first showing, and how long frames stay up */
static uint32_t last_shown_vblank;
static uint32_t holds[2] = {1, 1};
static Frame *last_shown;

static void note_shown(Frame *d) {
    if (d == last_shown && d && d->shown)
        return;
    if (d && !d->shown) {
        d->shown = port_vblanks;
        uint32_t h = port_vblanks - last_shown_vblank;
        if (last_shown_vblank && h >= 1) {
            holds[1] = holds[0];
            holds[0] = h > 8 ? 8 : h;
        }
        last_shown_vblank = port_vblanks;
    }
    last_shown = d;
}

/* recording on or off: what was recorded is dropped either way (a frame is
   recorded whole or not at all) */
static void rec_set(int on) {
    if (on == rec_on)
        return;
    rec_on = on;
    for (int i = 0; i < MAX_FRAMES; i++)
        frames[i].used = 0;
    recording = NULL;
    keeping = NULL;
    if (glr) {
        psxgl_keep_frame(glr, -1, 0);
        psxgl_keep_drop(glr);
        psxgl_keep_prim(glr, -1);
    }
    pending_from = -1;
    bnv = 0;
    bnviews = 0;
    pc.ok = 0;
    fifo[0] = fifo[1] = fifo[2] = -1;
    map_clear(&b_addr);
    map_clear(&b_value);
    map_clear(&b_count);
    b_full = b_named = b_nstored = 0;
    cur_prim = NULL;
    if (on) {
        const PortGteWatch *pw = host_precise_watch();
        if (pw)
            port_gtewatch_remove(pw);
        watching = pw ? &watch_both : &watch;
        port_gtewatch_add(watching);
        libgpu_port_set_prim_watch(w_prim);
        libgpu_port_set_after_otag(host_frame_point);
    } else {
        port_gtewatch_remove(watching);
        if (watching == &watch_both)
            port_gtewatch_add(host_precise_watch());
        watching = NULL;
        libgpu_port_set_prim_watch(NULL);
        libgpu_port_set_after_otag(NULL);
    }
    if (interp_debug)
        port_log("interp: frame %u: recording %s\n", port_vblanks, on ? "on" : "off");
}

void host_interp_vblank(int want) {
    if (!attached)
        return;
    rec_set(want);
    note_shown(displayed());
}

static int interp_image(double phase);
int host_interp_image(double phase) {
    if (!rec_on || !glr)
        return 0;
    prof_enter(PROF_INTERP_IMG);
    int r = interp_image(phase);
    prof_leave();
    if (r)
        prof_count(PROF_C_INBETWEENS, 1);
    return r;
}

static int interp_image(double phase) {
    Frame *d = displayed();
    note_shown(d);
    if (!d || !d->complete || ((disp.mode >> 4) & 1) || disp.off) {
        st.none++;
        return 0;
    }
    /* the next frame: drawn since, into another buffer, finished */
    Frame *n = NULL;
    for (int i = 0; i < MAX_FRAMES; i++) {
        Frame *g = &frames[i];
        if (g->used && g != d && g->seq > d->seq && g->complete && g->np && (!n || g->seq > n->seq))
            n = g;
    }
    if (!n || n->vram_op || !d->nv || !n->nv) {
        if (n && (!d->nv || !n->nv))
            st.frames_2d++;
        else
            st.none++;
        return 0;
    }
    /* how long, in vertical blanks, the next frame's simulation is after
       the displayed one's: the game's step (the mission loop's), else a
       guess from how long the last two frames stayed up */
    uint32_t hold = d->step > 0 ? (uint32_t) d->step : holds[0] < holds[1] ? holds[0] : holds[1];
    if (d->step > 0)
        st.stepped++;
    if (hold < 1)
        hold = 1;
    if (hold > 4)
        hold = 4;
    double t = ((double) (port_vblanks - d->shown) + phase) / hold;
    if (t > 1.0)
        t = 1.0;
    int slot = (int) (n - frames), kept = 0, keep = !interp_replay && psxgl_keep_ok(glr, slot);
    int r = pair_prep(d, n, keep);
    pair_count();
    if (r < 0) {
        st.cuts++;
        if (interp_debug)
            port_log("interp: frame %u +%.3f: a cut\n", port_vblanks, phase);
        return 0;
    }
    /* drawn from the frame's batches kept on the GPU, the moves alone
       worked out here; else (--interp-replay, a frame not kept whole) the
       frame's primitives replayed through the renderer */
    if (keep && keep_records(d, n, slot)) {
        psxgl_twin_begin(glr, n->x0, n->y0, n->x1 - n->x0 + 1, n->y1 - n->y0 + 1, n->x0, n->y0);
        kept = psxgl_keep_draw(glr, slot, (float) t, pair.reach);
        if (!kept) {
            st.keep_failed++;
        } else {
            st.kept++;
            st.prims += pair.prims, st.prims_moved += pair.prims_moved, st.billboards += pair.billboards;
        }
    } else {
        psxgl_twin_begin(glr, n->x0, n->y0, n->x1 - n->x0 + 1, n->y1 - n->y0 + 1, n->x0, n->y0);
    }
    if (!kept) {
        move_vertices(d, n, t);
        replay(n);
    }
    st.images++;
    if (interp_debug)
        port_log("interp: frame %u +%.3f: t %.3f, %d prims, %d vertices\n", port_vblanks, phase, t, n->np, r);
    return 1;
}

void host_interp_done(void) {
    if (glr) {
        prof_enter(PROF_INTERP_IMG);
        psxgl_twin_end(glr);
        prof_leave();
    }
}

void host_interp_report(void) {
    if (!attached)
        return;
    port_log("interpolate: %llu in-between images (%llu cuts, %llu times nothing newer, %llu of 2D frames); "
             "vertices %llu: %llu by name, %llu holding still in the world, %llu too far, %llu unknown "
             "(%llu clamped, %llu not as projected); "
             "%llu of %llu primitives moved (%llu billboards); %llu images timed by the game's step; "
             "%llu drawn from the kept frame\n",
             (unsigned long long) st.images, (unsigned long long) st.cuts, (unsigned long long) st.none,
             (unsigned long long) st.frames_2d, (unsigned long long) st.verts, (unsigned long long) st.by_name,
             (unsigned long long) st.by_world, (unsigned long long) st.too_far, (unsigned long long) st.unknown,
             (unsigned long long) st.clamped, (unsigned long long) st.mismatch,
             (unsigned long long) st.prims_moved, (unsigned long long) st.prims, (unsigned long long) st.billboards, (unsigned long long) st.stepped,
             (unsigned long long) st.kept);
}

#else /* no GL: no in-between images */

PsxRenderer host_interp_wrap(PsxRenderer r, void *gl) {
    (void) gl;
    return r;
}
int host_interp_active(void) { return 0; }
int host_interp_recording(void) { return 0; }
uint32_t host_interp_flips(void) { return 0; }
int host_interp_image(double phase) {
    (void) phase;
    return 0;
}
void host_interp_done(void) {}
void host_interp_vblank(int want) { (void) want; }
void host_interp_report(void) {}
void port_view(const void *view) { (void) view; }
void port_interp_step(int step) { (void) step; }

#endif
