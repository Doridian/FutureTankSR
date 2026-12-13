/* FutureTankSR: --hd-hud's tracing (hud_trace.h; docs/PORT.md, "The HUD's
 * line art").
 *
 * A shape (a colour's texels, or every opaque one) is traced along its
 * texels' edges, the shape on the left of the way round (on the screen, y
 * down: counterclockwise; a hole clockwise), and where two of its texels
 * touch only at a corner the path goes from one to the other (the join
 * that keeps a line one texel wide drawn as a staircase one line).  The
 * path's vertices are its turns.  A vertex turning the way of the vertex
 * before or after it is a corner (a rectangle's, a line's end, a notch a
 * texel deep) and stays, and so does one between two edges of two texels
 * or more (a step of the outlines' right angles, not of a slope); the
 * others are steps of a staircase, replaced by
 * points on their two edges: an edge between two steps by its midpoint (so
 * a staircase of steps 1 and n becomes the line of slope 1/n through the
 * steps' middles), an edge from a step to a corner by a point at most the
 * step's other edge (and at least a texel) from the step, so that one step
 * in a long straight edge is a short chamfer, not a slope along the edge.
 * Two passes of Chaikin's corner cutting between the corners round what is
 * left.  The paths are filled with exact area coverage (the signed area
 * each segment leaves in each pixel, summed along the rows: font-rs's
 * accumulation), the non-zero rule as the paths never cross.
 */
#include "hud_trace.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    float x, y;
    int fixed;                  /* a corner: Chaikin keeps it */
} Pt;

/* closed paths, end to end: path i is p[start[i]] .. p[start[i + 1] - 1] */
typedef struct {
    Pt *p;
    int n, cap;
    int *start;
    int ns, cap_s;
    int ok;                     /* 0: out of memory */
} Paths;

static void pt_push(Paths *ps, float x, float y, int fixed) {
    if (ps->n == ps->cap) {
        int cap = ps->cap ? ps->cap * 2 : 256;
        Pt *p = realloc(ps->p, (size_t)cap * sizeof *p);
        if (!p) {
            ps->ok = 0;
            return;
        }
        ps->p = p, ps->cap = cap;
    }
    ps->p[ps->n++] = (Pt){x, y, fixed};
}

static void path_begin(Paths *ps) {
    if (ps->ns + 1 >= ps->cap_s) {
        int cap = ps->cap_s ? ps->cap_s * 2 : 64;
        int *s = realloc(ps->start, (size_t)cap * sizeof *s);
        if (!s) {
            ps->ok = 0;
            return;
        }
        ps->start = s, ps->cap_s = cap;
    }
    ps->start[ps->ns++] = ps->n;
    ps->start[ps->ns] = ps->n;
}

static void path_end(Paths *ps) {
    if (ps->ok && ps->ns)
        ps->start[ps->ns] = ps->n;
}

static void paths_clear(Paths *ps) {
    ps->n = 0;
    ps->ns = 0;
}

static void paths_free(Paths *ps) {
    free(ps->p);
    free(ps->start);
}

/* ---- the paths' corners and staircases ---- */

static const int DX[4] = {1, 0, -1, 0}, DY[4] = {0, 1, 0, -1}; /* right, down, left, up */

static int isign(long v) { return (v > 0) - (v < 0); }

/* Chaikin's corner cutting of a closed path in[0..n-1], its fixed points
   kept; into out (room for 2 n); its length */
static int chaikin(const Pt *in, int n, Pt *out) {
    int f = -1, m = 0;
    for (int i = 0; i < n && f < 0; i++)
        if (in[i].fixed)
            f = i;
    for (int j = 0; j < n; j++) {
        const Pt *a = &in[(f < 0 ? j : f + j) % n], *b = &in[((f < 0 ? j : f + j) + 1) % n];
        if (a->fixed)
            out[m++] = *a;
        else
            out[m++] = (Pt){0.75f * a->x + 0.25f * b->x, 0.75f * a->y + 0.25f * b->y, 0};
        if (!b->fixed)
            out[m++] = (Pt){0.25f * a->x + 0.75f * b->x, 0.25f * a->y + 0.75f * b->y, 0};
    }
    return m;
}

/* the path whose turns are (px, py)[0..n-1], straightened and rounded,
   into ps; tmp has room for 15 n points */
