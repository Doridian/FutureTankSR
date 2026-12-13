/* FutureTankSR: resource packs and the 2D art's filter for the GL renderer
 * (gpu_gl.h, port/gpu/README.md "Resource packs", docs/PORT.md "Resource
 * packs").
 *
 * Textures by content.  The game puts its images into VRAM with LoadImage:
 * whole texture pages (64x256 halfwords of 4-bit texels, 128x256 of 8-bit),
 * TIMs, full-screen pictures (512x240).  Each upload is a record: its
 * rectangle and a hash of its halfwords (FNV-1a 64, row by row, seeded with
 * its size), kept until VRAM under it changes (another upload, a fill, a
 * copy, a primitive drawn there).  A textured polygon's texels (the range
 * of its u, v in its texture page) inside one record sample that record's
 * image, through its CLUT (hashed too: the CLUT's 16 or 256 entries as
 * they are when it is drawn), so the texture's name is the record's hash,
 * the depth and the CLUT's hash, whatever VRAM address the level put it at:
 * "t4-<texels>-<clut>", then "t4-<texels>" (the image under any CLUT),
 * "t15-<texels>".  The polygon's (u, v) is the record's texel (u + ox,
 * v + oy), ox, oy the texture page's corner in the record: a primitive
 * that samples a sub-rectangle of a texture page samples that part of the
 * page's replacement.
 *
 * Replacements live in an atlas, a 2D array texture (RGBA8, premultiplied,
 * bilinear), placed in shelves the first time a polygon needs them; a
 * polygon carries its replacement's atlas origin, box, scale and layer
 * (GlVtx's rb, rbox, rk) and the shader samples it in place of the texels
 * (gpu_gl.c's FS_DRAW, the functions here).  Alpha is coverage: where the
 * polygon's texels in the replacement are all opaque or clear (alpha 255 or
 * 0), the filtered alpha cut at half (the GPU's texel 0x0000 transparent);
 * where one is part-transparent, part-covered pixels blended over what is
 * there in pass 2 (as --hd-text's glyph edges), so such a polygon is
 * batched as a semi-transparent one.  The semi-transparency bit
 * is the original texel's, or every texel's when the original's are all
 * set or all clear under that CLUT.  An upload of a picture whose t15
 * replacement there is (the menus' backgrounds) is drawn into the target
 * from it instead of S x S from its texels.  All of it above scale 1: at
 * scale 1 the GPU's picture, as gl-check checks.
 *
 * --dump-textures: every texture a polygon samples is kept as it is seen
 * (the texels sampled, through the CLUT, the rest transparent; under any
 * CLUT, each texel as its last sampler's CLUT made it), and every picture
 * uploaded into a display area, for the host's dump() (PNGs named so).
 *
 * The 2D art: a textured quad square to the screen, its u along x and v
 * along y, with no precise GTE hint (the HUD, the menus, the pictures) is
 * sampled, above scale 1, sharp-bilinearly (EF_SHARP: the bilinear weight
 * squeezed into the last pixel of each texel's run of whole pixels, so a
 * texel a native pixel stays exactly the GPU's nearest texel and a stretched
 * picture has no uneven columns) or by xBR (EF_XBR: level 1, each texel's
 * corner nearest the sample cut along a diagonal edge when the edge rule
 * says one runs there), within the quad's texels.  Uploads drawn into the
 * target get xBR too (sharp bilinear is the nearest texel there: S x S).
 */
#include "gpu_gl_int.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_RECS 512
#define CACHE_SLOTS 4096           /* power of two */
#define MAX_DUMP_BOXES 32
#define NAME_LEN 48

typedef struct {
    int x, y, w, h;                /* VRAM halfwords */
    uint64_t hash;
} Rec;

typedef struct {
    char name[NAME_LEN];
    int w, h, k;                   /* texels, and the pixels a texel (after any shrinking) */
    uint8_t *px;                   /* premultiplied RGBA8, (w k) x (h k) */
    uint32_t *sat;                 /* (w + 1) x (h + 1): the texels with a pixel part-transparent (alpha
                                      neither 0 nor 255), summed */
    int placed, layer, ax, ay;
} Ent;

typedef struct {
    uint64_t key;                  /* 0: free */
    int ent;                       /* -1: no replacement */
    uint8_t stp;                   /* 0 the texel's bit, 1 all set, 2 all clear */
} Slot;

typedef struct {
    int layer, y, h, x;
} Shelf;

typedef struct {
    char name[NAME_LEN];
    int w, h;
    uint8_t *rgba;
    uint32_t boxes[MAX_DUMP_BOXES][2]; /* boxes filled already: (x0 | y0 << 16), (x1 | y1 << 16) */
    int nbox, next;
    int dirty;
} Dump;

