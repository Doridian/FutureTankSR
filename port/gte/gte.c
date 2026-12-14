/* The GTE in C, bit-exact (gte.h, port/gte/README.md).

   The arithmetic, as the hardware does it (psx-spx, "Geometry
   Transformation Engine"):
   - MAC1-MAC3 sums are 44 bits wide: after every addition the sum is
     checked against +-2^43 (FLAG bits 30-25) and wrapped to 44 bits; the
     result is shifted right by sf*12 and kept as 32 bits.
   - MAC0 sums are checked against 32 bits (FLAG 16/15) and kept as 32.
   - IR1-IR3 saturate to -0x8000..0x7FFF, or 0..0x7FFF with lm (FLAG
     24-22); the colour FIFO's bytes to 0..0xFF (21-19); SZ3 and OTZ to
     0..0xFFFF (18); SX2/SY2 to -0x400..0x3FF (14/13); IR0 to 0..0x1000
     (12); the divide's overflow is FLAG 17.  FLAG 31 is the OR of 30-23
     and 18-13.
   No host-specific behaviour: shifts left are done unsigned, shifts right
   of negative values are arithmetic (as every compiler the port supports
   does them). */
#include "gte.h"

#include <string.h>

typedef int64_t s64;
typedef uint64_t u64;
typedef int32_t s32;
typedef uint32_t u32;
typedef int16_t s16;
typedef uint16_t u16;

#define FLAG_MAC_POS(i) (1u << (30 - (i))) /* MAC1-3 > 2^43 - 1 */
#define FLAG_MAC_NEG(i) (1u << (27 - (i))) /* MAC1-3 < -2^43 */
#define FLAG_IR(i)      (1u << (24 - (i))) /* IR1-3 saturated */
#define FLAG_COLOR(i)   (1u << (21 - (i))) /* colour FIFO R/G/B saturated */
#define FLAG_SZ         (1u << 18)         /* SZ3 or OTZ saturated */
#define FLAG_DIV        (1u << 17)         /* divide overflow */
#define FLAG_MAC0_POS   (1u << 16)
#define FLAG_MAC0_NEG   (1u << 15)
#define FLAG_SXY(i)     (1u << (14 - (i))) /* SX2/SY2 saturated */
#define FLAG_IR0        (1u << 12)
#define FLAG_ERROR_BITS 0x7F87E000u        /* the bits FLAG 31 summarises */

static s64 shl64(s64 v, unsigned n) {
    return (s64) ((u64) v << n);
}

/* ---- the saturations, each setting its FLAG bit ---- */

/* a MAC1-3 sum after an addition: checked, then wrapped to 44 bits */
static s64 mac44(u32 *flag, int i, s64 v) {
    if (v > (((s64) 1 << 43) - 1)) {
        *flag |= FLAG_MAC_POS(i);
    } else if (v < -((s64) 1 << 43)) {
        *flag |= FLAG_MAC_NEG(i);
    }
    return shl64(v, 20) >> 20;
}

/* a MAC0 sum: checked against 32 bits (the caller keeps its low 32) */
static s64 mac0(u32 *flag, s64 v) {
    if (v > INT32_MAX) {
        *flag |= FLAG_MAC0_POS;
    } else if (v < INT32_MIN) {
        *flag |= FLAG_MAC0_NEG;
    }
    return v;
}

static s16 sat_ir(u32 *flag, int i, s32 v, int lm) {
    s32 lo = lm ? 0 : -0x8000;
    if (v < lo) {
        *flag |= FLAG_IR(i);
        return (s16) lo;
    }
    if (v > 0x7FFF) {
        *flag |= FLAG_IR(i);
        return 0x7FFF;
    }
    return (s16) v;
}

static uint8_t sat_color(u32 *flag, int i, s32 v) {
    if (v < 0) {
        *flag |= FLAG_COLOR(i);
        return 0;
    }
    if (v > 0xFF) {
        *flag |= FLAG_COLOR(i);
        return 0xFF;
    }
    return (uint8_t) v;
}

