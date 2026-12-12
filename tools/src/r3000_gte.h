/*
 * The harness tools/src/equiv_libgte.c and tools/src/gte_macros_check.c
 * share: an R3000A interpreter (as tools/src/equiv_53BF0.c's, with the rest
 * of MIPS I's integer instructions and coprocessor 2) whose GTE is the
 * port's (port/gte/gte.c, itself checked against two emulators' by
 * tools/src/gte_oracle.c), a second GTE, the port's one (port_gte()), and
 * ways to set both alike and compare them.  Branch and load delay slots;
 * mfc2/cfc2 delayed as loads.  Static: one includer per program, which
 * defines TOOL before including it.
 */
#ifndef TOOLS_R3000_GTE_H
#define TOOLS_R3000_GTE_H

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"

#include "gte.h"
#include "gte_macros.h"

/* ---- the interpreter ---- */

#define RAM_BASE 0x80000000u
#define RAM_SIZE 0x400000u /* the executable below 0x80200000, the cases above */
#define DATA     0x80300000u
#define STACK    0x803FF000u
#define RET      0x803F0000u /* where every run returns to */

static u8 ram[RAM_SIZE];
static u32 reg[32], hi, lo, pc, npc;
static PsxGte asm_gte;
static u32 stub_addr; /* a call there returns at once */
static int trapped;
static u64 rng = 0x11B67E11B67Eull;
static long failures;

static u64 rnd(void) {
    rng ^= rng << 13;
    rng ^= rng >> 7;
    rng ^= rng << 17;
    return rng;
}

static void die(const char *what, u32 addr) {
    fprintf(stderr, TOOL ": %s at %08X (pc %08X)\n", what, addr, pc);
    exit(2);
}

static u8 *mem(u32 addr, u32 size) {
    if (addr < RAM_BASE || addr - RAM_BASE > RAM_SIZE - size) die("access outside RAM", addr);
    return &ram[addr - RAM_BASE];
}

static u32 rd32(u32 a) {
    u8 *p = mem(a, 4);
    if (a & 3) die("unaligned word load", a);
    return p[0] | p[1] << 8 | p[2] << 16 | (u32) p[3] << 24;
}

static void wr32(u32 a, u32 v) {
    u8 *p = mem(a, 4);
    if (a & 3) die("unaligned word store", a);
    p[0] = (u8) v;
    p[1] = (u8) (v >> 8);
    p[2] = (u8) (v >> 16);
    p[3] = (u8) (v >> 24);
}

static u16 rd16(u32 a) {
    u8 *p = mem(a, 2);
    if (a & 1) die("unaligned halfword load", a);
    return (u16) (p[0] | p[1] << 8);
}

static void wr16(u32 a, u16 v) {
    u8 *p = mem(a, 2);
    if (a & 1) die("unaligned halfword store", a);
    p[0] = (u8) v;
    p[1] = (u8) (v >> 8);
}

