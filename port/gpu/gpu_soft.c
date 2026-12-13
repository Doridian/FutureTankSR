/* FutureTankSR: the software renderer (gpu_soft.h), the reference.
 *
 * The rules, from psx-spx ("GPU Render Polygon/Line/Rectangle Commands",
 * "GPU Rendering Attributes", "GPU Memory Transfer Commands") and, for the
 * sub-pixel details psx-spx leaves open, Mednafen's and DuckStation's
 * findings on the hardware:
 *  - polygons: a quad is two triangles (v0 v1 v2, v1 v2 v3), each skipped
 *    if an edge is 1024 or more wide or 512 or more tall; a pixel is drawn
 *    when its top-left corner is inside, so the right and bottom edges are
 *    left out; colours and texture coordinates interpolated across the
 *    plane from the leftmost vertex in fixed point;
 *  - lines: every pixel of the major axis, both ends included;
 *  - rectangles: clipped, never dithered, textures stepped a texel a pixel;
 *  - dithering (E1 bit 9) on gouraud and modulated-textured polygons and
 *    gouraud lines; colours cut from 8 to 5 bits after it;
 *  - texels of 0x0000 are transparent; a textured pixel is semi-transparent
 *    only when its texel's bit 15 is set, and keeps that bit;
 *  - the mask bit: pixels with bit 15 set kept when E6 bit 1, bit 15 set on
 *    everything written when E6 bit 0 (fills excepted).
 * Not modelled: the texture cache (stale texels when a primitive's own
 * texture page is drawn to), interlaced fields (480i drawing every line),
 * drawing timings.
 */
#include "prof.h"
#include "gpu_soft.h"

#include <string.h>

static inline int iabs(int v) { return v < 0 ? -v : v; }

/* the dither matrix (psx-spx, "Dithering"), added to 8-bit components */
static const int dither_matrix[4][4] = {
    {-4, 0, -3, 1},
    {2, -2, 3, -1},
    {-3, 1, -4, 0},
    {3, -1, 2, -2},
};

/* an 8-bit-scale component (0..511 after a texture modulation) plus the
   dither offset, clamped and cut to 5 bits */
static inline int to5(int v, int d) {
    v += d;
    if (v < 0)
        v = 0;
    if (v > 255)
        v = 255;
    return v >> 3;
}

/* ------------------------------------------------------------------ */
/* pixels */

/* one pixel through semi-transparency and the mask bit: fore is 15 bits of
   colour, semi whether it is blended, bit15 the texel's bit 15 */
static inline void plot(PsxSoft *s, const PsxDrawState *st, int x, int y, uint16_t fore, int semi, int bit15) {
    uint16_t *p = &s->vram[(y & 511) * PSXGPU_VRAM_W + (x & 1023)];
    uint16_t bg = *p;
    if (bg & st->mask_check)
        return;
    if (semi) {
        int fr = fore & 31, fg = (fore >> 5) & 31, fb = (fore >> 10) & 31;
        int br = bg & 31, bgc = (bg >> 5) & 31, bb = (bg >> 10) & 31;
        int r, g, b;
        switch (st->abr) {
        case 0: /* B/2 + F/2 */
            r = (br + fr) >> 1, g = (bgc + fg) >> 1, b = (bb + fb) >> 1;
            break;
        case 1: /* B + F */
            r = br + fr, g = bgc + fg, b = bb + fb;
            break;
        case 2: /* B - F */
            r = br - fr, g = bgc - fg, b = bb - fb;
            break;
        default: /* B + F/4 */
            r = br + (fr >> 2), g = bgc + (fg >> 2), b = bb + (fb >> 2);
            break;
        }
        r = r < 0 ? 0 : r > 31 ? 31 : r;
        g = g < 0 ? 0 : g > 31 ? 31 : g;
        b = b < 0 ? 0 : b > 31 ? 31 : b;
        fore = (uint16_t)(r | g << 5 | b << 10);
    }
    *p = (uint16_t)((fore & 0x7FFF) | (bit15 ? 0x8000 : 0) | st->mask_set);
    s->pixels++;
}

/* a texel at (u, v) of the state's texture page and CLUT, through the
   texture window: u = (u AND NOT (mask*8)) OR ((offset AND mask)*8) */
