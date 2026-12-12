/* The GTE's precise path (gte_precise.h): observers of RTPS/RTPT and of
   the screen positions' stores, and each vertex's projection in floating
   point.  Host-side only: nothing here is read back by the game, so its
   floating point can't reach the simulation. */
#include "gte_precise.h"

#include <math.h>
#include <stddef.h>

#define MAX_OBS 4

int psx_gte_precise_on;

static PsxGteRtpObserver rtp_fn[MAX_OBS];
static void *rtp_ctx[MAX_OBS];
static int n_rtp;
static PsxGteStoreObserver store_fn[MAX_OBS];
static void *store_ctx[MAX_OBS];
static int n_store;

/* the screen FIFO's projections, as SXY0-SXY2 hold their integers */
static PsxGteProj fifo[3];

int psx_gte_observe_rtp(PsxGteRtpObserver fn, void *ctx) {
    if (n_rtp == MAX_OBS)
        return 0;
    rtp_fn[n_rtp] = fn;
    rtp_ctx[n_rtp++] = ctx;
    psx_gte_precise_on = 1;
    return 1;
}

int psx_gte_observe_store(PsxGteStoreObserver fn, void *ctx) {
    if (n_store == MAX_OBS)
        return 0;
    store_fn[n_store] = fn;
    store_ctx[n_store++] = ctx;
    psx_gte_precise_on = 1;
    return 1;
}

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
    double x = mac[0] / 4096.0, y = mac[1] / 4096.0, z = mac[2] / 4096.0;
    out->ok = 0;
    out->sx = out->sy = 0;
    out->z = (float)z;
    out->isx = out->isy = 0;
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
    out->isx = (int16_t)floor(sx);
    out->isy = (int16_t)floor(sy);
    out->ok = 1;
}

void psx_gte_precise_rtp_(const PsxGte *g, int n) {
    PsxGteRtp r;
    r.gte = g;
    r.n = n;
    if (n == 1) {
        fifo[0] = fifo[1];
        fifo[1] = fifo[2];
    }
    for (int k = 0; k < n; k++) {
        int slot = n == 1 ? 2 : k;
        PsxGteProj *p = &fifo[slot];
        for (int i = 0; i < 3; i++)
            r.v[k][i] = g->v[k][i];
        psx_gte_project(g, g->v[k], p);
        /* the GTE's own integers; a vertex whose precise position isn't
           within a pixel of them (the divider's rounding near the limits)
           keeps them */
        int16_t isx = g->sxy[slot][0], isy = g->sxy[slot][1];
        if (p->ok && (fabsf(p->sx - 0.5f - isx) > 1.0f || fabsf(p->sy - 0.5f - isy) > 1.0f))
            p->ok = 0;
        p->isx = isx;
        p->isy = isy;
        r.p[k] = *p;
    }
    for (int i = 0; i < n_rtp; i++)
        rtp_fn[i](&r, rtp_ctx[i]);
}

void psx_gte_precise_store_(const PsxGte *g, const void *addr, unsigned reg) {
    int slot = reg == 15 ? 2 : (int)reg - 12;
    const PsxGteProj *p = NULL;
    if (slot >= 0 && slot < 3 && fifo[slot].isx == g->sxy[slot][0] && fifo[slot].isy == g->sxy[slot][1])
        p = &fifo[slot];
    for (int i = 0; i < n_store; i++)
        store_fn[i](addr, p, store_ctx[i]);
}