static u16 sat_sz(u32 *flag, s64 v) {
    if (v < 0) {
        *flag |= FLAG_SZ;
        return 0;
    }
    if (v > 0xFFFF) {
        *flag |= FLAG_SZ;
        return 0xFFFF;
    }
    return (u16) v;
}

static s16 sat_sxy(u32 *flag, int i, s32 v) {
    if (v < -0x400) {
        *flag |= FLAG_SXY(i);
        return -0x400;
    }
    if (v > 0x3FF) {
        *flag |= FLAG_SXY(i);
        return 0x3FF;
    }
    return (s16) v;
}

static s16 sat_ir0(u32 *flag, s32 v) {
    if (v < 0) {
        *flag |= FLAG_IR0;
        return 0;
    }
    if (v > 0x1000) {
        *flag |= FLAG_IR0;
        return 0x1000;
    }
    return (s16) v;
}

/* ---- the divider ---- */

static unsigned clz16(u16 v) {
#if defined(__GNUC__) || defined(__clang__)
    return v ? (unsigned) __builtin_clz((unsigned) v) - (unsigned) (8 * sizeof(unsigned) - 16) : 16;
#else
    unsigned n = 0;
    while (n < 16 && !(v & 0x8000)) {
        v <<= 1;
        n++;
    }
    return n;
#endif
}

/* the reciprocal table (entries 0..0x100), as the hardware's ROM holds it:
   computable, so computed (by the compiler) */
#define UNR_E(k) (((0x40000 / ((k) + 0x100) + 1) / 2) - 0x101)
#define UNR1(k) (UNR_E(k) < 0 ? 0u : (u32) UNR_E(k))
#define UNR4(k) UNR1(k), UNR1((k) + 1), UNR1((k) + 2), UNR1((k) + 3)
#define UNR16(k) UNR4(k), UNR4((k) + 4), UNR4((k) + 8), UNR4((k) + 12)
#define UNR64(k) UNR16(k), UNR16((k) + 16), UNR16((k) + 32), UNR16((k) + 48)
static const u32 unr_table[0x101] = {UNR64(0), UNR64(64), UNR64(128), UNR64(192), UNR1(256)};

static u32 unr_entry(u32 i) {
    return unr_table[i];
}

uint32_t psx_gte_divide(uint16_t h, uint16_t sz, int *overflow) {
    unsigned z;
    u32 n, d, u;
    u64 q;

    if (!((u32) h < (u32) sz * 2)) {
        *overflow = 1;
        return 0x1FFFF;
    }
    *overflow = 0;
    z = clz16(sz);
    n = (u32) h << z;
    d = (u32) sz << z;
    u = unr_entry((d - 0x7FC0) >> 7) + 0x101;
    d = (u32) ((s32) (0x2000080 - d * u) >> 8);
    d = (0x80 + d * u) >> 8;
    q = ((u64) n * d + 0x8000) >> 16;
    return q > 0x1FFFF ? 0x1FFFF : (u32) q;
}

/* ---- registers ---- */

void psx_gte_reset(PsxGte *g) {
    memset(g, 0, sizeof(*g));
}

static u32 pack16(s16 lo, s16 hi) {
    return (u32) (u16) lo | (u32) (u16) hi << 16;
}

static u32 pack8(const uint8_t *c) {
    return (u32) c[0] | (u32) c[1] << 8 | (u32) c[2] << 16 | (u32) c[3] << 24;
}

static void unpack8(uint8_t *c, u32 v) {
    c[0] = (uint8_t) v;
    c[1] = (uint8_t) (v >> 8);
    c[2] = (uint8_t) (v >> 16);
    c[3] = (uint8_t) (v >> 24);
}

static u32 sat5(s16 v) {
    s16 c = (s16) (v >> 7);
    return c < 0 ? 0 : c > 0x1F ? 0x1F : (u32) c;
}

