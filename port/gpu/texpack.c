/* FutureTankSR: resource packs' textures by content (texpack.h; docs/PORT.md
 * "Resource packs").  The records, names, entries, CLUT relations' gains
 * and --dump-textures, for gl_pack.c and the software renderer alike.
 *
 * An any-CLUT replacement with a reference image (the texture as it was
 * painted against: the dump's picture) is drawn relative to the colours the
 * polygon's CLUT gives its texels (the fog's steps, the lighting's, an
 * animated CLUT's, a texture page's CLUTs for its other pictures): each
 * replacement's pixel is the GPU's texel now plus a gain times its
 * difference from the reference, the gain fitted over the polygon's texels
 * (exactly the fog's and the light's affine map: rel_gain).
 *
 * --dump-textures: every texture a polygon samples is kept as it is seen
 * (the texels sampled, through the CLUT, the rest transparent; under any
 * CLUT, each texel as the CLUT with the most contrast over a polygon's
 * texels made it: the least fog, the most light), and every picture
 * uploaded into a display area, for the host's dump() (PNGs named so).
 */
#include "texpack.h"

#include "gpu_soft.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VW PSXGPU_VRAM_W
#define VH PSXGPU_VRAM_H
#define BLK 16                     /* VRAM's blocks (records', --dump-textures' marks) */
#define BH (VH / BLK)
#define MAX_RECS 512
#define CACHE_SLOTS 4096           /* power of two */
#define MAX_DUMP_BOXES 32
#define NAME_LEN PSXPACK_NAME_LEN
#define REC_DIRTY 16

typedef struct {
    int x0, y0, x1, y1;            /* inclusive */
} PBox;

typedef struct {
    int x, y, w, h;                /* VRAM halfwords */
    uint64_t hash;
    PBox dirty[REC_DIRTY];         /* its parts changed since (merged where that adds least) */
    int ndirty;
} Rec;

typedef struct {
    char name[NAME_LEN];
    int w, h;
    uint8_t *rgba;
    uint32_t boxes[MAX_DUMP_BOXES][2]; /* boxes filled already: (x0 | y0 << 16), (x1 | y1 << 16) */
    int nbox, next;
    int dirty;
    /* an any-CLUT texture: each texel as the CLUT with the most contrast
       over the polygon's texels drew it (the least fog, the most light) */
    float *score;
    uint64_t box_clut[MAX_DUMP_BOXES]; /* the CLUT of each box */
} Dump;

struct PsxPack {
    PsxPackHost host;
    int replace, dump, on;
    int max_px;
    uint16_t *shadow;              /* VRAM as uploads, fills and copies left it */
    uint32_t gen;                  /* shadow's changes */
    Rec recs[MAX_RECS];
    int nrec, last;
    uint64_t rec_blocks[BH];       /* the 16x16 blocks a record covers */
    PsxPackSlot slots[CACHE_SLOTS];
    struct {
        int x, y, d;
        uint32_t gen;
        uint64_t h;
    } clut_cache[256];
    PsxPackEnt *ents;
    int nent, cap_ent;
    uint64_t loaded;
    int disp_x[2], disp_y[2];      /* the last two display areas' corners */
    Dump *dumps;
    int ndump, cap_dump;
    /* --dump-textures: what VRAM's 16x16 blocks hold besides the records,
       for the polygons no record names (unnamed) */
    uint64_t drawn_blocks[BH];     /* drawn into by a primitive since their last upload */
    uint64_t small_blocks[BH];     /* uploaded by an upload under 4x4 since */
    PsxSoftPack soft;              /* the software renderer's hooks (psxpack_soft) */
    uint64_t soft_unnamed[5], soft_uploads;
};

/* ------------------------------------------------------------------ */
/* hashes */

static uint64_t fnv_seed(int w, int h) {
    uint64_t x = 0xCBF29CE484222325ull;
    uint32_t s[2] = {(uint32_t)w, (uint32_t)h};
    for (int i = 0; i < 2; i++)
        for (int b = 0; b < 4; b++) {
            x ^= (s[i] >> (8 * b)) & 0xFF;
            x *= 0x100000001B3ull;
        }
    return x;
}

static inline uint64_t fnv_half(uint64_t x, uint16_t v) {
    x ^= v & 0xFF;
    x *= 0x100000001B3ull;
    x ^= v >> 8;
    x *= 0x100000001B3ull;
    return x;
}

static uint64_t mix64(uint64_t x) {
    x ^= x >> 33;
    x *= 0xFF51AFD7ED558CCDull;
    x ^= x >> 33;
    x *= 0xC4CEB9FE1A85EC53ull;
    x ^= x >> 33;
    return x;
}

/* the CLUT's hash (its 16 or 256 entries, from the shadow) */
static uint64_t clut_hash(PsxPack *k, int cx, int cy, int d) {
    int i = ((cx >> 4) * 7 + cy * 13 + d) & 255;
    if (k->clut_cache[i].gen == k->gen && k->clut_cache[i].x == cx && k->clut_cache[i].y == cy &&
        k->clut_cache[i].d == d)
        return k->clut_cache[i].h;
    int n = d == 0 ? 16 : 256;
    uint64_t x = fnv_seed(n, 1);
    const uint16_t *row = &k->shadow[(size_t)(cy & (VH - 1)) * VW];
    for (int j = 0; j < n; j++)
        x = fnv_half(x, row[(cx + j) & (VW - 1)]);
    k->clut_cache[i].x = cx, k->clut_cache[i].y = cy, k->clut_cache[i].d = d;
    k->clut_cache[i].gen = k->gen, k->clut_cache[i].h = x;
    return x;
}