struct GlPack {
    PsxGlPackHost host;
    int replace, dump, on;
    int filter2d;
    uint16_t *shadow;              /* VRAM as uploads, fills and copies left it */
    uint32_t gen;                  /* shadow's changes */
    Rec recs[MAX_RECS];
    int nrec, last;
    uint64_t rec_blocks[BH];       /* the 16x16 blocks a record covers */
    Slot slots[CACHE_SLOTS];
    struct {
        int x, y, d;
        uint32_t gen;
        uint64_t h;
    } clut_cache[256];
    Ent *ents;
    int nent, cap_ent;
    GLuint atlas, dummy;
    int size, layers, max_layers;
    int *layer_y;                  /* each layer's next free row for a new shelf */
    Shelf *shelves;
    int nshelf, cap_shelf;
    GLuint prog_rup, prog_upx;
    int up_ent;                    /* the upload in progress: its replacement (or -1) */
    int up_x, up_y, up_w, up_h;
    int disp_x[2], disp_y[2];      /* the last two display areas' corners */
    Dump *dumps;
    int ndump, cap_dump;
};

/* ------------------------------------------------------------------ */
/* the shaders' side */

/* the xBR rule (level 1) on texels fetched by PK_FETCH(ivec2), shared by
   the draw program (texels through the window and the CLUT) and the upload
   program (VRAM's halfwords) */
static const char XBR_GLSL[] =
    "float pk_d(uint a, uint b) {\n" /* two texels' difference: luma-weighted, transparency apart */
    "    vec3 d = vec3(uvec3(a, a >> 5, a >> 10) & 31u) - vec3(uvec3(b, b >> 5, b >> 10) & 31u);\n"
    "    float y = abs(dot(d, vec3(0.299, 0.587, 0.114)));\n"
    "    float u = abs(dot(d, vec3(-0.169, -0.331, 0.5)));\n"
    "    float v = abs(dot(d, vec3(0.5, -0.419, -0.081)));\n"
    "    return 48.0 * y + 7.0 * u + 6.0 * v + ((a == 0u) != (b == 0u) ? 1000.0 : 0.0);\n"
    "}\n"
    /* the texel at e and, for the corner of it nearest the sample (f: the
       sample's place in it, 0..1), the texel an edge across that corner
       gives it and how much (wn), ppt the pixels a texel */
    "void pk_xbr(ivec2 e, vec2 fp, float ppt, out uint te, out uint tn, out float wn) {\n"
    "    ivec2 s = ivec2(fp.x >= 0.5 ? 1 : -1, fp.y >= 0.5 ? 1 : -1);\n"
    "    vec2 f = vec2(s.x > 0 ? fp.x : 1.0 - fp.x, s.y > 0 ? fp.y : 1.0 - fp.y);\n"
    "    uint E = PK_FETCH(e), F = PK_FETCH(e + ivec2(s.x, 0)), H = PK_FETCH(e + ivec2(0, s.y));\n"
    "    te = E; tn = E; wn = 0.0;\n"
    "    if ((E & 0x7FFFu) == (F & 0x7FFFu) || (E & 0x7FFFu) == (H & 0x7FFFu)) return;\n"
    "    uint I = PK_FETCH(e + s), C = PK_FETCH(e + ivec2(s.x, -s.y)), G = PK_FETCH(e + ivec2(-s.x, s.y));\n"
    "    uint B = PK_FETCH(e + ivec2(0, -s.y)), D = PK_FETCH(e + ivec2(-s.x, 0));\n"
    "    uint F4 = PK_FETCH(e + ivec2(2 * s.x, 0)), H5 = PK_FETCH(e + ivec2(0, 2 * s.y));\n"
    "    uint I4 = PK_FETCH(e + ivec2(2 * s.x, s.y)), I5 = PK_FETCH(e + ivec2(s.x, 2 * s.y));\n"
    "    float wd1 = pk_d(E, C) + pk_d(E, G) + pk_d(I, F4) + pk_d(I, H5) + 4.0 * pk_d(H, F);\n"
    "    float wd2 = pk_d(H, D) + pk_d(H, I5) + pk_d(F, I4) + pk_d(F, B) + 4.0 * pk_d(E, I);\n"
    "    if (wd1 >= wd2) return;\n"
    "    tn = pk_d(E, F) <= pk_d(E, H) ? F : H;\n"
    /* the edge is the line f.x + f.y = 1.5, smoothed over a pixel */
    "    wn = clamp((f.x + f.y - 1.5) * 0.70710678 * ppt + 0.5, 0.0, 1.0);\n"
    "}\n";

