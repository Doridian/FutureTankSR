/*
 * gte_macros_check: the port's GTE macros (port/gte/gte_macros.c) against
 * include/psyq/gte.h's own, their PlayStation instructions.
 *
 *   gte_macros_check BIN LIST [SEED]
 *
 * BIN and LIST come from tools/gte_macros_asm.py: every macro of gte.h
 * assembled on its own (arguments in $a0-$a2).  Each runs in the R3000A
 * interpreter (tools/src/r3000_gte.h) and its port_gte_* function on the
 * host, from the same GTE registers and the same bytes at the same
 * arguments; the bytes and all 64 GTE registers must be equal after.
 * The primitives' (stsxy3_*) differ: the port's primitives have a host
 * tag (OTTag, include/psyq/libgpu.h), so their corners are elsewhere than
 * the asm's offsets; there the asm's buffer must be what it was but for
 * SXY0-SXY2 at the PlayStation's corners (the host offsets less the tag's
 * growth), the host's struct what it was but for the same values in its
 * x0/y0, x1/y1, x2/y2.
 * Every macro of gte.h must have its function here, and the reverse.
 * Assumes a little-endian host (the bytes compared as the PlayStation
 * lays them out).  Exit status 1 on any difference.
 */
#define TOOL "gte_macros_check"
#include <stddef.h>

#include "psyq/libgpu.h"
#include "psyq/libgte.h"

#include "r3000_gte.h"

#define CODE 0x80010000u
#define BUF  DATA       /* three argument buffers, 0x100 bytes apart */
#define BUFN 64

enum kind { K_NONE, K_P1, K_P3, K_VAL, K_MATRIX, K_PRIM };

typedef struct Macro {
    const char *name;
    enum kind kind;
    void (*fn)();
    size_t corner[3]; /* K_PRIM: x0, x1, x2's offsets in the host's type */
    size_t first;     /* K_PRIM: the first field after the tag */
} Macro;

#define M(name, kind) {#name, kind, (void (*)()) port_gte_##name, {0, 0, 0}, 0}
#define MP(name, type)                                                                   \
    {#name, K_PRIM, (void (*)()) port_gte_##name,                                       \
     {offsetof(type, x0), offsetof(type, x1), offsetof(type, x2)}, offsetof(type, r0)}
static const Macro table[] = {
    M(SetRotMatrix, K_MATRIX), M(SetTransMatrix, K_MATRIX), M(SetLightMatrix, K_MATRIX),
    M(ldtr_v, K_P1),   M(ldfc_sv, K_P1),  M(sttr, K_P1),     M(ldv0, K_P1),     M(ldv3, K_P3),
    M(ldlv0, K_P1),    M(ldclmv, K_P1),   M(ldsv_s, K_P1),   M(lddp, K_VAL),
    M(rtps, K_NONE),   M(rtpt, K_NONE),   M(nclip, K_NONE),  M(avsz3, K_NONE),  M(avsz4, K_NONE),
    M(intpl, K_NONE),  M(rtv0, K_NONE),   M(rtv0tr, K_NONE), M(rtir, K_NONE),   M(llv0, K_NONE),
    M(llv0tr, K_NONE),
    M(stclmv, K_P1),   M(stsv, K_P1),     M(stlvl, K_P1),    M(stlvnl, K_P1),   M(stsxy, K_P1),
    M(stsz, K_P1),     M(stsxy3, K_P3),   M(stopz, K_P1),    M(stotz, K_P1),
    MP(stsxy3_g4, POLY_G4), MP(stsxy3_gt4, POLY_GT4), MP(stsxy3_gt3, POLY_GT3),
    MP(stsxy3_ft3, POLY_FT3), MP(stsxy3_ft4, POLY_FT4), MP(stsxy3_f4, POLY_F4),
};
#define N_MACROS (sizeof(table) / sizeof(table[0]))

static u32 offset[N_MACROS];
static long n_cases[N_MACROS];

/* the host's copies of the argument buffers (aligned for a MATRIX) */
static union {
    MATRIX m;
    u8 b[BUFN];
} host[3];

static void put_sxy(u8 *p, size_t off, u32 v) {
    s16 h[2];
    h[0] = (s16) v;
    h[1] = (s16) (v >> 16);
    memcpy(p + off, h, sizeof(h));
}

