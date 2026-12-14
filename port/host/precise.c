/* FutureTankSR: the precise GTE path, the host's side (docs/PORT.md, "The
 * precise GTE path"): sub-pixel vertices, perspective-correct texturing,
 * texture filtering and the true colour for the GL renderer above scale 1.
 *
 * The game's GTE stays bit-exact (its results are what the simulation
 * keeps).  A watcher of it (port/gte/gte_watch.h) has, for each vertex an
 * RTPS/RTPT projects, its projection in floating point (port/gte/
 * gte_precise.c: the screen position before the integer cut, the depth),
 * and is told where each screen position is stored.  The association with
 * the primitives the game builds:
 *
 *  - by address: Steel Reign stores nearly every projected corner straight
 *    into its primitive (gte_stsxy3_gt4(prim), gte_stsxy(&prim->x3), and
 *    RotAverageNclip3/4's pointers into the sky's), so a table keyed by the
 *    address stored to has the projection; when the primitive is drawn
 *    (libgpu's hint hook) each corner's address is looked up, and taken
 *    when the corner still holds the integers that store wrote;
 *  - by value: for corners copied from elsewhere, a table keyed by the
 *    integer position (this frame's projections).  A collision there (two
 *    projections at the same integer position) can only move a corner
 *    within its pixel; they are counted (--precise-stats).
 *
 * A polygon whose every corner is found gets a PsxGlPrecise hint: each
 * corner's offset from its integer position (the projection less half a
 * pixel: the GPU draws a vertex at the floor of where it projects, so the
 * offsets are within half a pixel either way and the picture doesn't shift)
 * and its 1 / depth.  Any other polygon (the 2D overlay, a corner the GTE
 * clamped) is drawn as the GPU draws it.
 *
 * Nothing here is read by the game: the simulation is unchanged
 * (--state-log, docs/PORT.md).
 */
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "psyq/libgpu.h"

#include "host.h"
#include "precise.h"
#include "gte_macros.h"
#include "gte_precise.h"
#include "gte_watch.h"

int precise_subpixel = -1;
int precise_perspective = -1;
int precise_filter = -1;
int precise_true_color = -1;
int precise_stats;

#ifdef PORT_HAVE_GL
#include "gpu_gl.h"

/* ---- the tables ---- */

#define ADDR_BITS 16
#define ADDR_FULL (3u << (ADDR_BITS - 2)) /* a table's entries at most (3/4) */
#define EPOCH 4      /* vertical blanks a table of addresses is written: one epoch's and the
                        last's are looked in (the projections checked by their integers) */
#define VALUE_BITS 15
#define VALUE_AGE 4  /* vertical blanks a value is kept (unchecked: a frame or two of the game's) */

/* The addresses: two open-addressed tables, one written in each epoch,
   emptied when its turn comes again, so that what is found depends only
   on what was stored (not on where the host's memory is: the same picture
   every run) */
typedef struct {
    uintptr_t addr;  /* 0: empty */
    int16_t isx, isy;
    float dx, dy, w;
} AddrEntry;

typedef struct {
    AddrEntry *e;
    uint32_t epoch, n;
} AddrTable;

typedef struct {
    uint32_t key;    /* isx | isy << 16 */
    uint32_t stamp;  /* 0: empty */
    float dx, dy, w;
} ValueEntry;

/* a set of tables: two windows (views.c) have two, each window's view's
   projections in its own and the rest (the split screen's) in both, so
   that each window finds what one view alone would have */
typedef struct {
    AddrTable addrs[2];
    ValueEntry *values;
} Tables;

static Tables tabs[2];
static int nsets = 1;
static int tab_write = 1;  /* the sets stores go into (a mask) */
static int tab_read;       /* the set lookups read */
static PsxGtePreciseFifo fifo;
static int on;

static struct {
    uint64_t projected, stored, unknown_store, clamped_store;
    uint64_t polys, by_addr, with_value, partial, none;
    uint64_t value_collisions;   /* a value stored twice in a frame with different projections */
    uint64_t value_disagree;     /* a corner found by address whose value lookup gives another projection */
    uint64_t addr_full;          /* stores dropped: an epoch's table full */
} st;

/* an address's first slot: a primitive's corners (within 64 bytes, a word
   apart) in neighbouring slots, so that its stores and its lookups touch a
   cache line or two rather than one each */
