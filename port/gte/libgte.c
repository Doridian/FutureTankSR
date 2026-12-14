/* Psy-Q's LIBGTE as the game links it (lib_objects.<v>.txt: MSC00, MSC01,
   REG10, REG12, REG13, CMB_06, CMB_07, FGO_01, RATAN; PATCHGTE is
   InitGeom's), in C over the port's GTE (gte_macros.h), giving what the
   library's asm gives (port/gte/README.md, "libgte"; checked by
   tools/src/equiv_libgte.c against that asm).

   The library's tables:
   - SquareRoot0's (192 halfwords, 4096 * sqrt(i / 64) for i = 64..255,
     rounded down) and RotMatrix's rcossin_tbl (4096 sin/cos pairs,
     4096 * sin(2 pi i / 4096) rounded to nearest for the first quarter,
     the second quarter the first's mirror one place off, as Sony's is,
     the second half the first's negation) are computed here.
   - ratan2's (1025 halfwords, 2048 / pi * atan(i / 1024) by a rounding
     we could not reproduce) is taken from the player's executable at run
     time: port_libgte_load_tables(), which finds it right after
     rcossin_tbl, as the library lays them out.  Never committed. */
#if !defined(VERSION_US) && !defined(VERSION_EU)
#define VERSION_US 1 /* nothing here differs between the versions */
#endif
#include "common.h"
#include "psyq/libgte.h"

#include <math.h>
#include <string.h>

#include "gte_macros.h"
#include "gte_watch.h"
#include "libgte_port.h"

#define RCOSSIN_N 4096
#define RATAN_N   1025

static s16 sqrt_tbl[192];
static s16 rcossin_tbl[RCOSSIN_N][2]; /* sin, cos */
static s16 ratan_tbl[RATAN_N];
static int tables_made, ratan_loaded;