/* a record's texel (tx, ty) at depth d through the CLUT, as a halfword */
static uint16_t rec_texel(const PsxPack *k, const Rec *r, int d, int cx, int cy, int tx, int ty) {
    int sh = d == 0 ? 2 : d == 1 ? 1 : 0;
    uint16_t hw = k->shadow[(size_t)(r->y + ty) * VW + r->x + (tx >> sh)];
    if (d == 2)
        return hw;
    int idx = d == 0 ? (hw >> ((tx & 3) * 4)) & 15 : (hw >> ((tx & 1) * 8)) & 255;
    return k->shadow[(size_t)(cy & (VH - 1)) * VW + ((cx + idx) & (VW - 1))];
}

static void texel_rgba(uint16_t t, uint8_t *o) {
    if (!t) {
        o[0] = o[1] = o[2] = o[3] = 0;
        return;
    }
    int r = t & 31, g = (t >> 5) & 31, b = (t >> 10) & 31;
    o[0] = (uint8_t)(r << 3 | r >> 2);
    o[1] = (uint8_t)(g << 3 | g >> 2);
    o[2] = (uint8_t)(b << 3 | b >> 2);
    o[3] = 255;
}

static void name_of(char *out, int d, uint64_t tex, int with_clut, uint64_t clut) {
    static const char *pre[3] = {"t4", "t8", "t15"};
    if (d < 2 && with_clut)
        snprintf(out, NAME_LEN, "%s-%016llx-%016llx", pre[d], (unsigned long long)tex, (unsigned long long)clut);
    else
        snprintf(out, NAME_LEN, "%s-%016llx", pre[d], (unsigned long long)tex);
}

/* ------------------------------------------------------------------ */
/* records */

/* the mask of the blocks x0..x1 covers along a row (inclusive) */
static uint64_t block_mask(int x0, int x1) {
    int bx0 = x0 / BLK, bx1 = x1 / BLK;
    return (bx1 == 63 ? ~0ull : ((1ull << (bx1 + 1)) - 1)) & ~((1ull << bx0) - 1);
}

static int blocks_any(const uint64_t *b, int x0, int y0, int x1, int y1) {
    uint64_t m = block_mask(x0, x1);
    for (int by = y0 / BLK; by <= y1 / BLK; by++)
        if (b[by] & m)
            return 1;
    return 0;
}

static void rec_blocks_rebuild(PsxPack *k) {
    memset(k->rec_blocks, 0, sizeof k->rec_blocks);
    for (int i = 0; i < k->nrec; i++) {
        const Rec *r = &k->recs[i];
        uint64_t m = block_mask(r->x, r->x + r->w - 1);
        for (int by = r->y / BLK; by <= (r->y + r->h - 1) / BLK; by++)
            k->rec_blocks[by] |= m;
    }
}

/* VRAM's x0..x1, y0..y1 (inside it) changed: the records it covers are
   gone, those it overlaps keep their other texels (a CLUT written into a
   texture page's spare rows, a picture drawn into part of one) */
static void rec_kill(PsxPack *k, int x0, int y0, int x1, int y1) {
    int m = 0, gone = 0;
    for (int i = 0; i < k->nrec; i++) {
        Rec *r = &k->recs[i];
        if (r->x <= x1 && x0 < r->x + r->w && r->y <= y1 && y0 < r->y + r->h) {
            if (x0 <= r->x && x1 >= r->x + r->w - 1 && y0 <= r->y && y1 >= r->y + r->h - 1) {
                gone = 1;
                continue;
            }
            PBox b = {x0 > r->x ? x0 : r->x, y0 > r->y ? y0 : r->y, x1 < r->x + r->w - 1 ? x1 : r->x + r->w - 1,
                      y1 < r->y + r->h - 1 ? y1 : r->y + r->h - 1};
            /* (into the box whose union with it adds least, if that adds
               nothing (a row of CLUTs side by side) or there is no room) */
            int best = -1;
            long grow = 0;
            for (int j = 0; j < r->ndirty; j++) {
                const PBox *d = &r->dirty[j];
                PBox u = {b.x0 < d->x0 ? b.x0 : d->x0, b.y0 < d->y0 ? b.y0 : d->y0, b.x1 > d->x1 ? b.x1 : d->x1,
                          b.y1 > d->y1 ? b.y1 : d->y1};
                long g = (long)(u.x1 - u.x0 + 1) * (u.y1 - u.y0 + 1) - (long)(d->x1 - d->x0 + 1) * (d->y1 - d->y0 + 1) -
                         (long)(b.x1 - b.x0 + 1) * (b.y1 - b.y0 + 1);
                if (best < 0 || g < grow)
                    best = j, grow = g;
            }
            if (best >= 0 && (grow <= 0 || r->ndirty == REC_DIRTY)) {
                PBox *d = &r->dirty[best];
                d->x0 = b.x0 < d->x0 ? b.x0 : d->x0, d->y0 = b.y0 < d->y0 ? b.y0 : d->y0;
                d->x1 = b.x1 > d->x1 ? b.x1 : d->x1, d->y1 = b.y1 > d->y1 ? b.y1 : d->y1;
            } else {
                r->dirty[r->ndirty++] = b;
            }
        }
        k->recs[m++] = *r;
    }
    k->nrec = m;
    k->last = 0;
    if (gone)
        rec_blocks_rebuild(k);
}

