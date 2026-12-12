/*
 * gte_oracle: the port's GTE (port/gte/gte.c) against two emulators' GTEs,
 * on random and edge-case registers and commands.
 *
 *   gte_oracle [CASES] [SEED]
 *
 * The oracles (tools/get_gte_oracles.sh fetches them; test-only, never
 * part of the port):
 *   - Mednafen 1.32.1's GTE, whose behaviour was checked against the
 *     hardware's: every register and FLAG must be equal, for every command
 *     word (all 64 opcodes, every sf/mx/v/cv/lm, junk in the unused bits)
 *     on registers anywhere in their range.
 *   - PCSX-ReARMed's (r26l): equal on the commands the game issues and the
 *     ones Psy-Q's libraries issue in their standard forms, with control
 *     vectors and MAC1-MAC3 below 2^30 and ZSF3/ZSF4 small enough that
 *     AVSZ cannot overflow: inside that domain its formulas are the
 *     hardware's.  Outside it PCSX is known to differ from the hardware
 *     (port/gte/README.md, "PCSX's differences"); those runs are counted
 *     and reported per opcode, not failed.
 * Then the divider alone, against both, for every SZ3 and a spread of H.
 *
 * Every case writes all 64 registers (in a random order, through each
 * GTE's own register writes: FIFO pushes, IRGB, LZCS, the masks), compares
 * all 64 reads, runs one to three commands and compares all 64 reads after
 * each.  Exit status 1 on any difference (the first 20 shown).
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gte.h"

typedef uint32_t u32;
typedef int32_t s32;
typedef uint64_t u64;

/* the oracles' C interfaces (tools/src/gte_oracle_{mednafen.cpp,pcsx.c}) */
void med_gte_init(void);
void med_gte_power(void);
u32 med_gte_read_data(unsigned r);
void med_gte_write_data(unsigned r, u32 v);
u32 med_gte_read_ctrl(unsigned r);
void med_gte_write_ctrl(unsigned r, u32 v);
void med_gte_op(u32 cmd);
u32 med_gte_divide(uint16_t h, uint16_t sz, int *overflow);

void pcsx_gte_init(void);
u32 pcsx_gte_read_data(unsigned r);
void pcsx_gte_write_data(unsigned r, u32 v);
u32 pcsx_gte_read_ctrl(unsigned r);
void pcsx_gte_write_ctrl(unsigned r, u32 v);
int pcsx_gte_op(u32 cmd);
u32 pcsx_gte_divide(uint16_t h, uint16_t sz);

static PsxGte me;
static u64 rng = 0x6E7E6E7E2026ull;
static long failures, fail_med, fail_pcsx;

static u64 rnd(void) {
    rng ^= rng << 13;
    rng ^= rng >> 7;
    rng ^= rng << 17;
    return rng;
}

static const char *const dnames[32] = {
    "VXY0", "VZ0", "VXY1", "VZ1", "VXY2", "VZ2", "RGBC", "OTZ", "IR0", "IR1", "IR2",
    "IR3", "SXY0", "SXY1", "SXY2", "SXYP", "SZ0", "SZ1", "SZ2", "SZ3", "RGB0", "RGB1",
    "RGB2", "RES1", "MAC0", "MAC1", "MAC2", "MAC3", "IRGB", "ORGB", "LZCS", "LZCR"};
static const char *const cnames[32] = {
    "RT11RT12", "RT13RT21", "RT22RT23", "RT31RT32", "RT33", "TRX", "TRY", "TRZ",
    "L11L12", "L13L21", "L22L23", "L31L32", "L33", "RBK", "GBK", "BBK",
    "LR1LR2", "LR3LG1", "LG2LG3", "LB1LB2", "LB3", "RFC", "GFC", "BFC",
    "OFX", "OFY", "H", "DQA", "DQB", "ZSF3", "ZSF4", "FLAG"};

/* ---- values ---- */

static u32 pick16(void) {
    static const int16_t edge[] = {0, 1, -1, 2, 0x7FFF, -0x8000, 0x7FFE, -0x7FFF, 0x1000, -0x1000,
                                   0xFFF, 0x0800, 0x00FF, 0x0100, 0x03FF, -0x0400, 0x0080, 0x4000};
    switch (rnd() % 5) {
    case 0: return (u32) (uint16_t) edge[rnd() % (sizeof(edge) / sizeof(edge[0]))];
    case 1: return (u32) (uint16_t) (rnd() % 0x2001 - 0x1000);  /* a matrix's, a vector's */
    case 2: return (u32) (rnd() % 0x400);
    default: return (u32) (uint16_t) rnd();
    }
}