/* the draw program's (after gpu_gl.c's texel(), rgb5() and the flat inputs) */
static const char FS_PACK_DRAW[] =
    "uniform highp sampler2DArray u_repl;\n"
    /* the texel at q of the page, within the triangle's u, v range */
    "uint pk_tx(ivec2 q) {\n"
    "    q = clamp(q, ivec2(v_uvb.xz), ivec2(v_uvb.yw));\n"
    "    return texel(uint(q.x), uint(q.y));\n"
    "}\n"
    "#define PK_FETCH(q) pk_tx(q)\n"
    /* the pixels a texel along u and v (the quad is square to the screen:
       u goes with x, v with y) */
    "vec2 pk_ppt() {\n"
    "    vec2 tp = abs(vec2(float(v_dx.x), float(v_dy.y))) * (1.0 / 4096.0);\n"
    "    return float(u_scale) / max(tp, vec2(1.0 / 1024.0));\n"
    "}\n"
    /* sharp bilinear: the next texel's weight fr squeezed into the last
       pixel of each texel's run of whole pixels */
    "vec2 pk_sharp(vec2 fr) {\n"
    "    return clamp((fr - 0.5) * max(floor(pk_ppt()), vec2(1.0)) + 0.5, 0.0, 1.0);\n"
    "}\n"
    /* the replacement at the sample's texture coordinates: premultiplied */
    "vec4 pk_repl(vec2 uvc) {\n"
    "    vec2 ap = vec2(v_rb) + uvc * float(v_rk.x);\n"
    "    ap = clamp(ap, vec2(v_rbox.xy) + 0.5, vec2(v_rbox.zw) + 0.5);\n"
    "    return texture(u_repl, vec3(ap / vec2(textureSize(u_repl, 0).xy), float(v_rk.y)));\n"
    "}\n";


/* the upload programs: a quad over the upload's piece in the target */
static const char FS_UP_HEAD[] =
    "uniform highp usampler2D u_vram;\n"
    "uniform highp sampler2DArray u_repl;\n"
    "uniform int u_scale;\n"
    "uniform ivec4 u_rect;\n"   /* the upload's x0, y0, x1, y1 (inclusive) */
    "layout(location = 0) out vec4 o_col;\n"
    "uint vr(ivec2 q) { return texelFetch(u_vram, clamp(q, u_rect.xy, u_rect.zw), 0).r; }\n"
    "#define PK_FETCH(q) vr(q)\n";

/* xBR's picture: the native pixels as texels */
static const char FS_UPX[] =
    "void main() {\n"
    "    vec2 n = (vec2(gl_FragCoord.xy) - 0.5) / float(u_scale) + 0.5 / float(u_scale);\n"
    "    ivec2 e = ivec2(floor(n));\n"
    "    uint te, tn; float wn;\n"
    "    pk_xbr(e, n - vec2(e), float(u_scale), te, tn, wn);\n"
    "    vec3 c = mix(vec3(uvec3(te, te >> 5, te >> 10) & 31u), vec3(uvec3(tn, tn >> 5, tn >> 10) & 31u), wn);\n"
    "    o_col = vec4(c * (32.0 / 1023.0), float(te >> 15));\n"
    "}\n";

/* a replacement's picture over the upload (composed over black), the
   semi-transparency bits VRAM's */