static void vram_changed(PsxPack *k, int x, int y, int w, int h) {
    k->gen++;
    /* (the pieces of a wrapping rectangle) */
    for (int py = 0; py < 2; py++)
        for (int px = 0; px < 2; px++) {
            int x0 = px ? 0 : x, x1 = px ? x + w - 1 - VW : (x + w - 1 < VW ? x + w - 1 : VW - 1);
            int y0 = py ? 0 : y, y1 = py ? y + h - 1 - VH : (y + h - 1 < VH ? y + h - 1 : VH - 1);
            if (x1 >= x0 && y1 >= y0)
                rec_kill(k, x0, y0, x1, y1);
        }
}

/* record r holds VRAM's x0..x1, y0..y1 as it was uploaded */
static int rec_holds(const Rec *r, int x0, int y0, int x1, int y1) {
    if (x0 < r->x || x1 >= r->x + r->w || y0 < r->y || y1 >= r->y + r->h)
        return 0;
    for (int j = 0; j < r->ndirty; j++) {
        const PBox *d = &r->dirty[j];
        if (d->x0 <= x1 && x0 <= d->x1 && d->y0 <= y1 && y0 <= d->y1)
            return 0;
    }
    return 1;
}

static const Rec *rec_find(PsxPack *k, int x0, int y0, int x1, int y1) {
    if (k->last < k->nrec && rec_holds(&k->recs[k->last], x0, y0, x1, y1))
        return &k->recs[k->last];
    for (int i = k->nrec - 1; i >= 0; i--)
        if (rec_holds(&k->recs[i], x0, y0, x1, y1)) {
            k->last = i;
            return &k->recs[i];
        }
    return NULL;
}

/* ------------------------------------------------------------------ */
/* entries */

static PsxPackEnt *ent_new(PsxPack *k) {
    if (k->nent == k->cap_ent) {
        int cap = k->cap_ent ? 2 * k->cap_ent : 64;
        PsxPackEnt *e = realloc(k->ents, (size_t)cap * sizeof *e);
        if (!e)
            return NULL;
        k->ents = e, k->cap_ent = cap;
    }
    PsxPackEnt *e = &k->ents[k->nent];
    memset(e, 0, sizeof *e);
    e->refent = -1;
    e->avg = -1;
    return e;
}

/* the texels with a pixel part-transparent, summed (PsxPackEnt's sat) */
static uint32_t *sat_make(const uint8_t *clear, int w, int h) {
    uint32_t *sat = calloc((size_t)(w + 1) * (h + 1), 4);
    if (!sat)
        return NULL;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            sat[(size_t)(y + 1) * (w + 1) + x + 1] = clear[(size_t)y * w + x] + sat[(size_t)y * (w + 1) + x + 1] +
                                                     sat[(size_t)(y + 1) * (w + 1) + x] - sat[(size_t)y * (w + 1) + x];
    return sat;
}

/* a new entry: name's picture src (straight RGBA8, w kk x h kk); its
   index, or -1 if it can't be held */
static int ent_make(PsxPack *k, const char *name, int w, int h, const uint8_t *src, int kk) {
    /* too large: fewer pixels a texel (an average of each box of the
       original's) */
    int k2 = kk;
    while (k2 > 1 && (w * k2 > k->max_px || h * k2 > k->max_px))
        k2--;
    if (w * k2 > k->max_px || h * k2 > k->max_px)
        return -1;
    int pw = w * k2, ph = h * k2, sw = w * kk;
    uint8_t *px = malloc((size_t)pw * ph * 4);
    uint8_t *clear = calloc((size_t)w * h, 1);
    PsxPackEnt *e = px && clear ? ent_new(k) : NULL;
    if (!e) {
        free(px), free(clear);
        return -1;
    }
    for (int y = 0; y < ph; y++)
        for (int x = 0; x < pw; x++) {
            int x0 = x * kk / k2, x1 = (x + 1) * kk / k2, y0 = y * kk / k2, y1 = (y + 1) * kk / k2;
            uint32_t acc[4] = {0, 0, 0, 0}, n = 0;
            for (int yy = y0; yy < y1; yy++)
                for (int xx = x0; xx < x1; xx++) {
                    const uint8_t *s = &src[((size_t)yy * sw + xx) * 4];
                    /* premultiplied */
                    acc[0] += (uint32_t)s[0] * s[3];
                    acc[1] += (uint32_t)s[1] * s[3];
                    acc[2] += (uint32_t)s[2] * s[3];
                    acc[3] += (uint32_t)s[3] * 255u;
                    n++;
                }
            uint8_t *o = &px[((size_t)y * pw + x) * 4];
            for (int c = 0; c < 4; c++)
                o[c] = (uint8_t)((acc[c] + n * 255 / 2) / (n * 255));
            if (o[3] > 0 && o[3] < 255)
                clear[(size_t)(y / k2) * w + x / k2] = 1;
        }
    /* (a polygon over texels whose alpha is all 0 or 255 isn't blended: its
       edges are where the filtered alpha crosses half) */
    e->sat = sat_make(clear, w, h);
    free(clear);
    snprintf(e->name, sizeof e->name, "%s", name);
    e->w = w, e->h = h, e->k = k2, e->px = px;
    return k->nent++;
}