uint32_t psx_gte_read_data(const PsxGte *g, unsigned reg) {
    switch (reg & 31) {
    case 0: case 2: case 4:
        return pack16(g->v[reg / 2][0], g->v[reg / 2][1]);
    case 1: case 3: case 5:
        return (u32) (s32) g->v[reg / 2][2];
    case 6:
        return pack8(g->rgbc);
    case 7:
        return g->otz;
    case 8: case 9: case 10: case 11:
        return (u32) (s32) g->ir[reg - 8];
    case 12: case 13: case 14:
        return pack16(g->sxy[reg - 12][0], g->sxy[reg - 12][1]);
    case 15: /* SXYP reads as SXY2 */
        return pack16(g->sxy[2][0], g->sxy[2][1]);
    case 16: case 17: case 18: case 19:
        return g->sz[reg - 16];
    case 20: case 21: case 22:
        return pack8(g->rgb[reg - 20]);
    case 23:
        return g->res1;
    case 24: case 25: case 26: case 27:
        return (u32) g->mac[reg - 24];
    case 28: case 29: /* IRGB and ORGB read IR1-IR3 as 5:5:5 */
        return sat5(g->ir[1]) | sat5(g->ir[2]) << 5 | sat5(g->ir[3]) << 10;
    case 30:
        return g->lzcs;
    default: /* 31 */
        return g->lzcr;
    }
}

void psx_gte_write_data(PsxGte *g, unsigned reg, uint32_t value) {
    switch (reg & 31) {
    case 0: case 2: case 4:
        g->v[reg / 2][0] = (s16) value;
        g->v[reg / 2][1] = (s16) (value >> 16);
        break;
    case 1: case 3: case 5:
        g->v[reg / 2][2] = (s16) value;
        break;
    case 6:
        unpack8(g->rgbc, value);
        break;
    case 7:
        g->otz = (u16) value;
        break;
    case 8: case 9: case 10: case 11:
        g->ir[reg - 8] = (s16) value;
        break;
    case 12: case 13: case 14:
        g->sxy[reg - 12][0] = (s16) value;
        g->sxy[reg - 12][1] = (s16) (value >> 16);
        break;
    case 15: /* SXYP: pushes the FIFO */
        memcpy(g->sxy[0], g->sxy[1], sizeof(g->sxy[0]));
        memcpy(g->sxy[1], g->sxy[2], sizeof(g->sxy[1]));
        g->sxy[2][0] = (s16) value;
        g->sxy[2][1] = (s16) (value >> 16);
        break;
    case 16: case 17: case 18: case 19:
        g->sz[reg - 16] = (u16) value;
        break;
    case 20: case 21: case 22:
        unpack8(g->rgb[reg - 20], value);
        break;
    case 23:
        g->res1 = value;
        break;
    case 24: case 25: case 26: case 27:
        g->mac[reg - 24] = (s32) value;
        break;
    case 28: /* IRGB: IR1-IR3 from 5:5:5 */
        g->ir[1] = (s16) ((value & 0x1F) << 7);
        g->ir[2] = (s16) (((value >> 5) & 0x1F) << 7);
        g->ir[3] = (s16) (((value >> 10) & 0x1F) << 7);
        break;
    case 29: /* ORGB: read-only */
        break;
    case 30: {
        u32 x = value ^ (u32) ((s32) value >> 31);
        unsigned n = 0;
        g->lzcs = value;
        while (n < 32 && !(x & 0x80000000u)) {
            x <<= 1;
            n++;
        }
        g->lzcr = n;
        break;
    }
    default: /* 31, LZCR: read-only */
        break;
    }
}

