/*
 * equiv_53BF0: the port's C for 53BF0 (src/53BF0.c) against the original
 * asm, on the same inputs.
 *
 *   equiv_53BF0 EXE ADDR [SEED]
 *
 * EXE is the version's original executable (assets/disc/files/<exe>, from
 * `make extract`: disc data, read here at run time and never committed);
 * ADDR is func_800633F0's address in it (us 0x800633F0, eu's from
 * vermap.eu.txt).  Without EXE it says so and exits 0.
 *
 * The asm runs in a small R3000A interpreter: the instructions 53BF0 uses
 * and nothing more (anything else stops the run), with branch and load
 * delay slots, mult's hi/lo, and add/addi/sub's overflow trap (a case
 * whose asm traps is no input the game gives: counted, not compared).  The
 * executable's text is loaded at its address, so 53BF0's own jumps and
 * calls go where they do on the PlayStation; the cases' data and stack are
 * above it, and func_800633F0's fn is a stop address the interpreter
 * answers.  Every case's results are compared with the C's (built with the
 * host's compiler, -DTARGET_PC), and every instruction of 53BF0 must have
 * run by the end.  Exit status 1 on the first differences (up to 10 shown).
 */
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "game/level.h"
#include "5DD08.h"
#include "53BF0.h"

/* ---- the interpreter ---- */

#define RAM_BASE 0x80000000u
#define RAM_SIZE 0x400000u /* 4 MB: the executable below 0x80200000, the cases above */
#define DATA     0x80200000u
#define STACK    0x803FF000u
#define HOOK     0x80380000u /* func_800633F0's fn */
#define RET      0x80390000u /* where every run returns to */
#define OBJ_SIZE 0x348u

static u8 ram[RAM_SIZE];
static u32 reg[32], hi, lo, pc, npc;
static u32 obj_addr;
static u8 covered[OBJ_SIZE / 4];
static int trapped;
static int hook_calls;
static u32 hook_a0, hook_sp;
static u64 rng = 0x53BF053BF0ull;
static long failures;

static u64 rnd(void) {
    rng ^= rng << 13;
    rng ^= rng >> 7;
    rng ^= rng << 17;
    return rng;
}

static void die(const char *what, u32 addr) {
    fprintf(stderr, "equiv_53BF0: %s at %08X (pc %08X)\n", what, addr, pc);
    exit(2);
}

static u8 *mem(u32 addr, u32 size) {
    if (addr < RAM_BASE || addr - RAM_BASE > RAM_SIZE - size) {
        die("access outside RAM", addr);
    }
    return &ram[addr - RAM_BASE];
}

static u32 rd32(u32 a) {
    u8 *p = mem(a, 4);
    if (a & 3) die("unaligned lw", a);
    return p[0] | p[1] << 8 | p[2] << 16 | (u32) p[3] << 24;
}

static void wr32(u32 a, u32 v) {
    u8 *p = mem(a, 4);
    if (a & 3) die("unaligned sw", a);
    p[0] = v;
    p[1] = v >> 8;
    p[2] = v >> 16;
    p[3] = v >> 24;
}

static u16 rd16(u32 a) {
    u8 *p = mem(a, 2);
    if (a & 1) die("unaligned lh", a);
    return p[0] | p[1] << 8;
}

static void wr16(u32 a, u16 v) {
    u8 *p = mem(a, 2);
    p[0] = v;
    p[1] = v >> 8;
}