/* the entry for name (the host's replacement, w x h texels): its index,
   or -1; an any-CLUT name's reference image too, if the pack has one */
static int ent_for(PsxPack *k, const char *name, int w, int h) {
    for (int i = 0; i < k->nent; i++)
        if (!strcmp(k->ents[i].name, name))
            return k->ents[i].w == w && k->ents[i].h == h ? i : -1;
    int kk = 0;
    const uint8_t *src = k->host.find ? k->host.find(k->host.ctx, name, w, h, &kk) : NULL;
    if (!src || kk < 1)
        return -1;
    int e = ent_make(k, name, w, h, src, kk);
    if (e >= 0)
        k->loaded++;
    const uint8_t *ref;
    if (e >= 0 && (!strncmp(name, "t4-", 3) || !strncmp(name, "t8-", 3)) && !strchr(name + 3, '-') &&
        k->host.find_ref && (ref = k->host.find_ref(k->host.ctx, name, w, h)) != NULL) {
        char rn[NAME_LEN];
        snprintf(rn, sizeof rn, "%s.ref", name);
        int r = ent_make(k, rn, w, h, ref, 1);
        if (r >= 0)
            k->ents[e].refent = r, k->ents[e].refpx = ref;
    }
    return e;
}

int psxpack_avg(PsxPack *k, int i) {
    if (i < 0 || i >= k->nent)
        return -1;
    if (k->ents[i].avg >= 0 || k->ents[i].k == 1)
        return k->ents[i].avg >= 0 ? k->ents[i].avg : i;
    int w = k->ents[i].w, h = k->ents[i].h, kk = k->ents[i].k;
    uint8_t *px = malloc((size_t)w * h * 4), *clear = calloc((size_t)w * h, 1);
    PsxPackEnt *e = px && clear ? ent_new(k) : NULL;
    if (!e) {
        free(px), free(clear);
        return -1;
    }
    const PsxPackEnt *s = &k->ents[i]; /* (after ent_new: the array may have moved) */
    size_t sw = (size_t)w * kk;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            uint32_t acc[4] = {0, 0, 0, 0}, n = (uint32_t)(kk * kk);
            for (int yy = 0; yy < kk; yy++)
                for (int xx = 0; xx < kk; xx++) {
                    const uint8_t *p = &s->px[(((size_t)y * kk + yy) * sw + (size_t)x * kk + xx) * 4];
                    for (int c = 0; c < 4; c++)
                        acc[c] += p[c];
                }
            uint8_t *o = &px[((size_t)y * w + x) * 4];
            for (int c = 0; c < 4; c++)
                o[c] = (uint8_t)((acc[c] + n / 2) / n);
            clear[(size_t)y * w + x] = o[3] > 0 && o[3] < 255;
        }
    e->sat = sat_make(clear, w, h);
    free(clear);
    snprintf(e->name, sizeof e->name, "%.40s@1", s->name);
    e->w = w, e->h = h, e->k = 1, e->px = px;
    e->refent = s->refent, e->refpx = s->refpx;
    k->ents[i].avg = k->nent;
    return k->nent++;
}

PsxPackEnt *psxpack_ent(PsxPack *k, int i) { return i >= 0 && i < k->nent ? &k->ents[i] : NULL; }

uint64_t psxpack_loaded(const PsxPack *k) { return k ? k->loaded : 0; }

/* ------------------------------------------------------------------ */
/* CLUT relations: an any-CLUT replacement with a reference image (the
   texture as the pack's author saw it: the dump's, each texel through the
   CLUT with the most contrast it was drawn under) under the CLUT a polygon
   has.  The game's CLUTs of one texture are mostly the reference's colours
   under an affine map per channel (the fog's steps blend toward the fog's
   colour, the lighting scales them): cur = gain ref + bias.  The gain is
   fitted by least squares over the polygon's texels (the first polygon's
   under that CLUT), and the pixel is cur(t) + gain (hd - ref(t)), t the
   texel under it, hd the replacement's colour: exactly gain hd + bias
   where the map holds (the fog, the light), and where it doesn't (an
   animated CLUT's steps, a texture page's CLUTs for its other pictures)
   the texel's own colour now, with the replacement's detail around the
   reference's colour on top.  Under the reference's colours it is hd. */

/* the gain of entry ei's reference image to record r's texels x0..x1,
   y0..y1 (depth d) under the CLUT at cx, cy into *gain: 1, or 0 when the
   polygon draws the replacement as it is (the texels are the reference's
   colours, or there is no reference) */
