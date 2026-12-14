/* FutureTankSR: the accelerated renderer (gpu_gl.h), OpenGL 3.3 core and
 * OpenGL ES 3.0 / WebGL 2 from the same code and GLSL.
 *
 * The images (port/gpu/README.md, "The GL renderer"):
 *  - vram: 1024x512 R16UI, VRAM at native resolution, what the shaders take
 *    texels and CLUTs from (texelFetch: 4-bit and 8-bit texels through the
 *    CLUT, 15-bit direct, the texture window applied first);
 *  - hi: (1024 S)x(512 S) RGB10_A2, the drawing target at scale S, standing
 *    for all of VRAM: a 5-bit component c is stored as 32 c (of 1023), the
 *    mask bit as alpha.  With --msaa the primitives go to a multisampled
 *    renderbuffer of that size, resolved into hi when hi is read.
 * hi is always current.  vram is current except in the 16x16 blocks drawn
 * since they were last brought down (`dirty`); a primitive whose texels or
 * CLUT lie in a dirty block, a VRAM-to-CPU or VRAM-to-VRAM transfer first
 * brings those blocks down (each native pixel from the target's sample at
 * its top-left corner, the point the GPU samples it at).  Transfers to
 * VRAM and fills write both images.
 *
 * Coordinates: native (x, y) is the target's window point (S x + 0.5,
 * S y + 0.5), VRAM's row 0 at the bottom of GL's window (the target is
 * VRAM upside down to GL, and the right way up to texelFetch).  So at scale
 * 1 GL's pixel centres are the GPU's sample points, the pixels' top-left
 * corners, and the edges' tie rule decides the rest (port/gpu/README.md
 * has what that gives).
 *
 * Colours and texture coordinates are not GL's interpolation: each
 * triangle carries its plane, as the software renderer computes it (the
 * "core" vertex, gradients with 12 fraction bits), and the fragment shader
 * evaluates it at its native point: at scale 1 in the same 32-bit integer
 * arithmetic as gpu_soft.c, above it in floating point at the sub-pixel's
 * point.
 *
 * Semi-transparency is blended in the shader.  A textured pixel is
 * semi-transparent only when its texel has bit 15, so every batch is drawn
 * twice: first the opaque pixels without blending, then (when the batch
 * has semi-transparent primitives) the semi-transparent ones, each against
 * a copy of the target's box of those primitives taken after the first
 * pass, by the GPU's equations in 5-bit integers.  A batch never holds a
 * primitive that overlaps an earlier semi-transparent one, so no pixel of
 * the second pass is written twice and the passes keep the GPU's order.
 * The mask bit's check (E6 bit 1) is blending by the target's alpha in the
 * first pass and a discard in the second; the game never sets it.
 */
#include "prof.h"
#include "gpu_gl_int.h"
#include "gl_text.h"

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* vertex flags (GlVtx.c1[1]) */
enum {
    VF_TEXTURED = 1 << 0,
    VF_RAW = 1 << 1,
    VF_SEMI = 1 << 2,
    VF_DITHER = 1 << 3,
    VF_MASKSET = 1 << 4,
    VF_SNAP = 1 << 5,             /* the plane at the native pixel (rectangles, exact lines) */
    VF_GLYPH = 1 << 6,            /* --hd-text: coverage from the atlas (gl_text.c), the ink texel tw[0..1], shadow tw[2..3] */
    VF_AA = 1 << 7,               /* --hd-hud: coverage from the shape's edges (aa_shape: pu, pv, pw and rb, rbox) */
};

/* ------------------------------------------------------------------ */
/* the shaders: GLSL 3.30 core and GLSL ES 3.00 alike (the version line
   and precisions are prepended) */

static const char *VS_DRAW =
    "layout(location = 0) in vec4 a_pos;\n" /* (z: the drawing order; w: the corner's slot in the moves + 1) */
    "layout(location = 1) in vec2 a_core;\n"
    "layout(location = 2) in uvec4 a_c0;\n"
    "layout(location = 3) in uvec4 a_c1;\n"
    "layout(location = 4) in ivec4 a_dx;\n"
    "layout(location = 5) in ivec4 a_dy;\n"
    "layout(location = 6) in ivec2 a_db;\n"
    "layout(location = 7) in uvec4 a_tex;\n"
    "layout(location = 8) in uvec4 a_tw;\n"
    "layout(location = 9) in vec3 a_pu;\n"
    "layout(location = 10) in vec3 a_pv;\n"
    "layout(location = 11) in vec3 a_pw;\n"
    "layout(location = 12) in uvec4 a_uvb;\n"
    "layout(location = 13) in ivec2 a_rb;\n"
    "layout(location = 14) in uvec4 a_rbox;\n"
    "layout(location = 15) in uvec4 a_rk;\n"
    "uniform float u_vscale;\n"
    "uniform vec2 u_size;\n"
    "uniform int u_move;\n"    /* a kept frame drawn again (psxgl_keep_draw): its corners moved */
    "uniform float u_t;\n"     /* the image's place between the frames */
    "uniform highp sampler2D u_mvs;\n" /* the slots' records: vertex, kind, (add or offset) */
    "uniform highp sampler2D u_mvv;\n" /* the vertices': camera-space positions then and now, projection */
    "uniform mat3 u_wa[4];\n"   /* the world held still: each view's map from now to then (u_wa c + u_wb) */
    "uniform vec3 u_wb[4];\n"
    "out vec2 v_ref;\n"         /* a moved triangle's point where the frame had it (window units), else -1e9 */
    "flat out vec2 v_core;\n"
    "flat out uvec4 v_c0, v_c1, v_tex, v_tw;\n"
    "flat out ivec4 v_dx, v_dy;\n"
    "flat out ivec4 v_dbrb;\n"   /* (db and rb in one: the varyings' rows are 15 in WebGL 2) */
    "flat out vec3 v_pu, v_pv, v_pw;\n"
    "flat out uvec4 v_uvb;\n"
    "flat out uvec4 v_rbox, v_rk;\n"
    "vec4 mvt(highp sampler2D s, int i) { return texelFetch(s, ivec2(i & 1023, i >> 10), 0); }\n"
    /* where the GTE puts camera-space c with vertex i's projection (interp.c's
       proj): xy, w 0 where its clamps have it */
    "vec3 mvproj(vec3 c, float h, vec2 of) {\n"
    "    bool cl = any(lessThan(c.xy, vec2(-32768.0))) || any(greaterThan(c.xy, vec2(32767.0))) || c.z * 2.0 <= h;\n"
    "    float z = clamp(c.z, 0.0, 65535.0);\n"
    "    vec2 s = of + clamp(c.xy, -32768.0, 32767.0) * (z * 2.0 > h ? h / z : 131071.0 / 65536.0);\n"
    "    cl = cl || any(lessThanEqual(s, vec2(-1024.0))) || any(greaterThanEqual(s, vec2(1023.0)));\n"
    "    return vec3(s, cl ? 0.0 : 1.0);\n"
    "}\n"
    /* vertex i's move at u_t from where the next frame has it: xy, z its
       depth's scale (a sprite's), w 0 where it isn't moved (none, clamped) */
    "vec4 mvvtx(int i) {\n"
    "    if (i < 0) return vec4(0.0);\n"
    "    vec4 a = mvt(u_mvv, 3 * i), b = mvt(u_mvv, 3 * i + 1), e = mvt(u_mvv, 3 * i + 2);\n"
    "    vec2 of = vec2(b.w, e.x);\n"
    "    int hv = int(e.y) - 1;\n"  /* held still under view hv: where it was is the view's map's */
    "    vec3 p = hv >= 0 ? u_wa[hv] * b.xyz + u_wb[hv] : a.xyz;\n"
    "    vec3 c = p + (b.xyz - p) * u_t;\n"
    "    vec3 q = mvproj(c, a.w, of), n = mvproj(b.xyz, a.w, of);\n"
    "    if (q.z == 0.0) return vec4(0.0);\n"
    "    return vec4(q.xy - n.xy, c.z > 1.0 && b.z > 1.0 ? b.z / c.z : 1.0, 1.0);\n"
    "}\n"
    /* slot s's move (interp.c's prim_move): z 0 where its primitive isn't
       moved; a corner not known by its primitive's others' */
    "vec3 mvslot(int s) {\n"
    "    vec4 r = mvt(u_mvs, s);\n"
    "    int info = int(r.y), kind = info & 3;\n"
    "    if (kind == 0) return vec3(0.0);\n"
    "    vec4 m = mvvtx(int(r.x));\n"
    "    if (kind == 2) return m.w == 0.0 ? vec3(0.0) : vec3(m.xy + r.zw * (m.z - 1.0), 1.0);\n" /* a sprite's corner */
    "    vec2 d = m.xy;\n"
    "    if (m.w == 0.0) {\n"
    "        int k = (info >> 3) & 3, nv = info >> 5;\n"
    "        vec2 sum = vec2(0.0);\n"
    "        float n = 0.0;\n"
    "        for (int j = 0; j < 4; j++) {\n"
    "            if (j >= nv || j == k) continue;\n"
    "            vec4 mj = mvvtx(int(mvt(u_mvs, s - k + j).x));\n"
    "            if (mj.w != 0.0) { sum += mj.xy; n += 1.0; }\n"
    "        }\n"
    "        if (n == 0.0) return vec3(0.0);\n"
    "        d = sum / n;\n"
    "    }\n"
    "    return (info & 4) != 0 ? vec3(roundEven(d), 1.0) : vec3(d + r.zw, 1.0);\n" /* (lines, glyphs: whole pixels) */
    "}\n"
    "void main() {\n"
    "    vec2 w = a_pos.xy * u_vscale + 0.5;\n"
    "    v_ref = vec2(-1.0e9);\n"
    /* moved: the corner by its slot's move (a line's between its two
       corners' by c1.w), the plane's point where the frame had it */
    "    if (u_move != 0 && a_pos.w > 0.0) {\n"
    "        int s = int(a_pos.w) - 1;\n"
    "        vec3 d = mvslot(s);\n"
    "        if (d.z != 0.0) {\n"
    "            if (a_c1.w != 0u) d.xy = mix(d.xy, mvslot(s + 1).xy, float(a_c1.w) / 255.0);\n"
    "            v_ref = w;\n"
    "            w += d.xy * u_vscale;\n"
    "        }\n"
    "    }\n"
    "    gl_Position = vec4(w / u_size * 2.0 - 1.0, a_pos.z * 2.0 - 1.0, 1.0);\n"
    "    v_core = a_core; v_c0 = a_c0; v_c1 = a_c1; v_tex = a_tex; v_tw = a_tw;\n"
    "    v_dx = a_dx; v_dy = a_dy; v_dbrb = ivec4(a_db, a_rb);\n"
    "    v_pu = a_pu; v_pv = a_pv; v_pw = a_pw; v_uvb = a_uvb;\n"
    "    v_rbox = a_rbox; v_rk = a_rk;\n"
    "}\n";

/* (its head: then gl_pack.c's functions, psxgl__fs_pack, then FS_DRAW's main) */
static const char *FS_DRAW_HEAD =
    "uniform highp usampler2D u_vram;\n"
    "uniform highp sampler2D u_dst;\n"   /* pass 2: the target as pass 1 left it */
    "uniform highp sampler2D u_glyphs;\n" /* --hd-text's atlas */
    "uniform highp sampler2D u_hud;\n"   /* --hd-hud's atlas: the CLUT entry, the coverage (gl_hud.c) */
    "uniform int u_scale;\n"
    "uniform int u_pass;\n"     /* 1: the opaque pixels, 2: the semi-transparent ones */
    "uniform int u_abr;\n"
    "uniform int u_mask_check;\n"
    "uniform int u_dither;\n"   /* 0: never, 1: where the primitive has it */
    "uniform ivec2 u_dorg;\n"   /* added to the native pixel for the dithering's pattern */
    "uniform int u_true;\n"     /* above scale 1: the colours unrounded (gl_precise.c) */
    "flat in vec2 v_core;\n"
    "flat in uvec4 v_c0, v_c1, v_tex, v_tw;\n"
    "flat in ivec4 v_dx, v_dy;\n"
    "flat in ivec4 v_dbrb;\n"
    "#define v_db v_dbrb.xy\n"
    "#define v_rb v_dbrb.zw\n"
    "in vec2 v_ref;\n"
    "flat in vec3 v_pu, v_pv, v_pw;\n"
    "flat in uvec4 v_uvb;\n"
    "flat in uvec4 v_rbox, v_rk;\n"
    "layout(location = 0) out vec4 o_col;\n"
    "uint vr(int x, int y) { return texelFetch(u_vram, ivec2(x & 1023, y & 511), 0).r; }\n"
    "int to5(int v, int d) { return clamp(v + d, 0, 255) >> 3; }\n"
    "const int dm[16] = int[16](-4, 0, -3, 1, 2, -2, 3, -1, -3, 1, -4, 0, 3, -1, 2, -2);\n"
    /* the texel at u, v of the primitive's page: through the texture window,
       then the CLUT */
    "uint texel(uint u, uint v) {\n"
    "    u = (u & ~(v_tw.x * 8u)) | ((v_tw.z & v_tw.x) * 8u);\n"
    "    v = (v & ~(v_tw.y * 8u)) | ((v_tw.w & v_tw.y) * 8u);\n"
    "    u &= 255u; v &= 255u;\n"
    "    int tx = int(v_tex.x & 1023u), ty = int(v_tex.y) + int(v);\n"
    "    uint depth = v_tex.x >> 12;\n"
    "    if (depth == 0u) {\n"
    "        uint w = vr(tx + int(u >> 2), ty);\n"
    "        return vr(int(v_tex.z) + int((w >> ((u & 3u) * 4u)) & 15u), int(v_tex.w));\n"
    "    } else if (depth == 1u) {\n"
    "        uint w = vr(tx + int(u >> 1), ty);\n"
    "        return vr(int(v_tex.z) + int((w >> ((u & 1u) * 8u)) & 255u), int(v_tex.w));\n"
    "    }\n"
    "    return vr(tx + int(u), ty);\n"
    "}\n"
    "vec3 rgb5(uint t) { return vec3(uvec3(t, t >> 5, t >> 10) & 31u); }\n";

