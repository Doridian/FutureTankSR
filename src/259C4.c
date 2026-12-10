/* 259C4 (include/259C4.h). */
#include "common.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "psyq/gte.h"
#include "2E710.h"
#include "259C4.h"

/* Called (8E34) and its result tested, but empty. */
s32 func_800351C4(s32 a, s32 b, s32 c) {
}

void func_800351CC(UnkStruct_800D8DE8 *map, DRAWENV *env) {
    env->isbg = 1;
    env->r0 = 0;
    env->g0 = 0;
    env->b0 = 0;
}

/* dist from near (both 0) to far (15 and 127). */
void func_800351E4(s32 unused, s16 dist, UnkStruct_800351E4 *e, s16 near, s16 far) {
    s16 a;
    s16 b;
    s32 d;

    if (far == near || dist < near) {
        a = 0;
        b = 0;
    } else {
        d = dist - near;
        a = (d << 4) / (far - near);
        if (a >= 16) {
            a = 15;
        }
        b = (d << 7) / (far - near);
        if (b >= 128) {
            b = 127;
        }
    }
    e->unkE = a;
    e->unkF = b;
}

INCLUDE_ASM("asm/nonmatchings/259C4", func_800352C0);

INCLUDE_ASM("asm/nonmatchings/259C4", func_80035BA8);

INCLUDE_ASM("asm/nonmatchings/259C4", func_80035F34);

static inline s16 func_800362AC_min(s16 a, s16 b) {
    return (a < b) ? a : b;
}

static inline s16 func_800362AC_max(s16 a, s16 b) {
    return (a > b) ? a : b;
}

void func_800362AC(UnkStruct_800363B4 *rows, DVECTOR *p) {
    s16 row;
    s16 v;
    u32 i;

    row = p->vx >> 1;
    v = p->vy >> 1;
    i = row - rows->unk2;
    if (i < 25 && rows->unk6[i].unk0 == row) {
        rows->unk6[i].unk2 = func_800362AC_min(rows->unk6[i].unk2, v);
        rows->unk6[i].unk4 = func_800362AC_max(rows->unk6[i].unk4, v);
    }
}

void func_80036344(UnkStruct_80036344 *dst, UnkStruct_800363B4 *rows) {
    s32 i;

    dst->unk0 = rows->unk0;
    dst->unk1 = rows->unk2;
    dst->unk2 = rows->unk4;
    for (i = 0; i + dst->unk1 <= dst->unk2; i++) {
        dst->unk4[i][0] = rows->unk6[i].unk2;
        dst->unk4[i][1] = rows->unk6[i].unk4;
    }
}

void func_800363B4(UnkStruct_800363B4 *rows) {
    s32 i;

    rows->unk0 = rows->unk4 - rows->unk2 + 1;
    if (rows->unk0 > 64) {
        rows->unk0 = 64;
    }
    for (i = 0; i < rows->unk0; i++) {
        rows->unk6[i].unk2 = 10000;
        rows->unk6[i].unk4 = -10000;
        rows->unk6[i].unk0 = rows->unk2 + i;
    }
}

INCLUDE_ASM("asm/nonmatchings/259C4", func_8003643C);

INCLUDE_ASM("asm/nonmatchings/259C4", func_80036720);

INCLUDE_ASM("asm/nonmatchings/259C4", func_800367C0);

INCLUDE_ASM("asm/nonmatchings/259C4", func_80036E20);

INCLUDE_ASM("asm/nonmatchings/259C4", func_800370A4);

INCLUDE_ASM("asm/nonmatchings/259C4", func_80037164);

INCLUDE_ASM("asm/nonmatchings/259C4", func_80037D5C);

INCLUDE_ASM("asm/nonmatchings/259C4", func_80037F38);

INCLUDE_ASM("asm/nonmatchings/259C4", func_80038014);

INCLUDE_ASM("asm/nonmatchings/259C4", func_80038248);

INCLUDE_ASM("asm/nonmatchings/259C4", func_80038300);
