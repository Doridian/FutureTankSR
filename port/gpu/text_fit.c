/* FutureTankSR: an outline font's glyph fitted to a bitmap glyph
 * (text_fit.h).  Adapted from DozerEncore's port/host/hdtext.c (the same
 * author, AGPL-3.0: NOTICES.md): there the stencil font's 32x32 glyphs, here
 * any bitmap glyph of w x h texels.
 */
#include "text_fit.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "../third_party/stb/stb_truetype.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

#define SDF_EM 192.0f           /* the font's em in the distance field, pixels */
#define SDF_PAD 24
#define SDF_SCALE 6.0f          /* distance-field units per pixel */
#define CHARS 256

/* a character's distance field, made once */
typedef struct {
    uint8_t *sdf;
    int w, h, done;
    float gx0, gy0, gx1, gy1;   /* the glyph's ink in the field's pixels (y down) */
} Field;

struct PsxTextFont {
    stbtt_fontinfo info;
    Field fields[CHARS];
};

PsxTextFont *psxtext_font_new(const unsigned char *ttf) {
    PsxTextFont *f = calloc(1, sizeof *f);
    int off = ttf ? stbtt_GetFontOffsetForIndex(ttf, 0) : -1;
    if (!f || off < 0 || !stbtt_InitFont(&f->info, ttf, off)) {
        free(f);
        return NULL;
    }
    return f;
}

void psxtext_font_free(PsxTextFont *f) {
    if (!f)
        return;
    for (int i = 0; i < CHARS; i++)
        free(f->fields[i].sdf);
    free(f);
}

int psxtext_font_has(PsxTextFont *f, int ch) {
    return f && ch > 0 && ch < CHARS && stbtt_FindGlyphIndex(&f->info, ch) != 0;
}

static const Field *field(PsxTextFont *f, int ch) {
    Field *fd = &f->fields[ch];
    if (fd->done)
        return fd->sdf ? fd : NULL;
    fd->done = 1;
    int g = stbtt_FindGlyphIndex(&f->info, ch);
    int ix0, iy0, ix1, iy1;
    if (!g || !stbtt_GetGlyphBox(&f->info, g, &ix0, &iy0, &ix1, &iy1))
        return NULL;
    float scale = stbtt_ScaleForMappingEmToPixels(&f->info, SDF_EM);
    int xo = 0, yo = 0;
    fd->sdf = stbtt_GetGlyphSDF(&f->info, scale, g, SDF_PAD, 128, SDF_SCALE, &fd->w, &fd->h, &xo, &yo);
    fd->gx0 = ix0 * scale - xo;
    fd->gy0 = -iy1 * scale - yo;
    fd->gx1 = ix1 * scale - xo;
    fd->gy1 = -iy0 * scale - yo;
    return fd->sdf ? fd : NULL;
}

/* the box the ink covers in texels (x right, y down), to a fraction of a
   texel from its edge texels' coverage; its ink area */
static int ink_box(const float *cov, int w, int h, float box[4], float *area) {
    float colmax[256] = {0}, rowmax[256] = {0}, sum = 0;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float a = cov[y * w + x];
            sum += a;
            if (a > colmax[x]) colmax[x] = a;
            if (a > rowmax[y]) rowmax[y] = a;
        }
    int x0 = 0, x1 = w - 1, y0 = 0, y1 = h - 1;
    while (x0 < w && colmax[x0] <= 0) x0++;
    if (x0 == w)
        return 0;
    while (colmax[x1] <= 0) x1--;
    while (rowmax[y0] <= 0) y0++;
    while (rowmax[y1] <= 0) y1--;
    box[0] = x0 + 1 - colmax[x0];
    box[1] = y0 + 1 - rowmax[y0];
    box[2] = x1 + colmax[x1];
    box[3] = y1 + rowmax[y1];
    *area = sum;
    return 1;
}

static float sdf_at(const Field *fd, float x, float y) {
    x -= 0.5f;
    y -= 0.5f;
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float fx = x - ix, fy = y - iy;
    float v[4];
    for (int k = 0; k < 4; k++) {
        int sx = ix + (k & 1), sy = iy + (k >> 1);
        v[k] = sx < 0 || sy < 0 || sx >= fd->w || sy >= fd->h ? 0 : fd->sdf[sy * fd->w + sx];
    }
    return (v[0] * (1 - fx) + v[1] * fx) * (1 - fy) + (v[2] * (1 - fx) + v[3] * fx) * fy;
}

static float cover_d(float d, float e, float aa) {
    float c = (d + e) / aa + 0.5f;
    return c < 0 ? 0 : c > 1 ? 1 : c;
}