static const char *FS_DRAW =
    "void main() {\n"
    "    uint fl = v_c1.y, ef = v_c1.z;\n"
    "    ivec2 hp = ivec2(gl_FragCoord.xy);\n"
    /* a moved triangle (psxgl_keep_draw) is planed at the point where the
       frame had this pixel: hpf, the target pixel's corner there */
    "    bool mvd = v_ref.x > -1.0e8;\n"
    "    vec2 hpf = mvd ? v_ref - 0.5 : vec2(hp);\n"
    "    ivec2 nd = u_scale == 1 ? hp : hp / u_scale;\n" /* the native pixel (the dithering's) */
    "    ivec2 np;\n"            /* the native pixel the plane is taken at */
    "    uint u, v, r, g, b;\n"
    "    bool tc = false;\n"     /* the true colour: fc, cf */
    "    vec3 fc = vec3(0.0);\n" /* the colour unrounded (0..255) */
    "    vec2 uvf = vec2(0.0);\n" /* filtering: the sample's texture coordinates */
    "    vec2 uvc = vec2(0.0);\n" /* gl_pack.c's (2D filters, replacements): at the sub-pixel's centre */
    "    if (u_scale == 1 || (fl & 32u) != 0u) {\n"
    /* the software renderer's arithmetic: 12 fraction bits, 12 of padding */
    "        np = mvd ? ivec2(floor(hpf / float(u_scale))) : nd;\n"
    "        ivec2 cp = ivec2(v_core);\n"
    "        uint px = uint(np.x - cp.x), py = uint(np.y - cp.y);\n"
    "        uvec4 a = ((v_c0 << 12) + 2048u) << 12;\n"
    "        uvec4 rr = a + (uvec4(v_dx) << 12) * px + (uvec4(v_dy) << 12) * py;\n"
    "        uint ab = ((((v_c1.x) << 12) + 2048u) << 12) + (uint(v_db.x) << 12) * px + (uint(v_db.y) << 12) * py;\n"
    "        u = rr.x >> 24; v = rr.y >> 24; r = rr.z >> 24; g = rr.w >> 24; b = ab >> 24;\n"
    "    } else {\n"
    /* the plane at the sub-pixel's point (its top-left corner, in native
       units); texture coordinates rounded at 1/(2 S) so that a texel a
       native pixel stays one */
    "        np = nd;\n"
    "        vec2 p = hpf / float(u_scale) - v_core;\n"
    "        vec4 dx = vec4(v_dx) * (1.0 / 4096.0), dy = vec4(v_dy) * (1.0 / 4096.0);\n"
    "        float bu = 0.5 / float(u_scale);\n"
    "        vec4 q = vec4(v_c0) + vec4(bu, bu, 0.5, 0.5) + dx * p.x + dy * p.y;\n"
    "        float qb = float(v_c1.x) + 0.5 + float(v_db.x) * (1.0 / 4096.0) * p.x + float(v_db.y) * (1.0 / 4096.0) * p.y;\n"
    "        uvec4 iq = uvec4(ivec4(floor(q))) & 255u;\n"
    "        u = iq.x; v = iq.y; r = iq.z; g = iq.w; b = uint(int(floor(qb))) & 255u;\n"
    "        tc = u_true != 0;\n"
    "        fc = clamp(vec3(q.z, q.w, qb) - 0.5, 0.0, 255.0);\n"
    /* the precise path's texture coordinates (gl_precise.c): perspective-
       correct, within the triangle's range; filtering samples at the
       sub-pixel's centre */
    "        if ((ef & 3u) != 0u) {\n"
    "            vec2 pc = (ef & 2u) != 0u ? p + bu : p;\n"
    "            if ((ef & 1u) != 0u) {\n"
    "                float w = v_pw.x + v_pw.y * pc.x + v_pw.z * pc.y;\n"
    "                uvf = vec2(v_pu.x + v_pu.y * pc.x + v_pu.z * pc.y, v_pv.x + v_pv.y * pc.x + v_pv.z * pc.y) / w;\n"
    "            } else {\n"
    "                uvf = vec2(v_c0.xy) + dx.xy * pc.x + dy.xy * pc.y;\n"
    "            }\n"
    "            if ((ef & 2u) == 0u) {\n"
    "                uvec2 iu = uvec2(clamp(uvf + bu, vec2(v_uvb.xz), vec2(v_uvb.yw) + 0.999));\n"
    "                u = iu.x; v = iu.y;\n"
    "            }\n"
    "        }\n"
    "        if ((ef & 60u) != 0u) {\n"
    "            vec2 pc = p + bu;\n"
    "            if ((ef & 1u) != 0u) {\n"
    "                float w = v_pw.x + v_pw.y * pc.x + v_pw.z * pc.y;\n"
    "                uvc = vec2(v_pu.x + v_pu.y * pc.x + v_pu.z * pc.y, v_pv.x + v_pv.y * pc.x + v_pv.z * pc.y) / w;\n"
    "            } else {\n"
    "                uvc = vec2(v_c0.xy) + dx.xy * pc.x + dy.xy * pc.y;\n"
    "            }\n"
    "        }\n"
    "    }\n"
    "    ivec2 dp = nd + u_dorg;\n"
    "    int d = (u_dither != 0 && (fl & 8u) != 0u) ? dm[(dp.y & 3) * 4 + (dp.x & 3)] : 0;\n"
    "    int c5r, c5g, c5b;\n"
    "    vec3 cf;\n"             /* the true colour's 5-bit components, unrounded */
    "    bool semi = (fl & 4u) != 0u;\n"
    "    uint bit15 = 0u;\n"
    "    bool glyph = (fl & 64u) != 0u;\n"
    "    float cov = 1.0, gsh = 0.0;\n"
    "    if ((fl & 1u) != 0u) {\n"
    "        uint t;\n"
    "        vec3 tf;\n"         /* the texel's components (filtered: unrounded) */
    "        bool repl = (ef & 16u) != 0u && !glyph;\n"
    "        bool filt = (ef & 6u) != 0u && !glyph && !repl;\n"
    "        bool xb = (ef & 8u) != 0u && !glyph && !repl;\n"
    "        bool vec = (ef & 32u) != 0u && !glyph;\n"
    /* --hd-text: the glyph's coverage at the pixel's centre (its atlas
       image is kf texels a native pixel from the quad's corner: red the
       ink's, green its shadow's), the ink texel's colour */
    "        if (glyph) {\n"
    "            vec2 kf = vec2(float(v_dx.x), float(v_dy.y)) * (1.0 / 4096.0);\n"
    "            vec2 ap = vec2(v_tex.xy) + (hpf / float(u_scale) - v_core + 0.5 / float(u_scale)) * kf;\n"
    "            vec2 cs = texture(u_glyphs, ap / vec2(textureSize(u_glyphs, 0))).rg;\n"
    "            cov = cs.r; gsh = cs.g * (1.0 - cs.r);\n"
    "            if (cov + gsh < 0.5 / 255.0) discard;\n"
    "            t = v_tw.x | (v_tw.y << 8u);\n"
    /* a resource pack's replacement (gl_pack.c): its alpha the coverage,
       the semi-transparency bit the original texel's or the texture's */
    "        } else if (repl) {\n"
    /* (under another CLUT than its reference: mapped through the CLUTs'
       relation, gl_pack.c) */
    /* (at scale 1 the texel's average, gl_pack.c, at the GPU's own texel,
       its colour as it is under its coverage, as gpu_soft.c's) */
    "            vec2 ur = u_scale == 1 ? vec2(uvec2(u, v)) + 0.5 : uvc;\n"
    "            vec4 rc = (v_rk.w >> 1u) != 0u ? pk_repl_rel(ur) : pk_repl(ur);\n"
    "            cov = rc.a;\n"
    "            float ca = u_scale == 1 ? max(cov, 0.5) : 1.0;\n"
    "            if ((v_rk.w & 1u) == 0u) { if (cov < 0.5) discard; cov = 1.0; }\n" /* (alpha 0 or 1: an edge at half) */
    "            if (cov < 0.5 / 255.0) discard;\n"
    "            tf = (v_rk.w >> 1u) != 0u ? rc.rgb : rc.rgb / (u_scale == 1 ? ca : cov) * 31.0;\n"
    "            uint sb = v_rk.z == 1u ? 1u : v_rk.z == 2u ? 0u : texel(u, v) >> 15;\n"
    "            t = (sb << 15) | 1u;\n"
    /* --hd-hud: a traced image (gl_hud.c): the outline's coverage filtered,
       the colour the CLUT's entry the nearest pixel names, as the CLUT is now;
       where the image's picture shows, its texels sharp-bilinearly (the 2D
       art's filter, its pixels a texel along u and v however the quad is
       turned), within the image's texels */
    "        } else if (vec) {\n"
    "            vec2 ap = vec2(v_rb) + uvc * float(v_rk.x);\n"
    "            ap = clamp(ap, vec2(v_rbox.xy) + 0.5, vec2(v_rbox.zw) + 0.5);\n"
    "            vec4 hs = texture(u_hud, ap / vec2(textureSize(u_hud, 0)));\n"
    "            cov = hs.g;\n"
    "            if (cov < 0.5 / 255.0) discard;\n"
    "            uint ix = uint(texelFetch(u_hud, ivec2(ap), 0).r * 255.0 + 0.5);\n"
    "            t = vr(int(v_tex.z) + int(ix), int(v_tex.w));\n"
    "            tf = rgb5(t);\n"
    "            if (hs.b > 0.5 / 255.0) {\n"
    "                vec2 s = uvc - 0.5, f0 = floor(s), fr = s - f0;\n"
    "                vec2 tp = vec2(length(vec2(float(v_dx.x), float(v_dy.x))), length(vec2(float(v_dx.y), float(v_dy.y)))) * (1.0 / 4096.0);\n"
    "                vec2 pp = max(floor(float(u_scale) / max(tp, vec2(1.0 / 1024.0))), vec2(1.0));\n"
    "                fr = clamp((fr - 0.5) * pp + 0.5, 0.0, 1.0);\n"
    "                ivec2 lo = ivec2(v_uvb.xz), hi = ivec2(v_uvb.yw);\n"
    "                uvec2 a = uvec2(clamp(ivec2(f0), lo, hi)), c = uvec2(clamp(ivec2(f0) + 1, lo, hi));\n"
    "                uvec4 tt = uvec4(texel(a.x, a.y), texel(c.x, a.y), texel(a.x, c.y), texel(c.x, c.y));\n"
    "                vec4 wo = vec4((1.0 - fr.x) * (1.0 - fr.y), fr.x * (1.0 - fr.y), (1.0 - fr.x) * fr.y, fr.x * fr.y)\n"
    "                    * vec4(notEqual(tt, uvec4(0u)));\n"
    "                float al = wo.x + wo.y + wo.z + wo.w;\n"
    "                if (al >= 0.5) {\n"
    "                    vec3 pf = (rgb5(tt.x) * wo.x + rgb5(tt.y) * wo.y + rgb5(tt.z) * wo.z + rgb5(tt.w) * wo.w) / al;\n"
    "                    tf = mix(tf, pf, hs.b);\n"
    "                    if (hs.b >= 0.5) t = dot(vec4(tt >> 15), wo) / al >= 0.5 ? 0x8000u : 1u;\n"
    "                }\n"
    "            }\n"
    /* xBR (the 2D art): the texel, or the edge's across its corner, by weight */
    "        } else if (xb) {\n"
    "            uint te, tn; float wn;\n"
    "            ivec2 e = ivec2(floor(uvc));\n"
    "            vec2 pp = pk_ppt();\n"
    "            pk_xbr(e, uvc - vec2(e), min(pp.x, pp.y), te, tn, wn);\n"
    "            vec2 wo = vec2(1.0 - wn, wn) * vec2(notEqual(uvec2(te, tn), uvec2(0u)));\n"
    "            float al = wo.x + wo.y;\n"
    "            if (al < 0.5) discard;\n"
    "            tf = (rgb5(te) * wo.x + rgb5(tn) * wo.y) / al;\n"
    "            t = (float(te >> 15) * wo.x + float(tn >> 15) * wo.y) / al >= 0.5 ? 0x8000u : 1u;\n"
    "        } else if (filt) {\n"
    /* bilinear: the four texels around the sample, each through the window
       and the CLUT, within the triangle's range; transparent texels (0)
       weigh nothing, and outweighing the rest make the pixel transparent;
       the semi-transparency bit is the weightier side's */
    "            vec2 s = ((ef & 4u) != 0u ? uvc : uvf) - 0.5;\n"
    "            vec2 f0 = floor(s), fr = s - f0;\n"
    "            if ((ef & 4u) != 0u) fr = pk_sharp(fr);\n"
    "            ivec2 lo = ivec2(v_uvb.xz), hi = ivec2(v_uvb.yw);\n"
    "            uvec2 a = uvec2(clamp(ivec2(f0), lo, hi)), c = uvec2(clamp(ivec2(f0) + 1, lo, hi));\n"
    "            uvec4 tt = uvec4(texel(a.x, a.y), texel(c.x, a.y), texel(a.x, c.y), texel(c.x, c.y));\n"
    "            vec4 wo = vec4((1.0 - fr.x) * (1.0 - fr.y), fr.x * (1.0 - fr.y), (1.0 - fr.x) * fr.y, fr.x * fr.y)\n"
    "                * vec4(notEqual(tt, uvec4(0u)));\n"
    "            float al = wo.x + wo.y + wo.z + wo.w;\n"
    "            if (al < 0.5) discard;\n"
    "            tf = (rgb5(tt.x) * wo.x + rgb5(tt.y) * wo.y + rgb5(tt.z) * wo.z + rgb5(tt.w) * wo.w) / al;\n"
    "            float sb = dot(vec4(tt >> 15), wo) / al;\n"
    "            t = sb >= 0.5 ? 0x8000u : 1u;\n"
    "        } else {\n"
    "            t = texel(u, v);\n"
    "        }\n"
    "        if (t == 0u) discard;\n"
    "        if (!filt && !xb && !repl && !vec) tf = rgb5(t);\n"
    "        bit15 = t >> 15;\n"
    "        semi = semi && bit15 != 0u;\n"
    "        int tr = int(tf.r + 0.5), tg = int(tf.g + 0.5), tb = int(tf.b + 0.5);\n"
    "        if ((fl & 2u) != 0u) {\n"
    "            c5r = tr; c5g = tg; c5b = tb;\n"
    "            cf = tf;\n"
    "        } else {\n"
    "            c5r = to5((tr * int(r)) >> 4, d); c5g = to5((tg * int(g)) >> 4, d); c5b = to5((tb * int(b)) >> 4, d);\n"
    "            cf = min(tf * fc / 128.0, 31.875);\n"
    "        }\n"
    /* a glyph's shadow (its texel tw.zw), under the ink */
    "        if (gsh > 0.0) {\n"
    "            uint s = v_tw.z | (v_tw.w << 8u);\n"
    "            int sr = int(s & 31u), sg = int((s >> 5) & 31u), sb = int((s >> 10) & 31u);\n"
    "            vec3 sc = (fl & 2u) != 0u ? vec3(sr, sg, sb)\n"
    "                : vec3(to5((sr * int(r)) >> 4, d), to5((sg * int(g)) >> 4, d), to5((sb * int(b)) >> 4, d));\n"
    "            float tot = cov + gsh;\n"
    "            vec3 m = floor((vec3(c5r, c5g, c5b) * cov + sc * gsh) / tot + 0.5);\n"
    "            c5r = int(m.r); c5g = int(m.g); c5b = int(m.b);\n"
    "            if (gsh > cov) bit15 = s >> 15;\n"
    "            semi = (fl & 4u) != 0u && bit15 != 0u;\n"
    "            cov = tot;\n"
    "        }\n"
    "    } else {\n"
    "        c5r = to5(int(r), d); c5g = to5(int(g), d); c5b = to5(int(b), d);\n"
    "        cf = fc / 8.0;\n"
    "    }\n"
    /* --hd-hud: a shape's coverage at the pixel's centre, from its edges
       (aa_shape: each a plane, the distance inside in native pixels) */
    "    if ((fl & 128u) != 0u) {\n"
    "        vec3 pc = vec3((hpf + 0.5) / float(u_scale), 1.0);\n"
    "        vec3 e3 = vec3(intBitsToFloat(v_rb.x), intBitsToFloat(v_rb.y), uintBitsToFloat(v_rbox.x | (v_rbox.y << 16u)));\n"
    "        float dm = min(min(dot(v_pu, pc), dot(v_pv, pc)), min(dot(v_pw, pc), dot(e3, pc)));\n"
    "        cov = clamp(dm * float(u_scale) + 0.5, 0.0, 1.0);\n"
    "        if (cov < 0.5 / 255.0) discard;\n"
    "    }\n"
    "    tc = tc && !glyph;\n"
    /* a glyph's edge (part coverage) is blended in pass 2 like a semi-
       transparent pixel: the GPU's colour (blended, if semi-transparent),
       then that much of it over what is there (and a replacement's, a
       traced image's, an anti-aliased shape's) */
    "    bool edge = (glyph || (ef & 48u) != 0u || (fl & 128u) != 0u) && cov < 0.998;\n"
    "    if ((semi || edge) != (u_pass == 2)) discard;\n"
    "    if (semi || edge) {\n"
    "        vec4 dc = texelFetch(u_dst, hp, 0);\n"
    "        if (u_mask_check != 0 && dc.a > 0.5) discard;\n"
    "        if (tc) {\n"
    "            vec3 bf = dc.rgb * (1023.0 / 32.0), of;\n"
    "            if (!semi) of = cf;\n"
    "            else if (u_abr == 0) of = (bf + cf) * 0.5;\n"
    "            else if (u_abr == 1) of = bf + cf;\n"
    "            else if (u_abr == 2) of = bf - cf;\n"
    "            else of = bf + cf * 0.25;\n"
    "            if (edge) of = bf + (of - bf) * cov;\n"
    "            cf = clamp(of, 0.0, 1023.0 / 32.0);\n"
    "        } else {\n"
    "        ivec3 bg = ivec3(uvec3(dc.rgb * 1023.0 + 0.5) >> 5), fg = ivec3(c5r, c5g, c5b), o;\n"
    "        if (!semi) o = fg;\n"
    "        else if (u_abr == 0) o = (bg + fg) >> 1;\n"
    "        else if (u_abr == 1) o = bg + fg;\n"
    "        else if (u_abr == 2) o = bg - fg;\n"
    "        else o = bg + (fg >> 2);\n"
    "        o = clamp(o, 0, 31);\n"
    "        if (edge) o = ivec3(floor(vec3(bg) + vec3(o - bg) * cov + 0.5));\n"
    "        c5r = o.r; c5g = o.g; c5b = o.b;\n"
    "        }\n"
    "    }\n"
    "    if ((fl & 16u) != 0u) bit15 = 1u;\n"
    /* the target's 10 bits rounded here, not left to the colour's export
       (radeonsi's half floats, rounded toward zero or to nearest as the
       variant of the shader has it: docs/PORT.md, "Determinism") */
    "    vec3 o10 = tc ? floor(cf * 32.0 + 0.5) : vec3(c5r, c5g, c5b) * 32.0;\n"
    "    o_col = vec4(o10 / 1023.0, float(bit15));\n"
    "}\n";

/* the quads the other programs draw: native positions */
const char *psxgl__vs_quad =
    "layout(location = 0) in vec2 a_pos;\n"
    "uniform vec2 u_vsize;\n"   /* the target's size in the positions' units */
    "void main() { gl_Position = vec4(a_pos / u_vsize * 2.0 - 1.0, 0.0, 1.0); }\n";

/* hi to vram: each native pixel from its top-left sample */
static const char *FS_DOWN =
    "uniform highp sampler2D u_hi;\n"
    "uniform int u_scale;\n"
    "layout(location = 0) out uvec4 o_v;\n"
    "void main() {\n"
    "    vec4 c = texelFetch(u_hi, ivec2(gl_FragCoord.xy) * u_scale, 0);\n"
    "    uvec3 c5 = uvec3(c.rgb * 1023.0 + 0.5) >> 5;\n"
    "    o_v = uvec4(c5.r | (c5.g << 5) | (c5.b << 10) | (c.a > 0.5 ? 0x8000u : 0u), 0u, 0u, 1u);\n"
    "}\n";

/* vram to hi (or to the msaa target): a native pixel S x S */
static const char *FS_UP =
    "uniform highp usampler2D u_vram;\n"
    "uniform int u_scale;\n"
    "layout(location = 0) out vec4 o_col;\n"
    "void main() {\n"
    "    uint t = texelFetch(u_vram, ivec2(gl_FragCoord.xy) / u_scale, 0).r;\n"
    "    o_col = vec4(vec3(uvec3(t, t >> 5, t >> 10) & 31u) * (32.0 / 1023.0), float(t >> 15));\n"
    "}\n";

/* fills: a constant into vram (o_v) or the target (o_col) */
static const char *FS_FILLU =
    "uniform uint u_v;\n"
    "layout(location = 0) out uvec4 o_v;\n"
    "void main() { o_v = uvec4(u_v, 0u, 0u, 1u); }\n";
static const char *FS_FILLF =
    "uniform vec4 u_c;\n"
    "layout(location = 0) out vec4 o_col;\n"
    "void main() { o_col = u_c; }\n";

/* a region of tmp (hi's size) into the target at an offset */
static const char *FS_COPY =
    "uniform highp sampler2D u_src;\n"
    "uniform ivec2 u_off;\n"
    "uniform ivec2 u_size;\n"
    "layout(location = 0) out vec4 o_col;\n"
    "void main() {\n"
    "    ivec2 p = ivec2(gl_FragCoord.xy) - u_off;\n"
    "    o_col = texelFetch(u_src, ivec2(p.x & (u_size.x - 1), p.y & (u_size.y - 1)), 0);\n"
    "}\n";

/* the twin's start (--interpolate): the target's pixels as they are */
static const char *FS_TWIN =
    "uniform highp sampler2D u_src;\n"
    "layout(location = 0) out vec4 o_col;\n"
    "void main() { o_col = texelFetch(u_src, ivec2(gl_FragCoord.xy), 0); }\n";

/* the display: out's pixel (x, y), y from the top, is VRAM's display area
   at (org + (x, y) / S) */
static const char *FS_DISP =
    "uniform highp sampler2D u_hi;\n"
    "uniform highp usampler2D u_vram;\n"
    "uniform int u_scale;\n"
    "uniform ivec2 u_org;\n"
    "uniform int u_mode;\n"     /* 0 15-bit, 1 24-bit, 2 off */
    "uniform ivec2 u_size;\n"   /* out's size */
    "uniform int u_xpad;\n"     /* the picture starts this many pixels in */
    "uniform int u_true;\n"     /* the target's 10 bits shown (true colour), not its 5 */
    "layout(location = 0) out vec4 o_col;\n"
    "uint vr(int x, int y) { return texelFetch(u_vram, ivec2(x & 1023, y & 511), 0).r; }\n"
    "void main() {\n"
    "    ivec2 p = ivec2(int(gl_FragCoord.x) - u_xpad, u_size.y - 1 - int(gl_FragCoord.y));\n"
    "    if (u_mode == 2) { o_col = vec4(0.0, 0.0, 0.0, 1.0); return; }\n"
    "    if (u_mode == 1) {\n"
    "        int y = u_org.y + p.y;\n"
    "        vec3 c;\n"
    "        for (int k = 0; k < 3; k++) {\n"
    "            int bi = u_org.x * 2 + p.x * 3 + k;\n"
    "            uint hw = vr(bi >> 1, y);\n"
    "            c[k] = float((bi & 1) != 0 ? (hw >> 8) : (hw & 255u)) / 255.0;\n"
    "        }\n"
    "        o_col = vec4(c, 1.0);\n"
    "        return;\n"
    "    }\n"
    "    ivec2 hs = ivec2(1024, 512) * u_scale;\n"
    "    ivec2 q = u_org * u_scale + p;\n"
    "    vec4 h = texelFetch(u_hi, ivec2(q.x % hs.x, q.y % hs.y), 0);\n"
    "    uvec3 c5 = uvec3(h.rgb * 1023.0 + 0.5) >> 5;\n"
    /* (the true colour's 8 bits rounded here, not by the export: FS_DRAW) */
    "    uvec3 k = min((uvec3(h.rgb * 1023.0 + 0.5) * 33u + 64u) >> 7, 255u);\n"
    "    o_col = vec4(vec3(u_true != 0 ? k : (c5 << 3) | (c5 >> 2)) / 255.0, 1.0);\n"
    "}\n";

static GLuint compile(PsxGl *gl, GLenum type, const char *const *src, int n) {
    const char *head = gl->es ? "#version 300 es\nprecision highp float;\nprecision highp int;\n"
                                "precision highp sampler2DArray;\n" : "#version 330 core\n";
    const char *srcs[8] = {head};
    for (int i = 0; i < n && i < 7; i++)
        srcs[i + 1] = src[i];
    GLuint s = glCreateShader(type);
    glShaderSource(s, n + 1, srcs, NULL);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[4096];
        glGetShaderInfoLog(s, sizeof log, NULL, log);
        fprintf(stderr, "gpu_gl: shader (%s) doesn't compile:\n%s\n", gl->es ? "GLSL ES 3.00" : "GLSL 3.30", log);
        glDeleteShader(s);
        return 0;
    }
    return s;
}

GLuint psxgl__link(PsxGl *gl, const char *vs, const char *fs) { return psxgl__link_parts(gl, vs, &fs, 1); }

GLuint psxgl__link_parts(PsxGl *gl, const char *vs, const char *const *fs, int n) {
    GLuint v = compile(gl, GL_VERTEX_SHADER, &vs, 1), f = compile(gl, GL_FRAGMENT_SHADER, fs, n);
    if (!v || !f)
        return 0;
    GLuint p = glCreateProgram();
    glAttachShader(p, v);
    glAttachShader(p, f);
    glLinkProgram(p);
    glDeleteShader(v);
    glDeleteShader(f);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[4096];
        glGetProgramInfoLog(p, sizeof log, NULL, log);
        fprintf(stderr, "gpu_gl: program doesn't link:\n%s\n", log);
        glDeleteProgram(p);
        return 0;
    }
    return p;
}

/* ------------------------------------------------------------------ */
/* images */