/* a stsxy3_* macro: compared by field (above) */
static void case_prim(unsigned i) {
    const Macro *m = &table[i];
    u8 ram_want[BUFN], host_want[BUFN];
    int k, j;

    gte_both_random();
    for (j = 0; j < BUFN; j++) {
        ram_want[j] = (u8) rnd();
        host[0].b[j] = host_want[j] = (u8) rnd();
    }
    memcpy(mem(BUF, BUFN), ram_want, BUFN);
    setup(BUF, 0, 0, 0);
    run(CODE + offset[i]);
    ((void (*)(void *)) m->fn)(host[0].b);
    for (k = 0; k < 3; k++) {
        u32 v = psx_gte_read_data(port_gte(), 12 + (unsigned) k);
        /* on the PlayStation the tag is one word */
        put_sxy(ram_want, m->corner[k] - m->first + 4, v);
        put_sxy(host_want, m->corner[k], v);
    }
    if (memcmp(mem(BUF, BUFN), ram_want, BUFN) != 0) {
        fail("gte_%s: the asm's bytes aren't SXY0-SXY2 at the PlayStation's corners", m->name);
    } else if (memcmp(host[0].b, host_want, BUFN) != 0) {
        fail("gte_%s: the host's primitive isn't SXY0-SXY2 in x0/y0..x2/y2", m->name);
    } else if (gte_compare(m->name)) {
        n_cases[i]++;
    }
}

static void case_macro(unsigned i) {
    const Macro *m = &table[i];
    u32 value = (u32) rnd();
    int k, j;

    gte_both_random();
    for (k = 0; k < 3; k++) {
        for (j = 0; j < BUFN; j++) host[k].b[j] = (u8) rnd();
        memcpy(mem(BUF + 0x100 * (u32) k, BUFN), host[k].b, BUFN);
    }
    if (m->kind == K_VAL) {
        setup(value, 0, 0, 0);
    } else {
        setup(BUF, BUF + 0x100, BUF + 0x200, 0);
    }
    run(CODE + offset[i]);
    switch (m->kind) {
    case K_NONE: ((void (*)(void)) m->fn)(); break;
    case K_P1: ((void (*)(void *)) m->fn)(host[0].b); break;
    case K_P3: ((void (*)(void *, void *, void *)) m->fn)(host[0].b, host[1].b, host[2].b); break;
    case K_VAL: ((void (*)(int32_t)) m->fn)((int32_t) value); break;
    default: ((void (*)(const MATRIX *)) m->fn)(&host[0].m); break;
    }
    for (k = 0; k < 3; k++) {
        if (memcmp(mem(BUF + 0x100 * (u32) k, BUFN), host[k].b, BUFN) != 0) {
            fail("gte_%s: argument %d's bytes differ", m->name, k);
            return;
        }
    }
    if (gte_compare(m->name)) n_cases[i]++;
}

int main(int argc, char **argv) {
    FILE *f;
    char name[64];
    unsigned long off;
    long size;
    unsigned i, found = 0;
    int r;

    if (argc < 3) {
        fprintf(stderr, "usage: gte_macros_check BIN LIST [SEED]\n");
        return 2;
    }
    if (argc > 3) rng = strtoull(argv[3], NULL, 0) | 1;
    f = fopen(argv[1], "rb");
    if (f == NULL || (size = fread(mem(CODE, 0x1000), 1, 0x1000, f)) <= 0) {
        fprintf(stderr, "gte_macros_check: can't read %s\n", argv[1]);
        return 2;
    }
    fclose(f);
    for (i = 0; i < N_MACROS; i++) offset[i] = 0xFFFFFFFF;
    f = fopen(argv[2], "r");
    if (f == NULL) {
        fprintf(stderr, "gte_macros_check: can't read %s\n", argv[2]);
        return 2;
    }
    while (fscanf(f, "%63s %lu", name, &off) == 2) {
        for (i = 0; i < N_MACROS && strcmp(table[i].name, name) != 0; i++) {
        }
        if (i == N_MACROS) {
            fail("gte_%s (include/psyq/gte.h) has no port_gte_%s", name, name);
            continue;
        }
        offset[i] = (u32) off;
        found++;
    }
    fclose(f);
    for (i = 0; i < N_MACROS; i++) {
        if (offset[i] == 0xFFFFFFFF) fail("port_gte_%s has no gte_%s in include/psyq/gte.h", table[i].name,
                                          table[i].name);
    }
    if (failures) return 1;

    for (i = 0; i < N_MACROS; i++) {
        for (r = 0; r < 20000; r++) table[i].kind == K_PRIM ? case_prim(i) : case_macro(i);
    }
    printf("gte_macros_check: %u macros, 20000 cases each; %ld differ\n", found, failures);
    return failures ? 1 : 0;
}