static u32 pick32(void) {
    static const u32 edge[] = {0, 1, 0xFFFFFFFF, 0x7FFFFFFF, 0x80000000, 0x7FFF, 0x8000, 0xFFFF8000,
                               0xFFFF, 0x10000, 0x1FFFF, 0x20000, 0x40000000, 0xC0000000,
                               0x7FFFF000, 0x80000FFF, 0x00A00000, 0x00780000, 0x01400000};
    switch (rnd() % 6) {
    case 0: return edge[rnd() % (sizeof(edge) / sizeof(edge[0]))];
    case 1: return (u32) (s32) (rnd() % 0x20001 - 0x10000);
    case 2: return (u32) (s32) (rnd() % 0x2000001 - 0x1000000);
    case 3: return pick16();
    default: return (u32) rnd();
    }
}

static u32 halves(void) {
    return pick16() | pick16() << 16;
}

static u32 bytes4(void) {
    return rnd() % 3 ? (u32) rnd() : (u32) (rnd() % 0x100) * 0x01010101u;
}

/* a 32-bit value below 2^30 in size */
static u32 below30(void) {
    s32 v = (s32) pick32();
    if (v >= (1 << 30) || v <= -(1 << 30)) v = (s32) (rnd() % 0x7FFFFFFF) - 0x3FFFFFFF;
    return (u32) v;
}

static u32 small16(int lim) {
    return (u32) (uint16_t) (s32) (rnd() % (2 * lim + 1) - lim);
}

/* one register file's values; pcsx_safe: inside PCSX's domain */
static void make_regs(u32 d[32], u32 c[32], int pcsx_safe) {
    int r;
    for (r = 0; r < 32; r++) {
        switch (r) {
        case 0: case 2: case 4: case 12: case 13: case 14: case 15: d[r] = halves(); break;
        case 6: case 20: case 21: case 22: d[r] = bytes4(); break;
        case 23: case 24: case 25: case 26: case 27: case 28: case 29: case 30: case 31: d[r] = pick32(); break;
        default: d[r] = rnd() % 4 ? pick16() : pick32(); break;
        }
        switch (r) {
        case 0: case 1: case 2: case 3: case 8: case 9: case 10: case 11:
        case 16: case 17: case 18: case 19: c[r] = halves(); break;
        case 4: case 12: case 20: case 26: case 27: case 29: case 30: c[r] = rnd() % 4 ? pick16() : pick32(); break;
        default: c[r] = pick32(); break;
        }
    }
    if (rnd() % 4 == 0) c[26] = 0x100 + rnd() % 0x300; /* H as games have it */
    if (pcsx_safe) {
        static const int vecs[] = {5, 6, 7, 13, 14, 15, 21, 22, 23};
        unsigned i;
        for (i = 0; i < sizeof(vecs) / sizeof(vecs[0]); i++) c[vecs[i]] = below30();
        for (r = 24; r < 28; r++) d[r] = below30();
        c[29] = small16(10922);
        c[30] = small16(8191);
    }
}

/* ---- the three GTEs ---- */

typedef struct Regs {
    u32 d[32], c[32];
} Regs;

enum { ME, MED, PCSX };

static void write_all(int who, const u32 d[32], const u32 c[32], const int order[64]) {
    int i;
    for (i = 0; i < 64; i++) {
        int r = order[i] & 31, ctrl = order[i] >= 32;
        u32 v = ctrl ? c[r] : d[r];
        switch (who) {
        case ME: ctrl ? psx_gte_write_ctrl(&me, r, v) : psx_gte_write_data(&me, r, v); break;
        case MED: ctrl ? med_gte_write_ctrl(r, v) : med_gte_write_data(r, v); break;
        default: ctrl ? pcsx_gte_write_ctrl(r, v) : pcsx_gte_write_data(r, v); break;
        }
    }
}

static void read_all(int who, Regs *s) {
    int r;
    for (r = 0; r < 32; r++) {
        switch (who) {
        case ME: s->d[r] = psx_gte_read_data(&me, r); s->c[r] = psx_gte_read_ctrl(&me, r); break;
        case MED: s->d[r] = med_gte_read_data(r); s->c[r] = med_gte_read_ctrl(r); break;
        default: s->d[r] = pcsx_gte_read_data(r); s->c[r] = pcsx_gte_read_ctrl(r); break;
        }
    }
}