uint32_t psx_gte_read_ctrl(const PsxGte *g, unsigned reg) {
    reg &= 31;
    if (reg < 24) {
        unsigned set = reg >> 3, r = reg & 7;
        if (r < 4) {
            return pack16(g->mtx[set][2 * r], g->mtx[set][2 * r + 1]);
        }
        if (r == 4) {
            return (u32) (s32) g->mtx[set][8];
        }
        return (u32) g->vec[set][r - 5];
    }
    switch (reg) {
    case 24: return (u32) g->ofx;
    case 25: return (u32) g->ofy;
    case 26: return (u32) (s32) (s16) g->h; /* unsigned, but read sign-extended */
    case 27: return (u32) (s32) g->dqa;
    case 28: return (u32) g->dqb;
    case 29: return (u32) (s32) g->zsf3;
    case 30: return (u32) (s32) g->zsf4;
    default: return g->flag;
    }
}

void psx_gte_write_ctrl(PsxGte *g, unsigned reg, uint32_t value) {
    reg &= 31;
    if (reg < 24) {
        unsigned set = reg >> 3, r = reg & 7;
        if (r < 4) {
            g->mtx[set][2 * r] = (s16) value;
            g->mtx[set][2 * r + 1] = (s16) (value >> 16);
        } else if (r == 4) {
            g->mtx[set][8] = (s16) value;
        } else {
            g->vec[set][r - 5] = (s32) value;
        }
        return;
    }
    switch (reg) {
    case 24: g->ofx = (s32) value; break;
    case 25: g->ofy = (s32) value; break;
    case 26: g->h = (u16) value; break;
    case 27: g->dqa = (s16) value; break;
    case 28: g->dqb = (s32) value; break;
    case 29: g->zsf3 = (s16) value; break;
    case 30: g->zsf4 = (s16) value; break;
    default:
        g->flag = (value & 0x7FFFF000u) | ((value & FLAG_ERROR_BITS) ? 0x80000000u : 0);
        break;
    }
}

/* ---- the commands' pieces ---- */

typedef struct Op {
    PsxGte *g;
    u32 flag;
    unsigned sf; /* 0 or 12 */
    int lm;
} Op;

static void mac_to_ir(Op *o) {
    int i;
    for (i = 0; i < 3; i++) {
        o->g->ir[1 + i] = sat_ir(&o->flag, i, o->g->mac[1 + i], o->lm);
    }
}

/* the colour FIFO pushed with MAC1-MAC3 / 16 and RGBC's code */
static void push_color(Op *o) {
    PsxGte *g = o->g;
    int i;
    memcpy(g->rgb[0], g->rgb[1], 4);
    memcpy(g->rgb[1], g->rgb[2], 4);
    for (i = 0; i < 3; i++) {
        g->rgb[2][i] = sat_color(&o->flag, i, g->mac[1 + i] >> 4);
    }
    g->rgb[2][3] = g->rgbc[3];
}

/* MAC = (cv * 0x1000 + mx * v) >> sf, IR = MAC saturated.  The matrix is
   three rows of three; cv NULL means none; fc_bug is MVMVA's cv=2, whose
   first column's product only sets flags (psx-spx, "MVMVA"). */
static void mat_vec(Op *o, const s16 m[9], const s16 v[3], const s32 *cv, int fc_bug) {
    int i;
    for (i = 0; i < 3; i++) {
        s64 sum = cv != NULL ? shl64(cv[i], 12) : 0;
        sum = mac44(&o->flag, i, sum + (s32) m[3 * i] * v[0]);
        if (fc_bug) {
            (void) sat_ir(&o->flag, i, (s32) (sum >> o->sf), 0);
            sum = 0;
        }
        sum = mac44(&o->flag, i, sum + (s32) m[3 * i + 1] * v[1]);
        sum = mac44(&o->flag, i, sum + (s32) m[3 * i + 2] * v[2]);
        o->g->mac[1 + i] = (s32) (sum >> o->sf);
    }
    mac_to_ir(o);
}