static inline uint16_t texel(const PsxSoft *s, const PsxDrawState *st, int u, int v) {
    u = (u & ~(st->tw_mask_x * 8)) | ((st->tw_ofs_x & st->tw_mask_x) * 8);
    v = (v & ~(st->tw_mask_y * 8)) | ((st->tw_ofs_y & st->tw_mask_y) * 8);
    u &= 0xFF, v &= 0xFF;
    const uint16_t *row = &s->vram[((st->tpage_y + v) & 511) * PSXGPU_VRAM_W];
    const uint16_t *clut = &s->vram[(st->clut_y & 511) * PSXGPU_VRAM_W];
    switch (st->tex_depth) {
    case 0: {
        uint16_t w = row[(st->tpage_x + (u >> 2)) & 1023];
        return clut[(st->clut_x + ((w >> ((u & 3) * 4)) & 0xF)) & 1023];
    }
    case 1: {
        uint16_t w = row[(st->tpage_x + (u >> 1)) & 1023];
        return clut[(st->clut_x + ((w >> ((u & 1) * 8)) & 0xFF)) & 1023];
    }
    default:
        return row[(st->tpage_x + u) & 1023];
    }
}

/* a texel modulated by an 8-bit colour, (texel * colour) / 128 a component
   (0x80 the identity), dithered by d */
static inline uint16_t modulate(uint16_t t, int r, int g, int b, int d) {
    int tr = t & 31, tg = (t >> 5) & 31, tb = (t >> 10) & 31;
    return (uint16_t)(to5((tr * r) >> 4, d) | to5((tg * g) >> 4, d) << 5 | to5((tb * b) >> 4, d) << 10);
}

/* ------------------------------------------------------------------ */
/* polygons */

/* Colours and texture coordinates are interpolated in 32-bit unsigned
   arithmetic, 24 fraction bits (12 of precision, 12 of padding); the
   edges' x in 64-bit with 32. */
#define COORD_FBS 12
#define COORD_PAD 12
#define ISHIFT (COORD_FBS + COORD_PAD)

typedef struct {
    uint32_t u, v, r, g, b;
} Interp;

typedef struct {
    uint32_t du_dx, dv_dx, dr_dx, dg_dx, db_dx;
    uint32_t du_dy, dv_dy, dr_dy, dg_dy, db_dy;
} Deltas;

static inline int64_t edge_x(int x) { return (int64_t)x * ((int64_t)1 << 32) + ((1LL << 32) - (1 << 11)); }

static inline int64_t edge_step(int dx, int dy) {
    int64_t d = (int64_t)dx * ((int64_t)1 << 32);
    if (d < 0)
        d -= dy - 1;
    if (d > 0)
        d += dy - 1;
    return d / dy;
}

static inline void add_dx(Interp *i, const Deltas *d, int32_t n) {
    uint32_t c = (uint32_t)n;
    i->u += d->du_dx * c, i->v += d->dv_dx * c;
    i->r += d->dr_dx * c, i->g += d->dg_dx * c, i->b += d->db_dx * c;
}

static inline void add_dy(Interp *i, const Deltas *d, int32_t n) {
    uint32_t c = (uint32_t)n;
    i->u += d->du_dy * c, i->v += d->dv_dy * c;
    i->r += d->dr_dy * c, i->g += d->dg_dy * c, i->b += d->db_dy * c;
}

/* the plane's gradients from the three vertices (A top, C bottom) */
static int calc_deltas(Deltas *d, const PsxVertex *A, const PsxVertex *B, const PsxVertex *C) {
    int64_t denom = (int64_t)(B->x - A->x) * (C->y - B->y) - (int64_t)(C->x - B->x) * (B->y - A->y);
    if (!denom)
        return 0;
#define DX(f) (uint32_t)(int32_t)((((int64_t)(B->f - A->f) * (C->y - B->y) - (int64_t)(C->f - B->f) * (B->y - A->y)) \
                                    * (1 << COORD_FBS)) / denom) << COORD_PAD
#define DY(f) (uint32_t)(int32_t)((((int64_t)(B->x - A->x) * (C->f - B->f) - (int64_t)(C->x - B->x) * (B->f - A->f)) \
                                    * (1 << COORD_FBS)) / denom) << COORD_PAD
    d->dr_dx = DX(r), d->dg_dx = DX(g), d->db_dx = DX(b), d->du_dx = DX(u), d->dv_dx = DX(v);
    d->dr_dy = DY(r), d->dg_dy = DY(g), d->db_dy = DY(b), d->du_dy = DY(u), d->dv_dy = DY(v);
#undef DX
#undef DY
    return 1;
}

#if defined(__GNUC__) || defined(__clang__)
#define ALWAYS_INLINE inline __attribute__((always_inline))
#else
#define ALWAYS_INLINE inline
#endif

/* A span's pixels, as plot() and texel() draw them, for one kind of
   primitive: the kind's flags and the texture's depth are constants where
   draw_span calls it, so that each kind gets a loop of its own, and the
   state is read once into locals (the stores into VRAM, uint16_t, could
   otherwise be the state's own fields to the compiler) */