/* the differences between our registers and an oracle's; report: show them */
static int compare(const char *oracle, const char *when, u32 cmd, const Regs *a, const Regs *b, int report) {
    int r, n = 0;
    for (r = 0; r < 64; r++) {
        u32 x = r < 32 ? a->d[r] : a->c[r - 32], y = r < 32 ? b->d[r] : b->c[r - 32];
        if (x != y) {
            if (report && failures + fail_med + fail_pcsx + n < 20) {
                printf("DIFF %s %s cmd %08X: %s ours %08X, %s's %08X\n", oracle, when, cmd,
                       r < 32 ? dnames[r] : cnames[r - 32], x, oracle, y);
            }
            n++;
        }
    }
    return n;
}

static void shuffle(int order[64]) {
    int i;
    for (i = 0; i < 64; i++) order[i] = i;
    if (rnd() % 4 == 0) return; /* control first, then data, in order */
    for (i = 63; i > 0; i--) {
        int j = (int) (rnd() % (u64) (i + 1)), t = order[i];
        order[i] = order[j];
        order[j] = t;
    }
}

/* ---- the commands ---- */

/* what the game's C issues (include/psyq/gte.h) */
static const u32 game_cmds[] = {
    0x4A180001, /* RTPS */  0x4A280030, /* RTPT */  0x4B400006, /* NCLIP */
    0x4B58002D, /* AVSZ3 */ 0x4B68002E, /* AVSZ4 */ 0x4A980011, /* INTPL */
    0x4A486012, /* rtv0 */  0x4A480012, /* rtv0tr */ 0x4A49E012, /* rtir */
    0x4A4A6012, /* llv0 */  0x4A4A0012, /* llv0tr */
};

/* Psy-Q's standard forms of the others, those PCSX has right (not NCT,
   NCDS, NCDT, CDP, DCPL, DPCT, nor GPL with sf=0: port/gte/README.md) */
static const u32 lib_cmds[] = {
    0x4AC8041E, /* NCS */  0x4B08041B, /* NCCS */ 0x4B18043F, /* NCCT */ 0x4B28041C, /* CC */
    0x4AA80428, /* SQR */  0x4B70000C, /* OP */   0x4B90003D, /* GPF */  0x4BA8003E, /* GPL sf=1 */
    0x4A780010, /* DPCS */
};

static u32 any_cmd(void) {
    static const unsigned known[] = {0x01, 0x06, 0x0C, 0x10, 0x11, 0x12, 0x13, 0x14, 0x16, 0x1B, 0x1C,
                                     0x1E, 0x20, 0x28, 0x29, 0x2A, 0x2D, 0x2E, 0x30, 0x3D, 0x3E, 0x3F};
    u32 op = rnd() % 8 == 0 ? (u32) (rnd() % 64) : known[rnd() % (sizeof(known) / sizeof(known[0]))];
    u32 junk = rnd() % 4 == 0 ? (u32) rnd() & 0x01F01BC0u : 0; /* bits no command looks at */
    if (rnd() % 8 == 0) return game_cmds[rnd() % (sizeof(game_cmds) / sizeof(game_cmds[0]))];
    return 0x4A000000u | ((u32) rnd() & 0x000FE400u) | junk | op;
}

static u32 pcsx_cmd(void) {
    if (rnd() % 2) return game_cmds[rnd() % (sizeof(game_cmds) / sizeof(game_cmds[0]))];
    return lib_cmds[rnd() % (sizeof(lib_cmds) / sizeof(lib_cmds[0]))];
}

/* ---- the runs ---- */

static long flag_seen[32]; /* each FLAG bit, how often our commands set it against mednafen's */
static long pcsx_dom_diff[64], n_med, n_pcsx, n_pcsx_full, pcsx_full_diff[64], pcsx_full_runs[64];

static void case_med(void) {
    u32 d[32], c[32];
    int order[64], k, r, steps = 1 + (int) (rnd() % 3);
    Regs a, b;

    make_regs(d, c, 0);
    shuffle(order);
    psx_gte_reset(&me); /* what the writes don't reach (a FIFO's oldest) is 0 */
    med_gte_power();
    write_all(ME, d, c, order);
    write_all(MED, d, c, order);
    read_all(ME, &a);
    read_all(MED, &b);
    fail_med += compare("mednafen", "after the writes", 0, &a, &b, 1) != 0;
    for (k = 0; k < steps; k++) {
        u32 cmd = any_cmd();
        psx_gte_op(&me, cmd);
        med_gte_op(cmd);
        read_all(ME, &a);
        read_all(MED, &b);
        fail_med += compare("mednafen", "after", cmd, &a, &b, 1) != 0;
        for (r = 12; r < 32; r++) flag_seen[r] += (a.c[31] >> r) & 1;
        n_med++;
    }
}

/* full: anywhere (one command, its differences counted per opcode);
   else inside PCSX's domain, failed on any difference */
