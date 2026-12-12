/* FutureTankSR: stubs for the GTE (port/include/psx_gte_api.h) and LIBGTE
   (include/psyq/libgte.h), for a build without port/gte (P2's library
   psx_gte, which replaces this file: port/CMakeLists.txt leaves it out when
   port/gte exists).  Loads and commands do nothing, stores write zeros, so
   the game runs on, drawing nothing in the right place. */
#include <string.h>

#include "common.h"
#include "psyq/libgte.h"
#include "psx_gte_api.h"
#include "port.h"

void port_gte_SetRotMatrix(const MATRIX *m) { (void) m; PORT_STUB(); }
void port_gte_SetTransMatrix(const MATRIX *m) { (void) m; }
void port_gte_SetLightMatrix(const MATRIX *m) { (void) m; }
void port_gte_ldtr_v(const s32 *t) { (void) t; }
void port_gte_ldfc_sv(const s16 *c) { (void) c; }
void port_gte_sttr(s32 *t) { t[0] = t[1] = t[2] = 0; }
void port_gte_ldv0(const SVECTOR *v) { (void) v; }
void port_gte_ldv3(const SVECTOR *v0, const SVECTOR *v1, const SVECTOR *v2) { (void) v0; (void) v1; (void) v2; }
void port_gte_ldlv0(const VECTOR *v) { (void) v; }
void port_gte_ldclmv(const s16 *m) { (void) m; }
void port_gte_ldsv_s(const s16 *v) { (void) v; }
void port_gte_lddp(s32 ir0) { (void) ir0; }
void port_gte_rtps(void) { PORT_STUB(); }
void port_gte_rtpt(void) { PORT_STUB(); }
void port_gte_nclip(void) {}
void port_gte_avsz3(void) {}
void port_gte_avsz4(void) {}
void port_gte_intpl(void) {}
void port_gte_rtv0(void) {}
void port_gte_rtv0tr(void) {}
void port_gte_rtir(void) {}
void port_gte_llv0(void) {}
void port_gte_llv0tr(void) {}
void port_gte_stclmv(s16 *m) { m[0] = m[3] = m[6] = 0; }
void port_gte_stsv(SVECTOR *v) { v->vx = v->vy = v->vz = 0; }
void port_gte_stlvl(s32 *v) { v[0] = v[1] = v[2] = 0; }
void port_gte_stlvnl(s32 *v) { v[0] = v[1] = v[2] = 0; }
void port_gte_stsxy(void *w) { memset(w, 0, 4); }
void port_gte_stsz(void *w) { memset(w, 0, 4); }
void port_gte_stsxy3(void *w0, void *w1, void *w2) { memset(w0, 0, 4); memset(w1, 0, 4); memset(w2, 0, 4); }
void port_gte_stopz(void *w) { memset(w, 0, 4); }
void port_gte_stotz(void *w) { memset(w, 0, 4); }

void InitGeom(void) {
    PORT_STUB();
}

/* the integer square root, rounded down (LIBGTE's of a 32-bit value) */
s32 SquareRoot0(s32 a) {
    u32 r = 0;
    u32 bit = 1u << 30;
    u32 x = (u32) a;

    while (bit > x) {
        bit >>= 2;
    }
    while (bit != 0) {
        if (x >= r + bit) {
            x -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return (s32) r;
}

void SetBackColor(s32 rbk, s32 gbk, s32 bbk) {
    (void) rbk;
    (void) gbk;
    (void) bbk;
}

void SetGeomOffset(s32 ofx, s32 ofy) {
    (void) ofx;
    (void) ofy;
}

void SetGeomScreen(s32 h) {
    (void) h;
}

s32 RotAverageNclip3(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *p, s32 *otz,
                     s32 *flag) {
    (void) v0;
    (void) v1;
    (void) v2;
    *sxy0 = *sxy1 = *sxy2 = 0;
    *p = *otz = *flag = 0;
    PORT_STUB();
    return 0;
}

s32 RotAverageNclip4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *sxy3,
                     s32 *p, s32 *otz, s32 *flag) {
    (void) v0;
    (void) v1;
    (void) v2;
    (void) v3;
    *sxy0 = *sxy1 = *sxy2 = *sxy3 = 0;
    *p = *otz = *flag = 0;
    PORT_STUB();
    return 0;
}

/* the identity: the angles aren't used yet */
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m) {
    (void) r;
    memset(m->m, 0, sizeof(m->m));
    m->m[0][0] = m->m[1][1] = m->m[2][2] = 4096;
    PORT_STUB();
    return m;
}

s32 ratan2(s32 y, s32 x) {
    (void) y;
    (void) x;
    PORT_STUB();
    return 0;
}
