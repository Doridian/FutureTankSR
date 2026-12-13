/* FutureTankSR: --hd-hud's images for the GL renderer (gpu_gl.h's
 * PsxGlHud, docs/PORT.md "The HUD's line art").
 *
 * An image is known by what its polygon samples: its texture page and
 * depth, its CLUT, its texels' rectangle (the hint's), and the pixels a
 * texel becomes.  Its texels are read from a copy of VRAM kept on the CPU
 * (what uploads, fills and copies put there; a block something else wrote
 * since is read back from the card first), each texel's colour named by
 * the first CLUT entry of that colour (so a colour's texels are one shape
 * whatever entries draw them) or transparent, and traced (hud_trace.c)
 * into an atlas of four bytes a pixel: the colour's CLUT entry, the
 * outline's coverage and how much the pixel shows the image's picture (a
 * many-coloured interior, not traced: the shader samples its texels there,
 * sharp-bilinearly as the 2D art's filter does).  The shader takes the
 * entry's colour from the CLUT as it is when the polygon is drawn (a CLUT
 * the game changes, as the radar's shields, changes the colours without
 * a new trace) and blends
 * the edge by the coverage.  An image is traced again when its texels or
 * which of its CLUT's entries are alike change.  The atlas is filled in
 * shelves; when full it starts again empty (after drawing what is queued).
 */
#include "gpu_gl_int.h"

#include <stdlib.h>
#include <string.h>

#include "hud_trace.h"

#define SLOTS 1024              /* the cache's entries (open addressing) */

typedef struct {
    uint8_t used, depth, u0, v0;
    uint16_t w, h, k, pad;
    uint16_t tpage_x, tpage_y, clut_x, clut_y;
} Key;

typedef struct {
    Key key;                    /* key.used 0: free */
    uint32_t checked;           /* VRAM's serial when its texels were last read */
    uint64_t hash;              /* of its texels' colours' names */
    int ok;                     /* has an image in the atlas */
    unsigned atlas_gen;
    int ax, ay;                 /* its top-left pixel in the atlas */
} Entry;

struct GlHud {
    int on;
    GLuint tex, dummy;
    int size;
    int shelf_x, shelf_y, shelf_h;
    unsigned atlas_gen;
    Entry slots[SLOTS];
    /* VRAM as uploads, fills and copies left it, and each block's write
       serial (PsxGl's wserial) when that was so */
    uint16_t *shadow;
    uint32_t sserial[BH][BW];
    int16_t labels[PSXHUD_MAX_TEXELS * PSXHUD_MAX_TEXELS];
    uint8_t *img;               /* a traced image, before its upload: index, coverage, picture, RGBA */
    uint8_t *idx, *cov, *pic;
    size_t img_cap;
};

int psxgl__hud_create(PsxGl *gl) {
    GlHud *h = calloc(1, sizeof *h);
    if (!h)
        return 0;
    gl->hud = h;
    /* (a sampler of the draw program's always has a texture) */
    glGenTextures(1, &h->dummy);
    glActiveTexture(GL_TEXTURE6);
    glBindTexture(GL_TEXTURE_2D, h->dummy);
    uint8_t z[4] = {0, 0, 0, 0};
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, z);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    return 1;
}

void psxgl__hud_free(PsxGl *gl) {
    GlHud *h = gl->hud;
    if (!h)
        return;
    if (h->tex)
        glDeleteTextures(1, &h->tex);
    if (h->dummy)
        glDeleteTextures(1, &h->dummy);
    free(h->shadow);
    free(h->img);
    free(h);
    gl->hud = NULL;
}

void psxgl_set_hud(PsxGl *gl, int on) {
    GlHud *h = gl->hud;
    if (!h)
        return;
    psxgl_flush(gl);
    if (on && !h->shadow) {
        h->shadow = malloc((size_t)VW * VH * 2);
        if (!h->shadow)
            return;
        /* (VRAM as it is now) */
        PsxRenderer r = psxgl_renderer(gl);
        r.vram_read(gl, 0, 0, VW, VH, h->shadow);
        memcpy(h->sserial, gl->wserial, sizeof h->sserial);
    }
    if (on && !h->tex) {
        GLint mt = 0;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &mt);
        h->size = mt >= 4096 ? 4096 : mt >= 2048 ? 2048 : mt;
        glGenTextures(1, &h->tex);
        glActiveTexture(GL_TEXTURE6);
        glBindTexture(GL_TEXTURE_2D, h->tex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, h->size, h->size, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        h->atlas_gen = 1;
    }
    h->on = on && h->shadow && h->tex;
}