int psxtext_fit(PsxTextFont *f, int ch, const float *cov, int w, int h, int k, float weight, uint8_t *out) {
    float box[4], area;
    if (!f || ch <= 0 || ch >= CHARS || w <= 0 || h <= 0 || w > 256 || h > 256 || k < 1)
        return 0;
    if (!ink_box(cov, w, h, box, &area))
        return 0;
    const Field *fd = field(f, ch);
    if (!fd)
        return 0;
    int W = w * k, H = h * k, n = W * H;
    float bx0 = box[0] * k, by0 = box[1] * k, bx1 = box[2] * k, by1 = box[3] * k;
    float ax = (fd->gx1 - fd->gx0) / (bx1 - bx0), ay = (fd->gy1 - fd->gy0) / (by1 - by0);
    float aa = ax > ay ? ax : ay;               /* field pixels a pixel */
    /* each pixel's signed distance to the outline, in field pixels (inside
       positive); pixels well outside the box have none */
    float *ds = malloc(sizeof(float) * (size_t)n);
    uint8_t *in = malloc((size_t)n);
    if (!ds || !in) {
        free(ds);
        free(in);
        return 0;
    }
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float u = (x + 0.5f - bx0) / (bx1 - bx0), v = (y + 0.5f - by0) / (by1 - by0);
            int i = y * W + x;
            in[i] = u >= -0.2f && u <= 1.2f && v >= -0.2f && v <= 1.2f;
            ds[i] = in[i] ? (sdf_at(fd, fd->gx0 + u * (fd->gx1 - fd->gx0), fd->gy0 + v * (fd->gy1 - fd->gy0)) - 128.0f) /
                                SDF_SCALE
                          : 0;
        }
    /* as heavy as the bitmap glyph: the outline's offset whose ink area is
       its (a bisection: the area grows with e) */
    float want = area * weight * (float)(k * k), lo = -SDF_PAD * 0.5f, hi = SDF_PAD * 0.9f, e = 0;
    for (int it = 0; it < 16; it++) {
        e = (lo + hi) / 2;
        float s = 0;
        for (int i = 0; i < n; i++)
            if (in[i])
                s += cover_d(ds[i], e, aa);
        if (s < want)
            lo = e;
        else
            hi = e;
    }
    for (int i = 0; i < n; i++)
        out[i] = in[i] ? (uint8_t)(cover_d(ds[i], e, aa) * 255.0f + 0.5f) : 0;
    free(ds);
    free(in);
    return 1;
}

/* ---- plain lines of text (the host's card menu, port/host/menu.c) ---- */

int psxtext_line(PsxTextFont *f, const char *s, float px, uint8_t *out, int ow, int oh, int x, int y) {
    float scale = stbtt_ScaleForMappingEmToPixels(&f->info, px);
    int asc, desc, gap, prev = 0;
    float pen = 0;

    stbtt_GetFontVMetrics(&f->info, &asc, &desc, &gap);
    for (; *s; s++) {
        int ch = (unsigned char)*s, adv, lsb;
        if (prev)
            pen += scale * (float)stbtt_GetCodepointKernAdvance(&f->info, prev, ch);
        stbtt_GetCodepointHMetrics(&f->info, ch, &adv, &lsb);
        if (out) {
            float sx = pen - (float)(int)pen;
            int x0, y0, x1, y1;
            stbtt_GetCodepointBitmapBoxSubpixel(&f->info, ch, scale, scale, sx, 0, &x0, &y0, &x1, &y1);
            int w = x1 - x0, h = y1 - y0;
            if (w > 0 && h > 0) {
                uint8_t *g = malloc((size_t)w * (size_t)h);
                if (g) {
                    stbtt_MakeCodepointBitmapSubpixel(&f->info, g, w, h, w, scale, scale, sx, 0, ch);
                    int gx = x + (int)pen + x0, gy = y + (int)(asc * scale + 0.5f) + y0;
                    for (int j = 0; j < h; j++) {
                        if (gy + j < 0 || gy + j >= oh)
                            continue;
                        for (int i = 0; i < w; i++) {
                            uint8_t *o = &out[(size_t)(gy + j) * (size_t)ow + (size_t)(gx + i)];
                            if (gx + i >= 0 && gx + i < ow && g[j * w + i] > *o)
                                *o = g[j * w + i];
                        }
                    }
                    free(g);
                }
            }
        }
        pen += scale * (float)adv;
        prev = ch;
    }
    return (int)(pen + 0.999f);
}