static void tex_params(void) {
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

void psxgl__make_target(GLuint *tex, GLuint *fbo, GLenum fmt, int w, int h) {
    GLenum f = GL_RGBA, t = GL_UNSIGNED_BYTE;
    if (fmt == GL_R16UI)
        f = GL_RED_INTEGER, t = GL_UNSIGNED_SHORT;
    else if (fmt == GL_RGB10_A2)
        t = GL_UNSIGNED_INT_2_10_10_10_REV;
    glActiveTexture(GL_TEXTURE3); /* (a unit no program samples) */
    glGenTextures(1, tex);
    glBindTexture(GL_TEXTURE_2D, *tex);
    glTexImage2D(GL_TEXTURE_2D, 0, (GLint)fmt, w, h, 0, f, t, NULL);
    tex_params();
    glGenFramebuffers(1, fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, *fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, *tex, 0);
}

void psxgl__free_target(GLuint *tex, GLuint *fbo) {
    if (*fbo)
        glDeleteFramebuffers(1, fbo);
    if (*tex)
        glDeleteTextures(1, tex);
    *tex = *fbo = 0;
}

static void free_hi(PsxGl *gl) {
    psxgl__delete_fbo(&gl->hi_fbo);
    psxgl__free_target(&gl->hi_tex, &gl->hi_fbo);
    psxgl__free_target(&gl->thi_tex, &gl->thi_fbo);
    if (gl->ms_fbo)
        psxgl__delete_fbo(&gl->ms_fbo);
    if (gl->ms_rb)
        glDeleteRenderbuffers(1, &gl->ms_rb);
    gl->ms_fbo = gl->ms_rb = 0;
}

int psxgl__make_ms(GLuint *rb, GLuint *fbo, int msaa, int w, int h) {
    GLint maxs = 0;
    *rb = *fbo = 0;
    if (msaa <= 1)
        return 0;
    glGetIntegerv(GL_MAX_SAMPLES, &maxs);
    int n = msaa < maxs ? msaa : maxs;
    if (n <= 1)
        return 0;
    glGenRenderbuffers(1, rb);
    glBindRenderbuffer(GL_RENDERBUFFER, *rb);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, n, GL_RGB10_A2, w, h);
    glGenFramebuffers(1, fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, *fbo);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, *rb);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        fprintf(stderr, "gpu_gl: no %dx msaa target; without msaa\n", n);
        glDeleteFramebuffers(1, fbo);
        glDeleteRenderbuffers(1, rb);
        *rb = *fbo = 0;
        return 0;
    }
    return 1;
}

static void make_hi(PsxGl *gl) {
    gl->hw = VW * gl->scale;
    gl->hh = VH * gl->scale;
    psxgl__make_target(&gl->hi_tex, &gl->hi_fbo, GL_RGB10_A2, gl->hw, gl->hh);
    psxgl__make_target(&gl->thi_tex, &gl->thi_fbo, GL_RGB10_A2, gl->hw, gl->hh);
    psxgl__make_ms(&gl->ms_rb, &gl->ms_fbo, gl->msaa, gl->hw, gl->hh);
    gl->ms_dirty = 0;
}

/* the framebuffer primitives are drawn into */
static GLuint draw_fbo(PsxGl *gl) { return gl->ms_fbo ? gl->ms_fbo : gl->hi_fbo; }

void psxgl__resolve(PsxGl *gl) {
    if (!gl->ms_fbo || !gl->ms_dirty)
        return;
    glBindFramebuffer(GL_READ_FRAMEBUFFER, gl->ms_fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, gl->hi_fbo);
    glDisable(GL_SCISSOR_TEST);
    glBlitFramebuffer(0, 0, gl->hw, gl->hh, 0, 0, gl->hw, gl->hh, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    gl->ms_dirty = 0;
}

/* ------------------------------------------------------------------ */
/* quads for the copy programs (native or hi positions) */

void psxgl__quad_add(Quads *q, float x0, float y0, float x1, float y1) {
    float *p = &q->v[q->n * 12];
    float t[12] = {x0, y0, x1, y0, x0, y1, x1, y0, x1, y1, x0, y1};
    memcpy(p, t, sizeof t);
    q->n++;
}

void psxgl__quads_draw(PsxGl *gl, Quads *q) {
    if (!q->n)
        return;
    glBindVertexArray(gl->qvao);
    glBindBuffer(GL_ARRAY_BUFFER, gl->qvbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(q->n * 12 * sizeof(float)), q->v, GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, q->n * 6);
    gl->st.draws++;
    q->n = 0;
}

void psxgl__set_vsize(GLuint prog, float w, float h) {
    glUniform2f(glGetUniformLocation(prog, "u_vsize"), w, h);
}

/* ------------------------------------------------------------------ */
/* the dirty blocks */

static void mark_dirty(PsxGl *gl, Box b) {
    if (b.x0 < 0) b.x0 = 0;
    if (b.y0 < 0) b.y0 = 0;
    if (b.x1 > VW - 1) b.x1 = VW - 1;
    if (b.y1 > VH - 1) b.y1 = VH - 1;
    if (b.x0 > b.x1 || b.y0 > b.y1)
        return;
    int bx0 = b.x0 / BLK, bx1 = b.x1 / BLK;
    uint64_t m = (bx1 == 63 ? ~0ull : ((1ull << (bx1 + 1)) - 1)) & ~((1ull << bx0) - 1);
    psxgl__pack_drawn(gl, b.x0, b.y0, b.x1, b.y1);
    gl->wcount++;
    for (int by = b.y0 / BLK; by <= b.y1 / BLK; by++) {
        if ((gl->dirty[by] & m) != m)
            gl->dirty_gen++;
        gl->dirty[by] |= m;
        for (int bx = bx0; bx <= bx1; bx++)
            gl->wserial[by][bx] = gl->wcount;
    }
}

/* VRAM's x, y, w, h (inside it) written by a transfer, fill or copy */
static void touch(PsxGl *gl, int x, int y, int w, int h) {
    gl->wcount++;
    for (int by = y / BLK; by <= (y + h - 1) / BLK; by++)
        for (int bx = x / BLK; bx <= (x + w - 1) / BLK; bx++)
            gl->wserial[by][bx] = gl->wcount;
}

uint32_t psxgl_vram_serial(const PsxGl *gl, int x, int y, int w, int h) {
    uint32_t m = 0;
    for (int yy = 0; yy < h + BLK; yy += BLK) {
        int by = ((y + (yy < h ? yy : h - 1)) & (VH - 1)) / BLK;
        for (int xx = 0; xx < w + BLK; xx += BLK) {
            int bx = ((x + (xx < w ? xx : w - 1)) & (VW - 1)) / BLK;
            if (gl->wserial[by][bx] > m)
                m = gl->wserial[by][bx];
        }
    }
    return m;
}

static uint64_t row_mask(int x0, int x1) { /* blocks of columns x0..x1, 0 <= x0 <= x1 < 1024 */
    int bx0 = x0 / BLK, bx1 = x1 / BLK;
    return (bx1 == 63 ? ~0ull : ((1ull << (bx1 + 1)) - 1)) & ~((1ull << bx0) - 1);
}

/* any dirty block in x, y, w, h (wrapping) */
static int any_dirty(const PsxGl *gl, int x, int y, int w, int h) {
    x &= VW - 1, y &= VH - 1;
    for (int pass = 0; pass < 2; pass++) {
        int xa = pass ? 0 : x, xb = pass ? x + w - 1 - VW : (x + w - 1 < VW ? x + w - 1 : VW - 1);
        if (xb < xa)
            continue;
        uint64_t m = row_mask(xa, xb);
        for (int yy = 0; yy < h; yy += BLK) {
            int by = ((y + yy) & (VH - 1)) / BLK;
            if (gl->dirty[by] & m)
                return 1;
        }
        int by = ((y + h - 1) & (VH - 1)) / BLK;
        if (gl->dirty[by] & m)
            return 1;
    }
    return 0;
}

static int keep_batch(PsxGl *gl, const GlBatch *b);
static void vtx_attribs(void);
static void gl_fill(void *ctx, int x, int y, int w, int h, uint16_t color);
static void keep_note(PsxGl *gl, int kind, int x, int y, int w, int h, uint16_t color);
static void flush(PsxGl *gl);

/* brings the dirty blocks in x, y, w, h (wrapping) down from hi to vram */
static void sync_down(PsxGl *gl, int x, int y, int w, int h) {
    if (!any_dirty(gl, x, y, w, h))
        return;
    prof_enter(PROF_GL_VRAM);
    flush(gl);
    psxgl__resolve(gl);
    x &= VW - 1, y &= VH - 1;
    uint64_t want[BH];
    memset(want, 0, sizeof want);
    for (int pass = 0; pass < 2; pass++) {
        int xa = pass ? 0 : x, xb = pass ? x + w - 1 - VW : (x + w - 1 < VW ? x + w - 1 : VW - 1);
        if (xb < xa)
            continue;
        uint64_t m = row_mask(xa, xb);
        for (int yy = 0; yy < h + BLK; yy += BLK) {
            int ty = yy < h ? yy : h - 1;
            int by = ((y + ty) & (VH - 1)) / BLK;
            want[by] |= gl->dirty[by] & m;
        }
    }
    static Quads q;
    glBindFramebuffer(GL_FRAMEBUFFER, gl->vram_fbo);
    glViewport(0, 0, VW, VH);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glUseProgram(gl->prog_down);
    psxgl__set_vsize(gl->prog_down, VW, VH);
    glUniform1i(gl->u_down_scale, gl->scale);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, gl->hi_tex);
    for (int by = 0; by < BH; by++) {
        uint64_t m = want[by];
        while (m) {
            int b0 = __builtin_ctzll(m), b1 = b0;
            while (b1 + 1 < BW && (m >> (b1 + 1) & 1))
                b1++;
            psxgl__quad_add(&q, (float)(b0 * BLK), (float)(by * BLK), (float)((b1 + 1) * BLK), (float)((by + 1) * BLK));
            if (q.n == 64)
                psxgl__quads_draw(gl, &q);
            gl->st.sync_blocks += (uint64_t)(b1 - b0 + 1);
            m &= ~((b1 == 63 ? ~0ull : ((1ull << (b1 + 1)) - 1)) & ~((1ull << b0) - 1));
        }
        gl->dirty[by] &= ~want[by];
    }
    psxgl__quads_draw(gl, &q);
    gl->st.sync_events++;
    prof_leave();
}

/* vram's x, y, w, h (inside VRAM) drawn into the target (hi or msaa) */
static void sync_up(PsxGl *gl, int x, int y, int w, int h) {
    static Quads q;
    glBindFramebuffer(GL_FRAMEBUFFER, draw_fbo(gl));
    glViewport(0, 0, gl->hw, gl->hh);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glUseProgram(gl->prog_up);
    psxgl__set_vsize(gl->prog_up, VW, VH);
    glUniform1i(gl->u_up_scale, gl->scale);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, gl->vram_tex);
    psxgl__quad_add(&q, (float)x, (float)y, (float)(x + w), (float)(y + h));
    psxgl__quads_draw(gl, &q);
    if (gl->ms_fbo)
        gl->ms_dirty = 1;
}

/* the blocks x, y, w, h covers whole are no longer dirty */
static void clean_covered(PsxGl *gl, int x, int y, int w, int h) {
    int bx0 = (x + BLK - 1) / BLK, bx1 = (x + w) / BLK - 1;
    int by0 = (y + BLK - 1) / BLK, by1 = (y + h) / BLK - 1;
    if (bx0 > bx1 || by0 > by1)
        return;
    uint64_t m = (bx1 == 63 ? ~0ull : ((1ull << (bx1 + 1)) - 1)) & ~((1ull << bx0) - 1);
    for (int by = by0; by <= by1; by++)
        gl->dirty[by] &= ~m;
}

/* calls f for the up to four pieces of a rectangle wrapping at VRAM's edges */
#define FOR_PIECES(x, y, w, h, ...) \
    do { \
        int x_ = (x) & (VW - 1), y_ = (y) & (VH - 1); \
        int wa_ = x_ + (w) > VW ? VW - x_ : (w), ha_ = y_ + (h) > VH ? VH - y_ : (h); \
        for (int pi_ = 0; pi_ < 4; pi_++) { \
            int px, py, pw, ph, ox, oy; \
            if (pi_ & 1) { if (wa_ == (w)) continue; px = 0; pw = (w) - wa_; ox = wa_; } \
            else { px = x_; pw = wa_; ox = 0; } \
            if (pi_ & 2) { if (ha_ == (h)) continue; py = 0; ph = (h) - ha_; oy = ha_; } \
            else { py = y_; ph = ha_; oy = 0; } \
            (void)ox, (void)oy; \
            __VA_ARGS__ \
        } \
    } while (0)

/* ------------------------------------------------------------------ */
/* the drawing order in a depth buffer (port/gpu/README.md, "Semi-
   transparency"): each primitive's GlVtx.z is its place in the order,
   pass 1 writes it with the opaque pixels, pass 2 draws a semi-transparent
   pixel only where no later primitive's opaque pixel is.  The places only
   grow, so nothing is cleared until they wrap.  Each framebuffer
   primitives are drawn into gets a depth buffer when it is first drawn
   into, kept here (one GL context a process) */

#define Z_WRAP (1u << 21)         /* z = n / 2^21: exact in a float and in 24 bits */
static struct {
    GLuint fbo, rb;
} zbufs[32];
static int nzbufs;

static void zclear(void) {
    float zero = 0;
    glDisable(GL_SCISSOR_TEST);
    glDepthMask(GL_TRUE);
    glClearBufferfv(GL_DEPTH, 0, &zero);
}

/* fbo's depth buffer, made (w x h, as many samples as its colour) and
   cleared if it has none yet */
static void zbuf_for(GLuint fbo, int w, int h) {
    for (int i = 0; i < nzbufs; i++)
        if (zbufs[i].fbo == fbo)
            return;
    if (nzbufs == (int)(sizeof zbufs / sizeof zbufs[0]))
        return; /* (never: a few targets) */
    GLint type = 0, name = 0, samples = 0;
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                                          GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE, &type);
    if (type == GL_RENDERBUFFER) {
        glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                                              GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME, &name);
        glBindRenderbuffer(GL_RENDERBUFFER, (GLuint)name);
        glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_SAMPLES, &samples);
    }
    GLuint rb;
    glGenRenderbuffers(1, &rb);
    glBindRenderbuffer(GL_RENDERBUFFER, rb);
    if (samples > 1)
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_DEPTH_COMPONENT24, w, h);
    else
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rb);
    zclear();
    zbufs[nzbufs].fbo = fbo;
    zbufs[nzbufs].rb = rb;
    nzbufs++;
}

void psxgl__delete_fbo(GLuint *fbo) {
    if (!*fbo)
        return;
    for (int i = 0; i < nzbufs; i++)
        if (zbufs[i].fbo == *fbo) {
            glDeleteRenderbuffers(1, &zbufs[i].rb);
            zbufs[i] = zbufs[--nzbufs];
            break;
        }
    glDeleteFramebuffers(1, fbo);
    *fbo = 0;
}

static void flush(PsxGl *gl);

/* the next primitive's place in the order; at the wrap every batch is
   drawn and every depth buffer cleared */
static void next_z(PsxGl *gl) {
    if (++gl->zcount >= Z_WRAP) {
        flush(gl);
        keep_note(gl, KEEP_ZCLEAR, 0, 0, 0, 0, 0);
        for (int i = 0; i < nzbufs; i++) {
            glBindFramebuffer(GL_FRAMEBUFFER, zbufs[i].fbo);
            zclear();
        }
        gl->zcount = 1;
    }
    gl->zcur = (float)gl->zcount * (1.0f / (float)Z_WRAP);
}

int psxgl__batch_init(GlBatch *b) {
    memset(b, 0, sizeof *b);
    b->v = malloc(sizeof(GlVtx) * MAX_VERTS);
    b->semis = malloc(sizeof(GlSemi) * MAX_SEMI);
    b->cap_node = MAX_SEMI * 4;
    b->node_next = malloc(sizeof(int32_t) * (size_t)b->cap_node);
    b->node_semi = malloc(sizeof(int32_t) * (size_t)b->cap_node);
    b->gen = 1;
    if (!b->v || !b->semis || !b->node_next || !b->node_semi) {
        psxgl__batch_free(b);
        return 0;
    }
    return 1;
}

void psxgl__batch_free(GlBatch *b) {
    free(b->v);
    free(b->semis);
    free(b->node_next);
    free(b->node_semi);
    memset(b, 0, sizeof *b);
}

/* ------------------------------------------------------------------ */
/* batches */

/* pass 1 writes the opaque pixels as they are, but for E6's mask check
   (keep a pixel whose alpha, bit 15, is set: blending by it); pass 2 blends
   in the shader */
static void blend_state(const GlBatch *b, int pass) {
    if (pass == 1 && b->mask_check) {
        glEnable(GL_BLEND);
        glBlendEquation(GL_FUNC_ADD);
        glBlendFunc(GL_ONE_MINUS_DST_ALPHA, GL_DST_ALPHA);
    } else {
        glDisable(GL_BLEND);
    }
}


/* draws batch b into d */
void psxgl__flush_batch(PsxGl *gl, GlBatch *b, const GlDest *d) {
    if (!b->nv) {
        b->open = 0;
        return;
    }
    prof_enter(b->hi ? PROF_GL_DRAW : PROF_WIDE);
    zbuf_for(d->fbo, d->pw, d->ph);
    glBindFramebuffer(GL_FRAMEBUFFER, d->fbo);
    glViewport(0, 0, d->pw, d->ph);
    glEnable(GL_SCISSOR_TEST);
    int s = gl->scale;
    glScissor(b->clip.x0 * s, b->clip.y0 * s, (b->clip.x1 - b->clip.x0 + 1) * s, (b->clip.y1 - b->clip.y0 + 1) * s);
    glUseProgram(gl->prog_draw);
    glUniform1f(gl->u_draw_vscale, (float)s);
    glUniform2f(gl->u_draw_size, (float)d->pw, (float)d->ph);
    glUniform1i(gl->u_draw_scale, s);
    glUniform1i(gl->u_draw_abr, b->abr);
    glUniform1i(gl->u_draw_mask_check, b->mask_check);
    glUniform1i(gl->u_draw_dither, gl->dither_opt < 0 ? s == 1 : gl->dither_opt);
    glUniform2i(gl->u_draw_dorg, d->dox, d->doy);
    glUniform1i(gl->u_draw_true, psxgl__true_color(gl));
    if (gl->text) {
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D, gltext_texture(gl->text));
    }
    psxgl__pack_bind(gl);
    psxgl__hud_bind(gl);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, gl->vram_tex);
    glUniform1i(gl->u_draw_move, 0);
    int first = keep_batch(gl, b);
    if (first < 0) {
        glBindVertexArray(gl->vao);
        glBindBuffer(GL_ARRAY_BUFFER, gl->vbo);
        glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(b->nv * sizeof(GlVtx)), b->v, GL_STREAM_DRAW);
        first = 0;
    }
    glUniform1i(gl->u_draw_pass, 1);
    blend_state(b, 1);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_ALWAYS);
    glDepthMask(GL_TRUE);
    glDrawArrays(GL_TRIANGLES, first, b->nv);
    gl->st.draws++;
    if (b->semi) {
        /* the image as pass 1 left it, for the shader to blend with: the
           semi-transparent primitives don't overlap each other, so each
           pixel of pass 2 is written once, and with a texture barrier
           pass 2 may read the image it draws into (ARB_texture_barrier's
           rule); else the primitives' box copied.  (The copy, a blit, was
           read before it was done now and then on radeonsi with delta
           colour compression: docs/PORT.md, "Determinism".) */
        GLuint dst = d->copy_tex;
#if !defined(__EMSCRIPTEN__) && !defined(__APPLE__) /* (WebGL 2 and macOS have none: tex_barrier stays 0) */
        if (gl->tex_barrier && d->tex) {
            glTextureBarrier();
            dst = d->tex;
        } else
#endif
        {
            Box u = b->su;
            glDisable(GL_SCISSOR_TEST);
            glBindFramebuffer(GL_READ_FRAMEBUFFER, d->fbo);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, d->copy_fbo);
            glBlitFramebuffer(u.x0 * s, u.y0 * s, (u.x1 + 1) * s, (u.y1 + 1) * s, u.x0 * s, u.y0 * s,
                              (u.x1 + 1) * s, (u.y1 + 1) * s, GL_COLOR_BUFFER_BIT, GL_NEAREST);
            glBindFramebuffer(GL_FRAMEBUFFER, d->fbo);
            glEnable(GL_SCISSOR_TEST);
        }
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, dst);
        glUniform1i(gl->u_draw_pass, 2);
        blend_state(b, 2);
        glDepthFunc(GL_GREATER);
        glDepthMask(GL_FALSE);
        glDrawArrays(GL_TRIANGLES, first, b->nv);
        gl->st.draws++;
    }
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    if (d->ms_dirty)
        *d->ms_dirty = 1;
    gl->st.batches++;
    b->nv = 0;
    b->nsemi = 0;
    b->nnode = 0;
    b->gen++;
    b->semi = 0;
    b->open = 0;
    prof_leave();
}