int psxgl__hud_on(const PsxGl *gl) { return gl->hud && gl->hud->on; }

void psxgl__hud_bind(PsxGl *gl) {
    GlHud *h = gl->hud;
    if (!h)
        return;
    glActiveTexture(GL_TEXTURE6);
    glBindTexture(GL_TEXTURE_2D, h->tex ? h->tex : h->dummy);
}

/* ---- the CPU's copy of VRAM ---- */

/* the blocks of x, y, w, h (wrapping) as current as PsxGl's serials say
   they are now */
static void blocks_now(PsxGl *gl, GlHud *h, int x, int y, int w, int hh) {
    for (int yy = 0; yy < hh + BLK; yy += BLK) {
        int by = ((y + (yy < hh ? yy : hh - 1)) & (VH - 1)) / BLK;
        for (int xx = 0; xx < w + BLK; xx += BLK) {
            int bx = ((x + (xx < w ? xx : w - 1)) & (VW - 1)) / BLK;
            h->sserial[by][bx] = gl->wserial[by][bx];
        }
    }
}

void psxgl__hud_upload(PsxGl *gl, int x, int y, int w, int hh, const uint16_t *data) {
    GlHud *h = gl->hud;
    if (!h || !h->shadow)
        return;
    for (int j = 0; j < hh; j++)
        for (int i = 0; i < w; i++)
            h->shadow[(size_t)((y + j) & (VH - 1)) * VW + ((x + i) & (VW - 1))] = data[(size_t)j * w + i];
    blocks_now(gl, h, x, y, w, hh);
}

void psxgl__hud_fill(PsxGl *gl, int x, int y, int w, int hh, uint16_t color) {
    GlHud *h = gl->hud;
    if (!h || !h->shadow)
        return;
    for (int j = 0; j < hh; j++)
        for (int i = 0; i < w; i++)
            h->shadow[(size_t)((y + j) & (VH - 1)) * VW + ((x + i) & (VW - 1))] = color;
    blocks_now(gl, h, x, y, w, hh);
}

/* (before PsxGl's serials for the destination are stepped: a source block
   drawn into since leaves the destination's as they were, to be read back) */
void psxgl__hud_copy(PsxGl *gl, int sx, int sy, int dx, int dy, int w, int hh, int after) {
    GlHud *h = gl->hud;
    static int fresh;
    if (!h || !h->shadow)
        return;
    if (!after) {
        fresh = 1;
        for (int yy = 0; yy < hh + BLK && fresh; yy += BLK)
            for (int xx = 0; xx < w + BLK && fresh; xx += BLK) {
                int by = ((sy + (yy < hh ? yy : hh - 1)) & (VH - 1)) / BLK;
                int bx = ((sx + (xx < w ? xx : w - 1)) & (VW - 1)) / BLK;
                if (gl->wserial[by][bx] != h->sserial[by][bx])
                    fresh = 0;
            }
        uint16_t *tmp = malloc((size_t)w * hh * 2);
        if (!tmp) {
            fresh = 0;
            return;
        }
        for (int j = 0; j < hh; j++)
            for (int i = 0; i < w; i++)
                tmp[(size_t)j * w + i] = h->shadow[(size_t)((sy + j) & (VH - 1)) * VW + ((sx + i) & (VW - 1))];
        for (int j = 0; j < hh; j++)
            for (int i = 0; i < w; i++)
                h->shadow[(size_t)((dy + j) & (VH - 1)) * VW + ((dx + i) & (VW - 1))] = tmp[(size_t)j * w + i];
        free(tmp);
        return;
    }
    if (fresh)
        blocks_now(gl, h, dx, dy, w, hh);
}

/* x, y, w, h (inside VRAM) of the copy brought up to date: the blocks
   written since otherwise (drawn into) read back from the card */