static ALWAYS_INLINE void span_kind(PsxSoft *s, const PsxDrawState *st, int y, int x, int w, Interp ig,
                                    const Deltas *d, int dither, int textured, int raw, int semi, int depth) {
    static const int no_dither[4] = {0, 0, 0, 0};
    uint16_t *row = &s->vram[(y & 511) * PSXGPU_VRAM_W];
    const uint16_t mask_check = st->mask_check, mask_set = st->mask_set;
    const int abr = st->abr;
    const int *drow = no_dither;
    if (dither)
        drow = dither_matrix[y & 3];
    const int u_and = ~(st->tw_mask_x * 8) & 0xFF, u_or = (st->tw_ofs_x & st->tw_mask_x) * 8 & 0xFF;
    const int v_and = ~(st->tw_mask_y * 8) & 0xFF, v_or = (st->tw_ofs_y & st->tw_mask_y) * 8 & 0xFF;
    const int tpage_x = st->tpage_x, tpage_y = st->tpage_y;
    const uint16_t *clut = &s->vram[(st->clut_y & 511) * PSXGPU_VRAM_W];
    const int clut_x = st->clut_x;
    const uint32_t du = d->du_dx, dv_ = d->dv_dx, dr = d->dr_dx, dg = d->dg_dx, db = d->db_dx;
    uint64_t pixels = 0;
    for (; w > 0; w--, x++, ig.u += du, ig.v += dv_, ig.r += dr, ig.g += dg, ig.b += db) {
        int r = (int) (ig.r >> ISHIFT), g = (int) (ig.g >> ISHIFT), b = (int) (ig.b >> ISHIFT);
        int dv = drow[x & 3];
        uint16_t fore, bit15 = 0;
        int blend = semi;
        if (textured) {
            int u = ((int) (ig.u >> ISHIFT) & u_and) | u_or, v = ((int) (ig.v >> ISHIFT) & v_and) | v_or;
            const uint16_t *trow = &s->vram[((tpage_y + v) & 511) * PSXGPU_VRAM_W];
            uint16_t t;
            if (depth == 0) {
                uint16_t tw = trow[(tpage_x + (u >> 2)) & 1023];
                t = clut[(clut_x + ((tw >> ((u & 3) * 4)) & 0xF)) & 1023];
            } else if (depth == 1) {
                uint16_t tw = trow[(tpage_x + (u >> 1)) & 1023];
                t = clut[(clut_x + ((tw >> ((u & 1) * 8)) & 0xFF)) & 1023];
            } else {
                t = trow[(tpage_x + u) & 1023];
            }
            if (!t)
                continue;
            fore = raw ? t : modulate(t, r, g, b, dv);
            bit15 = t & 0x8000;
            blend = semi && bit15;
        } else {
            fore = (uint16_t) (to5(r, dv) | to5(g, dv) << 5 | to5(b, dv) << 10);
        }
        uint16_t *px = &row[x & 1023];
        uint16_t bg = *px;
        if (bg & mask_check)
            continue;
        if (blend) {
            int fr = fore & 31, fg = (fore >> 5) & 31, fb = (fore >> 10) & 31;
            int br = bg & 31, bgc = (bg >> 5) & 31, bb = (bg >> 10) & 31;
            int cr, cg, cb;
            switch (abr) {
            case 0:
                cr = (br + fr) >> 1, cg = (bgc + fg) >> 1, cb = (bb + fb) >> 1;
                break;
            case 1:
                cr = br + fr, cg = bgc + fg, cb = bb + fb;
                break;
            case 2:
                cr = br - fr, cg = bgc - fg, cb = bb - fb;
                break;
            default:
                cr = br + (fr >> 2), cg = bgc + (fg >> 2), cb = bb + (fb >> 2);
                break;
            }
            cr = cr < 0 ? 0 : cr > 31 ? 31 : cr;
            cg = cg < 0 ? 0 : cg > 31 ? 31 : cg;
            cb = cb < 0 ? 0 : cb > 31 ? 31 : cb;
            fore = (uint16_t) (cr | cg << 5 | cb << 10);
        }
        *px = (uint16_t) ((fore & 0x7FFF) | (bit15 ? 0x8000 : 0) | mask_set);
        pixels++;
    }
    s->pixels += pixels;
}

/* a resource pack's replacement's texel standing in for the GPU's t0 at
   (u, v) (gpu_soft.h's PsxSoftRepl): 0 transparent, or 1 and *t */