static inline uint32_t hash_ptr(uintptr_t a) {
    uint64_t x = (uint64_t) (a >> 6) * 0x9E3779B97F4A7C15ull;
    return ((uint32_t) (x >> (64 - ADDR_BITS + 4)) << 4) | (uint32_t) ((a >> 2) & 15);
}

/* the table of addresses written now (emptied when its epoch begins) */
static AddrTable *addr_now(Tables *T) {
    uint32_t ep = port_vblanks / EPOCH + 1;
    AddrTable *t = &T->addrs[ep & 1];
    if (t->epoch != ep) {
        memset(t->e, 0, sizeof *t->e << ADDR_BITS);
        t->epoch = ep;
        t->n = 0;
    }
    return t;
}

static AddrEntry *addr_slot(AddrTable *t, uintptr_t a) {
    uint32_t m = (1u << ADDR_BITS) - 1;
    for (uint32_t i = hash_ptr(a);; i = (i + 1) & m)
        if (t->e[i].addr == a || t->e[i].addr == 0)
            return &t->e[i];
}

static inline uint32_t hash_val(uint32_t k) {
    return (k * 0x9E3779B1u) >> (32 - VALUE_BITS);
}

static void w_load(int slot, const void *src) {
    (void) slot;
    (void) src;
}

static void w_rtp(const PsxGte *g, int n) {
    psx_gte_precise_rtp(&fifo, g, n);
    st.projected += (uint64_t) n;
}

static void w_store(void *dst, unsigned reg) {
    const PsxGte *g = port_gte();
    const PsxGteProj *p = psx_gte_precise_sxy(&fifo, g, reg);
    int slot = reg == 15 ? 2 : (int) reg - 12;
    if (!p) {
        st.unknown_store++;
        if (slot >= 0 && slot < 3 && !fifo.p[slot].ok)
            st.clamped_store++;
        return;
    }
    int16_t isx = g->sxy[slot][0], isy = g->sxy[slot][1];
    float dx = p->sx - 0.5f - isx, dy = p->sy - 0.5f - isy, w = 1.0f / p->z;
    uint32_t now = port_vblanks + 1; /* (never 0) */
    uint32_t key = (uint16_t) isx | (uint32_t) (uint16_t) isy << 16;
    int first = 1;
    for (int s = 0; s < nsets; s++) {
        if (!(tab_write >> s & 1))
            continue;
        AddrTable *t = addr_now(&tabs[s]);
        AddrEntry *a = addr_slot(t, (uintptr_t) dst);
        if (a->addr || t->n < ADDR_FULL) {
            t->n += !a->addr;
            a->addr = (uintptr_t) dst;
            a->isx = isx, a->isy = isy;
            a->dx = dx, a->dy = dy, a->w = w;
        } else if (first) {
            st.addr_full++;
        }
        ValueEntry *v = &tabs[s].values[hash_val(key)];
        if (first && v->stamp && v->key == key && now - v->stamp <= 1 &&
            (fabsf(v->dx - dx) > 0.01f || fabsf(v->dy - dy) > 0.01f))
            st.value_collisions++;
        v->key = key;
        v->stamp = now;
        v->dx = dx, v->dy = dy, v->w = w;
        first = 0;
    }
    st.stored++;
}

/* two windows (views.c): a second set of tables, and which sets the stores
   go into (a mask) and which the lookups read */
void host_precise_sets(int write_mask, int read) {
    if (!on)
        return;
    if (nsets == 1 && (write_mask > 1 || read > 0)) {
        tabs[1].addrs[0].e = calloc((size_t) 1 << ADDR_BITS, sizeof *tabs[1].addrs[0].e);
        tabs[1].addrs[1].e = calloc((size_t) 1 << ADDR_BITS, sizeof *tabs[1].addrs[1].e);
        tabs[1].values = calloc((size_t) 1 << VALUE_BITS, sizeof *tabs[1].values);
        if (!tabs[1].addrs[0].e || !tabs[1].addrs[1].e || !tabs[1].values)
            port_fatal("precise: out of memory\n");
        /* (from the first set as it is: what both have seen) */
        for (int k = 0; k < 2; k++) {
            memcpy(tabs[1].addrs[k].e, tabs[0].addrs[k].e, sizeof *tabs[0].addrs[k].e << ADDR_BITS);
            tabs[1].addrs[k].epoch = tabs[0].addrs[k].epoch;
            tabs[1].addrs[k].n = tabs[0].addrs[k].n;
        }
        memcpy(tabs[1].values, tabs[0].values, sizeof *tabs[0].values << VALUE_BITS);
        nsets = 2;
    }
    tab_write = write_mask;
    tab_read = read;
}