/* ------------------------------------------------------------------ */
/* --interpolate's kept frames (gpu_gl.h, psxgl_keep_frame) */

static GlKeepOp *keep_op(GlKeep *k) {
    if (k->nops == k->cap) {
        int cap = k->cap ? k->cap * 2 : 256;
        GlKeepOp *o = realloc(k->ops, sizeof *o * (size_t)cap);
        if (!o) {
            k->ok = 0;
            return NULL;
        }
        k->ops = o, k->cap = cap;
    }
    GlKeepOp *op = &k->ops[k->nops++];
    memset(op, 0, sizeof *op);
    return op;
}

/* batch b's vertices into the kept frame's buffers, the buffer's vertex
   array bound: the first vertex's index there (-1: not kept, the stream's) */
static int keep_batch(PsxGl *gl, const GlBatch *b) {
    if (gl->keep_cur < 0 || gl->twin)
        return -1;
    GlKeep *k = &gl->keep[gl->keep_cur];
    if (!k->ok)
        return -1;
    int dest = -1;
    unsigned serial = 0;
    if (!b->hi && (dest = psxgl__wide_screen_of(gl, b, &serial)) < 0) {
        k->ok = 0;
        return -1;
    }
    size_t bytes = (size_t)b->nv * sizeof(GlVtx);
    if (k->used + bytes > KEEP_CHUNK) {
        k->cur++;
        k->used = 0;
    }
    if (k->cur == k->nchunks) {
        if (k->nchunks == k->chunk_cap) {
            int cap = k->chunk_cap ? k->chunk_cap * 2 : 4;
            GlKeepChunk *c = realloc(k->chunks, sizeof *c * (size_t)cap);
            if (!c) {
                k->ok = 0;
                return -1;
            }
            k->chunks = c, k->chunk_cap = cap;
        }
        GlKeepChunk *c = &k->chunks[k->nchunks++];
        glGenBuffers(1, &c->buf);
        glGenVertexArrays(1, &c->vao);
        glBindVertexArray(c->vao);
        glBindBuffer(GL_ARRAY_BUFFER, c->buf);
        glBufferData(GL_ARRAY_BUFFER, KEEP_CHUNK, NULL, GL_DYNAMIC_DRAW);
        vtx_attribs();
    }
    GlKeepOp *op = keep_op(k);
    if (!op)
        return -1;
    GlKeepChunk *c = &k->chunks[k->cur];
    glBindVertexArray(c->vao);
    glBindBuffer(GL_ARRAY_BUFFER, c->buf);
    if (k->used == 0) /* (the buffer's last frame orphaned: no wait on draws still reading it) */
        glBufferData(GL_ARRAY_BUFFER, KEEP_CHUNK, NULL, GL_DYNAMIC_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, (GLintptr)k->used, (GLsizeiptr)bytes, b->v);
    op->kind = KEEP_BATCH;
    op->dest = (int8_t)dest;
    op->serial = serial;
    op->chunk = k->cur;
    op->first = (int)(k->used / sizeof(GlVtx));
    op->count = b->nv;
    op->clip = b->clip;
    op->su = b->su;
    op->abr = b->abr;
    op->mask_check = b->mask_check;
    op->semi = b->semi;
    k->used += bytes;
    return op->first;
}

/* the kept frame's primitive at slot blended in pass 2 (psxgl_keep_semi) */
static void keep_semi(PsxGl *gl, int slot) {
    GlKeep *k = &gl->keep[gl->keep_cur];
    if (slot >= k->semi_cap) {
        int cap = slot + 1 > 2 * k->semi_cap ? slot + 1 + 4096 : 2 * k->semi_cap;
        uint8_t *m = realloc(k->semi, (size_t)cap);
        if (!m) {
            k->ok = 0;
            return;
        }
        k->semi = m, k->semi_cap = cap;
    }
    if (slot >= k->semi_n) {
        memset(k->semi + k->semi_n, 0, (size_t)(slot + 1 - k->semi_n));
        k->semi_n = slot + 1;
    }
    k->semi[slot] = 1;
}

const uint8_t *psxgl_keep_semi(const PsxGl *gl, int slot, int *n) {
    if (slot < 0 || slot >= KEEPS) {
        *n = 0;
        return NULL;
    }
    *n = gl->keep[slot].semi_n;
    return gl->keep[slot].semi;
}

static void keep_note(PsxGl *gl, int kind, int x, int y, int w, int h, uint16_t color) {
    if (gl->keep_cur < 0 || gl->twin || !gl->keep[gl->keep_cur].ok)
        return;
    GlKeepOp *op = keep_op(&gl->keep[gl->keep_cur]);
    if (!op)
        return;
    op->kind = (uint8_t)kind;
    op->x = x, op->y = y, op->w = w, op->h = h, op->color = color;
}

static void keeps_free(PsxGl *gl) {
    for (int i = 0; i < KEEPS; i++) {
        GlKeep *k = &gl->keep[i];
        for (int j = 0; j < k->nchunks; j++) {
            glDeleteBuffers(1, &k->chunks[j].buf);
            glDeleteVertexArrays(1, &k->chunks[j].vao);
        }
        free(k->chunks);
        free(k->ops);
        free(k->semi);
        memset(k, 0, sizeof *k);
    }
    for (int i = 0; i < 2; i++) {
        if (gl->mv_tex[i])
            glDeleteTextures(1, &gl->mv_tex[i]);
        gl->mv_tex[i] = 0;
        free(gl->mv_buf[i]);
        gl->mv_buf[i] = NULL;
        gl->mv_rows[i] = gl->mv_cap[i] = 0;
    }
}

void psxgl_keep_frame(PsxGl *gl, int slot, int reset) {
    if (slot >= KEEPS)
        slot = -1;
    flush(gl); /* (what was drawn so far is the frame before's) */
    gl->keep_cur = slot;
    if (slot >= 0 && reset) {
        GlKeep *k = &gl->keep[slot];
        k->nops = 0;
        k->cur = 0;
        k->used = 0;
        k->semi_n = 0;
        k->ok = 1;
    }
}

void psxgl_keep_prim(PsxGl *gl, int slot) { gl->mv_base = slot >= 0 ? (float)(slot + 1) : 0.0f; }

void psxgl_keep_drop(PsxGl *gl) {
    for (int i = 0; i < KEEPS; i++)
        gl->keep[i].ok = 0;
}

int psxgl_keep_ok(const PsxGl *gl, int slot) {
    return slot >= 0 && slot < KEEPS && gl->keep[slot].ok && gl->keep[slot].nops > 0;
}

/* the records' texels (4 floats each): slots a texel, vertices three */
static const int mv_texels[2] = {1, 3};

int psxgl_keep_records(PsxGl *gl, int nslots, int nverts, float **slots, float **verts) {
    int n[2] = {nslots, nverts};
    GLint mt = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &mt);
    for (int i = 0; i < 2; i++) {
        int rows = (n[i] * mv_texels[i] + 1023) / 1024;
        if (rows < 1)
            rows = 1;
        if (rows > mt)
            return 0;
        if (rows > gl->mv_cap[i]) {
            int cap = rows + rows / 4;
            if (cap > mt)
                cap = mt;
            float *m = realloc(gl->mv_buf[i], sizeof *m * 4 * 1024 * (size_t)cap);
            if (!m)
                return 0;
            gl->mv_buf[i] = m;
            gl->mv_cap[i] = cap;
        }
    }
    *slots = gl->mv_buf[0];
    *verts = gl->mv_buf[1];
    return 1;
}

void psxgl_keep_upload(PsxGl *gl, int nslots, int nverts, const float *world) {
    int n[2] = {nslots, nverts};
    memcpy(gl->mv_world, world, sizeof gl->mv_world);
    for (int i = 0; i < 2; i++) {
        int rows = (n[i] * mv_texels[i] + 1023) / 1024;
        if (rows < 1)
            rows = 1;
        if (!gl->mv_tex[i])
            glGenTextures(1, &gl->mv_tex[i]);
        glActiveTexture(GL_TEXTURE7 + i); /* (their own units: 0's VRAM stays bound) */
        glBindTexture(GL_TEXTURE_2D, gl->mv_tex[i]);
        if (rows > gl->mv_rows[i]) {
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, 1024, gl->mv_cap[i], 0, GL_RGBA, GL_FLOAT, NULL);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            gl->mv_rows[i] = gl->mv_cap[i];
        }
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 1024, rows, GL_RGBA, GL_FLOAT, gl->mv_buf[i]);
    }
    glActiveTexture(GL_TEXTURE0);
}

/* the twin's depth buffers (the target's and the twinned screens') to 0:
   a kept frame's places are its own, older than the counter's */
static void keep_zclear(PsxGl *gl) {
    GlDest d;
    zbuf_for(draw_fbo(gl), gl->hw, gl->hh);
    glBindFramebuffer(GL_FRAMEBUFFER, draw_fbo(gl));
    zclear();
    for (int i = 0, r; gl->wide && (r = psxgl__wide_dest(gl, i, 0, &d)) >= 0; i++)
        if (r == 1) {
            zbuf_for(d.fbo, d.pw, d.ph);
            glBindFramebuffer(GL_FRAMEBUFFER, d.fbo);
            zclear();
        }
}

int psxgl_keep_draw(PsxGl *gl, int slot, float t, float reach) {
    if (!gl->twin || !psxgl_keep_ok(gl, slot) || !gl->mv_tex[0] || !gl->mv_tex[1])
        return 0;
    GlKeep *k = &gl->keep[slot];
    GlDest d;
    for (int i = 0; i < k->nops; i++) /* (a screen made again since: the image replayed) */
        if (k->ops[i].kind == KEEP_BATCH && k->ops[i].dest >= 0 &&
            psxgl__wide_dest(gl, k->ops[i].dest, k->ops[i].serial, &d) == 2)
            return 0;
    prof_enter(PROF_GL_DRAW);
    keep_zclear(gl);
    int s = gl->scale, grow = (int)ceilf(reach) + 2;
    glUseProgram(gl->prog_draw);
    glUniform1f(gl->u_draw_vscale, (float)s);
    glUniform1i(gl->u_draw_scale, s);
    glUniform1i(gl->u_draw_dither, gl->dither_opt < 0 ? s == 1 : gl->dither_opt);
    glUniform1i(gl->u_draw_true, psxgl__true_color(gl));
    int bound = 0, chunk = -1;
    /* the state the batches before left, set again only where it changes
       (on: pass 1's depth test, scissor and pass; blend: blend_state's, 1 on,
       2 off, -1 not known), and put back as each batch used to leave it before a
       fill, a depth clear and at the end */
    int on = 0, blend = -1, abr = -1, mc = -1, vw = -1, vh = -1, dox = 0, doy = 0, dorg = 0;
    int sx = 0, sy = 0, sw = -1, sh = -1;
    GLuint fbo = 0;
    int fbo_ok = 0;
#define KEEP_OFF()                                                                                          \
    do {                                                                                                     \
        if (on || blend != 2) {                                                                              \
            glDisable(GL_DEPTH_TEST);                                                                        \
            glDepthMask(GL_TRUE);                                                                            \
            glDisable(GL_BLEND);                                                                             \
        }                                                                                                    \
        on = 0, blend = 2;                                                                                   \
    } while (0)
    for (int i = 0; i < k->nops; i++) {
        const GlKeepOp *op = &k->ops[i];
        if (op->kind == KEEP_FILL) {
            KEEP_OFF();
            prof_leave();
            gl_fill(gl, op->x, op->y, op->w, op->h, op->color);
            prof_enter(PROF_GL_DRAW);
            bound = 0;
            continue;
        }
        if (op->kind == KEEP_ZCLEAR) {
            KEEP_OFF();
            keep_zclear(gl);
            bound = 0;
            continue;
        }
        if (op->dest < 0) {
            if (gl->tw_skip_hi)
                continue;
            GlDest h = {draw_fbo(gl), gl->ms_fbo ? 0 : gl->hi_tex, gl->thi_fbo, gl->thi_tex, gl->hw, gl->hh, 0, 0, gl->ms_fbo ? &gl->ms_dirty : NULL};
            d = h;
        } else if (psxgl__wide_dest(gl, op->dest, op->serial, &d) != 1) {
            continue;
        }
        if (!bound) {
            glUseProgram(gl->prog_draw);
            glUniform1i(gl->u_draw_move, 1);
            glUniform1f(gl->u_draw_t, t);
            for (int v = 0; v < 4; v++) {
                glUniformMatrix3fv(gl->u_draw_wa + v, 1, GL_FALSE, gl->mv_world + 12 * v);
                glUniform3fv(gl->u_draw_wb + v, 1, gl->mv_world + 12 * v + 9);
            }
            if (gl->text) {
                glActiveTexture(GL_TEXTURE3);
                glBindTexture(GL_TEXTURE_2D, gltext_texture(gl->text));
            }
            psxgl__pack_bind(gl);
            psxgl__hud_bind(gl);
            glActiveTexture(GL_TEXTURE7);
            glBindTexture(GL_TEXTURE_2D, gl->mv_tex[0]);
            glActiveTexture(GL_TEXTURE8);
            glBindTexture(GL_TEXTURE_2D, gl->mv_tex[1]);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, gl->vram_tex);
            bound = 1;
            chunk = -1;
            fbo_ok = 0, vw = -1, sw = -1, abr = mc = -1, dorg = 0;
        }
        if (op->chunk != chunk) {
            glBindVertexArray(k->chunks[op->chunk].vao);
            chunk = op->chunk;
        }
        if (!fbo_ok || d.fbo != fbo) {
            zbuf_for(d.fbo, d.pw, d.ph);
            glBindFramebuffer(GL_FRAMEBUFFER, d.fbo);
            fbo = d.fbo, fbo_ok = 1;
        }
        if (d.pw != vw || d.ph != vh) {
            glViewport(0, 0, d.pw, d.ph);
            glUniform2f(gl->u_draw_size, (float)d.pw, (float)d.ph);
            vw = d.pw, vh = d.ph;
        }
        if (!on) {
            glEnable(GL_SCISSOR_TEST);
            glUniform1i(gl->u_draw_pass, 1);
            glEnable(GL_DEPTH_TEST);
            glDepthFunc(GL_ALWAYS);
            glDepthMask(GL_TRUE);
            on = 1;
        }
        const Box *c = &op->clip;
        if (c->x0 * s != sx || c->y0 * s != sy || (c->x1 - c->x0 + 1) * s != sw || (c->y1 - c->y0 + 1) * s != sh) {
            sx = c->x0 * s, sy = c->y0 * s, sw = (c->x1 - c->x0 + 1) * s, sh = (c->y1 - c->y0 + 1) * s;
            glScissor(sx, sy, sw, sh);
        }
        if (op->abr != abr) {
            glUniform1i(gl->u_draw_abr, op->abr);
            abr = op->abr;
        }
        if (op->mask_check != mc) {
            glUniform1i(gl->u_draw_mask_check, op->mask_check);
            mc = op->mask_check;
        }
        if (!dorg || d.dox != dox || d.doy != doy) {
            glUniform2i(gl->u_draw_dorg, d.dox, d.doy);
            dox = d.dox, doy = d.doy, dorg = 1;
        }
        GlBatch bs;
        bs.mask_check = op->mask_check;
        if (blend != (op->mask_check ? 1 : 2)) {
            blend_state(&bs, 1);
            blend = op->mask_check ? 1 : 2;
        }
        glDrawArrays(GL_TRIANGLES, op->first, op->count);
        gl->st.draws++;
        if (op->semi) {
            /* (the semi-transparent primitives' box as the frame had it,
               grown by the farthest move, within the drawing area) */
            Box u = op->su;
            u.x0 -= grow, u.y0 -= grow, u.x1 += grow, u.y1 += grow;
            if (u.x0 < c->x0) u.x0 = c->x0;
            if (u.y0 < c->y0) u.y0 = c->y0;
            if (u.x1 > c->x1) u.x1 = c->x1;
            if (u.y1 > c->y1) u.y1 = c->y1;
            glDisable(GL_SCISSOR_TEST);
            glBindFramebuffer(GL_READ_FRAMEBUFFER, d.fbo);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, d.copy_fbo);
            glBlitFramebuffer(u.x0 * s, u.y0 * s, (u.x1 + 1) * s, (u.y1 + 1) * s, u.x0 * s, u.y0 * s, (u.x1 + 1) * s,
                              (u.y1 + 1) * s, GL_COLOR_BUFFER_BIT, GL_NEAREST);
            glBindFramebuffer(GL_FRAMEBUFFER, d.fbo);
            glEnable(GL_SCISSOR_TEST);
            glActiveTexture(GL_TEXTURE2);
            glBindTexture(GL_TEXTURE_2D, d.copy_tex);
            glActiveTexture(GL_TEXTURE0);
            glUniform1i(gl->u_draw_pass, 2);
            blend_state(&bs, 2);
            glDepthFunc(GL_GREATER);
            glDepthMask(GL_FALSE);
            glDrawArrays(GL_TRIANGLES, op->first, op->count);
            gl->st.draws++;
            on = 0, blend = 2; /* (pass 2's depth and blending: set again for the next) */
        }
        if (d.ms_dirty)
            *d.ms_dirty = 1;
        gl->st.batches++;
    }
    on = 1; /* (pass 2's too) */
    KEEP_OFF();
#undef KEEP_OFF
    glUseProgram(gl->prog_draw);
    glUniform1i(gl->u_draw_move, 0);
    keep_zclear(gl); /* (as the replays expect it: below every place) */
    prof_leave();
    return 1;
}

static void flush_hi(PsxGl *gl) {
    GlDest d = {draw_fbo(gl), gl->ms_fbo ? 0 : gl->hi_tex, gl->thi_fbo, gl->thi_tex, gl->hw, gl->hh, 0, 0,
                gl->ms_fbo ? &gl->ms_dirty : NULL};
    psxgl__flush_batch(gl, &gl->hb, &d);
}

/* every batch drawn: before anything changes the native image, which the
   batches' primitives read their texels from */
static void flush(PsxGl *gl) {
    flush_hi(gl);
    if (gl->wide)
        psxgl__wide_flush(gl);
}

static int box_overlap(const Box *a, const Box *b) {
    return a->x0 <= b->x1 && b->x0 <= a->x1 && a->y0 <= b->y1 && b->y0 <= a->y1;
}

/* the texels and CLUT a textured primitive can read, brought down; uv the
   range of its texture coordinates */
static void need_texture(PsxGl *gl, const PsxDrawState *st, int umin, int umax, int vmin, int vmax) {
    if (!gl->dirty_gen || gl->twin) /* (the twin: VRAM's textures as they are) */
        return;
    if (st->tw_mask_x)
        umin = 0, umax = 255;
    if (st->tw_mask_y)
        vmin = 0, vmax = 255;
    int sh = st->tex_depth == 0 ? 2 : st->tex_depth == 1 ? 1 : 0;
    int x = st->tpage_x + (umin >> sh), w = (umax >> sh) - (umin >> sh) + 1;
    int y = st->tpage_y + vmin, h = vmax - vmin + 1;
    int cw = st->tex_depth == 0 ? 16 : 256;
    int t = any_dirty(gl, x, y, w, h), c = st->tex_depth < 2 && any_dirty(gl, st->clut_x, st->clut_y, cw, 1);
    if (!t && !c)
        return;
    if (gl->hb.nv)
        gl->st.flush_texture++;
    if (t)
        sync_down(gl, x, y, w, h);
    if (c)
        sync_down(gl, st->clut_x, st->clut_y, cw, 1);
}

/* whether triangles a and b can't have a pixel in common: an edge of one
   with the other wholly beyond it, by a margin (GL snaps the vertices to a
   sub-pixel grid), or exactly the other's edge too, with the two on its
   sides (GL's rule, as the GPU's, gives the edge's pixels to one) */