static inline int repl_texel(const PsxSoftRepl *rp, int u, int v, uint16_t t0, uint16_t *t) {
    int tx = u + rp->ox, ty = v + rp->oy;
    tx = tx < 0 ? 0 : tx >= rp->w ? rp->w - 1 : tx;
    ty = ty < 0 ? 0 : ty >= rp->h ? rp->h - 1 : ty;
    size_t o = ((size_t)ty * rp->w + tx) * 4;
    const uint8_t *c = &rp->px[o];
    int sb = rp->stp == 1 ? 1 : rp->stp == 2 ? 0 : t0 >> 15;
    float m[3], a;
    if (rp->rel) {
        /* (the GL renderer's pk_repl_rel at one texel) */
        const uint8_t *rf = &rp->ref[o];
        if (!t0)
            return 0;
        a = rf[3] < 128 ? 1.0f : (float)c[3] / 255.0f;
        for (int i = 0; i < 3; i++) {
            m[i] = (float)((t0 >> (5 * i)) & 31);
            if (rf[3] >= 128 && c[3] > 0)
                m[i] += rp->gain * ((float)c[i] / (float)c[3] - (float)rf[i] / 255.0f) * 31.0f;
            m[i] = m[i] < 0 ? 0 : m[i] > 31 ? 31 : m[i];
        }
    } else {
        a = (float)c[3] / 255.0f;
        for (int i = 0; i < 3; i++)
            m[i] = a > 0 ? (float)c[i] / 255.0f / a * 31.0f : 0;
    }
    if (a < 0.5f)
        return 0;
    int r = (int)(m[0] + 0.5f), g = (int)(m[1] + 0.5f), b = (int)(m[2] + 0.5f);
    r = r > 31 ? 31 : r, g = g > 31 ? 31 : g, b = b > 31 ? 31 : b;
    *t = (uint16_t)(r | g << 5 | b << 10 | sb << 15);
    return 1;
}

/* a span of a polygon drawn from a replacement (s->repl): as span_kind
   draws it, the texel the replacement's (no texture window: texpack.c names
   no polygon with one) */
static void span_repl(PsxSoft *s, const PsxPrim *p, int y, int x, int w, Interp ig, const Deltas *d, int dither) {
    static const int no_dither[4] = {0, 0, 0, 0};
    const PsxDrawState *st = &p->st;
    const int *drow = dither ? dither_matrix[y & 3] : no_dither;
    int raw = (p->flags & PSXPRIM_RAW) != 0, semi = (p->flags & PSXPRIM_SEMI) != 0;
    for (; w > 0; w--, x++, ig.u += d->du_dx, ig.v += d->dv_dx, ig.r += d->dr_dx, ig.g += d->dg_dx, ig.b += d->db_dx) {
        int u = (int)(ig.u >> ISHIFT) & 0xFF, v = (int)(ig.v >> ISHIFT) & 0xFF;
        uint16_t t;
        if (!repl_texel(s->repl, u, v, texel(s, st, u, v), &t))
            continue;
        int r = (int)(ig.r >> ISHIFT), g = (int)(ig.g >> ISHIFT), b = (int)(ig.b >> ISHIFT);
        uint16_t fore = raw ? t : modulate(t, r, g, b, drow[x & 3]);
        plot(s, st, x, y, fore, semi && (t & 0x8000), t & 0x8000);
    }
}

static void draw_span(PsxSoft *s, const PsxPrim *p, int y, int x_start, int x_bound, Interp ig, const Deltas *d) {
    const PsxDrawState *st = &p->st;
    int x = x_start, w = x_bound - x_start;
    if (x < st->clip_x0) {
        w -= st->clip_x0 - x;
        x = st->clip_x0;
    }
    if (x + w > st->clip_x1 + 1)
        w = st->clip_x1 + 1 - x;
    if (w <= 0)
        return;
    add_dx(&ig, d, x);
    add_dy(&ig, d, y);
    int textured = (p->flags & PSXPRIM_TEXTURED) != 0, raw = (p->flags & PSXPRIM_RAW) != 0;
    int semi = (p->flags & PSXPRIM_SEMI) != 0;
    int dt = st->dither && ((p->flags & PSXPRIM_SHADED) || (textured && !raw));
    if (!textured) {
        if (semi)
            span_kind(s, st, y, x, w, ig, d, dt, 0, 0, 1, 0);
        else
            span_kind(s, st, y, x, w, ig, d, dt, 0, 0, 0, 0);
        return;
    }
    if (s->repl) {
        span_repl(s, p, y, x, w, ig, d, dt);
        return;
    }
    int depth = st->tex_depth > 2 ? 2 : st->tex_depth;
#define KIND(dep) do { \
        if (raw) { if (semi) span_kind(s, st, y, x, w, ig, d, dt, 1, 1, 1, dep); else span_kind(s, st, y, x, w, ig, d, dt, 1, 1, 0, dep); } \
        else { if (semi) span_kind(s, st, y, x, w, ig, d, dt, 1, 0, 1, dep); else span_kind(s, st, y, x, w, ig, d, dt, 1, 0, 0, dep); } \
    } while (0)
    switch (depth) {
    case 0: KIND(0); break;
    case 1: KIND(1); break;
    default: KIND(2); break;
    }