static const PortGteWatch watch = {w_load, w_rtp, w_store, NULL};

/* one watcher for both (interp.c's, while it records): the camera-space
   positions it has made already, and the stores it sees */
const PortGteWatch *host_precise_watch(void) { return on ? &watch : NULL; }

void host_precise_rtp_c(const PsxGte *g, int n, const double (*c)[3]) {
    if (n == 1) {
        fifo.p[0] = fifo.p[1];
        fifo.p[1] = fifo.p[2];
        psx_gte_project_c(g, c[0][0], c[0][1], c[0][2], &fifo.p[2]);
    } else {
        for (int k = 0; k < 3; k++)
            psx_gte_project_c(g, c[k][0], c[k][1], c[k][2], &fifo.p[k]);
    }
    st.projected += (uint64_t) n;
}

void host_precise_store(void *dst, unsigned reg) { w_store(dst, reg); }

/* ---- the hints ---- */

#define RING 256
static PsxGlPrecise ring[RING];
static unsigned ring_next;

/* corner (x, y at addr) found: its offsets and 1 / depth; 0 none, 1 by
   address, 2 by value */
static int find(const void *addr, int16_t x, int16_t y, float *dx, float *dy, float *w) {
    uint32_t now = port_vblanks + 1;
    Tables *T = &tabs[tab_read];
    AddrTable *t = addr_now(T), *o = &T->addrs[(t - T->addrs) ^ 1];
    const AddrEntry *a = addr_slot(t, (uintptr_t) addr);
    if (!a->addr && o->epoch + 1 == t->epoch)
        a = addr_slot(o, (uintptr_t) addr);
    uint32_t key = (uint16_t) x | (uint32_t) (uint16_t) y << 16;
    const ValueEntry *v = &T->values[hash_val(key)];
    if (a->addr && a->isx == x && a->isy == y) {
        *dx = a->dx, *dy = a->dy, *w = a->w;
        /* (the value looked up only for the count: a cache miss) */
        if (precise_stats && v->stamp && v->key == key && now - v->stamp <= VALUE_AGE &&
            (v->dx != a->dx || v->dy != a->dy))
            st.value_disagree++;
        return 1;
    }
    if (v->stamp && v->key == key && now - v->stamp <= VALUE_AGE) {
        *dx = v->dx, *dy = v->dy, *w = v->w;
        return 2;
    }
    return 0;
}

/* the corners' x fields of a polygon primitive (code 0x20-0x3F) */
static int corners(const void *prim, int code, s16 *xy[4]) {
    switch (code & 0x1C) {
    case 0x00: { POLY_F3 *q = (POLY_F3 *) prim; xy[0] = &q->x0, xy[1] = &q->x1, xy[2] = &q->x2; return 3; }
    case 0x04: { POLY_FT3 *q = (POLY_FT3 *) prim; xy[0] = &q->x0, xy[1] = &q->x1, xy[2] = &q->x2; return 3; }
    case 0x08: { POLY_F4 *q = (POLY_F4 *) prim; xy[0] = &q->x0, xy[1] = &q->x1, xy[2] = &q->x2, xy[3] = &q->x3; return 4; }
    case 0x0C: { POLY_FT4 *q = (POLY_FT4 *) prim; xy[0] = &q->x0, xy[1] = &q->x1, xy[2] = &q->x2, xy[3] = &q->x3; return 4; }
    case 0x10: { POLY_G3 *q = (POLY_G3 *) prim; xy[0] = &q->x0, xy[1] = &q->x1, xy[2] = &q->x2; return 3; }
    case 0x14: { POLY_GT3 *q = (POLY_GT3 *) prim; xy[0] = &q->x0, xy[1] = &q->x1, xy[2] = &q->x2; return 3; }
    case 0x18: { POLY_G4 *q = (POLY_G4 *) prim; xy[0] = &q->x0, xy[1] = &q->x1, xy[2] = &q->x2, xy[3] = &q->x3; return 4; }
    default: { POLY_GT4 *q = (POLY_GT4 *) prim; xy[0] = &q->x0, xy[1] = &q->x1, xy[2] = &q->x2, xy[3] = &q->x3; return 4; }
    }
}