static int tri_side_apart(const GlSemi *a, const GlSemi *b) {
    for (int e = 0; e < 3; e++) {
        double px = a->x[e], py = a->y[e], qx = a->x[(e + 1) % 3], qy = a->y[(e + 1) % 3];
        double ex = qx - px, ey = qy - py;
        double r = ex * (a->y[(e + 2) % 3] - py) - ey * (a->x[(e + 2) % 3] - px);
        if (r == 0)
            return 0;
        double sgn = r > 0 ? 1 : -1, margin = (1.0 / 64) * (__builtin_fabs(ex) + __builtin_fabs(ey));
        int beyond = 0, on = 0;
        for (int i = 0; i < 3; i++) {
            double d = sgn * (ex * (b->y[i] - py) - ey * (b->x[i] - px));
            if (d < -margin)
                beyond++;
            else if (d == 0 && ((b->x[i] == px && b->y[i] == py) || (b->x[i] == qx && b->y[i] == qy)))
                on++;
            else if (d < 0)
                ; /* within the margin */
            else
                break;
        }
        if (beyond == 3 || (beyond == 1 && on == 2))
            return 1;
    }
    return 0;
}

static int semi_overlap(const GlSemi *a, const GlSemi *b) {
    if (!box_overlap(&a->b, &b->b))
        return 0;
    if (a->tri && b->tri && (tri_side_apart(a, b) || tri_side_apart(b, a)))
        return 0;
    return 1;
}

/* the grid's cells a box covers */
#define GRID_RANGE(bx, cx0, cy0, cx1, cy1) \
    int cx0 = (bx).x0 < 0 ? 0 : (bx).x0 / GRID_CELL, cy0 = (bx).y0 < 0 ? 0 : (bx).y0 / GRID_CELL; \
    int cx1 = (bx).x1 / GRID_CELL, cy1 = (bx).y1 / GRID_CELL; \
    if (cx1 >= GRID_W) cx1 = GRID_W - 1; \
    if (cy1 >= GRID_H) cy1 = GRID_H - 1

/* whether shape s overlaps one of b's semi-transparent ones (a quad's
   second triangle too: the first's shared edge keeps them apart, unless the
   quad folds over itself) */
static int semi_hit(GlBatch *b, const GlSemi *s) {
    unsigned seen = ++b->seen;
    GRID_RANGE(s->b, cx0, cy0, cx1, cy1);
    for (int cy = cy0; cy <= cy1; cy++)
        for (int cx = cx0; cx <= cx1; cx++) {
            int c = cy * GRID_W + cx;
            if (b->cell_gen[c] != b->gen)
                continue;
            for (int32_t n = b->cell[c]; n >= 0; n = b->node_next[n]) {
                GlSemi *o = &b->semis[b->node_semi[n]];
                if (o->seen == seen)
                    continue;
                o->seen = seen;
                if (semi_overlap(s, o))
                    return 1;
            }
        }
    return 0;
}

/* shape s kept as b's semi-transparent primitive's (0: no room) */
static int semi_add(GlBatch *b, const GlSemi *s) {
    GRID_RANGE(s->b, cx0, cy0, cx1, cy1);
    if (b->nsemi == MAX_SEMI || b->nnode + (cx1 - cx0 + 1) * (cy1 - cy0 + 1) > b->cap_node)
        return 0;
    int k = b->nsemi++;
    b->semis[k] = *s;
    b->semis[k].seen = 0;
    for (int cy = cy0; cy <= cy1; cy++)
        for (int cx = cx0; cx <= cx1; cx++) {
            int c = cy * GRID_W + cx;
            if (b->cell_gen[c] != b->gen)
                b->cell_gen[c] = b->gen, b->cell[c] = -1;
            b->node_semi[b->nnode] = k;
            b->node_next[b->nnode] = b->cell[c];
            b->cell[c] = b->nnode++;
        }
    if (k == 0)
        b->su = s->b;
    else {
        if (s->b.x0 < b->su.x0) b->su.x0 = s->b.x0;
        if (s->b.y0 < b->su.y0) b->su.y0 = s->b.y0;
        if (s->b.x1 > b->su.x1) b->su.x1 = s->b.x1;
        if (b->su.y1 < s->b.y1) b->su.y1 = s->b.y1;
    }
    return 1;
}

/* room for n vertices in batch b, which the primitive (box bx, semi or not,
   its state) may join; a batch that it can't is drawn first (the target's:
   all of them, as gl_wide.c's are drawn whenever it is).  tx, ty: a
   triangle's corners (NULL: the box alone).  Opaque primitives join
   whatever they overlap (the depth test keeps the order); a semi-
   transparent one can't overlap another of the batch, as pass 2 blends
   each pixel once (and with E6's mask check nothing may overlap one) */
static GlVtx *batch_room_tri(PsxGl *gl, GlBatch *b, const PsxPrim *p, Box bx, int semi, int n, const float *tx,
                             const float *ty) {
    const PsxDrawState *st = &p->st;
    Box clip = {st->clip_x0, st->clip_y0, st->clip_x1, st->clip_y1};
    int mc = st->mask_check != 0;
    if (b->open) {
        int ok = 1;
        if (b->nv + n > MAX_VERTS) {
            ok = 0;
            gl->st.flush_full++;
        } else if (memcmp(&clip, &b->clip, sizeof clip) || mc != b->mask_check ||
                   (semi && b->semi && st->abr != b->abr)) {
            ok = 0;
            gl->st.flush_state++;
        } else if ((semi || mc) && b->nsemi) {
            GlSemi sh = {bx, {0}, {0}, 0, 0};
            if (tx) {
                memcpy(sh.x, tx, sizeof sh.x);
                memcpy(sh.y, ty, sizeof sh.y);
                sh.tri = 1;
            }
            if (semi_hit(b, &sh)) {
                ok = 0;
                gl->st.flush_overlap++;
            }
        }
        if (!ok) {
            if (b->hi)
                flush_hi(gl);
            else
                psxgl__wide_flush(gl);
        }
    }
    if (!b->open) {
        b->open = 1;
        b->clip = clip;
        b->mask_check = mc;
        b->abr = st->abr;
    }
    if (semi) {
        GlSemi sh = {bx, {0}, {0}, 0, 0};
        if (tx) {
            memcpy(sh.x, tx, sizeof sh.x);
            memcpy(sh.y, ty, sizeof sh.y);
            sh.tri = 1;
        }
        if (!semi_add(b, &sh)) {
            gl->st.flush_full++;
            if (b->hi)
                flush_hi(gl);
            else
                psxgl__wide_flush(gl);
            b->open = 1;
            b->clip = clip;
            b->mask_check = mc;
            b->abr = st->abr;
            semi_add(b, &sh);
        }
        b->semi = 1;
        b->abr = st->abr;
        if (gl->mv_base > 0 && gl->keep_cur >= 0 && !gl->twin)
            keep_semi(gl, (int)gl->mv_base - 1);
    }
    GlVtx *v = &b->v[b->nv];
    b->nv += n;
    return v;
}

static GlVtx *batch_room(PsxGl *gl, GlBatch *b, const PsxPrim *p, Box bx, int semi, int n) {
    return batch_room_tri(gl, b, p, bx, semi, n, NULL, NULL);
}

/* the box (inclusive, native) clipped to the drawing area; 0 if empty */
static int clip_box(const PsxDrawState *st, Box *b) {
    if (b->x0 < st->clip_x0) b->x0 = st->clip_x0;
    if (b->y0 < st->clip_y0) b->y0 = st->clip_y0;
    if (b->x1 > st->clip_x1) b->x1 = st->clip_x1;
    if (b->y1 > st->clip_y1) b->y1 = st->clip_y1;
    return b->x0 <= b->x1 && b->y0 <= b->y1;
}

/* the triangle's shared fields (everything but the position) */
static void fill_common(const PsxGl *gl, GlVtx *t, const PsxPrim *p, int flags) {
    const PsxDrawState *st = &p->st;
    memset(t, 0, sizeof *t);
    t->z = gl->zcur;
    t->c1[1] = (uint8_t)flags;
    t->tex[0] = (uint16_t)(st->tpage_x | st->tex_depth << 12);
    t->tex[1] = st->tpage_y;
    t->tex[2] = st->clut_x;
    t->tex[3] = st->clut_y;
    t->tw[0] = st->tw_mask_x, t->tw[1] = st->tw_mask_y, t->tw[2] = st->tw_ofs_x, t->tw[3] = st->tw_ofs_y;
}

static int prim_flags(const PsxGl *gl, const PsxPrim *p, int dither_ok) {
    int f = 0, textured = p->flags & PSXPRIM_TEXTURED, raw = p->flags & PSXPRIM_RAW;
    if (textured)
        f |= VF_TEXTURED;
    if (textured && raw)
        f |= VF_RAW;
    if (p->flags & PSXPRIM_SEMI)
        f |= VF_SEMI;
    if (dither_ok && p->st.dither && ((p->flags & PSXPRIM_SHADED) || (textured && !raw)))
        f |= VF_DITHER;
    if (p->st.mask_set)
        f |= VF_MASKSET;
    (void)gl;
    return f;
}

/* ------------------------------------------------------------------ */
/* polygons */

static inline int iabs(int v) { return v < 0 ? -v : v; }

typedef struct {
    float x, y;
    int ix, iy;
    int u, v, r, g, b;
    float w;                      /* 1 / depth (the precise hint's), or 0 */
    int k;                        /* the primitive's corner */
} TV;

/* one triangle, as gpu_soft.c's draw_triangle decides what it draws and
   its plane; precise: its vertices' x, y are sub-pixel (gl_precise.c), pr
   its precise hint (perspective, filtering) or NULL */
static void tri(PsxGl *gl, GlBatch *b, const PsxPrim *p, TV a, TV bb, TV c, int flags, int precise,
                const PsxGlPrecise *pr, const GlExtra *ex) {
    TV v[3] = {a, bb, c};
    unsigned cv;
    if (v[1].ix <= v[0].ix)
        cv = v[2].ix <= v[1].ix ? 4 : 2;
    else
        cv = v[2].ix < v[0].ix ? 4 : 1;
#define TSWAP(i, j) do { TV t_ = v[i]; v[i] = v[j]; v[j] = t_; } while (0)
    if (v[2].iy < v[1].iy) {
        TSWAP(2, 1);
        cv = ((cv >> 1) & 2) | ((cv << 1) & 4) | (cv & 1);
    }
    if (v[1].iy < v[0].iy) {
        TSWAP(1, 0);
        cv = ((cv >> 1) & 1) | ((cv << 1) & 2) | (cv & 4);
    }
    if (v[2].iy < v[1].iy) {
        TSWAP(2, 1);
        cv = ((cv >> 1) & 2) | ((cv << 1) & 4) | (cv & 1);
    }
#undef TSWAP
    const TV *core = &v[cv >> 1];
    if (v[2].iy - v[0].iy >= 512)
        return;
    if (iabs(v[2].ix - v[0].ix) >= 1024 || iabs(v[2].ix - v[1].ix) >= 1024 || iabs(v[1].ix - v[0].ix) >= 1024)
        return;
    const TV *A = &v[0], *B = &v[1], *C = &v[2];
    int64_t denom = (int64_t)(B->ix - A->ix) * (C->iy - B->iy) - (int64_t)(C->ix - B->ix) * (B->iy - A->iy);
    double fden = (double)(B->x - A->x) * (C->y - B->y) - (double)(C->x - B->x) * (B->y - A->y);
    /* (a triangle the integers make flat has an area of its own with the
       precise vertices: drawn, so no crack is left where it was) */
    if (precise ? fden == 0 : (!denom || v[0].iy == v[2].iy))
        return;
    Box box = {A->ix, A->iy, A->ix, C->iy - 1};
    for (int i = 0; i < 3; i++) {
        if (v[i].ix < box.x0) box.x0 = v[i].ix;
        if (v[i].ix > box.x1) box.x1 = v[i].ix;
    }
    box.x1--;
    if (precise) { /* the precise vertices may reach further: their own box */
        float x0 = A->x, x1 = A->x, y0 = A->y, y1 = A->y;
        for (int i = 1; i < 3; i++) {
            if (v[i].x < x0) x0 = v[i].x;
            if (v[i].x > x1) x1 = v[i].x;
            if (v[i].y < y0) y0 = v[i].y;
            if (v[i].y > y1) y1 = v[i].y;
        }
        box.x0 = (int)__builtin_floorf(x0) - 1, box.x1 = (int)__builtin_ceilf(x1) + 1;
        box.y0 = (int)__builtin_floorf(y0) - 1, box.y1 = (int)__builtin_ceilf(y1) + 1;
    }
    /* (outside the drawing area: nothing to draw, but a kept frame's
       movable triangle is kept, an in-between image may move it in; the
       scissor leaves the frame's pixels as they are, and it joins its batch
       as an opaque one, no pixel of its own to order) */
    int outside = !clip_box(&p->st, &box);
    if (outside && !(gl->mv_base > 0 && gl->keep_cur >= 0 && !gl->twin && !(b->hi && gl->wide)))
        return; /* (the 4:3 target's: with the wide picture its own in-between isn't drawn) */
    int semi = !outside && ((p->flags & PSXPRIM_SEMI) != 0 || (ex && ex->semi && (ex->ef & (EF_REPL | EF_VEC))));
    float tx[3] = {A->x, B->x, C->x}, ty[3] = {A->y, B->y, C->y};
    GlVtx *out = batch_room_tri(gl, b, p, box, semi, 3, tx, ty);
    GlVtx *t = out; /* (made in place, then copied to the other two corners) */
    fill_common(gl, t, p, flags);
    t->cx = (float)core->ix, t->cy = (float)core->iy;
    t->c0[0] = (uint8_t)core->u, t->c0[1] = (uint8_t)core->v, t->c0[2] = (uint8_t)core->r, t->c0[3] = (uint8_t)core->g;
    t->c1[0] = (uint8_t)core->b;
#define DX(f) (int32_t)((((int64_t)(B->f - A->f) * (C->iy - B->iy) - (int64_t)(C->f - B->f) * (B->iy - A->iy)) * 4096) / denom)
#define DY(f) (int32_t)((((int64_t)(B->ix - A->ix) * (C->f - B->f) - (int64_t)(C->ix - B->ix) * (B->f - A->f)) * 4096) / denom)
    if (denom && !precise) { /* (precise: the floating-point plane's, below) */
        t->dx[0] = DX(u), t->dx[1] = DX(v), t->dx[2] = DX(r), t->dx[3] = DX(g), t->db[0] = DX(b);
        t->dy[0] = DY(u), t->dy[1] = DY(v), t->dy[2] = DY(r), t->dy[3] = DY(g), t->db[1] = DY(b);
    }
#undef DX
#undef DY
    if (precise) {
        /* the plane from the precise positions, in floating point */
        {
#define FDX(f) (int32_t)(((double)(B->f - A->f) * (C->y - B->y) - (double)(C->f - B->f) * (B->y - A->y)) * 4096 / fden)
#define FDY(f) (int32_t)(((double)(B->x - A->x) * (C->f - B->f) - (double)(C->x - B->x) * (B->f - A->f)) * 4096 / fden)
            t->dx[0] = FDX(u), t->dx[1] = FDX(v), t->dx[2] = FDX(r), t->dx[3] = FDX(g), t->db[0] = FDX(b);
            t->dy[0] = FDY(u), t->dy[1] = FDY(v), t->dy[2] = FDY(r), t->dy[3] = FDY(g), t->db[1] = FDY(b);
#undef FDX
#undef FDY
            t->cx = core->x, t->cy = core->y;
        }
    }
    if (pr && (flags & VF_TEXTURED)) {
        float px[3] = {A->x, B->x, C->x}, py[3] = {A->y, B->y, C->y}, pw[3] = {A->w, B->w, C->w};
        int pu[3] = {A->u, B->u, C->u}, pv[3] = {A->v, B->v, C->v};
        psxgl__precise_tri(gl, t, pr, px, py, pu, pv, pw);
    }
    if (ex && ex->ef && (flags & VF_TEXTURED)) { /* gl_pack.c's */
        t->c1[2] |= (uint8_t)ex->ef;
        if (ex->ef & (EF_SHARP | EF_XBR | EF_VEC))
            memcpy(t->uvb, ex->uvb, 4);
        memcpy(t->rb, ex->rb, sizeof t->rb);
        memcpy(t->rbox, ex->rbox, sizeof t->rbox);
        memcpy(t->rk, ex->rk, sizeof t->rk);
        if (ex->ef & EF_REPL)
            gl->st.pack_tris++;
        if (ex->ef & EF_VEC)
            gl->st.hud_tris++;
    }
    out[1] = out[2] = *t;
    for (int i = 0; i < 3; i++) {
        out[i].x = v[i].x;
        out[i].y = v[i].y;
        out[i].mv = gl->mv_base > 0 ? gl->mv_base + (float)v[i].k : 0.0f;
    }
    if (b->hi && !outside)
        mark_dirty(gl, box);
    gl->st.tris += !outside;
}

/* --hd-text: a character's quad (an axis-aligned flat textured quad whose
   hint is a PsxGlGlyph) from its outline glyph (gl_text.c), above scale 1;
   0: draw it as it is */
static int glyph_quad(PsxGl *gl, GlBatch *b, const PsxPrim *p, const PsxGlGlyph *g) {
    const PsxVertex *v = p->v;
    if (gl->scale == 1 || !gltext_has_font(gl->text, g->font) || p->nverts != 4 ||
        (p->flags & (PSXPRIM_SHADED | PSXPRIM_TEXTURED)) != PSXPRIM_TEXTURED || p->st.tw_mask_x || p->st.tw_mask_y)
        return 0;
    if (v[0].x != v[2].x || v[1].x != v[3].x || v[0].y != v[1].y || v[2].y != v[3].y)
        return 0;
    int x0 = v[0].x, y0 = v[0].y, x1 = v[1].x, y1 = v[2].y;
    if (x1 <= x0 || y1 <= y0 || x1 - x0 >= 1024 || y1 - y0 >= 512)
        return 0;
    if (v[1].u <= v[0].u || v[2].v <= v[0].v || v[1].u != v[3].u || v[2].u != v[0].u || v[1].v != v[0].v ||
        v[3].v != v[2].v)
        return 0;
    /* (a quad larger than its cell: its image at as many texels more) */
    int mx = (x1 - x0 + g->cell_w - 1) / g->cell_w, my = (y1 - y0 + g->cell_h - 1) / g->cell_h;
    int m = mx > my ? mx : my;
    int k = gl->scale * (m < 1 ? 1 : m > 4 ? 4 : m);
    const GlTextImage *im = gltext_lookup(gl->text, gl, p, g, k);
    if (!im)
        return 0;
    gl->st.glyphs++;
    Box box = {x0, y0, x1 - 1, y1 - 1};
    if (!clip_box(&p->st, &box))
        return 1;
    /* (its edges are blended in pass 2: kept apart as a semi-transparent
       primitive is) */
    GlVtx *out = batch_room(gl, b, p, box, 1, 6);
    GlVtx t;
    fill_common(gl, &t, p, prim_flags(gl, p, 1) | VF_GLYPH);
    t.tex[0] = (uint16_t)im->ax, t.tex[1] = (uint16_t)im->ay;
    t.tw[0] = (uint8_t)(im->ink & 255), t.tw[1] = (uint8_t)(im->ink >> 8);
    t.tw[2] = (uint8_t)(im->shade & 255), t.tw[3] = (uint8_t)(im->shade >> 8);
    t.cx = (float)x0, t.cy = (float)y0;
    t.c0[2] = v[0].r, t.c0[3] = v[0].g, t.c1[0] = v[0].b;
    /* (the quad's own texture coordinates' slope, as the GPU steps them: a
       quad w pixels wide from u to u + w - 1 shows its texels a little
       wider than one a pixel, and so does the glyph) */
    t.dx[0] = (int32_t)((int64_t)(v[1].u - v[0].u) * im->k * 4096 / (x1 - x0));
    t.dy[1] = (int32_t)((int64_t)(v[2].v - v[0].v) * im->k * 4096 / (y1 - y0));
    float fx0 = (float)x0, fy0 = (float)y0, fx1 = (float)x1, fy1 = (float)y1;
    float xy[6][2] = {{fx0, fy0}, {fx1, fy0}, {fx0, fy1}, {fx1, fy0}, {fx1, fy1}, {fx0, fy1}};
    static const uint8_t corner[6] = {0, 1, 2, 1, 3, 2}; /* (the quad's corners: v[0..3]) */
    for (int i = 0; i < 6; i++) {
        out[i] = t;
        out[i].x = xy[i][0];
        out[i].y = xy[i][1];
        out[i].mv = gl->mv_base > 0 ? gl->mv_base + (float)corner[i] : 0.0f;
    }
    if (b->hi)
        mark_dirty(gl, box);
    gl->st.tris += 2;
    return 1;
}