/* Runs from entry until the return to RET; 0, or 1 when the asm trapped. */
static int run(u32 entry) {
    int pend_reg = 0, wrote;
    u32 pend_val = 0;
    long steps = 0;

    pc = entry;
    npc = entry + 4;
    reg[31] = RET;
    trapped = 0;
    while (pc != RET) {
        u32 cur = pc, op, rs, rt, rd, sa, imm, target;
        s32 simm;
        int load_reg = 0;
        u32 load_val = 0;

        if (++steps > 100000000) die("runaway", pc);
        if (pc == HOOK) {
            /* fn: a compiled C function, which may change every register
               the calling convention doesn't keep */
            static const int scratch[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 24, 25};
            unsigned i;
            hook_calls++;
            hook_a0 = reg[4];
            hook_sp = reg[29];
            for (i = 0; i < sizeof(scratch) / sizeof(scratch[0]); i++) {
                reg[scratch[i]] = (u32) rnd();
            }
            pc = reg[31];
            npc = pc + 4;
            if (pend_reg) reg[pend_reg] = pend_val, pend_reg = 0;
            continue;
        }
        if (cur - obj_addr < OBJ_SIZE) covered[(cur - obj_addr) / 4] = 1;
        op = rd32(cur);
        pc = npc;
        npc += 4;
        rs = op >> 21 & 31;
        rt = op >> 16 & 31;
        rd = op >> 11 & 31;
        sa = op >> 6 & 31;
        imm = op & 0xFFFF;
        simm = (s16) imm;
        target = (cur & 0xF0000000) | (op & 0x3FFFFFF) << 2;
        wrote = 0;
#define SET(r, v) do { u32 v_ = (v); if (r) { reg[r] = v_; wrote = (r); } } while (0)
        switch (op >> 26) {
        case 0x00:
            switch (op & 0x3F) {
            case 0x00: SET(rd, reg[rt] << sa); break;                       /* sll */
            case 0x02: SET(rd, reg[rt] >> sa); break;                       /* srl */
            case 0x08: npc = reg[rs]; break;                                /* jr */
            case 0x09: { u32 t = reg[rs]; SET(rd, cur + 8); npc = t; break; } /* jalr */
            case 0x10: SET(rd, hi); break;                                  /* mfhi */
            case 0x12: SET(rd, lo); break;                                  /* mflo */
            case 0x18: {                                                    /* mult */
                s64 p = (s64) (s32) reg[rs] * (s32) reg[rt];
                lo = (u32) p;
                hi = (u32) ((u64) p >> 32);
                break;
            }
            case 0x20: {                                                    /* add */
                u32 r = reg[rs] + reg[rt];
                if (~(reg[rs] ^ reg[rt]) & (reg[rs] ^ r) & 0x80000000u) { trapped = 1; return 1; }
                SET(rd, r);
                break;
            }
            case 0x21: SET(rd, reg[rs] + reg[rt]); break;                   /* addu */
            case 0x22: {                                                    /* sub */
                u32 r = reg[rs] - reg[rt];
                if ((reg[rs] ^ reg[rt]) & (reg[rs] ^ r) & 0x80000000u) { trapped = 1; return 1; }
                SET(rd, r);
                break;
            }
            case 0x23: SET(rd, reg[rs] - reg[rt]); break;                   /* subu */
            case 0x24: SET(rd, reg[rs] & reg[rt]); break;                   /* and */
            case 0x25: SET(rd, reg[rs] | reg[rt]); break;                   /* or */
            case 0x26: SET(rd, reg[rs] ^ reg[rt]); break;                   /* xor */
            case 0x2A: SET(rd, (s32) reg[rs] < (s32) reg[rt]); break;       /* slt */
            default: die("instruction not implemented", cur);
            }
            break;
        case 0x02: npc = target; break;                                     /* j */
        case 0x03: SET(31, cur + 8); npc = target; break;                   /* jal */
        case 0x04: if (reg[rs] == reg[rt]) npc = cur + 4 + ((u32) simm << 2); break; /* beq */
        case 0x05: if (reg[rs] != reg[rt]) npc = cur + 4 + ((u32) simm << 2); break; /* bne */
        case 0x08: {                                                        /* addi */
            u32 r = reg[rs] + (u32) simm;
            if (~(reg[rs] ^ (u32) simm) & (reg[rs] ^ r) & 0x80000000u) { trapped = 1; return 1; }
            SET(rt, r);
            break;
        }
        case 0x09: SET(rt, reg[rs] + (u32) simm); break;                   /* addiu */
        case 0x0A: SET(rt, (s32) reg[rs] < simm); break;                    /* slti */
        case 0x0C: SET(rt, reg[rs] & imm); break;                           /* andi */
        case 0x0D: SET(rt, reg[rs] | imm); break;                           /* ori */
        case 0x0F: SET(rt, imm << 16); break;                               /* lui */
        case 0x21: load_reg = rt; load_val = (u32) (s32) (s16) rd16(reg[rs] + simm); break; /* lh */
        case 0x23: load_reg = rt; load_val = rd32(reg[rs] + simm); break;   /* lw */
        case 0x28: *mem(reg[rs] + simm, 1) = (u8) reg[rt]; break;           /* sb */
        case 0x2B: wr32(reg[rs] + simm, reg[rt]); break;                    /* sw */
        default: die("instruction not implemented", cur);
        }
#undef SET
        /* the previous load lands now, unless this instruction wrote its
           register; this one's lands after the next */
        if (pend_reg && pend_reg != wrote) reg[pend_reg] = pend_val;
        pend_reg = load_reg;
        pend_val = load_val;
    }
    if (pend_reg) reg[pend_reg] = pend_val;
    return 0;
}