const void *host_precise_hint(const void *prim, const void *next) {
    if (!on)
        return next;
    const OTTag *t = prim;
    if (t->len < 4)
        return next;
    uint8_t code = ((const P_TAG *) prim)->code;
    if ((code & 0xE0) != 0x20)
        return next;
    s16 *xy[4];
    int n = corners(prim, code, xy);
    if ((int) t->len < (n == 3 ? 4 : 5)) /* (shorter than the polygon its code says) */
        return next;
    PsxGlPrecise *h = &ring[ring_next % RING];
    int how = 0, found = 0;
    st.polys++;
    for (int k = 0; k < n; k++) {
        int f = find(xy[k], xy[k][0], xy[k][1], &h->dx[k], &h->dy[k], &h->w[k]);
        if (!f)
            h->dx[k] = h->dy[k] = h->w[k] = 0;
        else
            found++;
        how |= f;
    }
    if (found == n) {
        if (how == 1)
            st.by_addr++;
        else
            st.with_value++;
    } else if (found && how == 1) {
        /* some corners the GTE clamped (too near, far off the screen): they
           stay where the GPU has them, as in every polygon that shares them,
           the others are precise; no perspective without their depths */
        st.partial++;
        h->w[0] = 0;
    } else {
        st.none++;
        return next;
    }
    ring_next++;
    h->h.magic = PSXGL_PRECISE_MAGIC;
    h->h.next = next;
    h->world = 1;
    h->moved = 0;
    if (!precise_subpixel)
        memset(h->dx, 0, sizeof h->dx), memset(h->dy, 0, sizeof h->dy);
    if (n == 3)
        h->dx[3] = h->dy[3] = 0, h->w[3] = h->w[2];
    return h;
}

int host_precise_active(void) { return on; }

static void report(void) {
    if (!precise_stats)
        return;
    double p = st.polys ? 100.0 / st.polys : 0;
    fprintf(stderr,
            "precise: %llu vertices projected, %llu stored (%llu stores of positions not known, %llu of them clamped by the GTE); "
            "%llu polygons drawn: %llu (%.1f%%) every corner by address, %llu (%.1f%%) with some by value, "
            "%llu (%.1f%%) some corners by address, the others clamped, %llu (%.1f%%) none; value collisions %llu, "
            "corners whose value lookup would differ from their address's %llu; stores dropped (table full) %llu\n",
            (unsigned long long) st.projected, (unsigned long long) st.stored, (unsigned long long) st.unknown_store,
            (unsigned long long) st.clamped_store,
            (unsigned long long) st.polys, (unsigned long long) st.by_addr, st.by_addr * p,
            (unsigned long long) st.with_value, st.with_value * p, (unsigned long long) st.partial, st.partial * p,
            (unsigned long long) st.none, st.none * p, (unsigned long long) st.value_collisions,
            (unsigned long long) st.value_disagree, (unsigned long long) st.addr_full);
}

void host_precise_attach(PsxGl *gl) {
    /* the defaults: everything on but the filter (docs/PORT.md, "The precise GTE path", says why) */
    PsxGlEnhance e = {precise_subpixel != 0, precise_perspective != 0,
                      precise_filter > 0 ? precise_filter : PSXGL_FILTER_NEAREST, precise_true_color != 0};
    precise_subpixel = e.subpixel;
    psxgl_set_enhance(gl, &e);
    if (!e.subpixel && !e.perspective && e.filter == PSXGL_FILTER_NEAREST)
        return;
    tabs[0].addrs[0].e = calloc((size_t) 1 << ADDR_BITS, sizeof *tabs[0].addrs[0].e);
    tabs[0].addrs[1].e = calloc((size_t) 1 << ADDR_BITS, sizeof *tabs[0].addrs[1].e);
    tabs[0].values = calloc((size_t) 1 << VALUE_BITS, sizeof *tabs[0].values);
    if (!tabs[0].addrs[0].e || !tabs[0].addrs[1].e || !tabs[0].values)
        port_fatal("precise: out of memory\n");
    if (!port_gtewatch_add(&watch))
        port_fatal("precise: no room for another GTE watcher\n");
    on = 1;
    atexit(report);
}
#else
const void *host_precise_hint(const void *prim, const void *next) {
    (void) prim;
    return next;
}
void host_precise_sets(int write_mask, int read) {
    (void) write_mask, (void) read;
}
int host_precise_active(void) { return 0; }
const PortGteWatch *host_precise_watch(void) { return NULL; }
void host_precise_rtp_c(const PsxGte *g, int n, const double (*c)[3]) {
    (void) g, (void) n, (void) c;
}
void host_precise_store(void *dst, unsigned reg) {
    (void) dst, (void) reg;
}
#endif