static void case_pcsx(int full) {
    u32 d[32], c[32];
    int order[64], k, steps = full ? 1 : 1 + (int) (rnd() % 3);
    Regs a, b;

    make_regs(d, c, !full);
    shuffle(order);
    psx_gte_reset(&me);
    pcsx_gte_init();
    write_all(ME, d, c, order);
    write_all(PCSX, d, c, order);
    read_all(ME, &a);
    read_all(PCSX, &b);
    fail_pcsx += compare("pcsx", "after the writes", 0, &a, &b, 1) != 0;
    for (k = 0; k < steps; k++) {
        u32 cmd = full ? any_cmd() : pcsx_cmd();
        psx_gte_op(&me, cmd);
        pcsx_gte_op(cmd);
        read_all(ME, &a);
        read_all(PCSX, &b);
        if (full) {
            pcsx_full_runs[cmd & 0x3F]++;
            pcsx_full_diff[cmd & 0x3F] += compare("pcsx", "after", cmd, &a, &b, 0) != 0;
            n_pcsx_full++;
        } else {
            if (compare("pcsx", "after", cmd, &a, &b, 1)) {
                fail_pcsx++;
                pcsx_dom_diff[cmd & 0x3F]++;
            }
            n_pcsx++;
        }
    }
}

static long n_div;

static void check_divide(void) {
    u32 sz, k;
    for (sz = 0; sz < 0x10000; sz++) {
        for (k = 0; k < 48; k++) {
            uint16_t h;
            u32 q, qm, qp;
            int ov, ovm;
            switch (k) {
            case 0: h = 0; break;
            case 1: h = 0xFFFF; break;
            case 2: h = (uint16_t) (sz * 2); break;
            case 3: h = (uint16_t) (sz * 2 - 1); break;
            case 4: h = (uint16_t) sz; break;
            case 5: h = (uint16_t) (sz + 1); break;
            default: h = (uint16_t) (k < 24 ? rnd() % (2 * sz + 1) : rnd()); break;
            }
            q = psx_gte_divide(h, (uint16_t) sz, &ov);
            qm = med_gte_divide(h, (uint16_t) sz, &ovm);
            qp = pcsx_gte_divide(h, (uint16_t) sz);
            if (q != qm || ov != ovm || (ov ? qp != 0xFFFFFFFFu : qp > 0x1FFFF ? q != 0x1FFFF : q != qp)) {
                if (failures++ < 20) {
                    printf("DIFF divide %04X / %04X: ours %05X%s, mednafen's %05X%s, pcsx's %08X\n", h, sz, q,
                           ov ? " (overflow)" : "", qm, ovm ? " (overflow)" : "", qp);
                }
            }
            n_div++;
        }
    }
}

int main(int argc, char **argv) {
    long cases = argc > 1 ? strtol(argv[1], NULL, 0) : 1000000;
    long i;
    int op;

    if (argc > 2) rng = strtoull(argv[2], NULL, 0) | 1;
    psx_gte_reset(&me);
    med_gte_init();
    pcsx_gte_init();

    check_divide();
    for (i = 0; i < cases; i++) case_med();
    for (i = 0; i < cases / 2; i++) case_pcsx(0);
    for (i = 0; i < cases / 4; i++) case_pcsx(1);

    printf("gte_oracle: %ld commands against mednafen (%ld cases differ), %ld against pcsx in its domain "
           "(%ld differ), %ld divides against both (%ld differ)\n",
           n_med, fail_med, n_pcsx, fail_pcsx, n_div, failures);
    failures += fail_med + fail_pcsx;
    /* the cases must have reached every FLAG condition */
    printf("gte_oracle: FLAG bits 12-31 set:");
    for (op = 12; op < 32; op++) {
        printf(" %ld", flag_seen[op]);
        if (cases >= 100000 && flag_seen[op] < 100) {
            printf(" (too few)");
            failures++;
        }
    }
    printf("\n");
    if (fail_pcsx) {
        printf("gte_oracle: pcsx in its domain, cases that differ per opcode:");
        for (op = 0; op < 64; op++) {
            if (pcsx_dom_diff[op]) printf(" %02X %ld", op, pcsx_dom_diff[op]);
        }
        printf("\n");
    }
    printf("gte_oracle: pcsx outside its domain (known differences, not failed), runs that differ per opcode:");
    for (op = 0; op < 64; op++) {
        if (pcsx_full_diff[op]) printf(" %02X %ld/%ld", op, pcsx_full_diff[op], pcsx_full_runs[op]);
    }
    printf("\n");
    return failures ? 1 : 0;
}