static const char FS_RUP[] =
    "uniform ivec4 u_ent;\n"    /* its atlas corner, k, layer */
    "void main() {\n"
    "    ivec2 hp = ivec2(gl_FragCoord.xy);\n"
    "    vec2 n = (vec2(hp) + 0.5) / float(u_scale) - vec2(u_rect.xy);\n"
    "    vec2 sz = vec2(u_rect.zw - u_rect.xy + 1) * float(u_ent.z);\n"
    "    vec2 ap = clamp(vec2(u_ent.xy) + n * float(u_ent.z), vec2(u_ent.xy) + 0.5, vec2(u_ent.xy) + sz - 0.5);\n"
    "    vec4 c = texture(u_repl, vec3(ap / vec2(textureSize(u_repl, 0).xy), float(u_ent.w)));\n"
    "    uint t = vr(hp / u_scale);\n"
    "    o_col = vec4(c.rgb * (31.0 * 32.0 / 1023.0), float(t >> 15));\n"
    "}\n";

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
static uint64_t clut_hash(GlPack *k, int cx, int cy, int d) {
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
static uint16_t rec_texel(const GlPack *k, const Rec *r, int d, int cx, int cy, int tx, int ty) {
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

static void rec_blocks_rebuild(GlPack *k) {
    memset(k->rec_blocks, 0, sizeof k->rec_blocks);
    for (int i = 0; i < k->nrec; i++) {
        const Rec *r = &k->recs[i];
        int bx0 = r->x / BLK, bx1 = (r->x + r->w - 1) / BLK;
        uint64_t m = (bx1 == 63 ? ~0ull : ((1ull << (bx1 + 1)) - 1)) & ~((1ull << bx0) - 1);
        for (int by = r->y / BLK; by <= (r->y + r->h - 1) / BLK; by++)
            k->rec_blocks[by] |= m;
    }
}

/* the records VRAM's x0..x1, y0..y1 (inside it) touches are gone */
static void rec_kill(GlPack *k, int x0, int y0, int x1, int y1) {
    int m = 0, gone = 0;
    for (int i = 0; i < k->nrec; i++) {
        const Rec *r = &k->recs[i];
        if (r->x <= x1 && x0 < r->x + r->w && r->y <= y1 && y0 < r->y + r->h) {
            gone = 1;
            continue;
        }
        k->recs[m++] = *r;
    }
    k->nrec = m;
    k->last = 0;
    if (gone)
        rec_blocks_rebuild(k);
}

static void vram_changed(GlPack *k, int x, int y, int w, int h) {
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

static const Rec *rec_find(GlPack *k, int x0, int y0, int x1, int y1) {
    if (k->last < k->nrec) {
        const Rec *r = &k->recs[k->last];
        if (x0 >= r->x && x1 < r->x + r->w && y0 >= r->y && y1 < r->y + r->h)
            return r;
    }
    for (int i = k->nrec - 1; i >= 0; i--) {
        const Rec *r = &k->recs[i];
        if (x0 >= r->x && x1 < r->x + r->w && y0 >= r->y && y1 < r->y + r->h) {
            k->last = i;
            return r;
        }
    }
    return NULL;
}

/* ------------------------------------------------------------------ */
/* the atlas */

static void atlas_alloc(GlPack *k, int layers) {
    GLuint t;
    glGenTextures(1, &t);
    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_2D_ARRAY, t);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, k->size, k->size, layers, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (k->atlas)
        glDeleteTextures(1, &k->atlas);
    k->atlas = t;
    k->layer_y = realloc(k->layer_y, (size_t)layers * sizeof *k->layer_y);
    for (int i = k->layers; i < layers; i++)
        k->layer_y[i] = 0;
    k->layers = layers;
    /* (the entries placed so far, again) */
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    for (int i = 0; i < k->nent; i++) {
        const Ent *e = &k->ents[i];
        if (e->placed)
            glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, e->ax, e->ay, e->layer, e->w * e->k, e->h * e->k, 1, GL_RGBA,
                            GL_UNSIGNED_BYTE, e->px);
    }
}

/* the entry in the atlas: 0 if it can't be */
static int place(PsxGl *gl, GlPack *k, Ent *e) {
    if (e->placed)
        return 1;
    int pw = e->w * e->k, ph = e->h * e->k;
    if (pw > k->size || ph > k->size)
        return 0;
    int si = -1;
    for (int i = 0; i < k->nshelf; i++) {
        Shelf *s = &k->shelves[i];
        if (s->h >= ph && s->h <= ph + ph / 2 + 16 && s->x + pw <= k->size) {
            si = i;
            break;
        }
    }
    if (si < 0) {
        int layer = -1;
        for (int l = 0; l < k->layers; l++)
            if (k->layer_y[l] + ph <= k->size) {
                layer = l;
                break;
            }
        if (layer < 0) {
            if (k->layers >= k->max_layers)
                return 0;
            /* (queued triangles keep their places: everything is put back) */
            psxgl_flush(gl);
            layer = k->layers;
            atlas_alloc(k, k->layers * 2 > k->max_layers ? k->max_layers : k->layers * 2);
        }
        if (k->nshelf == k->cap_shelf) {
            k->cap_shelf = k->cap_shelf ? 2 * k->cap_shelf : 32;
            k->shelves = realloc(k->shelves, (size_t)k->cap_shelf * sizeof *k->shelves);
        }
        si = k->nshelf++;
        k->shelves[si] = (Shelf){layer, k->layer_y[layer], ph, 0};
        k->layer_y[layer] += ph;
    }
    Shelf *s = &k->shelves[si];
    e->layer = s->layer, e->ax = s->x, e->ay = s->y;
    s->x += pw;
    e->placed = 1;
    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_2D_ARRAY, k->atlas);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, e->ax, e->ay, e->layer, pw, ph, 1, GL_RGBA, GL_UNSIGNED_BYTE, e->px);
    gl->st.pack_textures++;
    return 1;
}

/* the entry for name (the host's replacement, w x h texels): its index,
   or -1 */