int psxgl_text_set(PsxGl *gl, int font, const unsigned char *ttf, const PsxGlTextShadow *shadow) {
    flush(gl);
    if (!gl->text) {
        if (!ttf)
            return 1;
        gl->text = gltext_new();
        if (!gl->text)
            return 0;
    }
    return gltext_set_font(gl->text, font, ttf, shadow);
}

/* --hd-hud: a convex polygon of the HUD, (x, y)[0..n-1] round it (n up to
   4, native positions), drawn with its edges anti-aliased at the target's
   resolution: grown by a pixel of the target and cut into triangles, each
   carrying the polygon's edges as planes (a x + b y + c, the distance
   inside in native pixels: pu, pv, pw, the fourth's bits in rb and rbox),
   from which the shader takes each pixel's coverage at its centre (the
   nearest edge's).  t: the triangles' fields (fill_common's, VF_AA added
   here, and the colours' plane).  0 if it isn't convex (or has no area):
   drawn as the GPU would.  ck: each of (x, y)'s corner of the primitive
   for a kept frame's moves (its slot's offset, a line's corner 1's weight:
   GlVtx.mv), each grown corner taking its nearest's */
static int aa_shape(PsxGl *gl, GlBatch *b, const PsxPrim *p, GlVtx *t, const float *x, const float *y, int n,
                    const uint8_t (*ck)[2]) {
    double px[4], py[4];
    int m = 0;
    /* (the corners, without repeats or corners on a straight edge) */
    for (int i = 0; i < n; i++) {
        if (m && fabs(x[i] - px[m - 1]) < 1e-4 && fabs(y[i] - py[m - 1]) < 1e-4)
            continue;
        px[m] = x[i], py[m] = y[i], m++;
    }
    if (m > 1 && fabs(px[0] - px[m - 1]) < 1e-4 && fabs(py[0] - py[m - 1]) < 1e-4)
        m--;
    for (int pass = 0; pass < 2 && m >= 3; pass++)
        for (int i = 0; i < m && m >= 3; i++) {
            int h = (i + m - 1) % m, j = (i + 1) % m;
            double c = (px[i] - px[h]) * (py[j] - py[i]) - (py[i] - py[h]) * (px[j] - px[i]);
            if (fabs(c) < 1e-6) {
                for (int k = i; k < m - 1; k++)
                    px[k] = px[k + 1], py[k] = py[k + 1];
                m--, i--;
            }
        }
    if (m < 3)
        return 0;
    double area = 0, cx = 0, cy = 0;
    for (int i = 0; i < m; i++) {
        int j = (i + 1) % m;
        area += px[i] * py[j] - px[j] * py[i];
        cx += px[i] / m, cy += py[i] / m;
    }
    for (int i = 0; i < m; i++) {
        int j = (i + 1) % m, k = (i + 2) % m;
        double c = (px[j] - px[i]) * (py[k] - py[j]) - (py[j] - py[i]) * (px[k] - px[j]);
        if (c * area <= 0)
            return 0;
    }
    /* the edges, inwards; the corners of the polygon grown by g */
    double e[4][3], g = 1.0 / gl->scale, gx[4], gy[4];
    for (int i = 0; i < m; i++) {
        int j = (i + 1) % m;
        double ex = px[j] - px[i], ey = py[j] - py[i], len = sqrt(ex * ex + ey * ey);
        double a = -ey / len, bb = ex / len;
        if (a * (cx - px[i]) + bb * (cy - py[i]) < 0)
            a = -a, bb = -bb;
        e[i][0] = a, e[i][1] = bb, e[i][2] = -(a * px[i] + bb * py[i]);
    }
    Box box = {1 << 30, 1 << 30, -(1 << 30), -(1 << 30)};
    for (int i = 0; i < m; i++) {
        const double *e0 = e[(i + m - 1) % m], *e1 = e[i];
        double det = e0[0] * e1[1] - e1[0] * e0[1];
        double r0 = -g - e0[2], r1 = -g - e1[2];
        gx[i] = (r0 * e1[1] - r1 * e0[1]) / det;
        gy[i] = (e0[0] * r1 - e1[0] * r0) / det;
        int x0 = (int)floor(gx[i]), y0 = (int)floor(gy[i]), x1 = (int)ceil(gx[i]), y1 = (int)ceil(gy[i]);
        if (x0 < box.x0) box.x0 = x0;
        if (y0 < box.y0) box.y0 = y0;
        if (x1 > box.x1) box.x1 = x1;
        if (y1 > box.y1) box.y1 = y1;
    }
    if (box.x1 - box.x0 >= 1024 || box.y1 - box.y0 >= 512)
        return 0;
    if (!clip_box(&p->st, &box))
        return 1;
    GlVtx *out = batch_room(gl, b, p, box, 1, (m - 2) * 3);
    t->c1[1] |= VF_AA;
    for (int k = 0; k < 3; k++) {
        t->pu[k] = (float)e[0][k];
        t->pv[k] = (float)e[1][k];
        t->pw[k] = (float)e[2][k];
    }
    float e3[3] = {0, 0, 1e6f};
    if (m == 4)
        e3[0] = (float)e[3][0], e3[1] = (float)e[3][1], e3[2] = (float)e[3][2];
    uint32_t bits[3];
    memcpy(bits, e3, sizeof bits);
    t->rb[0] = (int32_t)bits[0], t->rb[1] = (int32_t)bits[1];
    t->rbox[0] = (uint16_t)(bits[2] & 0xFFFF), t->rbox[1] = (uint16_t)(bits[2] >> 16);
    for (int i = 1; i + 1 < m; i++) {
        int c[3] = {0, i, i + 1};
        for (int k = 0; k < 3; k++) {
            *out = *t;
            out->x = (float)gx[c[k]];
            out->y = (float)gy[c[k]];
            if (gl->mv_base > 0) {
                int near = 0;
                double best = 1e30;
                for (int j = 0; j < n; j++) {
                    double dx = x[j] - gx[c[k]], dy = y[j] - gy[c[k]];
                    if (dx * dx + dy * dy < best)
                        best = dx * dx + dy * dy, near = j;
                }
                out->mv = gl->mv_base + ck[near][0];
                out->c1[3] = ck[near][1];
            }
            out++;
        }
    }
    if (b->hi)
        mark_dirty(gl, box);
    gl->st.tris += m - 2;
    gl->st.hud_shapes++;
    return 1;
}

/* --hd-hud: a flat polygon of the HUD (one colour, or a triangle's
   shading) anti-aliased (aa_shape); 0: drawn as the GPU would */
static int aa_poly(PsxGl *gl, GlBatch *b, const PsxPrim *p, const TV *v, int n) {
    int shaded = (p->flags & PSXPRIM_SHADED) != 0;
    for (int i = 1; i < n && shaded && n == 4; i++)
        if (v[i].r != v[0].r || v[i].g != v[0].g || v[i].b != v[0].b)
            return 0; /* (a quad's two planes) */
    GlVtx t;
    fill_common(gl, &t, p, prim_flags(gl, p, 1));
    t.cx = v[0].x, t.cy = v[0].y;
    t.c0[2] = (uint8_t)v[0].r, t.c0[3] = (uint8_t)v[0].g, t.c1[0] = (uint8_t)v[0].b;
    if (shaded && n == 3) {
        double x1 = v[1].x - v[0].x, y1 = v[1].y - v[0].y, x2 = v[2].x - v[0].x, y2 = v[2].y - v[0].y;
        double den = x1 * y2 - x2 * y1;
        if (den == 0)
            return 0;
#define PDX(f) (int32_t)(((double)(v[1].f - v[0].f) * y2 - (double)(v[2].f - v[0].f) * y1) * 4096 / den)
#define PDY(f) (int32_t)((x1 * (double)(v[2].f - v[0].f) - x2 * (double)(v[1].f - v[0].f)) * 4096 / den)
        t.dx[2] = PDX(r), t.dx[3] = PDX(g), t.db[0] = PDX(b);
        t.dy[2] = PDY(r), t.dy[3] = PDY(g), t.db[1] = PDY(b);
#undef PDX
#undef PDY
    }
    /* (a quad's corners round it: 0, 1, 3, 2) */
    float x[4] = {v[0].x, v[1].x, n == 4 ? v[3].x : v[2].x, v[2].x};
    float y[4] = {v[0].y, v[1].y, n == 4 ? v[3].y : v[2].y, v[2].y};
    const uint8_t ck[4][2] = {{0, 0}, {1, 0}, {(uint8_t)(n == 4 ? 3 : 2), 0}, {2, 0}};
    return aa_shape(gl, b, p, &t, x, y, n, ck);
}

/* --hd-hud: the pixels of the target a texel of an image becomes (the
   texture map's largest stretch, from the polygon's first three corners) */
static int hud_k(const PsxGl *gl, const TV *v) {
    double du1 = v[1].u - v[0].u, dv1 = v[1].v - v[0].v, du2 = v[2].u - v[0].u, dv2 = v[2].v - v[0].v;
    double det = du1 * dv2 - du2 * dv1;
    if (det == 0)
        return gl->scale;
    /* J = X U^-1: d(x, y)/d(u, v) */
    double x1 = v[1].x - v[0].x, y1 = v[1].y - v[0].y, x2 = v[2].x - v[0].x, y2 = v[2].y - v[0].y;
    double a = (x1 * dv2 - x2 * dv1) / det, bb = (x2 * du1 - x1 * du2) / det;
    double c = (y1 * dv2 - y2 * dv1) / det, d = (y2 * du1 - y1 * du2) / det;
    double s2 = a * a + bb * bb + c * c + d * d, q = sqrt((a * a + bb * bb - c * c - d * d) * (a * a + bb * bb - c * c - d * d) +
                                                         4 * (a * c + bb * d) * (a * c + bb * d));
    double sig = sqrt((s2 + q) / 2);
    int k = (int)floor(sig * gl->scale + 0.5);
    return k < 1 ? 1 : k > 16 ? 16 : k;
}

/* the polygon's triangles into b (the precise hint's offsets are from the
   primitive's vertices, so gl_wide.c's moved ones keep them) */
static void poly_into(PsxGl *gl, GlBatch *b, const PsxPrim *p) {
    next_z(gl);
    const PsxGlGlyph *gh = psxhint_find(p->hint, PSXGL_GLYPH_MAGIC);
    if (gh && gl->text && glyph_quad(gl, b, p, gh))
        return;
    const PsxGlHud *hh = gl->scale > 1 && psxgl__hud_on(gl) ? psxhint_find(p->hint, PSXGL_HUD_MAGIC) : NULL;
    const PsxGlPrecise *pr = psxgl__precise(gl, p);
    int precise = pr && (pr->moved || gl->enh.subpixel);
    TV v[4];
    int n = p->nverts;
    int umin = 255, umax = 0, vmin = 255, vmax = 0;
    for (int i = 0; i < n; i++) {
        const PsxVertex *s = &p->v[i];
        const PsxVertex *cs = (p->flags & PSXPRIM_SHADED) ? s : &p->v[0];
        v[i].ix = s->x, v[i].iy = s->y;
        v[i].k = i;
        v[i].x = precise ? (float)s->x + pr->dx[i] : (float)s->x;
        v[i].y = precise ? (float)s->y + pr->dy[i] : (float)s->y;
        v[i].w = pr ? pr->w[i] : 0;
        v[i].u = s->u, v[i].v = s->v;
        v[i].r = cs->r, v[i].g = cs->g, v[i].b = cs->b;
        if (s->u < umin) umin = s->u;
        if (s->u > umax) umax = s->u;
        if (s->v < vmin) vmin = s->v;
        if (s->v > vmax) vmax = s->v;
    }
    if (hh && hh->kind == PSXGL_HUD_SHAPE && !(p->flags & PSXPRIM_TEXTURED) && aa_poly(gl, b, p, v, n))
        return;
    if ((b->hi || gl->wide_only || gl->tw_skip_hi) && (p->flags & PSXPRIM_TEXTURED))
        need_texture(gl, &p->st, umin, umax, vmin, vmax);
    int flags = prim_flags(gl, p, 1);
    GlExtra ex;
    int has_ex = 0;
    if (p->flags & PSXPRIM_TEXTURED) {
        /* a pack's replacement before the traced image (the pack's art is
           the player's choice), the traced image before the 2D art's
           filter (the HUD's unturned images: the compass, the sight, the
           weapons' outlines) */
        has_ex = psxgl__pack_prim(gl, p, umin, umax, vmin, vmax, &ex);
        GlExtra hx;
        if (!(has_ex && (ex.ef & EF_REPL)) && hh && hh->kind == PSXGL_HUD_IMAGE &&
            psxgl__hud_image(gl, p, hh, hud_k(gl, v), &hx)) {
            if (has_ex)
                gl->st.tris_2d -= 2; /* (counted by gl_pack.c's filter) */
            ex = hx;
            has_ex = 1;
        }
    }
    tri(gl, b, p, v[0], v[1], v[2], flags, precise, pr, has_ex ? &ex : NULL);
    if (n == 4)
        tri(gl, b, p, v[1], v[2], v[3], flags, precise, pr, has_ex ? &ex : NULL);
}

void psxgl__poly_into(PsxGl *gl, GlBatch *b, const PsxPrim *p) { poly_into(gl, b, p); }

static void gl_polygon(void *ctx, const PsxPrim *p) {
    PsxGl *gl = ctx;
    gl->st.prims++;
    if (!gl->wide_only && !gl->tw_skip_hi)
        poly_into(gl, &gl->hb, p);
    if (gl->wide)
        psxgl__wide_prim(gl, p, 0);
}

/* ------------------------------------------------------------------ */
/* rectangles and lines: quads whose plane is evaluated per native pixel */

/* the six vertices of a quad covering box (inclusive), its plane's core at
   (cx, cy) with values u, v, rgb and gradients du/dx, dv/dy (12 fraction
   bits), evaluated per native pixel */
static void snap_quad(PsxGl *gl, GlBatch *bt, GlVtx *out, const PsxPrim *p, Box box, int flags, int cx, int cy, int u, int v,
                      int r, int g, int b, int dudx, int dvdy) {
    GlVtx t;
    fill_common(gl, &t, p, flags | VF_SNAP);
    t.cx = (float)cx, t.cy = (float)cy;
    t.c0[0] = (uint8_t)u, t.c0[1] = (uint8_t)v, t.c0[2] = (uint8_t)r, t.c0[3] = (uint8_t)g;
    t.c1[0] = (uint8_t)b;
    t.dx[0] = dudx;
    t.dy[1] = dvdy;
    float x0 = (float)box.x0, y0 = (float)box.y0, x1 = (float)box.x1 + 1, y1 = (float)box.y1 + 1;
    float xy[6][2] = {{x0, y0}, {x1, y0}, {x0, y1}, {x1, y0}, {x1, y1}, {x0, y1}};
    for (int i = 0; i < 6; i++) {
        out[i] = t;
        out[i].x = xy[i][0];
        out[i].y = xy[i][1];
    }
    if (bt->hi)
        mark_dirty(gl, box);
    gl->st.tris += 2;
}

static void rect_into(PsxGl *gl, GlBatch *bt, const PsxPrim *p) {
    next_z(gl);
    const PsxDrawState *st = &p->st;
    int textured = p->flags & PSXPRIM_TEXTURED;
    int x0 = p->v[0].x, y0 = p->v[0].y;
    Box box = {x0, y0, x0 + p->w - 1, y0 + p->h - 1};
    if (!p->w || !p->h || !clip_box(st, &box))
        return;
    int u = p->v[0].u, v = p->v[0].v, du = 4096, dv = 4096;
    if (textured) {
        if (st->rect_flip_x)
            du = -4096, u |= 1;
        if (st->rect_flip_y)
            dv = -4096;
        /* the texels it reads: the window, the flips and the wrap at 256 make
           it the whole page but for the plain case */
        int ul = u, uh = u + (du > 0 ? p->w - 1 : 0), vl = v, vh = v + (dv > 0 ? p->h - 1 : 0);
        if (du < 0 || uh > 255)
            ul = 0, uh = 255;
        if (dv < 0 || vh > 255)
            vl = 0, vh = 255;
        if (bt->hi || gl->tw_skip_hi)
            need_texture(gl, st, ul, uh, vl, vh);
    }
    int flags = prim_flags(gl, p, 0);
    int r = p->v[0].r, g = p->v[0].g, b = p->v[0].b;
    GlVtx *out = batch_room(gl, bt, p, box, (p->flags & PSXPRIM_SEMI) != 0, 6);
    snap_quad(gl, bt, out, p, box, flags, x0, y0, u, v, r, g, b, du, dv);
}

void psxgl__rect_into(PsxGl *gl, GlBatch *b, const PsxPrim *p) { rect_into(gl, b, p); }

static void gl_rect(void *ctx, const PsxPrim *p) {
    PsxGl *gl = ctx;
    gl->st.prims++;
    if (gl->wide_only)
        return; /* (polygons only: wide.c's sky) */
    if (!gl->tw_skip_hi)
        rect_into(gl, &gl->hb, p);
    if (gl->wide)
        psxgl__wide_prim(gl, p, 2);
}

static inline int64_t line_divide(int64_t delta, int dk) {
    delta = (int64_t)((uint64_t)delta << 32);
    if (delta < 0)
        delta -= dk - 1;
    if (delta > 0)
        delta += dk - 1;
    return delta / dk;
}