static void smooth(const int *px, const int *py, int n, Paths *ps, Pt *tmp) {
    long a2 = 0;
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n;
        a2 += (long)px[i] * py[j] - (long)px[j] * py[i];
    }
    path_begin(ps);
    if (labs(a2) <= 4) { /* (no more than two texels: as they are) */
        for (int i = 0; i < n; i++)
            pt_push(ps, (float)px[i], (float)py[i], 1);
        path_end(ps);
        return;
    }
    /* each turn's way, each edge's length, the corners */
    int *turn = (int *)(tmp + 14 * n), *len = turn + n;
    uint8_t *corner = (uint8_t *)(len + n);
    for (int i = 0; i < n; i++) {
        int h = (i + n - 1) % n, j = (i + 1) % n;
        long ex0 = px[i] - px[h], ey0 = py[i] - py[h], ex1 = px[j] - px[i], ey1 = py[j] - py[i];
        turn[i] = isign(ex0 * ey1 - ey0 * ex1);
        len[i] = abs(px[j] - px[i]) + abs(py[j] - py[i]);
    }
    for (int i = 0; i < n; i++)
        corner[i] = turn[i] == turn[(i + n - 1) % n] || turn[i] == turn[(i + 1) % n] ||
                    (len[i] >= 2 && len[(i + n - 1) % n] >= 2);
    int m = 0;
    Pt *a = tmp, *b = tmp + 2 * n, *c = tmp + 6 * n; /* (2 n, 4 n, 8 n: each pass at most doubles) */
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n;
        float L = (float)len[i];
        float ex = (float)(px[j] - px[i]) / L, ey = (float)(py[j] - py[i]) / L;
        if (corner[i])
            a[m++] = (Pt){(float)px[i], (float)py[i], 1};
        if (!corner[i] && !corner[j]) {
            a[m++] = (Pt){px[i] + ex * L * 0.5f, py[i] + ey * L * 0.5f, 0};
            continue;
        }
        if (!corner[i]) {
            float o = (float)len[(i + n - 1) % n], c = L * 0.5f < (o > 1 ? o : 1) ? L * 0.5f : (o > 1 ? o : 1);
            a[m++] = (Pt){px[i] + ex * c, py[i] + ey * c, 0};
        }
        if (!corner[j]) {
            float o = (float)len[j], c = L * 0.5f < (o > 1 ? o : 1) ? L * 0.5f : (o > 1 ? o : 1);
            a[m++] = (Pt){px[j] - ex * c, py[j] - ey * c, 0};
        }
    }
    m = chaikin(b, chaikin(a, m, b), c);
    for (int i = 0; i < m; i++)
        pt_push(ps, c[i].x, c[i].y, c[i].fixed);
    path_end(ps);
}

/* the shape mask (w x h, non-zero: in it) traced into ps */
static int trace(const uint8_t *mask, int w, int h, Paths *ps) {
    int vw = w + 1, vh = h + 1;
    uint8_t *orig = calloc((size_t)vw * vh, 2), *cur = orig + (size_t)vw * vh;
    int cap = 4 * (w + 1) * (h + 1) + 8;
    int8_t *mv = malloc((size_t)cap);
    int *pxy = malloc((size_t)cap * 2 * sizeof *pxy);
    Pt *tmp = malloc((size_t)cap * 16 * sizeof *tmp);
    if (!orig || !mv || !pxy || !tmp) {
        free(orig), free(mv), free(pxy), free(tmp);
        return 0;
    }
#define IN(x, y) ((x) >= 0 && (y) >= 0 && (x) < w && (y) < h && mask[(y) * w + (x)])
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            if (!mask[y * w + x])
                continue;
            if (!IN(x, y - 1)) orig[y * vw + x + 1] |= 1 << 2;          /* top, leftwards */
            if (!IN(x, y + 1)) orig[(y + 1) * vw + x] |= 1 << 0;        /* bottom, rightwards */
            if (!IN(x - 1, y)) orig[y * vw + x] |= 1 << 1;              /* left, downwards */
            if (!IN(x + 1, y)) orig[(y + 1) * vw + x + 1] |= 1 << 3;    /* right, upwards */
        }
