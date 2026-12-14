/* The GTE's precise path (gte_precise.h): each vertex's projection in
   floating point, and the screen FIFO followed with them.  Host-side only:
   nothing here is read back by the game, so its floating point can't reach
   the simulation. */
#include "gte_precise.h"

#include <math.h>
#include <stddef.h>

/* RTPS's arithmetic (psx-spx: MAC = TR * 0x1000 + RT * V, shifted by 12 with
   sf set, as the game's RTPS/RTPT have it; IR saturated without lm; SZ3 the
   depth's floor clamped to 0..0xFFFF; SX = (OFX + IR1 * (H / SZ3)) >> 16)
   without the cuts: the sums in double, the division by the depth itself */
void psx_gte_project(const PsxGte *g, const int16_t v[3], PsxGteProj *out) {
    const int16_t *m = g->mtx[PSX_GTE_ROT];
    const int32_t *t = g->vec[PSX_GTE_TR];
    double mac[3];
    for (int i = 0; i < 3; i++)
        mac[i] = (double)t[i] * 4096.0 + (double)m[i * 3] * v[0] + (double)m[i * 3 + 1] * v[1] +
                 (double)m[i * 3 + 2] * v[2];
    psx_gte_project_c(g, mac[0] / 4096.0, mac[1] / 4096.0, mac[2] / 4096.0, out);
}

void psx_gte_project_c(const PsxGte *g, double x, double y, double z, PsxGteProj *out) {
    out->ok = 0;
    out->sx = out->sy = out->hx = out->hy = 0;
    out->z = (float)z;
    /* where the GTE saturates or clamps, the integer is not the projection */
    if (floor(x) < -0x8000 || floor(x) > 0x7FFF || floor(y) < -0x8000 || floor(y) > 0x7FFF)
        return;
    double sz = floor(z);
    if (sz < 1 || sz > 0xFFFF || g->h >= sz * 2)
        return;
    double sx = g->ofx / 65536.0 + x * g->h / z;
    double sy = g->ofy / 65536.0 + y * g->h / z;
    if (sx < -0x400 || sx >= 0x400 || sy < -0x400 || sy >= 0x400)
        return;
    out->sx = (float)sx;
    out->sy = (float)sy;
    out->hx = (float)(g->ofx / 65536.0 + x * g->h / sz);
    out->hy = (float)(g->ofy / 65536.0 + y * g->h / sz);
    out->ok = 1;
}

void psx_gte_precise_rtp(PsxGtePreciseFifo *f, const PsxGte *g, int n) {
    if (n == 1) {
        f->p[0] = f->p[1];
        f->p[1] = f->p[2];
        psx_gte_project(g, g->v[0], &f->p[2]);
        return;
    }
    for (int k = 0; k < 3; k++)
        psx_gte_project(g, g->v[k], &f->p[k]);
}

const PsxGteProj *psx_gte_precise_sxy(const PsxGtePreciseFifo *f, const PsxGte *g, unsigned reg) {
    int slot = reg == 15 ? 2 : (int)reg - 12;
    if (slot < 0 || slot > 2)
        return NULL;
    const PsxGteProj *p = &f->p[slot];
    /* the integer is floor(sx) but for the divider's rounding: a vertex not
       within a pixel of it isn't this projection, or the GTE clamped it */
    if (!p->ok || fabsf(p->hx - 0.5f - g->sxy[slot][0]) > 1.0f || fabsf(p->hy - 0.5f - g->sxy[slot][1]) > 1.0f)
        return NULL;
    return p;
}