static void line_into(PsxGl *gl, GlBatch *bt, const PsxPrim *p) {
    next_z(gl);
    const PsxDrawState *st = &p->st;
    PsxVertex p0 = p->v[0], p1 = p->v[1];
    int shaded = p->flags & PSXPRIM_SHADED, semi = (p->flags & PSXPRIM_SEMI) != 0;
    int dx = iabs(p1.x - p0.x), dy = iabs(p1.y - p0.y);
    int k = dx > dy ? dx : dy;
    if (dx >= 1024 || dy >= 512)
        return;
    int swapped = 0;
    if (p0.x >= p1.x && k) {
        PsxVertex t = p0;
        p0 = p1;
        p1 = t;
        swapped = 1;
    }
    int flags = prim_flags(gl, p, 1) & ~VF_TEXTURED;
    if (gl->scale > 1) {
        /* a quad one native pixel wide along the segment, the ends half a
           pixel past the end points' centres; the colours' plane along it */
        float ax = p0.x + 0.5f, ay = p0.y + 0.5f, bx = p1.x + 0.5f, by = p1.y + 0.5f;
        float ex = bx - ax, ey = by - ay, len2 = ex * ex + ey * ey;
        float len = len2 > 0 ? __builtin_sqrtf(len2) : 1;
        float tx = len2 > 0 ? ex / len : 1, ty = len2 > 0 ? ey / len : 0;
        float nx = -ty * 0.5f, ny = tx * 0.5f;
        ax -= tx * 0.5f, ay -= ty * 0.5f, bx += tx * 0.5f, by += ty * 0.5f;
        Box box = {(p0.x < p1.x ? p0.x : p1.x) - 1, (p0.y < p1.y ? p0.y : p1.y) - 1,
                   (p0.x > p1.x ? p0.x : p1.x) + 1, (p0.y > p1.y ? p0.y : p1.y) + 1};
        if (!clip_box(st, &box))
            return;
        GlVtx t;
        fill_common(gl, &t, p, flags);
        t.cx = p0.x + 0.5f, t.cy = p0.y + 0.5f;
        t.c0[2] = p0.r, t.c0[3] = p0.g, t.c1[0] = p0.b;
        if (shaded && len2 > 0) {
            /* d/dx = dc * ex / len2 */
            float fx = ex / len2 * 4096, fy = ey / len2 * 4096;
            t.dx[2] = (int32_t)((p1.r - p0.r) * fx), t.dy[2] = (int32_t)((p1.r - p0.r) * fy);
            t.dx[3] = (int32_t)((p1.g - p0.g) * fx), t.dy[3] = (int32_t)((p1.g - p0.g) * fy);
            t.db[0] = (int32_t)((p1.b - p0.b) * fx), t.db[1] = (int32_t)((p1.b - p0.b) * fy);
        }
        const PsxGlHud *hh = psxgl__hud_on(gl) ? psxhint_find(p->hint, PSXGL_HUD_MAGIC) : NULL;
        if (hh && hh->kind == PSXGL_HUD_SHAPE) {
            /* --hd-hud: the quad's edges anti-aliased */
            float qx[4] = {ax + nx, bx + nx, bx - nx, ax - nx}, qy[4] = {ay + ny, by + ny, by - ny, ay - ny};
            uint8_t wa = swapped ? 255 : 0, wb = swapped ? 0 : 255;
            const uint8_t ck[4][2] = {{0, wa}, {0, wb}, {0, wb}, {0, wa}};
            if (aa_shape(gl, bt, p, &t, qx, qy, 4, ck))
                return;
        }
        GlVtx *out = batch_room(gl, bt, p, box, semi, 6);
        float xy[6][2] = {{ax + nx, ay + ny}, {bx + nx, by + ny}, {ax - nx, ay - ny},
                          {bx + nx, by + ny}, {bx - nx, by - ny}, {ax - nx, ay - ny}};
        static const uint8_t at_b[6] = {0, 1, 0, 1, 1, 0}; /* (the vertices at p1's end) */
        for (int i = 0; i < 6; i++) {
            out[i] = t;
            out[i].x = xy[i][0] - 0.5f / gl->scale; /* (positions are the sub-pixels' corners) */
            out[i].y = xy[i][1] - 0.5f / gl->scale;
            out[i].mv = gl->mv_base;
            out[i].c1[3] = gl->mv_base > 0 && (at_b[i] ^ swapped) ? 255 : 0;
        }
        if (bt->hi)
            mark_dirty(gl, box);
        gl->st.tris += 2;
        return;
    }
    /* at scale 1, gpu_soft.c's steps: a pixel quad each (a segment's pixels
       never overlap each other, so its box is one for the batch) */
    int64_t sx = 0, sy = 0;
    int32_t sr = 0, sg = 0, sb = 0;
    if (k) {
        sx = line_divide(p1.x - p0.x, k);
        sy = line_divide(p1.y - p0.y, k);
        sr = (int32_t)((uint32_t)(p1.r - p0.r) << 12) / k;
        sg = (int32_t)((uint32_t)(p1.g - p0.g) << 12) / k;
        sb = (int32_t)((uint32_t)(p1.b - p0.b) << 12) / k;
    }
    for (int pass = 0, n = 0; pass < 2; pass++) {
        GlVtx *out = NULL;
        if (pass) {
            Box all = {p0.x < p1.x ? p0.x : p1.x, p0.y < p1.y ? p0.y : p1.y, p0.x > p1.x ? p0.x : p1.x,
                       p0.y > p1.y ? p0.y : p1.y};
            if (!n)
                return;
            out = batch_room(gl, bt, p, all, semi, 6 * n);
        }
        int64_t cx = ((int64_t)p0.x * ((int64_t)1 << 32)) | (1LL << 31);
        int64_t cy = ((int64_t)p0.y * ((int64_t)1 << 32)) | (1LL << 31);
        cx -= 1024;
        if (sy < 0)
            cy -= 1024;
        uint32_t cr = (uint32_t)(p0.r << 12) | (1 << 11);
        uint32_t cg = (uint32_t)(p0.g << 12) | (1 << 11);
        uint32_t cb = (uint32_t)(p0.b << 12) | (1 << 11);
        for (int i = 0; i <= k; i++) {
            int x = (int)(cx >> 32) & 2047, y = (int)(cy >> 32) & 2047;
            if (x >= st->clip_x0 && x <= st->clip_x1 && y >= st->clip_y0 && y <= st->clip_y1) {
                if (!pass) {
                    n++;
                } else {
                    Box box = {x, y, x, y};
                    int r = p0.r, g = p0.g, b = p0.b, f = flags;
                    if (shaded)
                        r = (int)(cr >> 12) & 0xFF, g = (int)(cg >> 12) & 0xFF, b = (int)(cb >> 12) & 0xFF;
                    else /* a flat line's colour is cut to 5 bits undithered */
                        f &= ~VF_DITHER;
                    snap_quad(gl, bt, out, p, box, f, x, y, 0, 0, r, g, b, 0, 0);
                    if (gl->mv_base > 0) {
                        int wb = k ? (i * 255 + k / 2) / k : 0;
                        for (int j = 0; j < 6; j++) {
                            out[j].mv = gl->mv_base;
                            out[j].c1[3] = (uint8_t)(swapped ? 255 - wb : wb);
                        }
                    }
                    out += 6;
                }
            }
            cx += sx;
            cy += sy;
            cr += (uint32_t)sr, cg += (uint32_t)sg, cb += (uint32_t)sb;
        }
    }
}

void psxgl__line_into(PsxGl *gl, GlBatch *b, const PsxPrim *p) { line_into(gl, b, p); }

static void gl_line(void *ctx, const PsxPrim *p) {
    PsxGl *gl = ctx;
    gl->st.prims++;
    if (gl->wide_only)
        return;
    if (!gl->tw_skip_hi)
        line_into(gl, &gl->hb, p);
    if (gl->wide)
        psxgl__wide_prim(gl, p, 1);
}

/* ------------------------------------------------------------------ */
/* VRAM */

/* (quads, not glClearBuffer with a scissor: llvmpipe leaves some of an
   integer image alone that way) */
static void gl_fill(void *ctx, int x, int y, int w, int h, uint16_t color) {
    PsxGl *gl = ctx;
    flush(gl);
    if (gl->twin) { /* only the twin's target */
        static Quads tq;
        FOR_PIECES(x, y, w, h, { psxgl__quad_add(&tq, (float)px, (float)py, (float)(px + pw), (float)(py + ph)); });
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_BLEND);
        glBindFramebuffer(GL_FRAMEBUFFER, draw_fbo(gl));
        glViewport(0, 0, gl->hw, gl->hh);
        glUseProgram(gl->prog_fillf);
        psxgl__set_vsize(gl->prog_fillf, VW, VH);
        glUniform4f(glGetUniformLocation(gl->prog_fillf, "u_c"), (color & 31) * 32 / 1023.0f,
                    ((color >> 5) & 31) * 32 / 1023.0f, ((color >> 10) & 31) * 32 / 1023.0f, (float)(color >> 15));
        psxgl__quads_draw(gl, &tq);
        if (gl->ms_fbo)
            gl->ms_dirty = 1;
        if (gl->wide)
            psxgl__wide_fill(gl, x, y, w, h, color);
        return;
    }
    gl->st.fills++;
    gl->st.flush_vram++;
    keep_note(gl, KEEP_FILL, x, y, w, h, color);
    psxgl__pack_vram(gl, x, y, w, h);
    static Quads q;
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    FOR_PIECES(x, y, w, h, {
        psxgl__quad_add(&q, (float)px, (float)py, (float)(px + pw), (float)(py + ph));
        clean_covered(gl, px, py, pw, ph);
        touch(gl, px, py, pw, ph);
    });
    Quads q2 = q;
    glBindFramebuffer(GL_FRAMEBUFFER, gl->vram_fbo);
    glViewport(0, 0, VW, VH);
    glUseProgram(gl->prog_fillu);
    psxgl__set_vsize(gl->prog_fillu, VW, VH);
    glUniform1ui(glGetUniformLocation(gl->prog_fillu, "u_v"), color);
    psxgl__quads_draw(gl, &q);
    glBindFramebuffer(GL_FRAMEBUFFER, draw_fbo(gl));
    glViewport(0, 0, gl->hw, gl->hh);
    glUseProgram(gl->prog_fillf);
    psxgl__set_vsize(gl->prog_fillf, VW, VH);
    glUniform4f(glGetUniformLocation(gl->prog_fillf, "u_c"), (color & 31) * 32 / 1023.0f,
                ((color >> 5) & 31) * 32 / 1023.0f, ((color >> 10) & 31) * 32 / 1023.0f, (float)(color >> 15));
    psxgl__quads_draw(gl, &q2);
    if (gl->ms_fbo)
        gl->ms_dirty = 1;
    psxgl__hud_fill(gl, x, y, w, h, color);
    if (gl->wide)
        psxgl__wide_fill(gl, x, y, w, h, color);
}

/* vram's x, y, w, h (in VRAM) as halfwords, rows of w, into out */
static void read_vram(PsxGl *gl, int x, int y, int w, int h, uint16_t *out) {
    glBindFramebuffer(GL_READ_FRAMEBUFFER, gl->vram_fbo);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    /* (llvmpipe has returned what the image held before the last draws
       without it; reads are rare: 8 in mission1) */
    glFinish();
    if (!gl->es) {
        glReadPixels(x, y, w, h, GL_RED_INTEGER, GL_UNSIGNED_SHORT, out);
        return;
    }
    /* ES (WebGL 2) reads an unsigned integer image as RGBA_INTEGER, UNSIGNED_INT only */
    size_t n = (size_t)w * h * 4;
    static uint32_t *tmp;
    static size_t cap;
    if (n > cap) {
        free(tmp);
        tmp = malloc(n * 4);
        cap = n;
    }
    glReadPixels(x, y, w, h, GL_RGBA_INTEGER, GL_UNSIGNED_INT, tmp);
    for (size_t i = 0; i < (size_t)w * h; i++)
        out[i] = (uint16_t)tmp[i * 4];
}

static void gl_vram_read(void *ctx, int x, int y, int w, int h, uint16_t *out) {
    PsxGl *gl = ctx;
    flush(gl);
    gl->st.reads++;
    sync_down(gl, x, y, w, h);
    if (gl->rowbuf_cap < (size_t)w * h) {
        free(gl->rowbuf);
        gl->rowbuf_cap = (size_t)w * h;
        gl->rowbuf = malloc(gl->rowbuf_cap * 2);
    }
    FOR_PIECES(x, y, w, h, {
        read_vram(gl, px, py, pw, ph, gl->rowbuf);
        for (int j = 0; j < ph; j++)
            memcpy(&out[(size_t)(oy + j) * w + ox], &gl->rowbuf[(size_t)j * pw], (size_t)pw * 2);
    });
}

static void gl_vram_write(void *ctx, int x, int y, int w, int h, const uint16_t *data, uint16_t mask_set,
                          uint16_t mask_check) {
    PsxGl *gl = ctx;
    if (gl->twin) /* (an in-between image draws, it doesn't upload) */
        return;
    flush(gl);
    gl->st.uploads++;
    gl->st.flush_vram++;
    uint16_t *merged = NULL;
    if (mask_set || mask_check) { /* (never in the game): merged with what is there on the CPU */
        merged = malloc((size_t)w * h * 2);
        gl_vram_read(ctx, x, y, w, h, merged);
        for (size_t i = 0; i < (size_t)w * h; i++)
            if (!(merged[i] & mask_check))
                merged[i] = data[i] | mask_set;
        data = merged;
    }
    psxgl__pack_upload(gl, x, y, w, h, data);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, gl->vram_tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 2);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, w);
    FOR_PIECES(x, y, w, h, {
        glPixelStorei(GL_UNPACK_SKIP_PIXELS, ox);
        glPixelStorei(GL_UNPACK_SKIP_ROWS, oy);
        glTexSubImage2D(GL_TEXTURE_2D, 0, px, py, pw, ph, GL_RED_INTEGER, GL_UNSIGNED_SHORT, data);
    });
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
    FOR_PIECES(x, y, w, h, {
        if (!psxgl__pack_up(gl, px, py, pw, ph)) /* (a replacement, or the 2D filter's xBR) */
            sync_up(gl, px, py, pw, ph);
        clean_covered(gl, px, py, pw, ph);
        touch(gl, px, py, pw, ph);
        if (gl->wide)
            psxgl__wide_mirror(gl, px, py, pw, ph, 1);
    });
    psxgl__hud_upload(gl, x, y, w, h, data);
    free(merged);
}

static void gl_vram_copy(void *ctx, int sx, int sy, int dx, int dy, int w, int h, uint16_t mask_set,
                         uint16_t mask_check) {
    PsxGl *gl = ctx;
    if (gl->twin)
        return;
    flush(gl);
    gl->st.copies++;
    gl->st.flush_vram++;
    int wraps = (sx & (VW - 1)) + w > VW || (sy & (VH - 1)) + h > VH || (dx & (VW - 1)) + w > VW ||
                (dy & (VH - 1)) + h > VH;
    int overlap = (sx & (VW - 1)) < (dx & (VW - 1)) + w && (dx & (VW - 1)) < (sx & (VW - 1)) + w &&
                  (sy & (VH - 1)) < (dy & (VH - 1)) + h && (dy & (VH - 1)) < (sy & (VH - 1)) + h;
    if (mask_set || mask_check || wraps || (overlap && w > 128)) {
        /* through the CPU, as the hardware's 128-pixel buffer copies (none in the game) */
        uint16_t *src = malloc((size_t)w * h * 2), *dst = malloc((size_t)w * h * 2);
        gl_vram_read(ctx, sx, sy, w, h, src);
        gl_vram_read(ctx, dx, dy, w, h, dst);
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                uint16_t *p = &dst[y * w + x];
                if (!(*p & mask_check))
                    *p = src[y * w + x] | mask_set;
            }
        gl_vram_write(ctx, dx, dy, w, h, dst, 0, 0);
        free(src);
        free(dst);
        return;
    }
    sx &= VW - 1, sy &= VH - 1, dx &= VW - 1, dy &= VH - 1;
    /* the native image: through tmp */
    sync_down(gl, sx, sy, w, h);
    glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, gl->vram_fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, gl->tmp_fbo);
    glBlitFramebuffer(sx, sy, sx + w, sy + h, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, gl->tmp_fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, gl->vram_fbo);
    glBlitFramebuffer(0, 0, w, h, dx, dy, dx + w, dy + h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    /* the target: through thi, with its detail */
    psxgl__resolve(gl);
    int s = gl->scale;
    glBindFramebuffer(GL_READ_FRAMEBUFFER, gl->hi_fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, gl->thi_fbo);
    glBlitFramebuffer(sx * s, sy * s, (sx + w) * s, (sy + h) * s, 0, 0, w * s, h * s, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, draw_fbo(gl));
    glViewport(0, 0, gl->hw, gl->hh);
    glDisable(GL_BLEND);
    glUseProgram(gl->prog_copy);
    psxgl__set_vsize(gl->prog_copy, VW, VH);
    glUniform2i(gl->u_copy_off, dx * s, dy * s);
    glUniform2i(gl->u_copy_size, gl->hw, gl->hh);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, gl->thi_tex);
    static Quads q;
    psxgl__quad_add(&q, (float)dx, (float)dy, (float)(dx + w), (float)(dy + h));
    psxgl__quads_draw(gl, &q);
    if (gl->ms_fbo)
        gl->ms_dirty = 1;
    /* the destination's blocks: what was dirty in the source is now in both */
    psxgl__pack_vram(gl, dx, dy, w, h);
    psxgl__hud_copy(gl, sx, sy, dx, dy, w, h, 0);
    clean_covered(gl, dx, dy, w, h);
    touch(gl, dx, dy, w, h);
    psxgl__hud_copy(gl, sx, sy, dx, dy, w, h, 1);
    if (gl->wide)
        psxgl__wide_mirror(gl, dx, dy, w, h, 0);
}

static void gl_display(void *ctx, const PsxDisplay *d) {
    PsxGl *gl = ctx;
    if (gl->twin)
        gl->tw_disp = *d;
    else
        gl->disp = *d;
}

/* ------------------------------------------------------------------ */
/* the twin (--interpolate) */

static void free_twin(PsxGl *gl) {
    psxgl__delete_fbo(&gl->tw_hi_fbo);
    psxgl__free_target(&gl->tw_hi_tex, &gl->tw_hi_fbo);
    if (gl->tw_ms_fbo)
        psxgl__delete_fbo(&gl->tw_ms_fbo);
    if (gl->tw_ms_rb)
        glDeleteRenderbuffers(1, &gl->tw_ms_rb);
    gl->tw_ms_fbo = gl->tw_ms_rb = 0;
    gl->tw_w = gl->tw_h = 0;
}

static void swap_targets(PsxGl *gl) {
    GLuint t;
    int d;
    t = gl->hi_tex, gl->hi_tex = gl->tw_hi_tex, gl->tw_hi_tex = t;
    t = gl->hi_fbo, gl->hi_fbo = gl->tw_hi_fbo, gl->tw_hi_fbo = t;
    t = gl->ms_rb, gl->ms_rb = gl->tw_ms_rb, gl->tw_ms_rb = t;
    t = gl->ms_fbo, gl->ms_fbo = gl->tw_ms_fbo, gl->tw_ms_fbo = t;
    d = gl->ms_dirty, gl->ms_dirty = gl->tw_ms_dirty, gl->tw_ms_dirty = d;
}

void psxgl_twin_begin(PsxGl *gl, int x, int y, int w, int h, int disp_x, int disp_y) {
    if (gl->twin)
        return;
    flush(gl);
    psxgl__resolve(gl);
    int ms = gl->ms_fbo != 0;
    if (gl->tw_w != gl->hw || gl->tw_h != gl->hh || gl->tw_msaa != ms) {
        free_twin(gl);
        psxgl__make_target(&gl->tw_hi_tex, &gl->tw_hi_fbo, GL_RGB10_A2, gl->hw, gl->hh);
        if (ms) {
            GLint n = 0;
            glBindRenderbuffer(GL_RENDERBUFFER, gl->ms_rb);
            glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_SAMPLES, &n);
            glGenRenderbuffers(1, &gl->tw_ms_rb);
            glBindRenderbuffer(GL_RENDERBUFFER, gl->tw_ms_rb);
            glRenderbufferStorageMultisample(GL_RENDERBUFFER, n, GL_RGB10_A2, gl->hw, gl->hh);
            glGenFramebuffers(1, &gl->tw_ms_fbo);
            glBindFramebuffer(GL_FRAMEBUFFER, gl->tw_ms_fbo);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, gl->tw_ms_rb);
        }
        gl->tw_w = gl->hw, gl->tw_h = gl->hh, gl->tw_msaa = ms;
    }
    if (!gl->prog_twin) {
        gl->prog_twin = psxgl__link(gl, psxgl__vs_quad, FS_TWIN);
        glUseProgram(gl->prog_twin);
        glUniform1i(glGetUniformLocation(gl->prog_twin, "u_src"), 1);
    }
    /* the area as the target has it, into the twin (its msaa target too) */
    GLuint src = gl->hi_tex;
    memcpy(gl->tw_dirty, gl->dirty, sizeof gl->dirty);
    gl->tw_dirty_gen = gl->dirty_gen;
    gl->tw_disp = gl->disp;
    swap_targets(gl);
    gl->twin = 1;
    glBindFramebuffer(GL_FRAMEBUFFER, draw_fbo(gl));
    glViewport(0, 0, gl->hw, gl->hh);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glUseProgram(gl->prog_twin);
    psxgl__set_vsize(gl->prog_twin, VW, VH);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, src);
    static Quads q;
    FOR_PIECES(x, y, w, h, { psxgl__quad_add(&q, (float)px, (float)py, (float)(px + pw), (float)(py + ph)); });
    psxgl__quads_draw(gl, &q);
    if (gl->ms_fbo)
        gl->ms_dirty = 1;
    gl->disp.x = disp_x;
    gl->disp.y = disp_y;
    /* (an in-between image of the wide picture is its screen's twin alone:
       the 4:3 twin, which isn't shown, isn't drawn into) */
    if (gl->wide)
        gl->tw_skip_hi = psxgl__wide_twin(gl, 1, x, y, w, h);
}

void psxgl_twin_end(PsxGl *gl) {
    if (!gl->twin)
        return;
    flush(gl);
    if (gl->wide)
        psxgl__wide_twin(gl, 0, 0, 0, 0, 0);
    gl->tw_skip_hi = 0;
    swap_targets(gl);
    gl->twin = 0;
    memcpy(gl->dirty, gl->tw_dirty, sizeof gl->dirty);
    gl->dirty_gen = gl->tw_dirty_gen;
    gl->disp = gl->tw_disp;
}