static int rel_gain(PsxPack *k, int ei, const Rec *r, int d, int cx, int cy, int x0, int y0, int x1, int y1,
                    float *gain_out) {
    const PsxPackEnt *e = &k->ents[ei];
    if (e->refent < 0)
        return 0;
    double sw = 0, sr[3] = {0, 0, 0}, sc[3] = {0, 0, 0}, srr[3] = {0, 0, 0}, src[3] = {0, 0, 0};
    int same = 1;
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            const uint8_t *rp = &e->refpx[((size_t)y * e->w + x) * 4];
            uint16_t t = rec_texel(k, r, d, cx, cy, x, y);
            if (!t || !rp[3]) {
                same &= !t == !rp[3];
                continue;
            }
            sw++;
            for (int c = 0; c < 3; c++) {
                double a = rp[c] >> 3, b = (t >> (5 * c)) & 31;
                same &= a == b;
                sr[c] += a, sc[c] += b, srr[c] += a * a, src[c] += a * b;
            }
        }
    if (same)
        return 0;
    /* (one gain for the three channels, as the fog and the light have it:
       the slope over all of them, steadier over a few texels; a texture of
       one colour gets the ratio of the two) */
    double vr = 0, cv = 0, mr = 0, mc = 0, gain = 1.0;
    for (int c = 0; c < 3 && sw > 0; c++) {
        double r0 = sr[c] / sw, c0 = sc[c] / sw;
        vr += srr[c] / sw - r0 * r0, cv += src[c] / sw - r0 * c0, mr += r0, mc += c0;
    }
    if (sw > 0)
        gain = vr > 0.75 ? cv / vr : mr > 1.5 ? mc / mr : 1.0;
    gain = gain < 0 ? 0 : gain > 2 ? 2 : gain;
    *gain_out = (float)gain;
    return 1;
}

/* the replacement and semi-transparency rule for a record seen at depth d
   through a CLUT (its hash ch): the cache's slot */
static PsxPackSlot *lookup(PsxPack *k, const Rec *r, int d, int cx, int cy, uint64_t ch, const int box[4]) {
    uint64_t key = mix64(r->hash ^ mix64(ch + (uint64_t)d * 0x9E3779B97F4A7C15ull)) | 1;
    unsigned i = (unsigned)key & (CACHE_SLOTS - 1);
    for (int n = 0; n < CACHE_SLOTS; n++, i = (i + 1) & (CACHE_SLOTS - 1)) {
        PsxPackSlot *s = &k->slots[i];
        if (s->key == key)
            return s;
        if (s->key)
            continue;
        int sh = d == 0 ? 2 : d == 1 ? 1 : 0;
        int tw = r->w << sh, th = r->h;
        char name[NAME_LEN];
        name_of(name, d, r->hash, 1, ch);
        int e = ent_for(k, name, tw, th), rel = 0;
        float gain = 1.0f;
        if (e < 0 && d < 2) {
            name_of(name, d, r->hash, 0, 0);
            e = ent_for(k, name, tw, th);
            if (e >= 0)
                rel = rel_gain(k, e, r, d, cx, cy, box[0], box[1], box[2], box[3], &gain);
        }
        /* the semi-transparency bits of the texels that aren't transparent */
        int set = 0, clear = 0;
        if (e >= 0)
            for (int y = 0; y < th && !(set && clear); y++)
                for (int x = 0; x < tw; x++) {
                    uint16_t t = rec_texel(k, r, d, cx, cy, x, y);
                    if (t)
                        (t & 0x8000) ? set++ : clear++;
                }
        memset(s, 0, sizeof *s);
        s->key = key;
        s->ent = e;
        s->stp = set && clear ? 0 : set ? 1 : 2;
        s->rel = (uint8_t)rel;
        s->gain = gain;
        return s;
    }
    /* (full: start again) */
    memset(k->slots, 0, sizeof k->slots);
    return lookup(k, r, d, cx, cy, ch, box);
}

void psxpack_rel_rows_reset(PsxPack *k) {
    for (int i = 0; i < CACHE_SLOTS; i++)
        k->slots[i].rel_row = 0;
}

/* ------------------------------------------------------------------ */
/* --dump-textures */

static Dump *dump_get(PsxPack *k, const char *name, int w, int h) {
    for (int i = k->ndump - 1; i >= 0; i--)
        if (!strcmp(k->dumps[i].name, name))
            return k->dumps[i].w == w && k->dumps[i].h == h ? &k->dumps[i] : NULL;
    if (k->ndump == k->cap_dump) {
        int cap = k->cap_dump ? 2 * k->cap_dump : 64;
        Dump *dd = realloc(k->dumps, (size_t)cap * sizeof *dd);
        if (!dd)
            return NULL;
        k->dumps = dd, k->cap_dump = cap;
    }
    Dump *dp = &k->dumps[k->ndump++];
    memset(dp, 0, sizeof *dp);
    snprintf(dp->name, sizeof dp->name, "%s", name);
    dp->w = w, dp->h = h;
    dp->rgba = calloc((size_t)w * h, 4);
    if (!dp->rgba) {
        k->ndump--;
        return NULL;
    }
    return dp;
}

/* the texels x0..x1, y0..y1 of record r (depth d, through the CLUT) into
   the dump */