#undef IN
    memcpy(cur, orig, (size_t)vw * vh);
    for (int v0 = 0; v0 < vw * vh; v0++) {
        while (cur[v0]) {
            int d = __builtin_ctz(cur[v0]), x = v0 % vw, y = v0 / vw, n = 0;
            int sx = x, sy = y;
            for (;;) {
                cur[y * vw + x] &= (uint8_t)~(1 << d);
                if (n < cap)
                    mv[n++] = (int8_t)d;
                x += DX[d], y += DY[d];
                /* the next edge: a right turn first (the join at a corner
                   two texels share), straight on, a left turn */
                int o = orig[y * vw + x], nd = -1;
                const int c[3] = {(d + 1) & 3, d, (d + 3) & 3};
                for (int i = 0; i < 3 && nd < 0; i++)
                    if (o & (1 << c[i]))
                        nd = c[i];
                if (nd < 0 || !(cur[y * vw + x] & (1 << nd)))
                    break;
                d = nd;
            }
            /* its turns, from one */
            int i0 = 0;
            while (i0 < n && mv[i0] == mv[(i0 + n - 1) % n])
                i0++;
            if (i0 == n || n < 4)
                continue;
            for (int i = 0; i < i0; i++)
                sx += DX[mv[i]], sy += DY[mv[i]];
            int np = 0, *xs = pxy, *ys = pxy + cap;
            for (int i = 0; i < n; i++) {
                int dd = mv[(i0 + i) % n];
                if (i == 0 || dd != mv[(i0 + i - 1) % n]) {
                    xs[np] = sx, ys[np] = sy;
                    np++;
                }
                sx += DX[dd], sy += DY[dd];
            }
            smooth(xs, ys, np, ps, tmp);
        }
    }
    free(orig), free(mv), free(pxy), free(tmp);
    return ps->ok;
}

/* ---- coverage ---- */

/* the segment p0-p1 (pixels) into acc (rows of st floats, h of them) */
static void acc_line(float *acc, int st, int h, float x0, float y0, float x1, float y1) {
    if (y0 == y1)
        return;
    float dir = 1;
    if (y0 > y1) {
        float t;
        t = x0, x0 = x1, x1 = t;
        t = y0, y0 = y1, y1 = t;
        dir = -1;
    }
    float dxdy = (x1 - x0) / (y1 - y0), x = x0;
    int ys = y0 < 0 ? 0 : (int)y0;
    if (y0 < 0)
        x -= y0 * dxdy;
    int ye = (int)ceilf(y1);
    if (ye > h)
        ye = h;
    for (int y = ys; y < ye; y++) {
        float *row = acc + (size_t)y * st;
        float top = (float)y > y0 ? (float)y : y0, bot = (float)(y + 1) < y1 ? (float)(y + 1) : y1;
        float dy = bot - top;
        float xn = x + dxdy * dy, d = dy * dir;
        float xa = x < xn ? x : xn, xb = x < xn ? xn : x;
        float xaf = floorf(xa);
        int xai = (int)xaf;
        float xbc = ceilf(xb);
        int xbi = (int)xbc;
        if (xai < 0) /* (the paths stay inside: rounding only) */
            xai = 0, xaf = 0;
        if (xbi > st - 2)
            xbi = st - 2, xbc = (float)xbi;
        if (xbi <= xai + 1) {
            float xm = 0.5f * (x + xn) - xaf;
            row[xai] += d - d * xm;
            row[xai + 1] += d * xm;
        } else {
            float s = 1.0f / (xb - xa);
            float xf0 = xa - xaf;
            float a0 = 0.5f * s * (1 - xf0) * (1 - xf0);
            float xf1 = xb - xbc + 1;
            float am = 0.5f * s * xf1 * xf1;
            row[xai] += d * a0;
            if (xbi == xai + 2) {
                row[xai + 1] += d * (1 - a0 - am);
            } else {
                float a1 = s * (1.5f - xf0);
                row[xai + 1] += d * (a1 - a0);
                for (int xi = xai + 2; xi < xbi - 1; xi++)
                    row[xi] += d * s;
                float a2 = a1 + (float)(xbi - xai - 3) * s;
                row[xbi - 1] += d * (1 - a2 - am);
            }
            row[xbi] += d * am;
        }
        x = xn;
    }
}