#undef KIND
}

#define SWAP(a, b) do { PsxVertex t_ = (a); (a) = (b); (b) = t_; } while (0)

static void draw_triangle(PsxSoft *s, const PsxPrim *p, PsxVertex v0, PsxVertex v1, PsxVertex v2) {
    const PsxDrawState *st = &p->st;
    PsxVertex v[3] = {v0, v1, v2};
    /* the "core" vertex the interpolants start from: the leftmost of the
       unsorted vertices, followed through the sort by y */
    unsigned cv;
    if (v[1].x <= v[0].x)
        cv = v[2].x <= v[1].x ? 4 : 2;
    else
        cv = v[2].x < v[0].x ? 4 : 1;
    if (v[2].y < v[1].y) {
        SWAP(v[2], v[1]);
        cv = ((cv >> 1) & 2) | ((cv << 1) & 4) | (cv & 1);
    }
    if (v[1].y < v[0].y) {
        SWAP(v[1], v[0]);
        cv = ((cv >> 1) & 1) | ((cv << 1) & 2) | (cv & 4);
    }
    if (v[2].y < v[1].y) {
        SWAP(v[2], v[1]);
        cv = ((cv >> 1) & 2) | ((cv << 1) & 4) | (cv & 1);
    }
    const PsxVertex *c = &v[cv >> 1];

    if (v[0].y == v[2].y)
        return;
    if (v[2].y - v[0].y >= 512)
        return;
    if (iabs(v[2].x - v[0].x) >= 1024 || iabs(v[2].x - v[1].x) >= 1024 || iabs(v[1].x - v[0].x) >= 1024)
        return;

    Deltas d;
    if (!calc_deltas(&d, &v[0], &v[1], &v[2]))
        return;

    Interp ig;
    ig.u = (uint32_t)((c->u << COORD_FBS) + (1 << (COORD_FBS - 1))) << COORD_PAD;
    ig.v = (uint32_t)((c->v << COORD_FBS) + (1 << (COORD_FBS - 1))) << COORD_PAD;
    ig.r = (uint32_t)((c->r << COORD_FBS) + (1 << (COORD_FBS - 1))) << COORD_PAD;
    ig.g = (uint32_t)((c->g << COORD_FBS) + (1 << (COORD_FBS - 1))) << COORD_PAD;
    ig.b = (uint32_t)((c->b << COORD_FBS) + (1 << (COORD_FBS - 1))) << COORD_PAD;
    add_dx(&ig, &d, -c->x);
    add_dy(&ig, &d, -c->y);

    int y_start = v[0].y, y_middle = v[1].y, y_bound = v[2].y;
    int64_t base = edge_x(v[0].x);
    int64_t base_step = edge_step(v[2].x - v[0].x, v[2].y - v[0].y);
    int64_t ul = edge_x(v[0].x), ll = edge_x(v[1].x), us, ls;
    int right;
    if (v[1].y == v[0].y) {
        us = 0;
        right = v[1].x > v[0].x;
    } else {
        us = edge_step(v[1].x - v[0].x, v[1].y - v[0].y);
        right = us > base_step;
    }
    ls = v[2].y == v[1].y ? 0 : edge_step(v[2].x - v[1].x, v[2].y - v[1].y);

    if (y_start < st->clip_y0) {
        int n = st->clip_y0 - y_start;
        y_start = st->clip_y0;
        base += base_step * n;
        ul += us * n;
        if (y_middle < st->clip_y0) {
            ll += ls * (st->clip_y0 - y_middle);
            y_middle = st->clip_y0;
        }
    }
    if (y_bound > st->clip_y1 + 1) {
        y_bound = st->clip_y1 + 1;
        if (y_middle > y_bound)
            y_middle = y_bound;
    }

    for (int y = y_start; y < y_middle; y++) {
        int a = (int)(base >> 32), b = (int)(ul >> 32);
        draw_span(s, p, y, right ? a : b, right ? b : a, ig, &d);
        base += base_step;
        ul += us;
    }
    for (int y = y_middle; y < y_bound; y++) {
        int a = (int)(base >> 32), b = (int)(ll >> 32);
        draw_span(s, p, y, right ? a : b, right ? b : a, ig, &d);
        base += base_step;
        ll += ls;
    }
}

/* a resource pack told of what a primitive over x0..x1, y0..y1 drew into
   (clipped by the drawing area) */