static void dump_box(PsxPack *k, Dump *dp, const Rec *r, int d, int cx, int cy, int x0, int y0, int x1, int y1) {
    uint32_t a = (uint32_t)x0 | (uint32_t)y0 << 16, b = (uint32_t)x1 | (uint32_t)y1 << 16;
    for (int i = 0; i < dp->nbox; i++)
        if (dp->boxes[i][0] == a && dp->boxes[i][1] == b)
            return;
    dp->boxes[dp->next][0] = a, dp->boxes[dp->next][1] = b;
    dp->next = (dp->next + 1) % MAX_DUMP_BOXES;
    if (dp->nbox < MAX_DUMP_BOXES)
        dp->nbox++;
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            uint8_t *o = &dp->rgba[((size_t)y * dp->w + x) * 4];
            uint8_t c[4];
            texel_rgba(rec_texel(k, r, d, cx, cy, x, y), c);
            if (memcmp(o, c, 4)) {
                memcpy(o, c, 4);
                dp->dirty = 1;
            }
        }
}

/* the any-CLUT texture's texels x0..x1, y0..y1 of record r (depth d) seen
   under the CLUT at cx, cy (hash ch): each texel as the CLUT with the most
   contrast over the texels of a polygon that sampled it drew it (the
   variance of their colours, the transparent ones left out) */
static void dump_any(PsxPack *k, Dump *dp, const Rec *r, int d, int cx, int cy, uint64_t ch, int x0, int y0, int x1,
                     int y1) {
    uint32_t a = (uint32_t)x0 | (uint32_t)y0 << 16, b = (uint32_t)x1 | (uint32_t)y1 << 16;
    for (int i = 0; i < dp->nbox; i++)
        if (dp->boxes[i][0] == a && dp->boxes[i][1] == b && dp->box_clut[i] == ch)
            return;
    dp->boxes[dp->next][0] = a, dp->boxes[dp->next][1] = b, dp->box_clut[dp->next] = ch;
    dp->next = (dp->next + 1) % MAX_DUMP_BOXES;
    if (dp->nbox < MAX_DUMP_BOXES)
        dp->nbox++;
    if (!dp->score) {
        dp->score = malloc((size_t)dp->w * dp->h * sizeof *dp->score);
        if (!dp->score)
            return;
        for (size_t i = 0; i < (size_t)dp->w * dp->h; i++)
            dp->score[i] = -1.0f;
    }
    double sw = 0, s[3] = {0, 0, 0}, ss[3] = {0, 0, 0};
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            uint16_t t = rec_texel(k, r, d, cx, cy, x, y);
            if (!t)
                continue;
            sw++;
            for (int c = 0; c < 3; c++) {
                double v = (t >> (5 * c)) & 31;
                s[c] += v, ss[c] += v * v;
            }
        }
    float sc = 0;
    for (int c = 0; c < 3 && sw > 0; c++)
        sc += (float)(ss[c] / sw - (s[c] / sw) * (s[c] / sw));
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            size_t o = (size_t)y * dp->w + x;
            if (sc <= dp->score[o])
                continue;
            dp->score[o] = sc;
            uint8_t c[4];
            texel_rgba(rec_texel(k, r, d, cx, cy, x, y), c);
            if (memcmp(&dp->rgba[o * 4], c, 4)) {
                memcpy(&dp->rgba[o * 4], c, 4);
                dp->dirty = 1;
            }
        }
}

void psxpack_dump(PsxPack *k) {
    if (!k || !k->host.dump)
        return;
    for (int i = 0; i < k->ndump; i++) {
        Dump *dp = &k->dumps[i];
        if (!dp->dirty)
            continue;
        k->host.dump(k->host.ctx, dp->name, dp->w, dp->h, dp->rgba);
        dp->dirty = 0;
    }
}

/* --dump-textures: why no record names a polygon over VRAM's x0..x1,
   y0..y1 (unnamed[]): 0 drawn into by a primitive, 1 across two or more
   uploads, 2 under an upload smaller than 4x4 (a CLUT written over a
   page's spare rows), 3 inside an upload changed since by a fill, a copy
   or another upload over part of it, 4 no upload */
static void unnamed(PsxPack *k, int x0, int y0, int x1, int y1, uint64_t *count) {
    int why = 4, inside = 0, in = 0;
    for (int i = 0; i < k->nrec; i++) {
        const Rec *r = &k->recs[i];
        inside |= x0 >= r->x && x1 < r->x + r->w && y0 >= r->y && y1 < r->y + r->h;
    }
    /* (every corner and the middle inside some record) */
    int px[5] = {x0, x1, x0, x1, (x0 + x1) / 2}, py[5] = {y0, y0, y1, y1, (y0 + y1) / 2};
    for (int j = 0; j < 5; j++)
        for (int i = 0; i < k->nrec; i++) {
            const Rec *r = &k->recs[i];
            if (px[j] >= r->x && px[j] < r->x + r->w && py[j] >= r->y && py[j] < r->y + r->h) {
                in++;
                break;
            }
        }
    if (blocks_any(k->drawn_blocks, x0, y0, x1, y1))
        why = 0;
    else if (blocks_any(k->small_blocks, x0, y0, x1, y1))
        why = 2;
    else if (inside)
        why = 3;
    else if (in == 5)
        why = 1;
    if (count)
        count[why]++;
}

/* ------------------------------------------------------------------ */
/* the hooks */