/* a call: arguments in a0-a3, $sp at STACK, callee-saved registers random
   and checked after */
static u32 saved_s[9];

static void setup(u32 a0, u32 a1, u32 a2, u32 a3) {
    int i;
    for (i = 1; i < 32; i++) reg[i] = (u32) rnd();
    for (i = 0; i < 8; i++) saved_s[i] = reg[16 + i];
    saved_s[8] = reg[30];
    reg[29] = STACK;
    reg[4] = a0;
    reg[5] = a1;
    reg[6] = a2;
    reg[7] = a3;
}

static void fail(const char *fmt, ...) {
    va_list ap;
    if (failures++ < 10) {
        va_start(ap, fmt);
        fputs("DIFF ", stdout);
        vprintf(fmt, ap);
        fputc('\n', stdout);
        va_end(ap);
    }
}

static int check_kept(const char *fn) {
    int i;
    for (i = 0; i < 8; i++) {
        if (reg[16 + i] != saved_s[i]) { fail("%s: $s%d not kept", fn, i); return 0; }
    }
    if (reg[30] != saved_s[8]) { fail("%s: $fp not kept", fn); return 0; }
    if (reg[29] != STACK) { fail("%s: $sp not restored", fn); return 0; }
    return 1;
}

/* ---- the cases ---- */

static u32 A(u32 us) { return obj_addr + (us - 0x800633F0u); }

static long n_633F0, n_63420, n_63420_trap, n_634AC, n_634E4, n_63670, n_6369C, n_636C4;

static void *host_arg;
static int host_calls;
static void host_fn(void *arg) {
    host_calls++;
    host_arg = arg;
}

static void case_633F0(void) {
    u32 sp = DATA + 0x10000 + ((u32) rnd() & 0xFFFC);
    u32 arg = (u32) rnd();
    s32 dummy[4];

    setup(sp, HOOK, arg, 0);
    hook_calls = 0;
    run(A(0x800633F0));
    host_calls = 0;
    func_800633F0(dummy + 2, host_fn, (void *) (uintptr_t) arg);
    if (hook_calls != 1 || host_calls != 1 || hook_a0 != arg || host_arg != (void *) (uintptr_t) arg) {
        fail("func_800633F0(%08X): asm %d calls (a0 %08X), C %d", arg, hook_calls, hook_a0, host_calls);
    }
    if (hook_sp != sp - 4) fail("func_800633F0: fn ran with $sp %08X, not sp - 4 (%08X)", hook_sp, sp - 4);
    check_kept("func_800633F0");
    n_633F0++;
}