/* RTPS's/RTPT's step for one vector; dq: also the depth cue (IR0, MAC0) */
static void rtp(Op *o, const s16 v[3], int dq) {
    PsxGte *g = o->g;
    const s16 *m = g->mtx[PSX_GTE_ROT];
    s64 sum[3];
    s64 x, y;
    u32 n;
    int i, ovf;

    for (i = 0; i < 3; i++) {
        sum[i] = shl64(g->vec[PSX_GTE_TR][i], 12);
        sum[i] = mac44(&o->flag, i, sum[i] + (s32) m[3 * i] * v[0]);
        sum[i] = mac44(&o->flag, i, sum[i] + (s32) m[3 * i + 1] * v[1]);
        sum[i] = mac44(&o->flag, i, sum[i] + (s32) m[3 * i + 2] * v[2]);
        g->mac[1 + i] = (s32) (sum[i] >> o->sf);
    }
    g->ir[1] = sat_ir(&o->flag, 0, g->mac[1], o->lm);
    g->ir[2] = sat_ir(&o->flag, 1, g->mac[2], o->lm);
    /* IR3 saturates from MAC3, but its flag is from the sum >> 12 whatever
       sf is, and without lm */
    {
        s32 z12 = (s32) (sum[2] >> 12);
        s32 lo = o->lm ? 0 : -0x8000;
        if (z12 < -0x8000 || z12 > 0x7FFF) {
            o->flag |= FLAG_IR(2);
        }
        g->ir[3] = (s16) (g->mac[3] < lo ? lo : g->mac[3] > 0x7FFF ? 0x7FFF : g->mac[3]);
    }
    g->sz[0] = g->sz[1];
    g->sz[1] = g->sz[2];
    g->sz[2] = g->sz[3];
    g->sz[3] = sat_sz(&o->flag, sum[2] >> 12);

    n = psx_gte_divide(g->h, g->sz[3], &ovf);
    if (ovf) {
        o->flag |= FLAG_DIV;
    }
    x = mac0(&o->flag, (s64) g->ofx + (s64) g->ir[1] * n);
    y = mac0(&o->flag, (s64) g->ofy + (s64) g->ir[2] * n);
    memcpy(g->sxy[0], g->sxy[1], sizeof(g->sxy[0]));
    memcpy(g->sxy[1], g->sxy[2], sizeof(g->sxy[1]));
    g->sxy[2][0] = sat_sxy(&o->flag, 0, (s32) (x >> 16));
    g->sxy[2][1] = sat_sxy(&o->flag, 1, (s32) (y >> 16));
    if (dq) {
        s64 d = mac0(&o->flag, (s64) g->dqb + (s64) g->dqa * n);
        g->mac[0] = (s32) d;
        g->ir[0] = sat_ir0(&o->flag, (s32) (d >> 12));
    }
}

/* the normal's light: IR = light matrix * v, then IR = BK + colour * IR */
static void light(Op *o, const s16 v[3]) {
    s16 t[3];
    mat_vec(o, o->g->mtx[PSX_GTE_LIGHT], v, NULL, 0);
    memcpy(t, &o->g->ir[1], sizeof(t));
    mat_vec(o, o->g->mtx[PSX_GTE_COLOR], t, o->g->vec[PSX_GTE_BK], 0);
}

/* MAC = (RGBC's colour * IR) << 4 >> sf, the colour FIFO pushed */
static void color_mul(Op *o) {
    PsxGte *g = o->g;
    int i;
    for (i = 0; i < 3; i++) {
        g->mac[1 + i] = (s32) (((s64) ((s32) g->rgbc[i] << 4) * g->ir[1 + i]) >> o->sf);
    }
    mac_to_ir(o);
    push_color(o);
}

/* The depth cue: MAC = start + (FC - start) * IR0, from start (a 44-bit
   value per component), the colour FIFO pushed. */
static void depth_cue(Op *o, const s64 start[3]) {
    PsxGte *g = o->g;
    int i;
    for (i = 0; i < 3; i++) {
        s64 d = mac44(&o->flag, i, shl64(g->vec[PSX_GTE_FC][i], 12) - start[i]);
        s16 t = sat_ir(&o->flag, i, (s32) (d >> o->sf), 0);
        s64 r = mac44(&o->flag, i, start[i] + (s64) g->ir[0] * t);
        g->mac[1 + i] = (s32) (r >> o->sf);
    }
    mac_to_ir(o);
    push_color(o);
}