static void shadow_get(PsxGl *gl, GlHud *h, int x, int y, int w, int hh) {
    for (int by = y / BLK; by <= (y + hh - 1) / BLK; by++)
        for (int bx = x / BLK; bx <= (x + w - 1) / BLK; bx++) {
            if (h->sserial[by][bx] == gl->wserial[by][bx])
                continue;
            uint16_t blk[BLK * BLK];
            PsxRenderer r = psxgl_renderer(gl);
            r.vram_read(gl, bx * BLK, by * BLK, BLK, BLK, blk);
            for (int j = 0; j < BLK; j++)
                memcpy(&h->shadow[(size_t)(by * BLK + j) * VW + bx * BLK], &blk[j * BLK], BLK * 2);
            h->sserial[by][bx] = gl->wserial[by][bx];
        }
}

/* ---- the atlas ---- */

static int atlas_alloc(GlHud *h, int w, int hh, int *x, int *y) {
    w += 2, hh += 2;
    if (w > h->size || hh > h->size)
        return 0;
    if (h->shelf_x + w > h->size) {
        h->shelf_y += h->shelf_h;
        h->shelf_x = 0;
        h->shelf_h = 0;
    }
    if (h->shelf_y + hh > h->size)
        return 0;
    *x = h->shelf_x + 1;
    *y = h->shelf_y + 1;
    h->shelf_x += w;
    if (hh > h->shelf_h)
        h->shelf_h = hh;
    return 1;
}