int psxgl_twin_active(const PsxGl *gl) { return gl->twin; }

/* ------------------------------------------------------------------ */

static int max_scale_for(void) {
    GLint mt = 0, mr = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &mt);
    glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &mr);
    int m = mt < mr ? mt : mr;
    int s = m / VW;
    return s < 1 ? 1 : s > 8 ? 8 : s;
}

/* GlVtx's attributes from the bound GL_ARRAY_BUFFER, into the bound vertex array */
static void vtx_attribs(void) {
    GLsizei sz = sizeof(GlVtx);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sz, (void *)offsetof(GlVtx, x));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sz, (void *)offsetof(GlVtx, cx));
    glEnableVertexAttribArray(2);
    glVertexAttribIPointer(2, 4, GL_UNSIGNED_BYTE, sz, (void *)offsetof(GlVtx, c0));
    glEnableVertexAttribArray(3);
    glVertexAttribIPointer(3, 4, GL_UNSIGNED_BYTE, sz, (void *)offsetof(GlVtx, c1));
    glEnableVertexAttribArray(4);
    glVertexAttribIPointer(4, 4, GL_INT, sz, (void *)offsetof(GlVtx, dx));
    glEnableVertexAttribArray(5);
    glVertexAttribIPointer(5, 4, GL_INT, sz, (void *)offsetof(GlVtx, dy));
    glEnableVertexAttribArray(6);
    glVertexAttribIPointer(6, 2, GL_INT, sz, (void *)offsetof(GlVtx, db));
    glEnableVertexAttribArray(7);
    glVertexAttribIPointer(7, 4, GL_UNSIGNED_SHORT, sz, (void *)offsetof(GlVtx, tex));
    glEnableVertexAttribArray(8);
    glVertexAttribIPointer(8, 4, GL_UNSIGNED_BYTE, sz, (void *)offsetof(GlVtx, tw));
    glEnableVertexAttribArray(9);
    glVertexAttribPointer(9, 3, GL_FLOAT, GL_FALSE, sz, (void *)offsetof(GlVtx, pu));
    glEnableVertexAttribArray(10);
    glVertexAttribPointer(10, 3, GL_FLOAT, GL_FALSE, sz, (void *)offsetof(GlVtx, pv));
    glEnableVertexAttribArray(11);
    glVertexAttribPointer(11, 3, GL_FLOAT, GL_FALSE, sz, (void *)offsetof(GlVtx, pw));
    glEnableVertexAttribArray(12);
    glVertexAttribIPointer(12, 4, GL_UNSIGNED_BYTE, sz, (void *)offsetof(GlVtx, uvb));
    glEnableVertexAttribArray(13);
    glVertexAttribIPointer(13, 2, GL_INT, sz, (void *)offsetof(GlVtx, rb));
    glEnableVertexAttribArray(14);
    glVertexAttribIPointer(14, 4, GL_UNSIGNED_SHORT, sz, (void *)offsetof(GlVtx, rbox));
    glEnableVertexAttribArray(15);
    glVertexAttribIPointer(15, 4, GL_UNSIGNED_SHORT, sz, (void *)offsetof(GlVtx, rk));
}

PsxGl *psxgl_create(const PsxGlOptions *o) {
    PsxGl *gl = calloc(1, sizeof *gl);
    if (!gl)
        return NULL;
#ifdef __EMSCRIPTEN__
    gl->es = 1;
#else
    gl->es = !epoxy_is_desktop_gl();
    if (epoxy_gl_version() < (gl->es ? 30 : 33)) {
        fprintf(stderr, "gpu_gl: OpenGL %s 3.%d or later needed, the context is %d.%d\n", gl->es ? "ES" : "",
                gl->es ? 0 : 3, epoxy_gl_version() / 10, epoxy_gl_version() % 10);
        free(gl);
        return NULL;
    }
#ifndef __APPLE__
    gl->tex_barrier = !gl->es && (epoxy_gl_version() >= 45 || epoxy_has_gl_extension("GL_ARB_texture_barrier") ||
                                  epoxy_has_gl_extension("GL_NV_texture_barrier"));
#endif
#endif
    int hb_ok = psxgl__batch_init(&gl->hb);
    gl->hb.hi = 1;
    const char *fs_draw[4] = {FS_DRAW_HEAD, psxgl__fs_pack[0], psxgl__fs_pack[1], FS_DRAW};
    gl->prog_draw = psxgl__link_parts(gl, VS_DRAW, fs_draw, 4);
    gl->prog_down = psxgl__link(gl, psxgl__vs_quad, FS_DOWN);
    gl->prog_up = psxgl__link(gl, psxgl__vs_quad, FS_UP);
    gl->prog_disp = psxgl__link(gl, psxgl__vs_quad, FS_DISP);
    gl->prog_copy = psxgl__link(gl, psxgl__vs_quad, FS_COPY);
    gl->prog_fillu = psxgl__link(gl, psxgl__vs_quad, FS_FILLU);
    gl->prog_fillf = psxgl__link(gl, psxgl__vs_quad, FS_FILLF);
    if (!hb_ok || !gl->prog_draw || !gl->prog_down || !gl->prog_up || !gl->prog_disp || !gl->prog_copy ||
        !gl->prog_fillu || !gl->prog_fillf) {
        psxgl__batch_free(&gl->hb);
        free(gl);
        return NULL;
    }
    /* the samplers' units: 0 vram, 1 hi, 2 copies' source, 3 glyphs, 4 replacements, 5 CLUT relations,
       6 the HUD's traced images, 7 and 8 the kept frames' moves' records */
    glUseProgram(gl->prog_draw);
    glUniform1i(glGetUniformLocation(gl->prog_draw, "u_vram"), 0);
    glUniform1i(glGetUniformLocation(gl->prog_draw, "u_dst"), 2);
    glUniform1i(glGetUniformLocation(gl->prog_draw, "u_glyphs"), 3);
    glUniform1i(glGetUniformLocation(gl->prog_draw, "u_repl"), 4);
    glUniform1i(glGetUniformLocation(gl->prog_draw, "u_rel"), 5);
    glUniform1i(glGetUniformLocation(gl->prog_draw, "u_hud"), 6);
    glUniform1i(glGetUniformLocation(gl->prog_draw, "u_mvs"), 7);
    glUniform1i(glGetUniformLocation(gl->prog_draw, "u_mvv"), 8);
    gl->u_draw_move = glGetUniformLocation(gl->prog_draw, "u_move");
    gl->u_draw_t = glGetUniformLocation(gl->prog_draw, "u_t");
    gl->u_draw_wa = glGetUniformLocation(gl->prog_draw, "u_wa");
    gl->u_draw_wb = glGetUniformLocation(gl->prog_draw, "u_wb");
    gl->keep_cur = -1;
    gl->u_draw_mask_check = glGetUniformLocation(gl->prog_draw, "u_mask_check");
    gl->u_draw_scale = glGetUniformLocation(gl->prog_draw, "u_scale");
    gl->u_draw_vscale = glGetUniformLocation(gl->prog_draw, "u_vscale");
    gl->u_draw_size = glGetUniformLocation(gl->prog_draw, "u_size");
    gl->u_draw_pass = glGetUniformLocation(gl->prog_draw, "u_pass");
    gl->u_draw_abr = glGetUniformLocation(gl->prog_draw, "u_abr");
    gl->u_draw_dither = glGetUniformLocation(gl->prog_draw, "u_dither");
    gl->u_draw_dorg = glGetUniformLocation(gl->prog_draw, "u_dorg");
    gl->u_draw_true = glGetUniformLocation(gl->prog_draw, "u_true");
    glUseProgram(gl->prog_down);
    glUniform1i(glGetUniformLocation(gl->prog_down, "u_hi"), 1);
    gl->u_down_scale = glGetUniformLocation(gl->prog_down, "u_scale");
    glUseProgram(gl->prog_up);
    glUniform1i(glGetUniformLocation(gl->prog_up, "u_vram"), 0);
    gl->u_up_scale = glGetUniformLocation(gl->prog_up, "u_scale");
    glUseProgram(gl->prog_disp);
    glUniform1i(glGetUniformLocation(gl->prog_disp, "u_hi"), 1);
    glUniform1i(glGetUniformLocation(gl->prog_disp, "u_vram"), 0);
    gl->u_disp_scale = glGetUniformLocation(gl->prog_disp, "u_scale");
    gl->u_disp_org = glGetUniformLocation(gl->prog_disp, "u_org");
    gl->u_disp_mode = glGetUniformLocation(gl->prog_disp, "u_mode");
    gl->u_disp_size = glGetUniformLocation(gl->prog_disp, "u_size");
    gl->u_disp_xpad = glGetUniformLocation(gl->prog_disp, "u_xpad");
    gl->u_disp_true = glGetUniformLocation(gl->prog_disp, "u_true");
    glUseProgram(gl->prog_copy);
    glUniform1i(glGetUniformLocation(gl->prog_copy, "u_src"), 2);
    gl->u_copy_off = glGetUniformLocation(gl->prog_copy, "u_off");
    gl->u_copy_size = glGetUniformLocation(gl->prog_copy, "u_size");

    glGenVertexArrays(1, &gl->vao);
    glGenBuffers(1, &gl->vbo);
    glBindVertexArray(gl->vao);
    glBindBuffer(GL_ARRAY_BUFFER, gl->vbo);
    vtx_attribs();
    glGenVertexArrays(1, &gl->qvao);
    glGenBuffers(1, &gl->qvbo);
    glBindVertexArray(gl->qvao);
    glBindBuffer(GL_ARRAY_BUFFER, gl->qvbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void *)0);

    psxgl__make_target(&gl->vram_tex, &gl->vram_fbo, GL_R16UI, VW, VH);
    psxgl__make_target(&gl->tmp_tex, &gl->tmp_fbo, GL_R16UI, VW, VH);
    GLuint zero[4] = {0, 0, 0, 0};
    glBindFramebuffer(GL_FRAMEBUFFER, gl->vram_fbo);
    glClearBufferuiv(GL_COLOR, 0, zero);

    gl->max_scale = max_scale_for();
    gl->scale = o && o->scale > 0 ? o->scale : 1;
    if (gl->scale > gl->max_scale)
        gl->scale = gl->max_scale;
    gl->msaa = o ? o->msaa : 0;
    gl->dither_opt = o ? o->dither : -1;
    make_hi(gl);
    float black[4] = {0, 0, 0, 0};
    glBindFramebuffer(GL_FRAMEBUFFER, gl->hi_fbo);
    glClearBufferfv(GL_COLOR, 0, black);
    if (gl->ms_fbo) {
        glBindFramebuffer(GL_FRAMEBUFFER, gl->ms_fbo);
        glClearBufferfv(GL_COLOR, 0, black);
    }
    gl->disp = (PsxDisplay){0, 0, 0x200, 0xC00, 0x10, 0x100, 0, 1};
    psxgl__pack_create(gl);
    psxgl__hud_create(gl);
    GLenum e = glGetError();
    if (e != GL_NO_ERROR)
        fprintf(stderr, "gpu_gl: GL error 0x%x while setting up\n", e);
    return gl;
}

void psxgl_destroy(PsxGl *gl) {
    if (!gl)
        return;
    gltext_free(gl->text);
    psxgl__pack_free(gl);
    psxgl__hud_free(gl);
    free_twin(gl);
    if (gl->prog_twin)
        glDeleteProgram(gl->prog_twin);
    free_hi(gl);
    psxgl__free_target(&gl->vram_tex, &gl->vram_fbo);
    psxgl__free_target(&gl->tmp_tex, &gl->tmp_fbo);
    psxgl__free_target(&gl->out_tex, &gl->out_fbo);
    GLuint progs[7] = {gl->prog_draw, gl->prog_down, gl->prog_up, gl->prog_disp, gl->prog_copy, gl->prog_fillu,
                       gl->prog_fillf};
    for (int i = 0; i < 7; i++)
        glDeleteProgram(progs[i]);
    glDeleteBuffers(1, &gl->vbo);
    glDeleteBuffers(1, &gl->qvbo);
    glDeleteVertexArrays(1, &gl->vao);
    glDeleteVertexArrays(1, &gl->qvao);
    psxgl__wide_free(gl);
    psxgl__batch_free(&gl->hb);
    keeps_free(gl);
    free(gl->rgba);
    free(gl->rowbuf);
    free(gl);
}

/* the callbacks timed (--bench: prof.h) */
static void prof_polygon(void *ctx, const PsxPrim *p) {
    prof_enter(PROF_GL_PRIM);
    gl_polygon(ctx, p);
    prof_leave();
}
static void prof_line(void *ctx, const PsxPrim *p) {
    prof_enter(PROF_GL_PRIM);
    gl_line(ctx, p);
    prof_leave();
}
static void prof_rect(void *ctx, const PsxPrim *p) {
    prof_enter(PROF_GL_PRIM);
    gl_rect(ctx, p);
    prof_leave();
}
static void prof_fill(void *ctx, int x, int y, int w, int h, uint16_t color) {
    prof_enter(PROF_GL_VRAM);
    gl_fill(ctx, x, y, w, h, color);
    prof_leave();
}
static void prof_vram_write(void *ctx, int x, int y, int w, int h, const uint16_t *data, uint16_t ms, uint16_t mc) {
    prof_enter(PROF_GL_VRAM);
    gl_vram_write(ctx, x, y, w, h, data, ms, mc);
    prof_leave();
}
static void prof_vram_read(void *ctx, int x, int y, int w, int h, uint16_t *out) {
    prof_enter(PROF_GL_VRAM);
    gl_vram_read(ctx, x, y, w, h, out);
    prof_leave();
}
static void prof_vram_copy(void *ctx, int sx, int sy, int dx, int dy, int w, int h, uint16_t ms, uint16_t mc) {
    prof_enter(PROF_GL_VRAM);
    gl_vram_copy(ctx, sx, sy, dx, dy, w, h, ms, mc);
    prof_leave();
}
static void prof_display(void *ctx, const PsxDisplay *d) {
    prof_enter(PROF_GL_VRAM);
    gl_display(ctx, d);
    prof_leave();
}

PsxRenderer psxgl_renderer(PsxGl *gl) {
    PsxRenderer r = {gl, prof_polygon, prof_line, prof_rect, prof_fill, prof_vram_write, prof_vram_read, prof_vram_copy, prof_display};
    return r;
}

void psxgl_set_scale(PsxGl *gl, int scale) {
    if (scale < 1)
        scale = 1;
    if (scale > gl->max_scale)
        scale = gl->max_scale;
    if (scale == gl->scale)
        return;
    flush(gl);
    psxgl_keep_drop(gl);
    sync_down(gl, 0, 0, VW, VH);
    free_hi(gl);
    gl->scale = scale;
    make_hi(gl);
    sync_up(gl, 0, 0, VW, VH);
    if (gl->wide)
        psxgl__wide_rescale(gl);
}

int psxgl_scale(const PsxGl *gl) { return gl->scale; }
int psxgl_max_scale(const PsxGl *gl) { return gl->max_scale; }
void psxgl_flush(PsxGl *gl) { flush(gl); }
const PsxGlStats *psxgl_stats(const PsxGl *gl) { return &gl->st; }

/* the 4:3 picture's size (the display area at the internal resolution) */
static int display_size(const PsxGl *gl, int *w, int *h) {
    psxgpu_display_size(&gl->disp, w, h);
    if (*w > 640)
        *w = 640;
    if (*h > 512)
        *h = 512;
    if (!*w || !*h)
        return 0;
    if (!((gl->disp.mode >> 4) & 1) && !gl->disp.off) {
        *w *= gl->scale;
        *h *= gl->scale;
    }
    return 1;
}

int psxgl_display_size(const PsxGl *gl, int *w, int *h) {
    if (gl->wide)
        return psxgl__wide_display_size(gl, w, h);
    return display_size(gl, w, h);
}

/* out at w x h, bound and cleared to black, for the display's draw.  The
   clear isn't only for the sides: drawing the display over the last one
   left, a whole-target quad, gave a 4x2 block of the old picture now and
   then on radeonsi with delta colour compression (an RX 7900 XTX, Mesa
   26.3: the image drawn from the same, glFinish(), glMemoryBarrier() or
   glTextureBarrier() before the draw or not); over a clear, never
   (docs/PORT.md, "Determinism") */
void psxgl__out_begin(PsxGl *gl, int w, int h) {
    if (!gl->out_fbo || gl->out_w != w || gl->out_h != h) {
        psxgl__free_target(&gl->out_tex, &gl->out_fbo);
        psxgl__make_target(&gl->out_tex, &gl->out_fbo, GL_RGBA8, w, h);
        glBindTexture(GL_TEXTURE_2D, gl->out_tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        gl->out_w = w, gl->out_h = h;
    }
    float black[4] = {0, 0, 0, 1};
    glBindFramebuffer(GL_FRAMEBUFFER, gl->out_fbo);
    glViewport(0, 0, w, h);
    glDisable(GL_SCISSOR_TEST);
    glClearBufferfv(GL_COLOR, 0, black);
}

/* the display into out, top row at out's top, pad pixels in from each side
   (black there) */
int psxgl__display_into(PsxGl *gl, int pad, int *wp, int *hp) {
    int w, h;
    if (!display_size(gl, &w, &h))
        return 0;
    flush(gl);
    int mode = gl->disp.off ? 2 : (gl->disp.mode >> 4) & 1;
    int nw, nh;
    psxgpu_display_size(&gl->disp, &nw, &nh);
    if (mode == 1)
        sync_down(gl, gl->disp.x, gl->disp.y, (nw * 3 + 1) / 2 + 1, nh);
    else
        psxgl__resolve(gl);
    psxgl__out_begin(gl, w + 2 * pad, h);
    glDisable(GL_BLEND);
    glUseProgram(gl->prog_disp);
    psxgl__set_vsize(gl->prog_disp, (float)(w + 2 * pad), (float)h);
    glUniform1i(gl->u_disp_scale, gl->scale);
    glUniform2i(gl->u_disp_org, gl->disp.x, gl->disp.y);
    glUniform1i(gl->u_disp_mode, mode);
    glUniform2i(gl->u_disp_size, w + 2 * pad, h);
    glUniform1i(gl->u_disp_xpad, pad);
    glUniform1i(gl->u_disp_true, psxgl__true_color(gl));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, gl->vram_tex);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, gl->hi_tex);
    static Quads q;
    psxgl__quad_add(&q, (float)pad, 0, (float)(pad + w), (float)h);
    psxgl__quads_draw(gl, &q);
    *wp = w + 2 * pad, *hp = h;
    return 1;
}

/* the display into out (sized *wp x *hp), top row at out's top */
static int render_display(PsxGl *gl, int *wp, int *hp) {
    if (gl->wide)
        return psxgl__wide_display(gl, wp, hp);
    return psxgl__display_into(gl, 0, wp, hp);
}

void psxgl_present(PsxGl *gl, unsigned fb, int x, int y, int w, int h) {
    int ow, oh;
    if (!render_display(gl, &ow, &oh))
        return;
    glBindFramebuffer(GL_READ_FRAMEBUFFER, gl->out_fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fb);
    /* out's top row is its last; the window's top is its last too */
    glBlitFramebuffer(0, 0, ow, oh, x, y, x + w, y + h, GL_COLOR_BUFFER_BIT,
                      ow == w && oh == h ? GL_NEAREST : GL_LINEAR);
}

const uint32_t *psxgl_display_rgba(PsxGl *gl, int *wp, int *hp) {
    int w, h;
    if (!render_display(gl, &w, &h)) {
        *wp = *hp = 0;
        return NULL;
    }
    size_t n = (size_t)w * h;
    if (n > gl->rgba_cap) {
        free(gl->rgba);
        gl->rgba = malloc(n * 4);
        gl->rgba_cap = n;
    }
    glBindFramebuffer(GL_READ_FRAMEBUFFER, gl->out_fbo);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, gl->rgba);
    /* GL's rows bottom first: out's bottom row is the picture's last */
    for (int y = 0; y < h / 2; y++) {
        uint32_t *a = &gl->rgba[(size_t)y * w], *b = &gl->rgba[(size_t)(h - 1 - y) * w];
        for (int x = 0; x < w; x++) {
            uint32_t t = a[x];
            a[x] = b[x];
            b[x] = t;
        }
    }
    *wp = w, *hp = h;
    return gl->rgba;
}