static int ent_for(GlPack *k, const char *name, int w, int h) {
    for (int i = 0; i < k->nent; i++)
        if (!strcmp(k->ents[i].name, name))
            return k->ents[i].w == w && k->ents[i].h == h ? i : -1;
    int kk = 0;
    const uint8_t *src = k->host.find ? k->host.find(k->host.ctx, name, w, h, &kk) : NULL;
    if (!src || kk < 1)
        return -1;
    /* too large for the atlas: fewer pixels a texel (an average of each
       box of the original's) */
    int k2 = kk;
    while (k2 > 1 && (w * k2 > k->size || h * k2 > k->size))
        k2--;
    if (w * k2 > k->size || h * k2 > k->size)
        return -1;
    int pw = w * k2, ph = h * k2, sw = w * kk;
    uint8_t *px = malloc((size_t)pw * ph * 4);
    uint8_t *clear = calloc((size_t)w * h, 1);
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
    uint32_t *sat = calloc((size_t)(w + 1) * (h + 1), 4);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            sat[(size_t)(y + 1) * (w + 1) + x + 1] = clear[(size_t)y * w + x] + sat[(size_t)y * (w + 1) + x + 1] +
                                                     sat[(size_t)(y + 1) * (w + 1) + x] - sat[(size_t)y * (w + 1) + x];
    free(clear);
    if (k->nent == k->cap_ent) {
        k->cap_ent = k->cap_ent ? 2 * k->cap_ent : 64;
        k->ents = realloc(k->ents, (size_t)k->cap_ent * sizeof *k->ents);
    }
    Ent *e = &k->ents[k->nent];
    memset(e, 0, sizeof *e);
    snprintf(e->name, sizeof e->name, "%s", name);
    e->w = w, e->h = h, e->k = k2, e->px = px, e->sat = sat;
    return k->nent++;
}

/* the replacement and semi-transparency rule for a record seen at depth d
   through a CLUT (its hash ch): the cache's slot */
static const Slot *lookup(GlPack *k, const Rec *r, int d, int cx, int cy, uint64_t ch) {
    uint64_t key = mix64(r->hash ^ mix64(ch + (uint64_t)d * 0x9E3779B97F4A7C15ull)) | 1;
    unsigned i = (unsigned)key & (CACHE_SLOTS - 1);
    for (int n = 0; n < CACHE_SLOTS; n++, i = (i + 1) & (CACHE_SLOTS - 1)) {
        Slot *s = &k->slots[i];
        if (s->key == key)
            return s;
        if (s->key)
            continue;
        int sh = d == 0 ? 2 : d == 1 ? 1 : 0;
        int tw = r->w << sh, th = r->h;
        char name[NAME_LEN];
        name_of(name, d, r->hash, 1, ch);
        int e = ent_for(k, name, tw, th);
        if (e < 0 && d < 2) {
            name_of(name, d, r->hash, 0, 0);
            e = ent_for(k, name, tw, th);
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
        s->key = key;
        s->ent = e;
        s->stp = set && clear ? 0 : set ? 1 : 2;
        return s;
    }
    /* (full: start again) */
    memset(k->slots, 0, sizeof k->slots);
    return lookup(k, r, d, cx, cy, ch);
}

/* ------------------------------------------------------------------ */
/* --dump-textures */

static Dump *dump_get(GlPack *k, const char *name, int w, int h) {
    for (int i = k->ndump - 1; i >= 0; i--)
        if (!strcmp(k->dumps[i].name, name))
            return k->dumps[i].w == w && k->dumps[i].h == h ? &k->dumps[i] : NULL;
    if (k->ndump == k->cap_dump) {
        k->cap_dump = k->cap_dump ? 2 * k->cap_dump : 64;
        k->dumps = realloc(k->dumps, (size_t)k->cap_dump * sizeof *k->dumps);
    }
    Dump *dp = &k->dumps[k->ndump++];
    memset(dp, 0, sizeof *dp);
    snprintf(dp->name, sizeof dp->name, "%s", name);
    dp->w = w, dp->h = h;
    dp->rgba = calloc((size_t)w * h, 4);
    return dp;
}

/* the texels x0..x1, y0..y1 of record r (depth d, through the CLUT) into
   the dump; overwrite: again if seen before (the any-CLUT image) */
static void dump_box(GlPack *k, Dump *dp, const Rec *r, int d, int cx, int cy, int x0, int y0, int x1, int y1,
                     int overwrite) {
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
            if (overwrite || memcmp(o, c, 4)) {
                memcpy(o, c, 4);
                dp->dirty = 1;
            }
        }
}