int psxpack_find(PsxPack *k, const PsxDrawState *st, int umin, int umax, int vmin, int vmax, PsxPackHit *hit,
                 uint64_t *count) {
    if (!k || !k->on || st->tw_mask_x || st->tw_mask_y)
        return 0;
    int d = st->tex_depth >= 2 ? 2 : st->tex_depth, sh = d == 0 ? 2 : d == 1 ? 1 : 0;
    int x0 = st->tpage_x + (umin >> sh), x1 = st->tpage_x + (umax >> sh);
    int y0 = st->tpage_y + vmin, y1 = st->tpage_y + vmax;
    if (x1 >= VW || y1 >= VH)
        return 0;
    const Rec *r = rec_find(k, x0, y0, x1, y1);
    if (!r) {
        if (k->dump)
            unnamed(k, x0, y0, x1, y1, count);
        return 0;
    }
    uint64_t ch = d < 2 ? clut_hash(k, st->clut_x, st->clut_y, d) : 0;
    int ox = (st->tpage_x - r->x) << sh, oy = st->tpage_y - r->y;
    if (k->dump) {
        char name[NAME_LEN];
        int tw = r->w << sh;
        name_of(name, d, r->hash, 1, ch);
        Dump *dp = dump_get(k, name, tw, r->h);
        if (dp)
            dump_box(k, dp, r, d, st->clut_x, st->clut_y, umin + ox, vmin + oy, umax + ox, vmax + oy);
        if (d < 2) {
            name_of(name, d, r->hash, 0, 0);
            dp = dump_get(k, name, tw, r->h);
            if (dp)
                dump_any(k, dp, r, d, st->clut_x, st->clut_y, ch, umin + ox, vmin + oy, umax + ox, vmax + oy);
        }
    }
    if (!k->replace)
        return 0;
    int box[4] = {umin + ox, vmin + oy, umax + ox, vmax + oy};
    PsxPackSlot *s = lookup(k, r, d, st->clut_x, st->clut_y, ch, box);
    if (s->ent < 0)
        return 0;
    hit->slot = s;
    hit->ox = ox, hit->oy = oy;
    hit->d = d;
    return 1;
}

void psxpack_upload(PsxPack *k, int x, int y, int w, int h, const uint16_t *data, const PsxDisplay *disp, int *ent) {
    if (ent)
        *ent = -1;
    if (!k || !k->on)
        return;
    /* the shadow, and the records it ends */
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
            k->shadow[(size_t)((y + j) & (VH - 1)) * VW + ((x + i) & (VW - 1))] = data[(size_t)j * w + i];
    vram_changed(k, x, y, w, h);
    if (k->dump && (x & (VW - 1)) + w <= VW && (y & (VH - 1)) + h <= VH) {
        /* (the blocks it fills whole are the upload's now; one under 4x4
           marks those it touches) */
        int xa = x & (VW - 1), ya = y & (VH - 1);
        int fx0 = (xa + BLK - 1) / BLK, fx1 = (xa + w) / BLK - 1, fy0 = (ya + BLK - 1) / BLK, fy1 = (ya + h) / BLK - 1;
        for (int by = fy0; by <= fy1 && fx0 <= fx1; by++) {
            uint64_t m = block_mask(fx0 * BLK, fx1 * BLK);
            k->drawn_blocks[by] &= ~m, k->small_blocks[by] &= ~m;
        }
        if (w < 4 || h < 4)
            for (int by = ya / BLK; by <= (ya + h - 1) / BLK; by++)
                k->small_blocks[by] |= block_mask(xa, xa + w - 1);
    }
    if ((x & (VW - 1)) + w > VW || (y & (VH - 1)) + h > VH || w < 4 || h < 4)
        return;
    x &= VW - 1, y &= VH - 1;
    uint64_t hs = fnv_seed(w, h);
    for (size_t i = 0; i < (size_t)w * h; i++)
        hs = fnv_half(hs, data[i]);
    if (k->nrec == MAX_RECS)
        memmove(&k->recs[0], &k->recs[1], (MAX_RECS - 1) * sizeof k->recs[0]), k->nrec--;
    k->recs[k->nrec++] = (Rec){x, y, w, h, hs, {{0, 0, 0, 0}}, 0};
    rec_blocks_rebuild(k);
    const Rec *r = &k->recs[k->nrec - 1];
    /* a picture put straight into a display area: t15 */
    int shown = 0, dw = 0, dh = 0;
    if (disp) {
        psxgpu_display_size(disp, &dw, &dh);
        if (disp->x != k->disp_x[0] || disp->y != k->disp_y[0]) {
            k->disp_x[1] = k->disp_x[0], k->disp_y[1] = k->disp_y[0];
            k->disp_x[0] = disp->x, k->disp_y[0] = disp->y;
        }
    }
    for (int i = 0; i < 2; i++)
        if (x >= k->disp_x[i] && x + w <= k->disp_x[i] + dw && y >= k->disp_y[i] && y + h <= k->disp_y[i] + dh)
            shown = 1;
    if (k->dump && shown && w >= 64 && h >= 64) {
        char name[NAME_LEN];
        name_of(name, 2, hs, 0, 0);
        Dump *dp = dump_get(k, name, w, h);
        if (dp)
            dump_box(k, dp, r, 2, 0, 0, 0, 0, w - 1, h - 1);
    }
    if (k->replace && ent && w >= 16 && h >= 16) {
        int box[4] = {0, 0, w - 1, h - 1};
        const PsxPackSlot *s = lookup(k, r, 2, 0, 0, 0, box);
        *ent = s->ent;
    }
}