/* Runs from entry until the return to RET; 0, or 1 when the asm trapped
   (break, or add/addi/sub's overflow). */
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

        if (++steps > 10000000) die("runaway", pc);
        if (pc == stub_addr) {
            pc = reg[31];
            npc = pc + 4;
            if (pend_reg) reg[pend_reg] = pend_val, pend_reg = 0;
            continue;
        }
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
#define BRANCH(c) do { if (c) npc = cur + 4 + ((u32) simm << 2); } while (0)
#define TRAP() do { trapped = 1; return 1; } while (0)
        switch (op >> 26) {
        case 0x00:
            switch (op & 0x3F) {
            case 0x00: SET(rd, reg[rt] << sa); break;                               /* sll */
            case 0x02: SET(rd, reg[rt] >> sa); break;                               /* srl */
            case 0x03: SET(rd, (u32) ((s32) reg[rt] >> sa)); break;                 /* sra */
            case 0x04: SET(rd, reg[rt] << (reg[rs] & 31)); break;                   /* sllv */
            case 0x06: SET(rd, reg[rt] >> (reg[rs] & 31)); break;                   /* srlv */
            case 0x07: SET(rd, (u32) ((s32) reg[rt] >> (reg[rs] & 31))); break;     /* srav */
            case 0x08: npc = reg[rs]; break;                                        /* jr */
            case 0x09: { u32 t = reg[rs]; SET(rd, cur + 8); npc = t; break; }       /* jalr */
            case 0x0D: TRAP();                                                      /* break */
            case 0x10: SET(rd, hi); break;                                          /* mfhi */
            case 0x11: hi = reg[rs]; break;                                         /* mthi */
            case 0x12: SET(rd, lo); break;                                          /* mflo */
            case 0x13: lo = reg[rs]; break;                                         /* mtlo */
            case 0x18: {                                                            /* mult */
                s64 p = (s64) (s32) reg[rs] * (s32) reg[rt];
                lo = (u32) p;
                hi = (u32) ((u64) p >> 32);
                break;
            }
            case 0x19: {                                                            /* multu */
                u64 p = (u64) reg[rs] * reg[rt];
                lo = (u32) p;
                hi = (u32) (p >> 32);
                break;
            }
            case 0x1A: {                                                            /* div */
                s32 n = (s32) reg[rs], d = (s32) reg[rt];
                if (d == 0) {
                    lo = n < 0 ? 1 : 0xFFFFFFFF;
                    hi = (u32) n;
                } else if (n == INT32_MIN && d == -1) {
                    lo = (u32) n;
                    hi = 0;
                } else {
                    lo = (u32) (n / d);
                    hi = (u32) (n % d);
                }
                break;
            }
            case 0x1B: {                                                            /* divu */
                u32 n = reg[rs], d = reg[rt];
                lo = d ? n / d : 0xFFFFFFFF;
                hi = d ? n % d : n;
                break;
            }
            case 0x20: {                                                            /* add */
                u32 r = reg[rs] + reg[rt];
                if (~(reg[rs] ^ reg[rt]) & (reg[rs] ^ r) & 0x80000000u) TRAP();
                SET(rd, r);
                break;
            }
            case 0x21: SET(rd, reg[rs] + reg[rt]); break;                           /* addu */
            case 0x22: {                                                            /* sub */
                u32 r = reg[rs] - reg[rt];
                if ((reg[rs] ^ reg[rt]) & (reg[rs] ^ r) & 0x80000000u) TRAP();
                SET(rd, r);
                break;
            }
            case 0x23: SET(rd, reg[rs] - reg[rt]); break;                           /* subu */
            case 0x24: SET(rd, reg[rs] & reg[rt]); break;                           /* and */
            case 0x25: SET(rd, reg[rs] | reg[rt]); break;                           /* or */
            case 0x26: SET(rd, reg[rs] ^ reg[rt]); break;                           /* xor */
            case 0x27: SET(rd, ~(reg[rs] | reg[rt])); break;                        /* nor */
            case 0x2A: SET(rd, (s32) reg[rs] < (s32) reg[rt]); break;               /* slt */
            case 0x2B: SET(rd, reg[rs] < reg[rt]); break;                           /* sltu */
            default: die("instruction not implemented", cur);
            }
            break;
        case 0x01:                                                                  /* regimm */
            if (rt & 0x10) SET(31, cur + 8);                                        /* bltzal, bgezal */
            BRANCH((rt & 1) ? (s32) reg[rs] >= 0 : (s32) reg[rs] < 0);              /* bgez, bltz */
            break;
        case 0x02: npc = target; break;                                             /* j */
        case 0x03: SET(31, cur + 8); npc = target; break;                           /* jal */
        case 0x04: BRANCH(reg[rs] == reg[rt]); break;                               /* beq */
        case 0x05: BRANCH(reg[rs] != reg[rt]); break;                               /* bne */
        case 0x06: BRANCH((s32) reg[rs] <= 0); break;                               /* blez */
        case 0x07: BRANCH((s32) reg[rs] > 0); break;                                /* bgtz */
        case 0x08: {                                                                /* addi */
            u32 r = reg[rs] + (u32) simm;
            if (~(reg[rs] ^ (u32) simm) & (reg[rs] ^ r) & 0x80000000u) TRAP();
            SET(rt, r);
            break;
        }
        case 0x09: SET(rt, reg[rs] + (u32) simm); break;                           /* addiu */
        case 0x0A: SET(rt, (s32) reg[rs] < simm); break;                            /* slti */
        case 0x0B: SET(rt, reg[rs] < (u32) simm); break;                            /* sltiu */
        case 0x0C: SET(rt, reg[rs] & imm); break;                                   /* andi */
        case 0x0D: SET(rt, reg[rs] | imm); break;                                   /* ori */
        case 0x0E: SET(rt, reg[rs] ^ imm); break;                                   /* xori */
        case 0x0F: SET(rt, imm << 16); break;                                       /* lui */
        case 0x10:                                                                  /* cop0 */
            if (rs == 0) { load_reg = rt; load_val = 0; }                           /* mfc0: SR as 0 */
            else if (rs != 4) die("cop0 instruction not implemented", cur);         /* mtc0: ignored */
            break;
        case 0x12:                                                                  /* cop2 */
            if (op & (1u << 25)) {
                psx_gte_op(&asm_gte, op);
            } else if (rs == 0) {                                                   /* mfc2 */
                load_reg = rt;
                load_val = psx_gte_read_data(&asm_gte, rd);
            } else if (rs == 2) {                                                   /* cfc2 */
                load_reg = rt;
                load_val = psx_gte_read_ctrl(&asm_gte, rd);
            } else if (rs == 4) {                                                   /* mtc2 */
                psx_gte_write_data(&asm_gte, rd, reg[rt]);
            } else if (rs == 6) {                                                   /* ctc2 */
                psx_gte_write_ctrl(&asm_gte, rd, reg[rt]);
            } else {
                die("cop2 instruction not implemented", cur);
            }
            break;
        case 0x20: load_reg = rt; load_val = (u32) (s32) (s8) *mem(reg[rs] + simm, 1); break;   /* lb */
        case 0x21: load_reg = rt; load_val = (u32) (s32) (s16) rd16(reg[rs] + simm); break;     /* lh */
        case 0x23: load_reg = rt; load_val = rd32(reg[rs] + simm); break;                       /* lw */
        case 0x24: load_reg = rt; load_val = *mem(reg[rs] + simm, 1); break;                    /* lbu */
        case 0x25: load_reg = rt; load_val = rd16(reg[rs] + simm); break;                       /* lhu */
        case 0x28: *mem(reg[rs] + simm, 1) = (u8) reg[rt]; break;                               /* sb */
        case 0x29: wr16(reg[rs] + simm, (u16) reg[rt]); break;                                  /* sh */
        case 0x2B: wr32(reg[rs] + simm, reg[rt]); break;                                        /* sw */
        case 0x32: psx_gte_write_data(&asm_gte, rt, rd32(reg[rs] + simm)); break;               /* lwc2 */
        case 0x3A: wr32(reg[rs] + simm, psx_gte_read_data(&asm_gte, rt)); break;                /* swc2 */
        default: die("instruction not implemented", cur);
        }