void psxgl_pack_dump(PsxGl *gl) {
    GlPack *k = gl->pack;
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

/* ------------------------------------------------------------------ */
/* the hooks */

/* a quad square to the screen, u along x and v along y, not the 3D
   world's: its texels' range (the texel at the right and bottom edges is
   never drawn) into uvb */
static int quad_2d(const PsxPrim *p, uint8_t uvb[4]) {
    const PsxVertex *v = p->v;
    if (p->nverts != 4 || !(p->flags & PSXPRIM_TEXTURED) || p->st.tw_mask_x || p->st.tw_mask_y)
        return 0;
    if (v[0].y != v[1].y || v[2].y != v[3].y || v[0].x != v[2].x || v[1].x != v[3].x || v[0].x == v[1].x ||
        v[0].y == v[2].y)
        return 0;
    if (v[0].v != v[1].v || v[2].v != v[3].v || v[0].u != v[2].u || v[1].u != v[3].u)
        return 0;
    const PsxGlPrecise *pr = psxhint_find(p->hint, PSXGL_PRECISE_MAGIC);
    if (pr && pr->world)
        return 0;
    int ul = v[0].x < v[1].x ? v[0].u : v[1].u, ur = v[0].x < v[1].x ? v[1].u : v[0].u;
    int vt = v[0].y < v[2].y ? v[0].v : v[2].v, vb = v[0].y < v[2].y ? v[2].v : v[0].v;
    int u0 = ul, u1 = ul, v0 = vt, v1 = vt;
    if (ur > ul)
        u1 = ur - 1;
    else if (ur < ul)
        u0 = ur + 1;
    if (vb > vt)
        v1 = vb - 1;
    else if (vb < vt)
        v0 = vb + 1;
    uvb[0] = (uint8_t)u0, uvb[1] = (uint8_t)u1, uvb[2] = (uint8_t)v0, uvb[3] = (uint8_t)v1;
    return 1;
}

int psxgl__pack_prim(PsxGl *gl, const PsxPrim *p, int umin, int umax, int vmin, int vmax, GlExtra *ex) {
    GlPack *k = gl->pack;
    memset(ex, 0, sizeof *ex);
    if (!k)
        return 0;
    if (gl->scale > 1 && k->filter2d != PSXGL_2D_NEAREST && quad_2d(p, ex->uvb)) {
        ex->ef = k->filter2d == PSXGL_2D_XBR ? EF_XBR : EF_SHARP;
        gl->st.tris_2d += 2;
    }
    if (!k->on || !(p->flags & PSXPRIM_TEXTURED) || p->st.tw_mask_x || p->st.tw_mask_y)
        return ex->ef != 0;
    const PsxDrawState *st = &p->st;
    int d = st->tex_depth >= 2 ? 2 : st->tex_depth, sh = d == 0 ? 2 : d == 1 ? 1 : 0;
    int x0 = st->tpage_x + (umin >> sh), x1 = st->tpage_x + (umax >> sh);
    int y0 = st->tpage_y + vmin, y1 = st->tpage_y + vmax;
    if (x1 >= VW || y1 >= VH)
        return ex->ef != 0;
    const Rec *r = rec_find(k, x0, y0, x1, y1);
    if (!r)
        return ex->ef != 0;
    uint64_t ch = d < 2 ? clut_hash(k, st->clut_x, st->clut_y, d) : 0;
    int ox = (st->tpage_x - r->x) << sh, oy = st->tpage_y - r->y;
    if (k->dump) {
        char name[NAME_LEN];
        int tw = r->w << sh;
        name_of(name, d, r->hash, 1, ch);
        Dump *dp = dump_get(k, name, tw, r->h);
        if (dp)
            dump_box(k, dp, r, d, st->clut_x, st->clut_y, umin + ox, vmin + oy, umax + ox, vmax + oy, 0);
        if (d < 2) {
            name_of(name, d, r->hash, 0, 0);
            dp = dump_get(k, name, tw, r->h);
            if (dp)
                dump_box(k, dp, r, d, st->clut_x, st->clut_y, umin + ox, vmin + oy, umax + ox, vmax + oy, 1);
        }
    }
    if (!k->replace || gl->scale == 1)
        return ex->ef != 0;
    const Slot *s = lookup(k, r, d, st->clut_x, st->clut_y, ch);
    if (s->ent < 0)
        return ex->ef != 0;
    Ent *e = &k->ents[s->ent];
    if (!place(gl, k, e))
        return ex->ef != 0;
    ex->ef |= EF_REPL;
    /* the polygon's texels (it samples nothing past them, as on the GPU):
       part-covered pixels, blended, when one of them is part-transparent */
    int bx0 = umin + ox, by0 = vmin + oy, bx1 = umax + ox + 1, by1 = vmax + oy + 1;
    size_t W = (size_t)e->w + 1;
    ex->semi = e->sat[by1 * W + bx1] - e->sat[by0 * W + bx1] - e->sat[by1 * W + bx0] + e->sat[by0 * W + bx0] != 0;
    ex->rb[0] = e->ax + ox * e->k, ex->rb[1] = e->ay + oy * e->k;
    ex->rbox[0] = (uint16_t)(e->ax + bx0 * e->k), ex->rbox[1] = (uint16_t)(e->ay + by0 * e->k);
    ex->rbox[2] = (uint16_t)(e->ax + bx1 * e->k - 1), ex->rbox[3] = (uint16_t)(e->ay + by1 * e->k - 1);
    ex->rk[0] = (uint8_t)e->k, ex->rk[1] = (uint8_t)e->layer, ex->rk[2] = s->stp, ex->rk[3] = (uint8_t)ex->semi;
    return 1;
}

void psxgl__pack_upload(PsxGl *gl, int x, int y, int w, int h, const uint16_t *data) {
    GlPack *k = gl->pack;
    if (!k)
        return;
    k->up_ent = -1;
    if (!k->on)
        return;
    /* the shadow, and the records it ends */
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
            k->shadow[(size_t)((y + j) & (VH - 1)) * VW + ((x + i) & (VW - 1))] = data[(size_t)j * w + i];
    vram_changed(k, x, y, w, h);
    if ((x & (VW - 1)) + w > VW || (y & (VH - 1)) + h > VH || w < 4 || h < 4)
        return;
    x &= VW - 1, y &= VH - 1;
    uint64_t hs = fnv_seed(w, h);
    for (size_t i = 0; i < (size_t)w * h; i++)
        hs = fnv_half(hs, data[i]);
    if (k->nrec == MAX_RECS)
        memmove(&k->recs[0], &k->recs[1], (MAX_RECS - 1) * sizeof k->recs[0]), k->nrec--;
    k->recs[k->nrec++] = (Rec){x, y, w, h, hs};
    rec_blocks_rebuild(k);
    const Rec *r = &k->recs[k->nrec - 1];
    /* a picture put straight into a display area: t15 */
    int shown = 0, dw, dh;
    psxgpu_display_size(&gl->disp, &dw, &dh);
    if (gl->disp.x != k->disp_x[0] || gl->disp.y != k->disp_y[0]) {
        k->disp_x[1] = k->disp_x[0], k->disp_y[1] = k->disp_y[0];
        k->disp_x[0] = gl->disp.x, k->disp_y[0] = gl->disp.y;
    }
    for (int i = 0; i < 2; i++)
        if (x >= k->disp_x[i] && x + w <= k->disp_x[i] + dw && y >= k->disp_y[i] && y + h <= k->disp_y[i] + dh)
            shown = 1;
    if (k->dump && shown && w >= 64 && h >= 64) {
        char name[NAME_LEN];
        name_of(name, 2, hs, 0, 0);
        Dump *dp = dump_get(k, name, w, h);
        if (dp)
            dump_box(k, dp, r, 2, 0, 0, 0, 0, w - 1, h - 1, 0);
    }
    if (k->replace && gl->scale > 1 && w >= 16 && h >= 16) {
        const Slot *s = lookup(k, r, 2, 0, 0, 0);
        if (s->ent >= 0 && place(gl, k, &k->ents[s->ent])) {
            k->up_ent = s->ent;
            k->up_x = x, k->up_y = y, k->up_w = w, k->up_h = h;
        }
    }
}

void psxgl__pack_vram(PsxGl *gl, int x, int y, int w, int h) {
    GlPack *k = gl->pack;
    if (!k || !k->on)
        return;
    vram_changed(k, x, y, w, h);
}

void psxgl__pack_drawn(PsxGl *gl, int x0, int y0, int x1, int y1) {
    GlPack *k = gl->pack;
    if (!k || !k->nrec)
        return;
    int bx0 = x0 / BLK, bx1 = x1 / BLK;
    uint64_t m = (bx1 == 63 ? ~0ull : ((1ull << (bx1 + 1)) - 1)) & ~((1ull << bx0) - 1);
    for (int by = y0 / BLK; by <= y1 / BLK; by++)
        if (k->rec_blocks[by] & m) {
            /* (drawn into: what it holds is no longer the upload's) */
            rec_kill(k, x0, y0, x1, y1);
            return;
        }
}

/* a quad over VRAM's x, y, w, h in the target with prog */
static void up_quad(PsxGl *gl, GLuint prog, int x, int y, int w, int h, int rx0, int ry0, int rx1, int ry1) {
    static Quads q;
    glBindFramebuffer(GL_FRAMEBUFFER, gl->ms_fbo ? gl->ms_fbo : gl->hi_fbo);
    glViewport(0, 0, gl->hw, gl->hh);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glUseProgram(prog);
    psxgl__set_vsize(prog, VW, VH);
    glUniform1i(glGetUniformLocation(prog, "u_scale"), gl->scale);
    glUniform4i(glGetUniformLocation(prog, "u_rect"), rx0, ry0, rx1, ry1);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, gl->vram_tex);
    psxgl__pack_bind(gl);
    psxgl__quad_add(&q, (float)x, (float)y, (float)(x + w), (float)(y + h));
    psxgl__quads_draw(gl, &q);
    if (gl->ms_fbo)
        gl->ms_dirty = 1;
}