static void pack_drawn(PsxSoft *s, const PsxDrawState *st, int x0, int y0, int x1, int y1) {
    x0 = x0 < st->clip_x0 ? st->clip_x0 : x0, y0 = y0 < st->clip_y0 ? st->clip_y0 : y0;
    x1 = x1 > st->clip_x1 ? st->clip_x1 : x1, y1 = y1 > st->clip_y1 ? st->clip_y1 : y1;
    x0 = x0 < 0 ? 0 : x0, y0 = y0 < 0 ? 0 : y0;
    x1 = x1 > PSXGPU_VRAM_W - 1 ? PSXGPU_VRAM_W - 1 : x1, y1 = y1 > PSXGPU_VRAM_H - 1 ? PSXGPU_VRAM_H - 1 : y1;
    if (x0 <= x1 && y0 <= y1)
        s->pack->drawn(s->pack->ctx, x0, y0, x1, y1);
}

static void soft_polygon(void *ctx, const PsxPrim *p) {
    PsxSoft *s = ctx;
    PsxSoftRepl rp;
    if (s->pack) {
        int x0 = p->v[0].x, y0 = p->v[0].y, x1 = x0, y1 = y0;
        int umin = 255, umax = 0, vmin = 255, vmax = 0;
        for (int i = 0; i < p->nverts; i++) {
            const PsxVertex *v = &p->v[i];
            x0 = v->x < x0 ? v->x : x0, x1 = v->x > x1 ? v->x : x1;
            y0 = v->y < y0 ? v->y : y0, y1 = v->y > y1 ? v->y : y1;
            umin = v->u < umin ? v->u : umin, umax = v->u > umax ? v->u : umax;
            vmin = v->v < vmin ? v->v : vmin, vmax = v->v > vmax ? v->v : vmax;
        }
        if ((p->flags & PSXPRIM_TEXTURED) && s->pack->find(s->pack->ctx, &p->st, umin, umax, vmin, vmax, &rp)) {
            s->repl = &rp;
            s->repl_prims++;
        }
        pack_drawn(s, &p->st, x0, y0, x1 - 1, y1 - 1);
    }
    draw_triangle(s, p, p->v[0], p->v[1], p->v[2]);
    if (p->nverts == 4)
        draw_triangle(s, p, p->v[1], p->v[2], p->v[3]);
    s->repl = NULL;
}

/* ------------------------------------------------------------------ */
/* lines */

static inline int64_t line_divide(int64_t delta, int dk) {
    delta = (int64_t)((uint64_t)delta << 32);
    if (delta < 0)
        delta -= dk - 1;
    if (delta > 0)
        delta += dk - 1;
    return delta / dk;
}

static void soft_line(void *ctx, const PsxPrim *p) {
    PsxSoft *s = ctx;
    const PsxDrawState *st = &p->st;
    PsxVertex p0 = p->v[0], p1 = p->v[1];
    int shaded = p->flags & PSXPRIM_SHADED, semi = p->flags & PSXPRIM_SEMI;
    int dx = iabs(p1.x - p0.x), dy = iabs(p1.y - p0.y);
    int k = dx > dy ? dx : dy;
    if (dx >= 1024 || dy >= 512)
        return;
    /* drawn from the left end */
    if (p0.x >= p1.x && k) {
        PsxVertex t = p0;
        p0 = p1;
        p1 = t;
    }
    int64_t sx = 0, sy = 0;
    int32_t sr = 0, sg = 0, sb = 0;
    if (k) {
        sx = line_divide(p1.x - p0.x, k);
        sy = line_divide(p1.y - p0.y, k);
        sr = (int32_t)((uint32_t)(p1.r - p0.r) << 12) / k;
        sg = (int32_t)((uint32_t)(p1.g - p0.g) << 12) / k;
        sb = (int32_t)((uint32_t)(p1.b - p0.b) << 12) / k;
    }
    int64_t cx = ((int64_t)p0.x * ((int64_t)1 << 32)) | (1LL << 31);
    int64_t cy = ((int64_t)p0.y * ((int64_t)1 << 32)) | (1LL << 31);
    cx -= 1024;
    if (sy < 0)
        cy -= 1024;
    uint32_t cr = (uint32_t)(p0.r << 12) | (1 << 11);
    uint32_t cg = (uint32_t)(p0.g << 12) | (1 << 11);
    uint32_t cb = (uint32_t)(p0.b << 12) | (1 << 11);
    int dither_on = shaded && st->dither;
    if (s->pack)
        pack_drawn(s, st, p0.x < p1.x ? p0.x : p1.x, p0.y < p1.y ? p0.y : p1.y, p0.x > p1.x ? p0.x : p1.x,
                   p0.y > p1.y ? p0.y : p1.y);
    for (int i = 0; i <= k; i++) {
        int x = (int)(cx >> 32) & 2047, y = (int)(cy >> 32) & 2047;
        uint16_t c;
        if (shaded) {
            int dv = dither_on ? dither_matrix[y & 3][x & 3] : 0;
            c = (uint16_t)(to5((int)(cr >> 12) & 0xFF, dv) | to5((int)(cg >> 12) & 0xFF, dv) << 5 |
                           to5((int)(cb >> 12) & 0xFF, dv) << 10);
        } else {
            c = (uint16_t)((p0.r >> 3) | (p0.g >> 3) << 5 | (p0.b >> 3) << 10);
        }
        if (x >= st->clip_x0 && x <= st->clip_x1 && y >= st->clip_y0 && y <= st->clip_y1)
            plot(s, st, x, y, c, semi, 0);
        cx += sx;
        cy += sy;
        cr += (uint32_t)sr, cg += (uint32_t)sg, cb += (uint32_t)sb;
    }
}