int psxgl__hud_image(PsxGl *gl, const PsxPrim *p, const PsxGlHud *hint, int k, GlExtra *ex) {
    GlHud *h = gl->hud;
    const PsxDrawState *st = &p->st;
    int w = hint->tw, hh = hint->th, u0 = hint->u0, v0 = hint->v0;
    if (!h || !h->on || st->tex_depth > 1 || w < 1 || hh < 1 || w > PSXHUD_MAX_TEXELS || hh > PSXHUD_MAX_TEXELS ||
        u0 + w > 256 || v0 + hh > 256 || st->tw_mask_x || st->tw_mask_y)
        return 0;
    while (k > 1 && (w * k > 2048 || hh * k > 2048 || w * k + 2 > h->size || hh * k + 2 > h->size))
        k--;
    int sh = st->tex_depth == 0 ? 2 : 1, cw = st->tex_depth == 0 ? 16 : 256;
    int tx = st->tpage_x + (u0 >> sh), tw = ((u0 + w - 1) >> sh) - (u0 >> sh) + 1, ty = st->tpage_y + v0;
    if (tx + tw > VW || ty + hh > VH || st->clut_x + cw > VW)
        return 0;
    Key key;
    memset(&key, 0, sizeof key);
    key.used = 1, key.depth = st->tex_depth, key.u0 = (uint8_t)u0, key.v0 = (uint8_t)v0;
    key.w = (uint16_t)w, key.h = (uint16_t)hh, key.k = (uint16_t)k;
    key.tpage_x = st->tpage_x, key.tpage_y = st->tpage_y, key.clut_x = st->clut_x, key.clut_y = st->clut_y;
    uint32_t kh = 0x811C9DC5u;
    for (size_t n = 0; n < sizeof key; n++)
        kh = (kh ^ ((const uint8_t *)&key)[n]) * 0x01000193u;
    uint32_t serial = psxgl_vram_serial(gl, tx, ty, tw, hh), cs = psxgl_vram_serial(gl, st->clut_x, st->clut_y, cw, 1);
    if (cs > serial)
        serial = cs;
    unsigned i = kh & (SLOTS - 1);
    Entry *e = NULL;
    for (int n = 0; n < SLOTS; n++, i = (i + 1) & (SLOTS - 1))
        if (!h->slots[i].key.used || !memcmp(&h->slots[i].key, &key, sizeof key)) {
            e = &h->slots[i];
            break;
        }
    if (!e) { /* (full: start again) */
        memset(h->slots, 0, sizeof h->slots);
        e = &h->slots[i];
    }
    int known = e->key.used != 0;
    int fresh = known && (!e->ok || e->atlas_gen == h->atlas_gen);
    if (!(known && e->checked >= serial && fresh)) {
        /* the texels' colours' names */
        shadow_get(gl, h, tx, ty, tw, hh);
        shadow_get(gl, h, st->clut_x, st->clut_y, cw, 1);
        const uint16_t *clut = &h->shadow[(size_t)st->clut_y * VW + st->clut_x];
        int16_t name[256];
        for (int c = 0; c < cw; c++) {
            name[c] = clut[c] ? (int16_t)c : -1;
            for (int d = 0; d < c && clut[c]; d++)
                if (clut[d] == clut[c]) {
                    name[c] = (int16_t)d;
                    break;
                }
        }
        uint64_t hs = 0xCBF29CE484222325ull;
        for (int y = 0; y < hh; y++) {
            const uint16_t *row = &h->shadow[(size_t)(ty + y) * VW];
            for (int x = 0; x < w; x++) {
                int u = u0 + x;
                uint16_t hw = row[st->tpage_x + (u >> sh)];
                int ix = sh == 2 ? (hw >> ((u & 3) * 4)) & 15 : (hw >> ((u & 1) * 8)) & 255;
                int16_t l = name[ix];
                h->labels[y * w + x] = l;
                hs = (hs ^ (uint16_t)l) * 0x100000001B3ull;
            }
        }
        if (fresh && e->hash == hs) {
            e->checked = serial;
        } else {
            e->key = key;
            e->checked = serial;
            e->hash = hs;
            e->ok = 0;
            int W = w * k, H = hh * k;
            size_t need = (size_t)(W + 2) * (H + 2) * 4 + (size_t)W * H * 3;
            if (need > h->img_cap) {
                free(h->img);
                h->img = malloc(need);
                h->img_cap = h->img ? need : 0;
                if (!h->img)
                    return 0;
            }
            h->idx = h->img + (size_t)(W + 2) * (H + 2) * 4;
            h->cov = h->idx + (size_t)W * H;
            h->pic = h->cov + (size_t)W * H;
            if (!psxhud_trace(h->labels, w, hh, k, h->idx, h->cov, h->pic))
                return 0;
            /* (uploaded with a pixel of nothing around it) */
            memset(h->img, 0, (size_t)(W + 2) * (H + 2) * 4);
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++) {
                    uint8_t *o = h->img + ((size_t)(y + 1) * (W + 2) + x + 1) * 4;
                    o[0] = h->idx[(size_t)y * W + x];
                    o[1] = h->cov[(size_t)y * W + x];
                    o[2] = h->pic[(size_t)y * W + x];
                }
            int ax, ay;
            if (!atlas_alloc(h, W, H, &ax, &ay)) {
                /* the queued triangles use the atlas as it is: drawn first */
                psxgl_flush(gl);
                h->atlas_gen++;
                h->shelf_x = h->shelf_y = h->shelf_h = 0;
                if (!atlas_alloc(h, W, H, &ax, &ay))
                    return 0;
            }
            glActiveTexture(GL_TEXTURE6);
            glBindTexture(GL_TEXTURE_2D, h->tex);
            glTexSubImage2D(GL_TEXTURE_2D, 0, ax - 1, ay - 1, W + 2, H + 2, GL_RGBA, GL_UNSIGNED_BYTE, h->img);
            e->ok = 1;
            e->atlas_gen = h->atlas_gen;
            e->ax = ax, e->ay = ay;
            gl->st.hud_traced++;
        }
    }
    if (!e->ok)
        return 0;
    memset(ex, 0, sizeof *ex);
    ex->ef = EF_VEC;
    ex->semi = 1;
    ex->rb[0] = e->ax - u0 * k, ex->rb[1] = e->ay - v0 * k;
    ex->rbox[0] = (uint16_t)e->ax, ex->rbox[1] = (uint16_t)e->ay;
    ex->rbox[2] = (uint16_t)(e->ax + w * k - 1), ex->rbox[3] = (uint16_t)(e->ay + hh * k - 1);
    ex->rk[0] = (uint16_t)k;
    /* (a picture's texels: the image's own) */
    ex->uvb[0] = (uint8_t)u0, ex->uvb[1] = (uint8_t)(u0 + w - 1);
    ex->uvb[2] = (uint8_t)v0, ex->uvb[3] = (uint8_t)(v0 + hh - 1);
    return 1;
}