void psxpack_vram(PsxPack *k, int x, int y, int w, int h) {
    if (!k || !k->on)
        return;
    vram_changed(k, x, y, w, h);
}

void psxpack_drawn(PsxPack *k, int x0, int y0, int x1, int y1) {
    if (!k || !k->on)
        return;
    if (k->dump) {
        uint64_t dm = block_mask(x0, x1);
        for (int by = y0 / BLK; by <= y1 / BLK; by++)
            k->drawn_blocks[by] |= dm;
    }
    if (!k->nrec)
        return;
    uint64_t m = block_mask(x0, x1);
    for (int by = y0 / BLK; by <= y1 / BLK; by++)
        if (k->rec_blocks[by] & m) {
            /* (drawn into: what it holds is no longer the upload's) */
            rec_kill(k, x0, y0, x1, y1);
            return;
        }
}

/* ------------------------------------------------------------------ */

PsxPack *psxpack_new(void) {
    PsxPack *k = calloc(1, sizeof *k);
    if (k)
        k->max_px = 2048;
    return k;
}

void psxpack_free(PsxPack *k) {
    if (!k)
        return;
    for (int i = 0; i < k->nent; i++) {
        free(k->ents[i].px);
        free(k->ents[i].sat);
    }
    for (int i = 0; i < k->ndump; i++) {
        free(k->dumps[i].rgba);
        free(k->dumps[i].score);
    }
    free(k->ents);
    free(k->dumps);
    free(k->shadow);
    free(k);
}

void psxpack_set(PsxPack *k, const PsxPackHost *host, int replace, int dump, const uint16_t *vram, int max_px) {
    if (!k)
        return;
    if (host)
        k->host = *host;
    if (max_px > 0)
        k->max_px = max_px;
    k->replace = replace && host && host->find;
    k->dump = dump && host && host->dump;
    int on = k->replace || k->dump;
    if (on && !k->shadow) {
        /* (VRAM as it is now: what the uploads so far left) */
        k->shadow = calloc((size_t)VW * VH, 2);
        if (!k->shadow) {
            k->on = 0;
            return;
        }
        if (vram)
            memcpy(k->shadow, vram, (size_t)VW * VH * 2);
    }
    k->on = on;
    k->gen++;
    memset(k->slots, 0, sizeof k->slots);
}

int psxpack_on(const PsxPack *k) { return k && k->on; }
int psxpack_replacing(const PsxPack *k) { return k && k->on && k->replace; }
int psxpack_dumping(const PsxPack *k) { return k && k->on && k->dump; }

/* ------------------------------------------------------------------ */
/* the software renderer's hooks */

static void soft_upload(void *ctx, PsxSoft *s, int x, int y, int w, int h, const uint16_t *data) {
    PsxPack *k = ctx;
    int ent = -1;
    psxpack_upload(k, x, y, w, h, data, &s->disp, &ent);
    const PsxPackEnt *e = psxpack_ent(k, ent >= 0 ? psxpack_avg(k, ent) : -1);
    if (!e || e->w != w || e->h != h)
        return;
    /* (as the GL renderer's FS_RUP draws it at scale 1: over black, the
       semi-transparency bits VRAM's; its target keeps 10 bits a channel) */
    x &= VW - 1, y &= VH - 1;
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
            const uint8_t *c = &e->px[((size_t)j * w + i) * 4];
            uint16_t *p = &s->vram[(size_t)(y + j) * VW + x + i];
            uint16_t v = *p & 0x8000;
            for (int ch = 0; ch < 3; ch++)
                v |= (uint16_t)((((uint32_t)c[ch] * 992u * 2u + 255u) / 510u) >> 5) << (5 * ch);
            *p = v;
        }
    k->soft_uploads++;
}

static void soft_vram(void *ctx, int x, int y, int w, int h) { psxpack_vram(ctx, x, y, w, h); }

static void soft_drawn(void *ctx, int x0, int y0, int x1, int y1) { psxpack_drawn(ctx, x0, y0, x1, y1); }

static int soft_find(void *ctx, const PsxDrawState *st, int umin, int umax, int vmin, int vmax, PsxSoftRepl *out) {
    PsxPack *k = ctx;
    PsxPackHit hit;
    if (!psxpack_find(k, st, umin, umax, vmin, vmax, &hit, k->soft_unnamed))
        return 0;
    const PsxPackEnt *e = psxpack_ent(k, psxpack_avg(k, hit.slot->ent));
    if (!e)
        return 0;
    const PsxPackEnt *re = hit.slot->rel ? psxpack_ent(k, e->refent) : NULL;
    out->px = e->px;
    out->w = e->w, out->h = e->h;
    out->ox = hit.ox, out->oy = hit.oy;
    out->stp = hit.slot->stp;
    out->rel = re != NULL;
    out->gain = hit.slot->gain;
    out->ref = re ? re->px : NULL;
    return 1;
}

const PsxSoftPack *psxpack_soft(PsxPack *k) {
    if (!k)
        return NULL;
    k->soft = (PsxSoftPack){k, soft_upload, soft_vram, soft_drawn, soft_find};
    return &k->soft;
}

const uint64_t *psxpack_soft_unnamed(const PsxPack *k) { return k->soft_unnamed; }

uint64_t psxpack_soft_uploads(const PsxPack *k) { return k->soft_uploads; }