/* ------------------------------------------------------------------ */
/* rectangles */

static void soft_rect(void *ctx, const PsxPrim *p) {
    PsxSoft *s = ctx;
    const PsxDrawState *st = &p->st;
    int textured = p->flags & PSXPRIM_TEXTURED, raw = p->flags & PSXPRIM_RAW, semi = p->flags & PSXPRIM_SEMI;
    int r = p->v[0].r, g = p->v[0].g, b = p->v[0].b;
    int x0 = p->v[0].x, y0 = p->v[0].y, x1 = x0 + p->w, y1 = y0 + p->h;
    uint8_t u = p->v[0].u, v = p->v[0].v;
    int u_inc = 1, v_inc = 1;
    if (textured) {
        if (st->rect_flip_x) {
            u_inc = -1;
            u |= 1;
        }
        if (st->rect_flip_y)
            v_inc = -1;
    }
    if (x0 < st->clip_x0) {
        u = (uint8_t)(u + (st->clip_x0 - x0) * u_inc);
        x0 = st->clip_x0;
    }
    if (y0 < st->clip_y0) {
        v = (uint8_t)(v + (st->clip_y0 - y0) * v_inc);
        y0 = st->clip_y0;
    }
    if (x1 > st->clip_x1 + 1)
        x1 = st->clip_x1 + 1;
    if (y1 > st->clip_y1 + 1)
        y1 = st->clip_y1 + 1;
    uint16_t flat = (uint16_t)((r >> 3) | (g >> 3) << 5 | (b >> 3) << 10);
    if (s->pack)
        pack_drawn(s, st, x0, y0, x1 - 1, y1 - 1);
    for (int y = y0; y < y1; y++, v = (uint8_t)(v + v_inc)) {
        uint8_t ur = u;
        for (int x = x0; x < x1; x++) {
            if (textured) {
                uint16_t t = texel(s, st, ur, v);
                ur = (uint8_t)(ur + u_inc);
                if (!t)
                    continue;
                uint16_t c = raw ? t : modulate(t, r, g, b, 0);
                plot(s, st, x, y, c, semi && (t & 0x8000), t & 0x8000);
            } else {
                plot(s, st, x, y, flat, semi, 0);
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/* VRAM */

static void soft_fill(void *ctx, int x0, int y0, int w, int h, uint16_t color) {
    PsxSoft *s = ctx;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            s->vram[((y0 + y) & 511) * PSXGPU_VRAM_W + ((x0 + x) & 1023)] = color;
    if (s->pack)
        s->pack->vram(s->pack->ctx, x0, y0, w, h);
}

static void soft_vram_write(void *ctx, int x0, int y0, int w, int h, const uint16_t *data, uint16_t mask_set,
                            uint16_t mask_check) {
    PsxSoft *s = ctx;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            uint16_t *p = &s->vram[((y0 + y) & 511) * PSXGPU_VRAM_W + ((x0 + x) & 1023)];
            if (!(*p & mask_check))
                *p = *data | mask_set;
            data++;
        }
    if (s->pack)
        s->pack->upload(s->pack->ctx, s, x0, y0, w, h, data - (size_t)w * h);
}

static void soft_vram_read(void *ctx, int x0, int y0, int w, int h, uint16_t *out) {
    PsxSoft *s = ctx;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            *out++ = s->vram[((y0 + y) & 511) * PSXGPU_VRAM_W + ((x0 + x) & 1023)];
}

/* through a buffer of 128 pixels at a time, as the hardware copies, which
   is what overlapping copies show */
static void soft_vram_copy(void *ctx, int sx, int sy, int dx, int dy, int w, int h, uint16_t mask_set,
                           uint16_t mask_check) {
    PsxSoft *s = ctx;
    uint16_t buf[128];
    for (int y = 0; y < h; y++) {
        const uint16_t *src = &s->vram[((sy + y) & 511) * PSXGPU_VRAM_W];
        uint16_t *dst = &s->vram[((dy + y) & 511) * PSXGPU_VRAM_W];
        for (int x = 0; x < w; x += 128) {
            int n = w - x < 128 ? w - x : 128;
            for (int i = 0; i < n; i++)
                buf[i] = src[(sx + x + i) & 1023];
            for (int i = 0; i < n; i++) {
                uint16_t *p = &dst[(dx + x + i) & 1023];
                if (!(*p & mask_check))
                    *p = buf[i] | mask_set;
            }
        }
    }
    if (s->pack)
        s->pack->vram(s->pack->ctx, dx, dy, w, h);
}

static void soft_display(void *ctx, const PsxDisplay *d) {
    PsxSoft *s = ctx;
    s->disp = *d;
}

/* ------------------------------------------------------------------ */

void psxsoft_init(PsxSoft *s) {
    memset(s, 0, sizeof *s);
    s->disp = (PsxDisplay){0, 0, 0x200, 0xC00, 0x10, 0x100, 0, 1};
}

void psxsoft_set_pack(PsxSoft *s, const PsxSoftPack *pack) {
    s->pack = pack;
    s->repl = NULL;
}

/* the callbacks timed (--bench: prof.h) */
static void prof_polygon(void *ctx, const PsxPrim *p) {
    prof_enter(PROF_SOFT);
    soft_polygon(ctx, p);
    prof_leave();
}
static void prof_line(void *ctx, const PsxPrim *p) {
    prof_enter(PROF_SOFT);
    soft_line(ctx, p);
    prof_leave();
}
static void prof_rect(void *ctx, const PsxPrim *p) {
    prof_enter(PROF_SOFT);
    soft_rect(ctx, p);
    prof_leave();
}
static void prof_fill(void *ctx, int x, int y, int w, int h, uint16_t color) {
    prof_enter(PROF_SOFT);
    soft_fill(ctx, x, y, w, h, color);
    prof_leave();
}
static void prof_vram_write(void *ctx, int x, int y, int w, int h, const uint16_t *data, uint16_t ms, uint16_t mc) {
    prof_enter(PROF_SOFT);
    soft_vram_write(ctx, x, y, w, h, data, ms, mc);
    prof_leave();
}
static void prof_vram_read(void *ctx, int x, int y, int w, int h, uint16_t *out) {
    prof_enter(PROF_SOFT);
    soft_vram_read(ctx, x, y, w, h, out);
    prof_leave();
}
static void prof_vram_copy(void *ctx, int sx, int sy, int dx, int dy, int w, int h, uint16_t ms, uint16_t mc) {
    prof_enter(PROF_SOFT);
    soft_vram_copy(ctx, sx, sy, dx, dy, w, h, ms, mc);
    prof_leave();
}
static void prof_display(void *ctx, const PsxDisplay *d) {
    prof_enter(PROF_SOFT);
    soft_display(ctx, d);
    prof_leave();
}

PsxRenderer psxsoft_renderer(PsxSoft *s) {
    PsxRenderer r = {
        s, prof_polygon, prof_line, prof_rect, prof_fill, prof_vram_write, prof_vram_read, prof_vram_copy, prof_display,
    };
    return r;
}

int psxsoft_display_rgba(const PsxSoft *s, uint32_t *out, int *wp, int *hp) {
    const PsxDisplay *d = &s->disp;
    int w, h;
    psxgpu_display_size(d, &w, &h);
    if (w > PSXGPU_DISPLAY_MAX_W)
        w = PSXGPU_DISPLAY_MAX_W;
    if (h > PSXGPU_DISPLAY_MAX_H)
        h = PSXGPU_DISPLAY_MAX_H;
    *wp = w;
    *hp = h;
    if (!w || !h)
        return 0;
    int rgb24 = (d->mode >> 4) & 1;
    for (int y = 0; y < h; y++) {
        const uint16_t *row = &s->vram[((d->y + y) & 511) * PSXGPU_VRAM_W];
        for (int x = 0; x < w; x++) {
            uint8_t px[3];
            if (d->off) {
                px[0] = px[1] = px[2] = 0;
            } else if (rgb24) {
                /* three bytes a pixel from the display area's start */
                for (int k = 0; k < 3; k++) {
                    int bi = d->x * 2 + x * 3 + k;
                    uint16_t hw = row[(bi >> 1) & 1023];
                    px[k] = (uint8_t)(bi & 1 ? hw >> 8 : hw);
                }
            } else {
                uint16_t c = row[(d->x + x) & 1023];
                for (int k = 0; k < 3; k++) {
                    int c5 = (c >> (5 * k)) & 31;
                    px[k] = (uint8_t)(c5 << 3 | c5 >> 2);
                }
            }
            uint8_t *o = (uint8_t *)&out[y * w + x];
            o[0] = px[0], o[1] = px[1], o[2] = px[2], o[3] = 0xFF;
        }
    }
    return 1;
}