static void case_63420(s16 dist, s32 near, s32 scale) {
    UnkStruct_800D8DE8_5F8 cell;
    u32 c = DATA;
    int i;
    u8 before[0x20];

    for (i = 0; i < 0x20; i++) before[i] = *mem(c + i, 1) = (u8) rnd();
    setup((u32) (s32) dist, c, (u32) near, (u32) scale);
    if (run(A(0x80063420))) {
        n_63420_trap++;
        return;
    }
    memset(&cell, 0x5A, sizeof(cell));
    cell.unkE = before[0xE];
    cell.unkF = before[0xF];
    func_80063420(dist, &cell, near, scale);
    for (i = 0; i < 0x20; i++) {
        if (i != 0xE && i != 0xF && *mem(c + i, 1) != before[i]) {
            fail("func_80063420(%d, %d, %d): asm wrote byte %X", dist, near, scale, i);
        }
    }
    if (cell.unkE != *mem(c + 0xE, 1) || cell.unkF != *mem(c + 0xF, 1)) {
        fail("func_80063420(%d, %d, %d): asm %02X %02X, C %02X %02X", dist, near, scale,
             *mem(c + 0xE, 1), *mem(c + 0xF, 1), cell.unkE, cell.unkF);
    }
    check_kept("func_80063420");
    n_63420++;
}

static void case_634E4(s32 x) {
    s32 c;
    setup((u32) x, 0, 0, 0);
    run(A(0x800634E4));
    c = func_800634E4(x);
    if ((u32) c != reg[2]) fail("func_800634E4(%d): asm %08X, C %08X", x, reg[2], (u32) c);
    n_634E4++;
}

static void case_634AC(s32 a, s32 b) {
    s32 c;
    setup((u32) a, (u32) b, 0, 0);
    run(A(0x800634AC));
    c = func_800634AC(a, b);
    if ((u32) c != reg[2]) fail("func_800634AC(%d, %d): asm %08X, C %08X", a, b, reg[2], (u32) c);
    check_kept("func_800634AC");
    n_634AC++;
}

#define MAX_N 700
#define GUARD 4

/* Sorts keys[0..n) both ways; each entry's unk0 is a tag (its first
   place), unk6 random. */
static void case_63670(const s16 *keys, int n) {
    static UnkStruct_8006D534_Entry e[MAX_N + 2 * GUARD];
    static u32 tag[MAX_N + 2 * GUARD], x[MAX_N + 2 * GUARD];
    u32 base = DATA + 0x1000;
    int i;

    for (i = 0; i < n + 2 * GUARD; i++) {
        u32 a = base + 8 * i;
        s16 k = (i >= GUARD && i < GUARD + n) ? keys[i - GUARD] : (s16) rnd();
        tag[i] = (u32) rnd();
        x[i] = (u32) rnd() & 0xFFFF;
        wr32(a, tag[i]);
        wr16(a + 4, (u16) k);
        wr16(a + 6, (u16) x[i]);
        e[i].unk0.unit = (struct UnkStruct_800219C4 *) (uintptr_t) tag[i];
        e[i].unk4 = k;
        e[i].unk6 = (s16) x[i];
    }
    setup(base + 8 * GUARD, base + 8 * (GUARD + n), 0, 0);
    if (run(A(0x80063670))) {
        fail("func_80063670(n %d): the asm trapped", n);
        return;
    }
    func_80063670(&e[GUARD], &e[GUARD + n]);
    for (i = 0; i < n + 2 * GUARD; i++) {
        u32 a = base + 8 * i;
        if (rd32(a) != (u32) (uintptr_t) e[i].unk0.unit || (s16) rd16(a + 4) != e[i].unk4
            || (s16) rd16(a + 6) != e[i].unk6) {
            fail("func_80063670(n %d): entry %d: asm %08X %d %d, C %08X %d %d", n, i - GUARD, rd32(a),
                 (s16) rd16(a + 4), (s16) rd16(a + 6), (u32) (uintptr_t) e[i].unk0.unit, e[i].unk4,
                 e[i].unk6);
            return;
        }
    }
    check_kept("func_80063670");
    n_63670++;
}

#define BUF_WORDS 256
#define BUF (DATA + 0x20000)

static void case_6369C(int sp_i, s32 n) {
    static u32 buf[BUF_WORDS];
    u32 *r;
    int i;

    for (i = 0; i < BUF_WORDS; i++) {
        buf[i] = (u32) rnd();
        wr32(BUF + 4 * i, buf[i]);
    }
    setup((u32) n, 0, 0, 0);
    reg[29] = BUF + 4 * sp_i;
    run(A(0x8006369C));
    r = func_8006369C(&buf[sp_i], n);
    if (reg[2] != BUF + 4 * (u32) (r - buf)) fail("func_8006369C(%d): returns differ", n);
    for (i = 0; i < BUF_WORDS; i++) {
        if (rd32(BUF + 4 * i) != buf[i]) {
            fail("func_8006369C(sp %d, %d): word %d: asm %08X, C %08X", sp_i, n, i, rd32(BUF + 4 * i), buf[i]);
            return;
        }
    }
    n_6369C++;
}

