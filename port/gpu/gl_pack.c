/* FutureTankSR: resource packs and the 2D art's filter for the GL renderer
 * (gpu_gl.h, port/gpu/README.md "Resource packs", docs/PORT.md "Resource
 * packs").
 *
 * Textures by content (texpack.c: the records, names, entries, the CLUT
 * relations' gains, --dump-textures).  A textured polygon whose texels lie
 * in one record samples that record's replacement, if the pack has one:
 * the polygon's (u, v) is the record's texel (u + ox, v + oy), ox, oy the
 * texture page's corner in the record, so a primitive that samples a
 * sub-rectangle of a texture page samples that part of the page's
 * replacement.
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
 * from it instead of S x S from its texels.  An any-CLUT replacement under
 * another CLUT than its reference image's is drawn through the relation
 * (a row of a small texture: the gain, both images' places).
 *
 * At scale 1 a replacement stands in for its texels as in the software
 * renderer (gpu_soft.c): each texel is the average of its k x k pixels
 * (texpack.c's psxpack_avg, an entry of its own), sampled at the GPU's own
 * texel, its alpha cut at half; an upload's picture is drawn from the
 * averages too.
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

#include "texpack.h"

#define REL_ROWS 2048              /* the CLUT relations' rows (any-CLUT replacements with a reference image) */
#define REL_W 2                    /* a row: the gain and the reference's layer, the two entries' atlas corners */

typedef struct {
    int layer, y, h, x;
} Shelf;

struct GlPack {
    PsxPack *c;                    /* the records, names and entries (texpack.c) */
    int filter2d;
    GLuint atlas, dummy;
    GLuint rel_tex, rel_dummy;     /* the CLUT relations (RGBA32F, REL_W x REL_ROWS) */
    int nrel;
    int size, layers, max_layers;
    int *layer_y;                  /* each layer's next free row for a new shelf */
    Shelf *shelves;
    int nshelf, cap_shelf;
    GLuint prog_rup, prog_upx;
    int up_ent;                    /* the upload in progress: its replacement (or -1) */
    int up_x, up_y, up_w, up_h;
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
    "}\n"
    /* an any-CLUT replacement under a CLUT that draws its texels otherwise
       than its reference image (rel_make): each of the four replacement's
       pixels around the sample is mapped as the texel under it changed,
       the GPU's texel now plus the gain times the replacement's difference
       from the reference (the texel transparent now: transparent; opaque
       now where the reference's is transparent: the texel), then blended as
       the bilinear filter would; the colour (5-bit units) and coverage.
       The relation's row: the gain and the reference's layer, the
       replacement's atlas corner and the reference's. */
    "uniform highp sampler2D u_rel;\n"
    "vec4 pk_repl_rel(vec2 uvc) {\n"
    "    int row = int(v_rk.w >> 1u) - 1, kk = int(v_rk.x);\n"
    "    vec4 r0 = texelFetch(u_rel, ivec2(0, row), 0), r1 = texelFetch(u_rel, ivec2(1, row), 0);\n"
    "    ivec2 eo = ivec2(r1.xy), ro = ivec2(r1.zw);\n"
    "    vec2 ap = vec2(v_rb) + uvc * float(kk);\n"
    "    ap = clamp(ap, vec2(v_rbox.xy) + 0.5, vec2(v_rbox.zw) + 0.5) - 0.5;\n"
    "    ivec2 p0 = ivec2(floor(ap));\n"
    "    vec2 fr = ap - vec2(p0);\n"
    "    vec4 acc = vec4(0.0);\n"
    "    for (int j = 0; j < 4; j++) {\n"
    "        ivec2 o = ivec2(j & 1, j >> 1);\n"
    "        ivec2 p = clamp(p0 + o, ivec2(v_rbox.xy), ivec2(v_rbox.zw));\n"
    "        float w = (o.x == 1 ? fr.x : 1.0 - fr.x) * (o.y == 1 ? fr.y : 1.0 - fr.y);\n"
    "        vec4 c = texelFetch(u_repl, ivec3(p, int(v_rk.y)), 0);\n"
    "        uvec2 t = uvec2((p - v_rb) / kk);\n"
    "        uint cu = texel(t.x, t.y);\n"
    "        vec4 rf = texelFetch(u_repl, ivec3(ro + (p - eo) / kk, int(r0.a)), 0);\n"
    "        float a = cu == 0u ? 0.0 : rf.a < 0.5 ? 1.0 : c.a;\n"
    "        vec3 m = rgb5(cu);\n"
    "        if (rf.a >= 0.5 && c.a > 0.0) m += r0.rgb * (c.rgb / c.a - rf.rgb) * 31.0;\n"
    "        acc += vec4(clamp(m, 0.0, 31.0) * a, a) * w;\n"
    "    }\n"
    "    return vec4(acc.a > 0.0 ? acc.rgb / acc.a : vec3(0.0), acc.a);\n"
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
    "    o_col = vec4(floor(c * 32.0 + 0.5) / 1023.0, float(te >> 15));\n"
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
    "    o_col = vec4(floor(c.rgb * (31.0 * 32.0) + 0.5) / 1023.0, float(t >> 15));\n"
    "}\n";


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
    const PsxPackEnt *e;
    for (int i = 0; (e = psxpack_ent(k->c, i)) != NULL; i++) {
        if (e->placed)
            glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, e->ax, e->ay, e->layer, e->w * e->k, e->h * e->k, 1, GL_RGBA,
                            GL_UNSIGNED_BYTE, e->px);
    }
}