/* depth cue from RGBC's colour times IR (NCDS, NCDT, CDP, DCPL) */
static void depth_cue_ir(Op *o) {
    s64 start[3];
    int i;
    for (i = 0; i < 3; i++) {
        start[i] = (s64) ((s32) o->g->rgbc[i] << 4) * o->g->ir[1 + i];
    }
    depth_cue(o, start);
}

/* depth cue from a colour (DPCS: RGBC; DPCT: RGB0) */
static void depth_cue_color(Op *o, const uint8_t *c) {
    s64 start[3];
    int i;
    for (i = 0; i < 3; i++) {
        start[i] = shl64((s64) c[i] << 4, 12);
    }
    depth_cue(o, start);
}

/* ---- the commands ---- */

void psx_gte_op(PsxGte *g, uint32_t cmd) {
    Op o;
    unsigned mx = (cmd >> 17) & 3, vi = (cmd >> 15) & 3, cv = (cmd >> 13) & 3;
    int i;

    o.g = g;
    o.flag = 0;
    o.sf = (cmd & (1u << 19)) ? 12 : 0;
    o.lm = (cmd >> 10) & 1;

    switch (cmd & 0x3F) {
    case 0x00: /* as RTPS (found on hardware by Mednafen's tests) */
    case 0x01: /* RTPS */
        rtp(&o, g->v[0], 1);
        break;

    case 0x06: { /* NCLIP */
        s64 a = (s64) g->sxy[0][0] * (g->sxy[1][1] - g->sxy[2][1])
              + (s64) g->sxy[1][0] * (g->sxy[2][1] - g->sxy[0][1])
              + (s64) g->sxy[2][0] * (g->sxy[0][1] - g->sxy[1][1]);
        g->mac[0] = (s32) mac0(&o.flag, a);
        break;
    }

    case 0x0C: { /* OP: IR x the rotation matrix's diagonal */
        s32 d1 = g->mtx[PSX_GTE_ROT][0], d2 = g->mtx[PSX_GTE_ROT][4], d3 = g->mtx[PSX_GTE_ROT][8];
        g->mac[1] = (s32) (((s64) d2 * g->ir[3] - (s64) d3 * g->ir[2]) >> o.sf);
        g->mac[2] = (s32) (((s64) d3 * g->ir[1] - (s64) d1 * g->ir[3]) >> o.sf);
        g->mac[3] = (s32) (((s64) d1 * g->ir[2] - (s64) d2 * g->ir[1]) >> o.sf);
        mac_to_ir(&o);
        break;
    }

    case 0x10: /* DPCS */
        depth_cue_color(&o, g->rgbc);
        break;

    case 0x11: { /* INTPL: IR towards FC by IR0 */
        s64 start[3];
        for (i = 0; i < 3; i++) {
            start[i] = shl64(g->ir[1 + i], 12);
        }
        depth_cue(&o, start);
        break;
    }

    case 0x12: { /* MVMVA */
        s16 v[3];
        s16 garbage[9];
        const s16 *m;
        if (vi == 3) {
            memcpy(v, &g->ir[1], sizeof(v));
        } else {
            memcpy(v, g->v[vi], sizeof(v));
        }
        if (mx == 3) {
            /* no matrix: -R*16, R*16, IR0; R13 x3; R22 x3 (psx-spx) */
            garbage[0] = (s16) -(g->rgbc[0] << 4);
            garbage[1] = (s16) (g->rgbc[0] << 4);
            garbage[2] = g->ir[0];
            garbage[3] = garbage[4] = garbage[5] = g->mtx[PSX_GTE_ROT][2];
            garbage[6] = garbage[7] = garbage[8] = g->mtx[PSX_GTE_ROT][4];
            m = garbage;
        } else {
            m = g->mtx[mx];
        }
        mat_vec(&o, m, v, cv == 3 ? NULL : g->vec[cv], cv == 2);
        break;
    }

    case 0x13: /* NCDS */
        light(&o, g->v[0]);
        depth_cue_ir(&o);
        break;

    case 0x14: { /* CDP */
        s16 t[3];
        memcpy(t, &g->ir[1], sizeof(t));
        mat_vec(&o, g->mtx[PSX_GTE_COLOR], t, g->vec[PSX_GTE_BK], 0);
        depth_cue_ir(&o);
        break;
    }

    case 0x16: /* NCDT */
        for (i = 0; i < 3; i++) {
            light(&o, g->v[i]);
            depth_cue_ir(&o);
        }
        break;

    case 0x1B: /* NCCS */
        light(&o, g->v[0]);
        color_mul(&o);
        break;

    case 0x1C: { /* CC */
        s16 t[3];
        memcpy(t, &g->ir[1], sizeof(t));
        mat_vec(&o, g->mtx[PSX_GTE_COLOR], t, g->vec[PSX_GTE_BK], 0);
        color_mul(&o);
        break;
    }

    case 0x1E: /* NCS */
        light(&o, g->v[0]);
        push_color(&o);
        break;

    case 0x20: /* NCT */
        for (i = 0; i < 3; i++) {
            light(&o, g->v[i]);
            push_color(&o);
        }
        break;

    case 0x28: /* SQR */
        for (i = 0; i < 3; i++) {
            g->mac[1 + i] = ((s32) g->ir[1 + i] * g->ir[1 + i]) >> o.sf;
        }
        mac_to_ir(&o);
        break;

    case 0x1A: /* as DCPL (Mednafen's tests) */
    case 0x29: /* DCPL */
        depth_cue_ir(&o);
        break;

    case 0x2A: /* DPCT: RGB0 three times, the FIFO moving under it */
        for (i = 0; i < 3; i++) {
            uint8_t c[4];
            memcpy(c, g->rgb[0], 4);
            depth_cue_color(&o, c);
        }
        break;

    case 0x2D: { /* AVSZ3 */
        s64 a = mac0(&o.flag, (s64) g->zsf3 * ((s32) g->sz[1] + g->sz[2] + g->sz[3]));
        g->mac[0] = (s32) a;
        g->otz = sat_sz(&o.flag, a >> 12);
        break;
    }

    case 0x2E: { /* AVSZ4 */
        s64 a = mac0(&o.flag, (s64) g->zsf4 * ((s32) g->sz[0] + g->sz[1] + g->sz[2] + g->sz[3]));
        g->mac[0] = (s32) a;
        g->otz = sat_sz(&o.flag, a >> 12);
        break;
    }

    case 0x30: /* RTPT */
        rtp(&o, g->v[0], 0);
        rtp(&o, g->v[1], 0);
        rtp(&o, g->v[2], 1);
        break;

    case 0x3D: /* GPF */
        for (i = 0; i < 3; i++) {
            g->mac[1 + i] = ((s32) g->ir[0] * g->ir[1 + i]) >> o.sf;
        }
        mac_to_ir(&o);
        push_color(&o);
        break;

    case 0x3E: /* GPL */
        for (i = 0; i < 3; i++) {
            s64 s = mac44(&o.flag, i, shl64(g->mac[1 + i], o.sf) + (s32) g->ir[0] * g->ir[1 + i]);
            g->mac[1 + i] = (s32) (s >> o.sf);
        }
        mac_to_ir(&o);
        push_color(&o);
        break;

    case 0x3F: /* NCCT */
        for (i = 0; i < 3; i++) {
            light(&o, g->v[i]);
            color_mul(&o);
        }
        break;

    default: /* no command: only FLAG is cleared */
        break;
    }

    if (o.flag & FLAG_ERROR_BITS) {
        o.flag |= 0x80000000u;
    }
    g->flag = o.flag;
}