static void case_636C4(int sp_i, int lo_i, int density) {
    static u32 buf[BUF_WORDS];
    u32 *r;
    u32 want;
    int i;

    for (i = 0; i < BUF_WORDS; i++) {
        buf[i] = (int) (rnd() % 100) < density ? 0xAAAAAAAA : (u32) rnd() | 1;
        wr32(BUF + 4 * i, buf[i]);
    }
    setup(BUF + 4 * lo_i, 0, 0, 0);
    reg[29] = BUF + 4 * sp_i;
    run(A(0x800636C4));
    r = func_800636C4(&buf[sp_i], &buf[lo_i]);
    want = r == NULL ? 0 : BUF + 4 * (u32) (r - buf);
    if (reg[2] != want) fail("func_800636C4(sp %d, lo %d): asm %08X, C %08X", sp_i, lo_i, reg[2], want);
    n_636C4++;
}

static s32 pick32(void) {
    static const s32 edge[] = {0, 1, -1, 2, -2, 0x7F, 0x80, 0xFF, 0x100, 0x7FFF, -0x8000, 0x8000, 0xFFFF,
                               0x10000, -0x10000, -0x10001, -0xFFFF, 0x7FFFFFFF, (s32) 0x80000000,
                               0x7FFF0000, (s32) 0xFFFF0000, (s32) 0xFFFEFFFF, 0x40000000, 0x3FFFFFFF};
    switch (rnd() % 4) {
    case 0: return edge[rnd() % (sizeof(edge) / sizeof(edge[0]))];
    case 1: return (s32) (rnd() % 0x20000) - 0x10000;
    case 2: return (s32) (rnd() % 0x200);
    default: return (s32) rnd();
    }
}