/* the entry in the atlas: 0 if it can't be */
static int place(PsxGl *gl, GlPack *k, PsxPackEnt *e) {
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
    if (!strstr(e->name, ".ref") && !strstr(e->name, "@1")) /* (not a reference image or averages) */
        gl->st.pack_textures++;
    return 1;
}


/* ------------------------------------------------------------------ */
/* CLUT relations (texpack.c's rel_gain): the slot's row, its gain and both
   entries' atlas places, made the first time a polygon draws it */

static void rel_alloc(GlPack *k) {
    glGenTextures(1, &k->rel_tex);
    glActiveTexture(GL_TEXTURE5);
    glBindTexture(GL_TEXTURE_2D, k->rel_tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, REL_W, REL_ROWS, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

/* slot s's relation for entry ei (the replacement, or its averages at
   scale 1): its row + 1, or 0 when the polygon draws the replacement as
   it is (no room) */
static int rel_row(PsxGl *gl, GlPack *k, PsxPackSlot *s, int ei, int scale1) {
    if (s->rel_row && s->rel_scale1 == scale1)
        return s->rel_row;
    PsxPackEnt *e = psxpack_ent(k->c, ei);
    PsxPackEnt *re = e ? psxpack_ent(k->c, e->refent) : NULL;
    /* (both in the atlas: the row holds their places, which never move) */
    if (!re || !place(gl, k, e) || !place(gl, k, re))
        return 0;
    if (!k->rel_tex)
        rel_alloc(k);
    if (k->nrel == REL_ROWS) {
        /* (full: what is queued is drawn first, then every row is free) */
        psxgl_flush(gl);
        k->nrel = 0;
        psxpack_rel_rows_reset(k->c);
    }
    float row[REL_W][4] = {{s->gain, s->gain, s->gain, (float)re->layer},
                           {(float)e->ax, (float)e->ay, (float)re->ax, (float)re->ay}};
    glActiveTexture(GL_TEXTURE5);
    glBindTexture(GL_TEXTURE_2D, k->rel_tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, k->nrel, REL_W, 1, GL_RGBA, GL_FLOAT, row);
    gl->st.pack_rels++;
    s->rel_row = (uint16_t)++k->nrel;
    s->rel_scale1 = (uint8_t)scale1;
    return s->rel_row;
}

void psxgl_pack_dump(PsxGl *gl) {
    if (gl->pack)
        psxpack_dump(gl->pack->c);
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
    if (!psxpack_on(k->c) || !(p->flags & PSXPRIM_TEXTURED))
        return ex->ef != 0;
    PsxPackHit hit;
    if (!psxpack_find(k->c, &p->st, umin, umax, vmin, vmax, &hit, gl->st.pack_unnamed))
        return ex->ef != 0;
    PsxPackSlot *s = hit.slot;
    int scale1 = gl->scale == 1;
    int ei = scale1 ? psxpack_avg(k->c, s->ent) : s->ent;
    PsxPackEnt *e = psxpack_ent(k->c, ei);
    if (!e || !place(gl, k, e))
        return ex->ef != 0;
    int rel = s->rel ? rel_row(gl, k, s, ei, scale1) : 0;
    ex->ef |= EF_REPL;
    /* the polygon's texels (it samples nothing past them, as on the GPU):
       part-covered pixels, blended, when one of them is part-transparent
       (above scale 1) */
    int ox = hit.ox, oy = hit.oy;
    int bx0 = umin + ox, by0 = vmin + oy, bx1 = umax + ox + 1, by1 = vmax + oy + 1;
    size_t W = (size_t)e->w + 1;
    ex->semi = !scale1 && e->sat[by1 * W + bx1] - e->sat[by0 * W + bx1] - e->sat[by1 * W + bx0] + e->sat[by0 * W + bx0] != 0;
    ex->rb[0] = e->ax + ox * e->k, ex->rb[1] = e->ay + oy * e->k;
    ex->rbox[0] = (uint16_t)(e->ax + bx0 * e->k), ex->rbox[1] = (uint16_t)(e->ay + by0 * e->k);
    ex->rbox[2] = (uint16_t)(e->ax + bx1 * e->k - 1), ex->rbox[3] = (uint16_t)(e->ay + by1 * e->k - 1);
    ex->rk[0] = (uint16_t)e->k, ex->rk[1] = (uint16_t)e->layer, ex->rk[2] = s->stp;
    ex->rk[3] = (uint16_t)(ex->semi | rel << 1);
    return 1;
}

void psxgl__pack_upload(PsxGl *gl, int x, int y, int w, int h, const uint16_t *data) {
    GlPack *k = gl->pack;
    if (!k)
        return;
    k->up_ent = -1;
    if (!psxpack_on(k->c))
        return;
    int ent = -1;
    psxpack_upload(k->c, x, y, w, h, data, &gl->disp, &ent);
    if (ent >= 0 && gl->scale == 1)
        ent = psxpack_avg(k->c, ent);
    PsxPackEnt *e = psxpack_ent(k->c, ent);
    if (e && place(gl, k, e)) {
        k->up_ent = ent;
        k->up_x = x & (VW - 1), k->up_y = y & (VH - 1), k->up_w = w, k->up_h = h;
    }
}

void psxgl__pack_vram(PsxGl *gl, int x, int y, int w, int h) {
    if (gl->pack)
        psxpack_vram(gl->pack->c, x, y, w, h);
}

void psxgl__pack_drawn(PsxGl *gl, int x0, int y0, int x1, int y1) {
    if (gl->pack)
        psxpack_drawn(gl->pack->c, x0, y0, x1, y1);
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
    if (!k)
        return 0;
    if (k->up_ent >= 0 && x == k->up_x && y == k->up_y && w == k->up_w && h == k->up_h && k->prog_rup) {
        const PsxPackEnt *e = psxpack_ent(k->c, k->up_ent);
        glUseProgram(k->prog_rup);
        glUniform4i(glGetUniformLocation(k->prog_rup, "u_ent"), e->ax, e->ay, e->k, e->layer);
        up_quad(gl, k->prog_rup, x, y, w, h, x, y, x + w - 1, y + h - 1);
        gl->st.pack_uploads++;
        return 1;
    }
    if (gl->scale > 1 && k->filter2d == PSXGL_2D_XBR && k->prog_upx) {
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
    glActiveTexture(GL_TEXTURE5);
    glBindTexture(GL_TEXTURE_2D, k->rel_tex ? k->rel_tex : k->rel_dummy);
}

/* ------------------------------------------------------------------ */

int psxgl__pack_create(PsxGl *gl) {
    GlPack *k = calloc(1, sizeof *k);
    if (!k)
        return 0;
    k->c = psxpack_new();
    if (!k->c) {
        free(k);
        return 0;
    }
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
    glGenTextures(1, &k->rel_dummy);
    glActiveTexture(GL_TEXTURE5);
    glBindTexture(GL_TEXTURE_2D, k->rel_dummy);
    float zf[4] = {0, 0, 0, 0};
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, 1, 1, 0, GL_RGBA, GL_FLOAT, zf);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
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
    psxpack_free(k->c);
    free(k->shelves);
    free(k->layer_y);
    if (k->atlas)
        glDeleteTextures(1, &k->atlas);
    if (k->dummy)
        glDeleteTextures(1, &k->dummy);
    if (k->rel_tex)
        glDeleteTextures(1, &k->rel_tex);
    if (k->rel_dummy)
        glDeleteTextures(1, &k->rel_dummy);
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
    uint16_t *vram = NULL;
    if ((replace || dump) && !psxpack_on(k->c)) {
        /* (VRAM as it is now: what the uploads so far left, read back) */
        vram = calloc((size_t)VW * VH, 2);
        if (!vram)
            return;
        PsxRenderer r = psxgl_renderer(gl);
        r.vram_read(gl, 0, 0, VW, VH, vram);
    }
    psxpack_set(k->c, host, replace, dump, vram, k->size);
    free(vram);
    if (psxpack_on(k->c) && !k->atlas)
        atlas_alloc(k, 1);
}

void psxgl_set_2d_filter(PsxGl *gl, int filter) {
    if (!gl->pack)
        return;
    psxgl_flush(gl);
    gl->pack->filter2d = filter;
}

/* the draw program's pieces, in order, between gpu_gl.c's head and main */
const char *const psxgl__fs_pack[2] = {FS_PACK_DRAW, XBR_GLSL};