static u32 isqrt(u32 v) {
    u32 r = 0, bit = 1u << 30;
    while (bit > v) bit >>= 2;
    while (bit != 0) {
        if (v >= r + bit) {
            v -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return r;
}

static void make_tables(void) {
    const double pi = 3.14159265358979323846;
    int i;

    if (tables_made) return;
    for (i = 0; i < 192; i++) {
        sqrt_tbl[i] = (s16) isqrt((u32) (i + 64) << 18);
    }
    /* sin: 0..1024 exact to the nearest (no value lies within 1/2000 of a
       half, so any libm gives the same); 1025..2047 the mirror, one off;
       2048..4095 negated */
    for (i = 0; i <= 1024; i++) {
        rcossin_tbl[i][0] = (s16) lround(4096.0 * sin(2.0 * pi * i / RCOSSIN_N));
    }
    for (i = 1025; i < 2048; i++) {
        rcossin_tbl[i][0] = rcossin_tbl[2047 - i][0];
    }
    for (i = 2048; i < RCOSSIN_N; i++) {
        rcossin_tbl[i][0] = (s16) -rcossin_tbl[i - 2048][0];
    }
    for (i = 0; i < RCOSSIN_N; i++) {
        rcossin_tbl[i][1] = rcossin_tbl[(i + 1024) % RCOSSIN_N][0];
    }
    /* until the executable's table is loaded: the nearest we found (not
       Sony's: 14 of 1025 entries differ) */
    for (i = 0; i < RATAN_N; i++) {
        ratan_tbl[i] = (s16) lround(2048.0 / pi * atan((i + 0.375) / 1024.0));
    }
    tables_made = 1;
}

int port_libgte_load_tables(const void *exe, size_t size) {
    const unsigned char *p = exe;
    unsigned char want[RCOSSIN_N * 4];
    size_t off;
    int i;

    make_tables();
    for (i = 0; i < RCOSSIN_N; i++) {
        want[4 * i + 0] = (unsigned char) rcossin_tbl[i][0];
        want[4 * i + 1] = (unsigned char) ((u16) rcossin_tbl[i][0] >> 8);
        want[4 * i + 2] = (unsigned char) rcossin_tbl[i][1];
        want[4 * i + 3] = (unsigned char) ((u16) rcossin_tbl[i][1] >> 8);
    }
    for (off = 0; off + sizeof(want) + RATAN_N * 2 <= size; off += 2) {
        if (memcmp(p + off, want, sizeof(want)) == 0) {
            const unsigned char *t = p + off + sizeof(want);
            s16 tbl[RATAN_N];
            for (i = 0; i < RATAN_N; i++) {
                tbl[i] = (s16) (t[2 * i] | t[2 * i + 1] << 8);
                if (i > 0 && (tbl[i] < tbl[i - 1] || tbl[i] > tbl[i - 1] + 1)) return -1;
            }
            if (tbl[0] != 0 || tbl[RATAN_N - 1] != 512) return -1;
            memcpy(ratan_tbl, tbl, sizeof(tbl));
            ratan_loaded = 1;
            return 0;
        }
    }
    return -1;
}

int port_libgte_tables_exact(void) {
    return ratan_loaded;
}

const s16 (*port_libgte_rcossin_tbl(void))[2] {
    make_tables();
    return (const s16 (*)[2]) rcossin_tbl;
}

/* ---- MSC00 (and PATCHGTE, which patches the kernel's exception
   handler for the GTE: nothing to do here) ---- */
void InitGeom(void) {
    PsxGte *g = port_gte();
    make_tables();
    psx_gte_write_ctrl(g, 29, 0x155);         /* ZSF3 */
    psx_gte_write_ctrl(g, 30, 0x100);         /* ZSF4 */
    psx_gte_write_ctrl(g, 26, 0x3E8);         /* H */
    psx_gte_write_ctrl(g, 27, (u32) -0x1062); /* DQA */
    psx_gte_write_ctrl(g, 28, 0x1400000);     /* DQB */
    psx_gte_write_ctrl(g, 24, 0);             /* OFX */
    psx_gte_write_ctrl(g, 25, 0);             /* OFY */
}

/* ---- MSC01 ---- */
s32 SquareRoot0(s32 a) {
    PsxGte *g = port_gte();
    u32 n, even;
    s32 t, root;

    make_tables();
    psx_gte_write_data(g, 30, (u32) a); /* LZCS */
    n = psx_gte_read_data(g, 31);       /* LZCR */
    if (n == 32) {
        return 0;
    }
    even = n & ~1u;
    t = even >= 24 ? (s32) ((u32) a << (even - 24)) : a >> (24 - even);
    if (t < 0x40 || t > 0xFF) {
        /* a negative a: the library reads the 0x280 bytes before its
           table, other libraries' variables (port/gte/README.md) */
        return 0;
    }
    root = (s32) ((u32) (s32) sqrt_tbl[t - 0x40] << ((31 - even) >> 1));
    return (s32) ((u32) root >> 12);
}

/* ---- REG10, REG12, REG13 ---- */
void SetBackColor(s32 rbk, s32 gbk, s32 bbk) {
    PsxGte *g = port_gte();
    psx_gte_write_ctrl(g, 13, (u32) rbk << 4);
    psx_gte_write_ctrl(g, 14, (u32) gbk << 4);
    psx_gte_write_ctrl(g, 15, (u32) bbk << 4);
}

void SetGeomOffset(s32 ofx, s32 ofy) {
    PsxGte *g = port_gte();
    psx_gte_write_ctrl(g, 24, (u32) ofx << 16);
    psx_gte_write_ctrl(g, 25, (u32) ofy << 16);
}

void SetGeomScreen(s32 h) {
    psx_gte_write_ctrl(port_gte(), 26, (u32) h);
}

/* ---- CMB_06, CMB_07 ---- */
/* an SXY register into memory as the PlayStation's swc2 leaves it: two
   halfwords, x first (the primitive's x and y the game passes; the same
   as a word on a little-endian host) */
static void put_sxy(s32 *dst, u32 v) {
    s16 h[2] = {(s16) v, (s16) (v >> 16)};
    memcpy(dst, h, sizeof(h));
}

s32 RotAverageNclip3(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *p,
                     s32 *otz, s32 *flag) {
    PsxGte *g = port_gte();
    s32 opz;

    port_gte_ldv3(v0, v1, v2);
    if (port_gtewatch)
        port_gtewatch->rtp(g, 3);
    psx_gte_op(g, 0x4A280030); /* RTPT */
    port_gtewatch_rtp_done(g, 3);
    *flag = (s32) psx_gte_read_ctrl(g, 31);
    psx_gte_op(g, 0x4B400006); /* NCLIP */
    opz = (s32) psx_gte_read_data(g, 24);
    if (opz > 0) {
        put_sxy(sxy0, psx_gte_read_data(g, 12));
        put_sxy(sxy1, psx_gte_read_data(g, 13));
        put_sxy(sxy2, psx_gte_read_data(g, 14));
        if (port_gtewatch) {
            port_gtewatch->store(sxy0, 12);
            port_gtewatch->store(sxy1, 13);
            port_gtewatch->store(sxy2, 14);
        }
        *p = (s32) psx_gte_read_data(g, 8);
        psx_gte_op(g, 0x4B58002D); /* AVSZ3 */
        *otz = (s32) psx_gte_read_data(g, 7);
    }
    return opz;
}

s32 RotAverageNclip4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, s32 *sxy0, s32 *sxy1, s32 *sxy2,
                     s32 *sxy3, s32 *p, s32 *otz, s32 *flag) {
    PsxGte *g = port_gte();
    u32 flag3;
    s32 opz;

    port_gte_ldv3(v0, v1, v2);
    if (port_gtewatch)
        port_gtewatch->rtp(g, 3);
    psx_gte_op(g, 0x4A280030); /* RTPT */
    port_gtewatch_rtp_done(g, 3);
    flag3 = psx_gte_read_ctrl(g, 31);
    *flag = (s32) flag3;
    psx_gte_op(g, 0x4B400006); /* NCLIP */
    opz = (s32) psx_gte_read_data(g, 24);
    if (opz > 0) {
        put_sxy(sxy0, psx_gte_read_data(g, 12));
        put_sxy(sxy1, psx_gte_read_data(g, 13));
        put_sxy(sxy2, psx_gte_read_data(g, 14));
        if (port_gtewatch) {
            port_gtewatch->store(sxy0, 12);
            port_gtewatch->store(sxy1, 13);
            port_gtewatch->store(sxy2, 14);
        }
        port_gte_ldv0(v3);
        if (port_gtewatch)
            port_gtewatch->rtp(g, 1);
        psx_gte_op(g, 0x4A180001); /* RTPS */
        port_gtewatch_rtp_done(g, 1);
        put_sxy(sxy3, psx_gte_read_data(g, 14));
        if (port_gtewatch)
            port_gtewatch->store(sxy3, 14);
        *p = (s32) psx_gte_read_data(g, 8);
        *flag = (s32) (psx_gte_read_ctrl(g, 31) | flag3);
        psx_gte_op(g, 0x4B68002E); /* AVSZ4 */
        *otz = (s32) psx_gte_read_data(g, 7);
    }
    return opz;
}

/* ---- FGO_01 ---- */

/* an angle's sine (sign taken from the angle) and cosine, as RotMatrix
   looks them up: by |angle| & 0xFFF */
static void angle_sincos(s16 angle, s32 *s, s32 *c) {
    s32 a = angle;
    s32 i = (a < 0 ? -a : a) & 0xFFF;
    *s = a < 0 ? -rcossin_tbl[i][0] : rcossin_tbl[i][0];
    *c = rcossin_tbl[i][1];
}

/* the products as the asm's mult/multu keep them: the low 32 bits */
static s32 mul(s32 a, s32 b) {
    return (s32) ((u32) a * (u32) b);
}

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m) {
    s32 sx, cx, sy, cy, sz, cz, t;

    make_tables();
    angle_sincos(r->vx, &sx, &cx);
    angle_sincos(r->vy, &sy, &cy);
    angle_sincos(r->vz, &sz, &cz);
    m->m[0][2] = (s16) sy;
    m->m[1][2] = (s16) (-mul(cy, sx) >> 12);
    m->m[2][2] = (s16) (mul(cy, cx) >> 12);
    m->m[0][0] = (s16) (mul(cz, cy) >> 12);
    m->m[0][1] = (s16) (-mul(sz, cy) >> 12);
    t = mul(cz, -sy) >> 12;
    m->m[1][0] = (s16) ((mul(sz, cx) >> 12) - (mul(t, sx) >> 12));
    m->m[2][0] = (s16) ((mul(sz, sx) >> 12) + (mul(t, cx) >> 12));
    t = mul(sz, -sy) >> 12;
    m->m[1][1] = (s16) ((mul(cz, cx) >> 12) + (mul(t, sx) >> 12));
    m->m[2][1] = (s16) ((mul(cz, sx) >> 12) - (mul(t, cx) >> 12));
    return m;
}

/* ---- RATAN ---- */
s32 ratan2(s32 y, s32 x) {
    int xneg = x < 0, yneg = y < 0;
    s32 i, v;

    make_tables();
    /* negated as the asm's negu: INT32_MIN stays itself */
    if (xneg) x = (s32) (0u - (u32) x);
    if (yneg) y = (s32) (0u - (u32) y);
    if (x == 0 && y == 0) {
        return 0;
    }
    /* (a division by 0, which the asm traps on, only from INT32_MIN
       and 0: the port takes the quotient as 0) */
    if (y < x) {
        if (y & 0x7FE00000) {
            i = y / (x >> 10);
        } else {
            i = x != 0 ? (s32) ((u32) y << 10) / x : 0;
        }
        v = ratan_tbl[i];
    } else {
        if (x & 0x7FE00000) {
            i = x / (y >> 10);
        } else {
            i = y != 0 ? (s32) ((u32) x << 10) / y : 0;
        }
        v = 0x400 - ratan_tbl[i];
    }
    if (xneg) v = 0x800 - v;
    if (yneg) v = -v;
    return v;
}