int psxgl__pack_up(PsxGl *gl, int x, int y, int w, int h) {
    GlPack *k = gl->pack;
    if (!k || gl->scale == 1)
        return 0;
    if (k->up_ent >= 0 && x == k->up_x && y == k->up_y && w == k->up_w && h == k->up_h && k->prog_rup) {
        const Ent *e = &k->ents[k->up_ent];
        glUseProgram(k->prog_rup);
        glUniform4i(glGetUniformLocation(k->prog_rup, "u_ent"), e->ax, e->ay, e->k, e->layer);
        up_quad(gl, k->prog_rup, x, y, w, h, x, y, x + w - 1, y + h - 1);
        gl->st.pack_uploads++;
        return 1;
    }
    if (k->filter2d == PSXGL_2D_XBR && k->prog_upx) {
        up_quad(gl, k->prog_upx, x, y, w, h, x, y, x + w - 1, y + h - 1);
        return 1;
    }
    return 0;
}

void psxgl__pack_bind(PsxGl *gl) {
    GlPack *k = gl->pack;
    if (!k)
        return;
    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_2D_ARRAY, k->atlas ? k->atlas : k->dummy);
}

/* ------------------------------------------------------------------ */

int psxgl__pack_create(PsxGl *gl) {
    GlPack *k = calloc(1, sizeof *k);
    if (!k)
        return 0;
    gl->pack = k;
    k->up_ent = -1;
    k->filter2d = PSXGL_2D_NEAREST;
    GLint mt = 0, ml = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &mt);
    glGetIntegerv(GL_MAX_ARRAY_TEXTURE_LAYERS, &ml);
    k->size = mt >= 2048 ? 2048 : mt;
    k->max_layers = ml > 64 ? 64 : ml < 1 ? 1 : ml;
    /* (a sampler of the draw program's always has a texture) */
    glGenTextures(1, &k->dummy);
    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_2D_ARRAY, k->dummy);
    uint8_t z[4] = {0, 0, 0, 0};
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, 1, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, z);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    const char *upx[3] = {FS_UP_HEAD, XBR_GLSL, FS_UPX};
    const char *rup[2] = {FS_UP_HEAD, FS_RUP};
    k->prog_upx = psxgl__link_parts(gl, psxgl__vs_quad, upx, 3);
    k->prog_rup = psxgl__link_parts(gl, psxgl__vs_quad, rup, 2);
    GLuint progs[2] = {k->prog_upx, k->prog_rup};
    for (int i = 0; i < 2; i++)
        if (progs[i]) {
            glUseProgram(progs[i]);
            glUniform1i(glGetUniformLocation(progs[i], "u_vram"), 0);
            glUniform1i(glGetUniformLocation(progs[i], "u_repl"), 4);
        }
    return 1;
}