/* ps's paths filled into cov (bw x bh, 0..1): texel (ox, oy) at pixel 0,
   k pixels a texel; acc has room for (bw + 2) x bh */
static void fill(const Paths *ps, int ox, int oy, int k, int bw, int bh, float *acc, float *cov) {
    int st = bw + 2;
    memset(acc, 0, (size_t)st * bh * sizeof *acc);
    for (int i = 0; i < ps->ns; i++)
        for (int a = ps->start[i], e = ps->start[i + 1], j = a; j < e; j++) {
            const Pt *p = &ps->p[j], *q = &ps->p[j + 1 < e ? j + 1 : a];
            acc_line(acc, st, bh, (p->x - (float)ox) * (float)k, (p->y - (float)oy) * (float)k,
                     (q->x - (float)ox) * (float)k, (q->y - (float)oy) * (float)k);
        }
    for (int y = 0; y < bh; y++) {
        float s = 0;
        const float *row = acc + (size_t)y * st;
        for (int x = 0; x < bw; x++) {
            s += row[x];
            float c = fabsf(s);
            cov[(size_t)y * bw + x] = c > 1 ? 1 : c;
        }
    }
}

/* the image's picture: a label is the line art's if most of its texels
   (PIC_EDGE of them) touch, across an edge, a transparent texel or the
   image's edge (the outline), or, a round later, a texel of the line
   art's (a colour drawn along the outline: PIC_ROUNDS rounds, so that a
   small picture isn't peeled away a ring of texels a round); with more
   than PIC_COLOURS colours the rest, if any, is the picture */
#define PIC_COLOURS 4
#define PIC_EDGE 0.6f
#define PIC_ROUNDS 2

int psxhud_picture(const int16_t *labels, int w, int h, uint8_t *pic) {
    int count[256] = {0}, n = 0, any = 0;
    uint8_t line[256];
    memset(pic, 0, 256);
    for (int i = 0; i < w * h; i++)
        if (labels[i] >= 0 && labels[i] <= 255 && !count[labels[i]]++)
            n++;
    if (n <= PIC_COLOURS)
        return 0;
    memset(line, 0, sizeof line);
    for (int round = 0, changed = 1; changed && round < PIC_ROUNDS; round++) {
        int touch[256] = {0};
        changed = 0;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                int l = labels[y * w + x];
                if (l < 0 || l > 255 || line[l])
                    continue;
                static const int8_t nb[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
                for (int j = 0; j < 4; j++) {
                    int ux = x + nb[j][0], uy = y + nb[j][1];
                    int m = ux < 0 || uy < 0 || ux >= w || uy >= h ? -1 : labels[uy * w + ux];
                    if (m < 0 || m > 255 || line[m]) {
                        touch[l]++;
                        break;
                    }
                }
            }
        uint8_t now[256];
        memcpy(now, line, sizeof now);
        for (int l = 0; l < 256; l++)
            if (count[l] && !line[l] && (float)touch[l] >= PIC_EDGE * (float)count[l])
                now[l] = 1, changed = 1;
        memcpy(line, now, sizeof line);
    }
    for (int l = 0; l < 256; l++)
        if (count[l] && !line[l])
            pic[l] = 1, any = 1;
    return any;
}

