/* FutureTankSR: the GL renderer's side of the precise GTE path (gpu_gl.h's
 * PsxGlPrecise, PsxGlEnhance; docs/PORT.md, "The precise GTE path").
 *
 * A polygon of the 3D world carries a PsxGlPrecise hint (port/host/
 * precise.c makes it from the GTE's precise projections): each vertex's
 * sub-pixel offset from its integer position and its 1 / depth.  Above
 * scale 1, as psxgl_set_enhance() says:
 *  - subpixel: gpu_gl.c's triangles are covered and planed from the moved
 *    vertices (no wobble: the vertices no longer snap to native pixels);
 *  - perspective: each triangle also carries the planes of u w, v w and w
 *    (in screen space: those are linear there), and the fragment shader
 *    divides, u = (u w) / w, clamped to the triangle's range of u and v (a
 *    sample just past an edge mustn't reach texels the GPU never would);
 *  - filter: the four texels around the sample, each through the texture
 *    window and the CLUT as the GPU fetches one, blended bilinearly with
 *    their transparency (a texel 0x0000 is none: the sample is transparent
 *    where they outweigh the rest) and their semi-transparency bit (the
 *    weightier side's), within the triangle's range of u and v (no texels
 *    of the neighbouring images of a texture page).
 * The true colour (gouraud shading and modulation not cut to 5 bits) is
 * the shaders' (u_true), for every polygon and line.
 * At scale 1 none of it applies: the GPU's rules, as gl-check checks.
 */
#include "gpu_gl_int.h"

#include <string.h>

void psxgl_set_enhance(PsxGl *gl, const PsxGlEnhance *e) {
    psxgl_flush(gl);
    gl->enh = *e;
}

int psxgl__true_color(const PsxGl *gl) { return gl->scale > 1 && gl->enh.true_color; }

const PsxGlPrecise *psxgl__precise(const PsxGl *gl, const PsxPrim *p) {
    if (!p->hint)
        return NULL;
    const PsxGlPrecise *pr = psxhint_find(p->hint, PSXGL_PRECISE_MAGIC);
    if (!pr || pr->moved)
        return pr; /* (--interpolate's moves apply at any scale) */
    if (gl->scale == 1 || !pr->world)
        return NULL;
    if (!gl->enh.subpixel && !gl->enh.perspective && gl->enh.filter == PSXGL_FILTER_NEAREST)
        return NULL;
    return pr;
}

/* f's plane through the three vertices: its value at the core (cx, cy) and
   its gradients */
static void plane(float out[3], const float x[3], const float y[3], const double f[3], double den, float cx,
                  float cy) {
    double a = ((f[1] - f[0]) * (y[2] - y[1]) - (f[2] - f[1]) * (y[1] - y[0])) / den;
    double b = ((double)(x[1] - x[0]) * (f[2] - f[1]) - (double)(x[2] - x[1]) * (f[1] - f[0])) / den;
    out[0] = (float)(f[0] + a * (cx - x[0]) + b * (cy - y[0]));
    out[1] = (float)a;
    out[2] = (float)b;
}

void psxgl__precise_tri(const PsxGl *gl, GlVtx *t, const PsxGlPrecise *pr, const float x[3], const float y[3],
                        const int u[3], const int v[3], const float w[3]) {
    if (gl->scale == 1 || !pr->world)
        return;
    int lo_u = u[0], hi_u = u[0], lo_v = v[0], hi_v = v[0];
    for (int i = 1; i < 3; i++) {
        if (u[i] < lo_u) lo_u = u[i];
        if (u[i] > hi_u) hi_u = u[i];
        if (v[i] < lo_v) lo_v = v[i];
        if (v[i] > hi_v) hi_v = v[i];
    }
    t->uvb[0] = (uint8_t)lo_u, t->uvb[1] = (uint8_t)hi_u, t->uvb[2] = (uint8_t)lo_v, t->uvb[3] = (uint8_t)hi_v;
    if (gl->enh.filter == PSXGL_FILTER_BILINEAR)
        t->c1[2] |= EF_FILTER;
    if (!gl->enh.perspective || !(pr->w[0] > 0))
        return;
    double den = (double)(x[1] - x[0]) * (y[2] - y[1]) - (double)(x[2] - x[1]) * (y[1] - y[0]);
    if (den == 0)
        return;
    /* w scaled to the largest's 1, so the planes stay in range */
    float wm = w[0];
    for (int i = 1; i < 3; i++)
        if (w[i] > wm) wm = w[i];
    if (!(wm > 0))
        return;
    double fw[3], fu[3], fv[3];
    for (int i = 0; i < 3; i++) {
        if (!(w[i] > 0))
            return;
        fw[i] = w[i] / wm;
        fu[i] = u[i] * fw[i];
        fv[i] = v[i] * fw[i];
    }
    plane(t->pw, x, y, fw, den, t->cx, t->cy);
    plane(t->pu, x, y, fu, den, t->cx, t->cy);
    plane(t->pv, x, y, fv, den, t->cx, t->cy);
    t->c1[2] |= EF_PERSP;
}