#undef SET
#undef BRANCH
#undef TRAP
        /* the previous load lands now, unless this instruction wrote its
           register; this one's lands after the next */
        if (pend_reg && pend_reg != wrote) reg[pend_reg] = pend_val;
        pend_reg = load_reg;
        pend_val = load_val;
    }
    if (pend_reg) reg[pend_reg] = pend_val;
    return 0;
}

static void setup(u32 a0, u32 a1, u32 a2, u32 a3) {
    int i;
    for (i = 1; i < 32; i++) reg[i] = (u32) rnd();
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

/* ---- the two GTEs ---- */

static u32 pick32(void) {
    static const u32 edge[] = {0, 1, 0xFFFFFFFF, 0x7FFFFFFF, 0x80000000, 0x7FFF, 0x8000, 0xFFFF8000,
                               0xFFFF, 0x10000, 0x1000, 0xFFFFF000, 0x200000, 0x1FFFFF, 0x7FE00000};
    switch (rnd() % 5) {
    case 0: return edge[rnd() % (sizeof(edge) / sizeof(edge[0]))];
    case 1: return (u32) (s32) (rnd() % 0x20001 - 0x10000);
    case 2: return (u32) (rnd() % 0x400);
    case 3: return (u32) (s32) (rnd() % 0x2000001 - 0x1000000);
    default: return (u32) rnd();
    }
}

static u32 pick16(void) {
    return rnd() % 3 ? (u32) (u16) (rnd() % 0x2001 - 0x1000) : (u32) (u16) rnd();
}

/* both GTEs to the same registers, as a game would have them, or any */
static void gte_both_random(void) {
    int r;
    psx_gte_reset(&asm_gte);
    psx_gte_reset(port_gte());
    for (r = 0; r < 32; r++) {
        u32 c = (r < 24 && (r & 7) < 5) || r >= 26 ? pick16() | pick16() << 16 : pick32();
        u32 d = pick32();
        if (r == 26 && rnd() % 2) c = 0x100 + rnd() % 0x300;                       /* H */
        if ((r == 24 || r == 25) && rnd() % 2) c = (u32) (rnd() % 0x200) << 16;   /* OFX, OFY */
        psx_gte_write_ctrl(&asm_gte, r, c);
        psx_gte_write_ctrl(port_gte(), r, c);
        psx_gte_write_data(&asm_gte, r, d);
        psx_gte_write_data(port_gte(), r, d);
    }
}

static int gte_compare(const char *fn) {
    int r;
    for (r = 0; r < 32; r++) {
        u32 a = psx_gte_read_data(&asm_gte, r), b = psx_gte_read_data(port_gte(), r);
        if (a != b) { fail("%s: GTE data register %d: asm %08X, C %08X", fn, r, a, b); return 0; }
        a = psx_gte_read_ctrl(&asm_gte, r);
        b = psx_gte_read_ctrl(port_gte(), r);
        if (a != b) { fail("%s: GTE control register %d: asm %08X, C %08X", fn, r, a, b); return 0; }
    }
    return 1;
}

#endif /* TOOLS_R3000_GTE_H */