int main(int argc, char **argv) {
    FILE *f;
    u8 hdr[0x800];
    u32 t_addr, t_size;
    long i;
    int j, n;
    static s16 keys[MAX_N];

    if (argc < 3) {
        fprintf(stderr, "usage: equiv_53BF0 EXE ADDR [SEED]\n");
        return 2;
    }
    f = fopen(argv[1], "rb");
    if (f == NULL) {
        printf("equiv_53BF0: no %s (make VERSION=<v> extract first): skipped\n", argv[1]);
        return 0;
    }
    obj_addr = (u32) strtoul(argv[2], NULL, 0);
    if (argc > 3) rng = strtoull(argv[3], NULL, 0) | 1;
    if (fread(hdr, 1, sizeof(hdr), f) != sizeof(hdr) || memcmp(hdr, "PS-X EXE", 8) != 0) {
        fprintf(stderr, "equiv_53BF0: %s is not a PS-X EXE\n", argv[1]);
        return 2;
    }
    t_addr = hdr[0x18] | hdr[0x19] << 8 | hdr[0x1A] << 16 | (u32) hdr[0x1B] << 24;
    t_size = hdr[0x1C] | hdr[0x1D] << 8 | hdr[0x1E] << 16 | (u32) hdr[0x1F] << 24;
    if (t_addr < RAM_BASE || t_addr + t_size > DATA) {
        fprintf(stderr, "equiv_53BF0: text %08X+%X doesn't fit\n", t_addr, t_size);
        return 2;
    }
    if (fread(mem(t_addr, t_size), 1, t_size, f) != t_size) {
        fprintf(stderr, "equiv_53BF0: %s is short\n", argv[1]);
        return 2;
    }
    fclose(f);
    /* 53BF0 starts with addi $sp, $sp, -8; func_800634AC calls func_800634E4 */
    if (rd32(obj_addr) != 0x23BDFFF8 || rd32(A(0x800634CC)) != (0x0C000000 | (A(0x800634E4) & 0x0FFFFFFF) >> 2)) {
        fprintf(stderr, "equiv_53BF0: no 53BF0 at %08X in %s\n", obj_addr, argv[1]);
        return 2;
    }

    for (i = 0; i < 2000; i++) case_633F0();

    /* func_80063420: every dist for some (near, scale), the game's kind
       (scale = 0x10000 / (far - near)) and any; then at random */
    for (j = 0; j < 48; j++) {
        s32 near, scale;
        if (j < 24) {
            near = (s32) (rnd() % 0x2000);
            scale = 0x10000 / (s32) (1 + rnd() % 0x4000);
        } else {
            near = pick32();
            scale = pick32();
        }
        for (i = -0x8000; i < 0x8000; i++) case_63420((s16) i, near, scale);
    }
    for (i = 0; i < 2000000; i++) case_63420((s16) rnd(), pick32(), pick32());

    /* func_800634E4: -0x20000..0x20000, the squares and their neighbours,
       the edges, then at random */
    for (i = -0x20000; i <= 0x20000; i++) case_634E4((s32) i);
    for (i = 0; i <= 46340; i++) {
        case_634E4((s32) (i * i - 1));
        case_634E4((s32) (i * i));
        case_634E4((s32) (i * i + 1));
    }
    for (i = 0; i < 1000000; i++) case_634E4(i < 200000 ? pick32() : (s32) rnd());

    for (i = 0; i < 200000; i++) case_634AC(pick32(), pick32());

    /* func_80063670: lists of every kind and length to MAX_N (past 256,
       where the asm's saved word loses the ends' high bits) */
    for (i = 0; i < 60000; i++) {
        int kind = (int) (rnd() % 9);
        n = i < 3 * 20 ? (int) (i % 20) /* every short length, often */
            : (int) (rnd() % 8 == 0 ? rnd() % (MAX_N + 1) : rnd() % 130);
        for (j = 0; j < n; j++) {
            switch (kind) {
            case 0: keys[j] = (s16) rnd(); break;                        /* any */
            case 1: keys[j] = (s16) (rnd() % 4); break;                  /* many equal */
            case 2: keys[j] = 7; break;                                  /* all equal */
            case 3: keys[j] = (s16) (j * 3 - 500); break;                /* sorted */
            case 4: keys[j] = (s16) (500 - j * 3); break;                /* reversed */
            case 5: keys[j] = (s16) (j < n / 2 ? j : n - j); break;      /* organ pipe */
            case 6: keys[j] = (s16) (j % 7); break;                      /* sawtooth */
            case 7: {                                                    /* extremes */
                static const s16 ex[] = {-0x8000, 0x7FFF, 0, -1, 1};
                keys[j] = ex[rnd() % 5];
                break;
            }
            default: keys[j] = (s16) ((s32) (rnd() % 0x2000) - 0x1000); break; /* the game's z */
            }
        }
        case_63670(keys, n);
    }

    for (i = 0; i < 20000; i++) case_6369C(64 + (int) (rnd() % 190), (s32) (rnd() % 65));
    for (i = 0; i < 50000; i++) {
        int sp_i = (int) (rnd() % BUF_WORDS), lo_i = (int) (rnd() % BUF_WORDS);
        case_636C4(sp_i, lo_i, (int) (rnd() % 101));
    }

    n = 0;
    for (j = 0; j < (int) (OBJ_SIZE / 4); j++) {
        if (!covered[j]) {
            if (n++ < 10) printf("not run: %08X\n", obj_addr + 4 * j);
        }
    }
    printf("equiv_53BF0 %s at %08X: func_800633F0 %ld, func_80063420 %ld (+%ld the asm traps on), "
           "func_800634AC %ld, func_800634E4 %ld, func_80063670 %ld, func_8006369C %ld, "
           "func_800636C4 %ld cases; %ld differ; %d of %u instructions not run\n",
           argv[1], obj_addr, n_633F0, n_63420, n_63420_trap, n_634AC, n_634E4, n_63670, n_6369C, n_636C4,
           failures, n, OBJ_SIZE / 4);
    return failures || n ? 1 : 0;
}