void psxgl__pack_free(PsxGl *gl) {
    GlPack *k = gl->pack;
    if (!k)
        return;
    for (int i = 0; i < k->nent; i++) {
        free(k->ents[i].px);
        free(k->ents[i].sat);
    }
    for (int i = 0; i < k->ndump; i++)
        free(k->dumps[i].rgba);
    free(k->ents);
    free(k->dumps);
    free(k->shelves);
    free(k->layer_y);
    free(k->shadow);
    if (k->atlas)
        glDeleteTextures(1, &k->atlas);
    if (k->dummy)
        glDeleteTextures(1, &k->dummy);
    if (k->prog_upx)
        glDeleteProgram(k->prog_upx);
    if (k->prog_rup)
        glDeleteProgram(k->prog_rup);
    free(k);
    gl->pack = NULL;
}

void psxgl_pack_set(PsxGl *gl, const PsxGlPackHost *host, int replace, int dump) {
    GlPack *k = gl->pack;
    if (!k)
        return;
    psxgl_flush(gl);
    if (host)
        k->host = *host;
    k->replace = replace && host && host->find;
    k->dump = dump && host && host->dump;
    int on = k->replace || k->dump;
    if (on && !k->shadow) {
        /* (VRAM as it is now: what the uploads so far left, read back) */
        k->shadow = calloc((size_t)VW * VH, 2);
        if (!k->shadow)
            return;
        PsxRenderer r = psxgl_renderer(gl);
        r.vram_read(gl, 0, 0, VW, VH, k->shadow);
    }
    if (on && !k->atlas)
        atlas_alloc(k, 1);
    k->on = on;
    k->gen++;
    memset(k->slots, 0, sizeof k->slots);
}

void psxgl_set_2d_filter(PsxGl *gl, int filter) {
    if (!gl->pack)
        return;
    psxgl_flush(gl);
    gl->pack->filter2d = filter;
}

/* the draw program's pieces, in order, between gpu_gl.c's head and main */
const char *const psxgl__fs_pack[2] = {FS_PACK_DRAW, XBR_GLSL};
