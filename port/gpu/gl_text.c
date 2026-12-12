/* FutureTankSR: --hd-text's glyph atlas for the GL renderer (gl_text.h,
 * port/gpu/README.md "HD text", docs/FONTS.md).
 *
 * A character is known by what its quad samples: its texture page, CLUT,
 * corner texel and cell size, its font and character (the hint), and the
 * pixels a texel becomes.  The first time, or once VRAM under its cell or
 * CLUT has been written since (psxgl_vram_serial), its texels are read
 * back and hashed; a new glyph is fitted (text_fit.c) and its image put in
 * the atlas, a texture of one byte a texel, coverage.  The atlas is filled
 * in shelves; when full it starts again empty (after drawing what is
 * queued: the queued quads point into it).
 */
#include "gl_text.h"

#ifdef __EMSCRIPTEN__
#include <GLES3/gl3.h>
#else
#include <epoxy/gl.h>
#endif

#include <stdlib.h>
#include <string.h>

#include "text_fit.h"

#define SLOTS 4096              /* the cache's entries (open addressing) */
#define MAX_CELL 64             /* the largest cell, texels */

/* what a character's quad samples, and how large it is drawn */
typedef struct {
    uint8_t used, font, ch, w, h, k, depth, u0, v0, pad;
    uint16_t tpage_x, tpage_y, clut_x, clut_y;
} Key;

typedef struct {
    Key key;                    /* key.used 0: free */
    uint32_t checked;           /* VRAM's serial when its texels were last read */
    uint32_t hash;              /* of those texels, as colours */
    int ok;                     /* has an image in the atlas */
    unsigned atlas_gen;         /* the atlas it is in (an older one: gone) */
    GlTextImage img;
} Entry;

struct GlText {
    PsxTextFont *fonts[PSXGL_TEXT_FONTS];
    PsxGlTextShadow shadow[PSXGL_TEXT_FONTS]; /* level 0: none */
    GLuint tex;
    int size;                   /* the atlas, size x size */
    int shelf_x, shelf_y, shelf_h;
    unsigned atlas_gen;
    Entry slots[SLOTS];
    float cov[MAX_CELL * MAX_CELL];
    uint8_t *img;               /* a fitted glyph, before its upload */
    size_t img_cap;
};

GlText *gltext_new(void) {
    GlText *t = calloc(1, sizeof *t);
    if (!t)
        return NULL;
    GLint mt = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &mt);
    t->size = mt >= 4096 ? 4096 : 2048;
    glGenTextures(1, &t->tex);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, t->tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RG8, t->size, t->size, 0, GL_RG, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    t->atlas_gen = 1;
    return t;
}

void gltext_free(GlText *t) {
    if (!t)
        return;
    for (int i = 0; i < PSXGL_TEXT_FONTS; i++)
        psxtext_font_free(t->fonts[i]);
    glDeleteTextures(1, &t->tex);
    free(t->img);
    free(t);
}

int gltext_set_font(GlText *t, int font, const unsigned char *ttf, const PsxGlTextShadow *shadow) {
    if (font < 0 || font >= PSXGL_TEXT_FONTS)
        return 0;
    memset(&t->shadow[font], 0, sizeof t->shadow[font]);
    if (shadow && shadow->level > 0 && shadow->level < 31)
        t->shadow[font] = *shadow;
    psxtext_font_free(t->fonts[font]);
    t->fonts[font] = ttf ? psxtext_font_new(ttf) : NULL;
    /* (every glyph of it fitted again) */
    memset(t->slots, 0, sizeof t->slots);
    return t->fonts[font] != NULL || !ttf;
}

int gltext_has_font(const GlText *t, int font) {
    return t && font >= 0 && font < PSXGL_TEXT_FONTS && t->fonts[font];
}

unsigned gltext_texture(const GlText *t) { return t->tex; }
int gltext_atlas_size(const GlText *t) { return t->size; }

/* room for a w x h image (with a texel of space around it); 0 if full */
static int atlas_alloc(GlText *t, int w, int h, int *x, int *y) {
    w += 2, h += 2;
    if (w > t->size || h > t->size)
        return 0;
    if (t->shelf_x + w > t->size) {
        t->shelf_y += t->shelf_h;
        t->shelf_x = 0;
        t->shelf_h = 0;
    }
    if (t->shelf_y + h > t->size)
        return 0;
    *x = t->shelf_x + 1;
    *y = t->shelf_y + 1;
    t->shelf_x += w;
    if (h > t->shelf_h)
        t->shelf_h = h;
    return 1;
}

static uint32_t fnv(uint32_t h, uint32_t v) {
    for (int i = 0; i < 4; i++, v >>= 8)
        h = (h ^ (v & 255)) * 0x01000193u;
    return h;
}