int psxhud_trace(const int16_t *labels, int w, int h, int k, uint8_t *idx, uint8_t *cov, uint8_t *pics) {
    if (w < 1 || h < 1 || w > PSXHUD_MAX_TEXELS || h > PSXHUD_MAX_TEXELS || k < 1 || k > 64)
        return 0;
    int W = w * k, H = h * k;
    if ((size_t)W * H > (size_t)2048 * 2048)
        return 0;
    size_t np = (size_t)W * H;
    uint8_t *mask = malloc((size_t)w * h);
    float *acc = malloc((size_t)(W + 2) * H * sizeof *acc);
    float *c = malloc(np * sizeof *c), *best = calloc(np, sizeof *best);
    Paths ps = {0};
    ps.ok = 1;
    int ok = mask && acc && c && best, any = 0;
    int bx0[256], by0[256], bx1[256], by1[256];
    uint8_t picl[256];
    if (!pics || !psxhud_picture(labels, w, h, picl))
        memset(picl, 0, sizeof picl);
    for (int l = 0; l < 256; l++)
        bx0[l] = by0[l] = 1 << 30, bx1[l] = by1[l] = -1;
    for (int y = 0; ok && y < h; y++)
        for (int x = 0; x < w; x++) {
            int l = labels[y * w + x];
            if (l < 0 || l > 255)
                continue;
            any = 1;
            if (x < bx0[l]) bx0[l] = x;
            if (x > bx1[l]) bx1[l] = x;
            if (y < by0[l]) by0[l] = y;
            if (y > by1[l]) by1[l] = y;
        }
    if (!ok || !any) {
        free(mask), free(acc), free(c), free(best);
        return 0;
    }
    /* the outline: every opaque texel */
    for (int i = 0; i < w * h; i++)
        mask[i] = labels[i] >= 0 && labels[i] <= 255;
    ok = trace(mask, w, h, &ps);
    if (ok) {
        fill(&ps, 0, 0, k, W, H, acc, c);
        for (size_t i = 0; i < np; i++)
            cov[i] = (uint8_t)(c[i] * 255.0f + 0.5f);
    }
    /* each colour's shape: the pixel shows the colour whose shape covers
       most of it */
    memset(idx, 0, np);
    for (int l = 0; ok && l < 256; l++) {
        if (bx1[l] < 0 || picl[l])
            continue;
        for (int i = 0; i < w * h; i++)
            mask[i] = labels[i] == l;
        paths_clear(&ps);
        if (!(ok = trace(mask, w, h, &ps)))
            break;
        int ox = bx0[l], oy = by0[l], bw = (bx1[l] - ox + 1) * k, bh = (by1[l] - oy + 1) * k;
        fill(&ps, ox, oy, k, bw, bh, acc, c);
        for (int y = 0; y < bh; y++)
            for (int x = 0; x < bw; x++) {
                float v = c[(size_t)y * bw + x];
                size_t o = (size_t)(oy * k + y) * W + (size_t)(ox * k + x);
                if (v > best[o])
                    best[o] = v, idx[o] = (uint8_t)l;
            }
    }
    if (ok) {
        /* covered but by no colour's shape (where shapes meet): the nearest
           opaque texel's */
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                size_t o = (size_t)y * W + x;
                if (!cov[o] || best[o] > 0)
                    continue;
                int tx = x / k, ty = y / k, l = labels[ty * w + tx];
                if (l < 0) {
                    float fx = ((float)x + 0.5f) / (float)k, fy = ((float)y + 0.5f) / (float)k, bd = 1e9f;
                    for (int j = -1; j <= 1; j++)
                        for (int i = -1; i <= 1; i++) {
                            int ux = tx + i, uy = ty + j;
                            if (ux < 0 || uy < 0 || ux >= w || uy >= h || labels[uy * w + ux] < 0)
                                continue;
                            float ddx = fx - ((float)ux + 0.5f), ddy = fy - ((float)uy + 0.5f), dd = ddx * ddx + ddy * ddy;
                            if (dd < bd)
                                bd = dd, l = labels[uy * w + ux];
                        }
                }
                if (l < 0)
                    cov[o] = 0;
                else
                    idx[o] = (uint8_t)l;
            }
        /* the picture: a pixel of a picture's texel shows the texels
           (filtered as the 2D art is) as much as no line art's shape
           covers it */
        if (pics)
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++) {
                    size_t o = (size_t)y * W + x;
                    int l = labels[(y / k) * w + x / k];
                    float v = l >= 0 && l <= 255 && picl[l] && cov[o] ? 1 - best[o] : 0;
                    pics[o] = (uint8_t)(v * 255.0f + 0.5f);
                }
        /* (and the pixels around the outline the colour inside it, for the
           filtered coverage's edge) */
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                size_t o = (size_t)y * W + x;
                if (cov[o])
                    continue;
                static const int8_t nb[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
                for (int n = 0; n < 8; n++) {
                    int ux = x + nb[n][0], uy = y + nb[n][1];
                    if (ux >= 0 && uy >= 0 && ux < W && uy < H && cov[(size_t)uy * W + ux]) {
                        idx[o] = idx[(size_t)uy * W + ux];
                        if (pics)
                            pics[o] = pics[(size_t)uy * W + ux];
                        break;
                    }
                }
            }
    }
    paths_free(&ps);
    free(mask), free(acc), free(c), free(best);
    return ok;
}