const GlTextImage *gltext_lookup(GlText *t, PsxGl *gl, const PsxPrim *p, const PsxGlGlyph *g, int k) {
    const PsxDrawState *st = &p->st;
    int w = g->cell_w, h = g->cell_h, u0 = p->v[0].u, v0 = p->v[0].v;
    if (!gltext_has_font(t, g->font) || w < 1 || h < 1 || w > MAX_CELL || h > MAX_CELL || st->tex_depth > 1)
        return NULL;
    /* the halfwords the cell's texels are in, and its CLUT */
    int sh = st->tex_depth == 0 ? 2 : 1;
    int tx = st->tpage_x + (u0 >> sh), tw = ((u0 + w - 1) >> sh) - (u0 >> sh) + 1, ty = st->tpage_y + v0;
    int cw = st->tex_depth == 0 ? 16 : 256;
    if (k > 255)
        return NULL;
    Key key;
    memset(&key, 0, sizeof key);
    key.used = 1, key.font = g->font, key.ch = g->ch, key.w = (uint8_t)w, key.h = (uint8_t)h, key.k = (uint8_t)k;
    key.depth = st->tex_depth, key.u0 = (uint8_t)u0, key.v0 = (uint8_t)v0;
    key.tpage_x = st->tpage_x, key.tpage_y = st->tpage_y, key.clut_x = st->clut_x, key.clut_y = st->clut_y;
    uint32_t kh = 0x811C9DC5u;
    for (size_t n = 0; n < sizeof key; n++)
        kh = (kh ^ ((const uint8_t *)&key)[n]) * 0x01000193u;
    uint32_t serial = psxgl_vram_serial(gl, tx, ty, tw, h);
    uint32_t cs = psxgl_vram_serial(gl, st->clut_x, st->clut_y, cw, 1);
    if (cs > serial)
        serial = cs;
    unsigned i = kh & (SLOTS - 1);
    Entry *e = NULL;
    for (int n = 0; n < SLOTS; n++, i = (i + 1) & (SLOTS - 1)) {
        if (!t->slots[i].key.used || !memcmp(&t->slots[i].key, &key, sizeof key)) {
            e = &t->slots[i];
            break;
        }
    }
    if (!e) {                   /* (full: start again) */
        memset(t->slots, 0, sizeof t->slots);
        e = &t->slots[i];
    }
    int known = e->key.used != 0;
    if (known && e->checked >= serial && (!e->ok || e->atlas_gen == t->atlas_gen))
        return e->ok ? &e->img : NULL;
    /* the texels, as the GPU would decode them */
    uint16_t pix[MAX_CELL * MAX_CELL / 2 + MAX_CELL], clut[256];
    PsxRenderer r = psxgl_renderer(gl);
    r.vram_read(gl, tx, ty, tw, h, pix);
    r.vram_read(gl, st->clut_x, st->clut_y, cw, 1, clut);
    uint32_t hash = 0x811C9DC5u;
    const PsxGlTextShadow *shw = &t->shadow[g->font];
    int peak = 0, sl = shw->level, best = 99;
    uint16_t ink = 0, shade = 0;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int u = u0 + x, rel = (u >> sh) - (u0 >> sh);
            uint16_t hw = pix[y * tw + rel];
            int idx = sh == 2 ? (hw >> ((u & 3) * 4)) & 15 : (hw >> ((u & 1) * 8)) & 255;
            uint16_t c = clut[idx];
            int r5 = c & 31, g5 = (c >> 5) & 31, b5 = (c >> 10) & 31;
            int in = c == 0 ? 0 : r5 > g5 ? (r5 > b5 ? r5 : b5) : (g5 > b5 ? g5 : b5);
            t->cov[y * w + x] = (float)in;
            if (in > peak) {
                peak = in;
                ink = c;
            }
            /* (the shadow's colour: the texel nearest its level) */
            if (sl && in && abs(in - sl) < best) {
                best = abs(in - sl);
                shade = c;
            }
            hash = fnv(hash, c);
        }
    if (known && e->hash == hash && (!e->ok || e->atlas_gen == t->atlas_gen)) {
        e->checked = serial;
        return e->ok ? &e->img : NULL;
    }
    e->key = key;
    e->checked = serial;
    e->hash = hash;
    e->ok = 0;
    if (peak <= sl)
        return NULL;
    /* the ink: what is brighter than the shadow, as a fraction of the
       brightest */
    for (int n = 0; n < w * h; n++) {
        float c = (t->cov[n] - (float)sl) / (float)(peak - sl);
        t->cov[n] = c < 0 ? 0 : c;
    }
    int W = w * k, H = h * k;
    size_t need = (size_t)(W + 2) * (H + 2) * 2 + (size_t)W * H;
    if (need > t->img_cap) {
        free(t->img);
        t->img = malloc(need);
        t->img_cap = t->img ? need : 0;
        if (!t->img)
            return NULL;
    }
    uint8_t *fit = t->img + (size_t)(W + 2) * (H + 2) * 2;
    if (!psxtext_fit(t->fonts[g->font], g->ch, t->cov, w, h, k, 1.0f, fit))
        return NULL;
    /* (uploaded with a texel of nothing around it, over whatever an older
       atlas left there) */
    memset(t->img, 0, (size_t)(W + 2) * (H + 2) * 2);
    int sdx = sl ? shw->dx * k : 0, sdy = sl ? shw->dy * k : 0;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            uint8_t *o = t->img + ((size_t)(y + 1) * (W + 2) + x + 1) * 2;
            int sx = x - sdx, sy = y - sdy;
            o[0] = fit[(size_t)y * W + x];
            o[1] = sl && sx >= 0 && sy >= 0 && sx < W && sy < H ? fit[(size_t)sy * W + sx] : 0;
        }
    int ax, ay;
    if (!atlas_alloc(t, w * k, h * k, &ax, &ay)) {
        /* the queued quads use the atlas as it is: drawn first */
        psxgl_flush(gl);
        t->atlas_gen++;
        t->shelf_x = t->shelf_y = t->shelf_h = 0;
        if (!atlas_alloc(t, w * k, h * k, &ax, &ay))
            return NULL;
    }
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, t->tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexSubImage2D(GL_TEXTURE_2D, 0, ax - 1, ay - 1, W + 2, H + 2, GL_RG, GL_UNSIGNED_BYTE, t->img);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    e->ok = 1;
    e->atlas_gen = t->atlas_gen;
    e->img = (GlTextImage){ax, ay, W, H, k, ink, shade};
    return &e->img;
}
