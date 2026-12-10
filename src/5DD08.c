/* 5DD08 (include/5DD08.h). */
#include "common.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "psyq/gte.h"
#include "5DD08.h"

INCLUDE_ASM("asm/nonmatchings/5DD08", func_8006D508);

INCLUDE_ASM("asm/nonmatchings/5DD08", func_8006D534);

INCLUDE_ASM("asm/nonmatchings/5DD08", func_8006D5FC);

INCLUDE_ASM("asm/nonmatchings/5DD08", func_8006D6AC);

INCLUDE_ASM("asm/nonmatchings/5DD08", func_8006D75C);

INCLUDE_ASM("asm/nonmatchings/5DD08", func_8006D814);

INCLUDE_ASM("asm/nonmatchings/5DD08", func_8006D938);

INCLUDE_ASM("asm/nonmatchings/5DD08", func_8006E590);

INCLUDE_ASM("asm/nonmatchings/5DD08", func_8006E708);

INCLUDE_ASM("asm/nonmatchings/5DD08", func_8006EAD8);

INCLUDE_ASM("asm/nonmatchings/5DD08", func_8006EE34);

INCLUDE_ASM("asm/nonmatchings/5DD08", func_8006FDB4);

INCLUDE_ASM("asm/nonmatchings/5DD08", func_8006FE2C);

INCLUDE_ASM("asm/nonmatchings/5DD08", func_800700F0);

INCLUDE_ASM("asm/nonmatchings/5DD08", func_800705E4);

INCLUDE_ASM("asm/nonmatchings/5DD08", func_800706B0);

void func_800708BC(UnkStruct_801DFA34 *line) {
}

/* A straight line: the points 256 apart along z. */
void func_800708C4(UnkStruct_801DFA34 *line) {
    s32 i;
    s32 z;
    s32 step;

    z = 0;
    step = 0x100000;
    for (i = 0; i < 16; i++) {
        line->unk8[i].vx = 0;
        line->unk8[i].vy = 0;
        line->unk8[i].vz = z >> 12;
        z += step;
    }
}

/* Midpoint displacement: the point halfway between `from` and `to` (in
   the array) is their average moved by up to `size` in x and y, then
   both halves the same with half the size. */
void func_800708FC(SVECTOR *from, SVECTOR *to, s32 size) {
    SVECTOR *mid;
    s32 x;
    s32 y;

    mid = &from[(to - from) >> 1];
    if (mid != from) {
        x = (from->vx + to->vx) >> 1;
        y = (from->vy + to->vy) >> 1;
        x += ((rand() * (size << 2)) >> 15) - size;
        y += ((rand() * (size << 1)) >> 15) + size - (size >> 2);
        mid->vx = x;
        mid->vy = y;
        mid->vz = (from->vz + to->vz) >> 1;
        func_800708FC(from, mid, size >> 1);
        func_800708FC(mid, to, size >> 1);
    }
}

void func_80070A04(UnkStruct_801DFA34 *line) {
    s32 saved;
    s32 top;
    UnkStruct_80070A04 *tmp;
    SVECTOR *from;
    SVECTOR *to;
    s32 step;
    s16 z;
    s32 i;
    SVECTOR *p;

    saved = D_8008EBC8.unk0;
    top = saved - 8;
    D_8008EBC8.unk0 = top;
    tmp = (UnkStruct_80070A04 *) &D_8008EBC4[top];
    step = line->unk1DA + 1;
    if (step >= line->unk1DC) {
        step = 0;
        from = line->unk1D0;
        line->unk1D0 = line->unk1D4;
        line->unk1D4 = from;
        func_800708FC(from, &from[16], line->unk1D8 >> 1);
    }
    line->unk1DA = step;
    gte_lddp((step << 12) / line->unk1DC);
    line->unk8[16].vz = 0x1000;
    from = line->unk1D0 + 1;
    to = line->unk1D4 + 1;
    line->unk8[0].vx = 0;
    line->unk8[0].vy = 0;
    line->unk8[0].vz = 0;
    line->unk8[16].vx = 0;
    line->unk8[16].vy = 0;
    p = line->unk8;
    z = 0x100;
    for (i = 1; i < 16; i++) {
        tmp->unk10.vx = from->vx;
        tmp->unk10.vy = from->vy;
        tmp->unk18.vx = to->vx;
        tmp->unk18.vy = to->vy;
        gte_ldfc_sv(&tmp->unk18);
        gte_ldsv_s(&tmp->unk10);
        gte_intpl();
        from++;
        to++;
        p++;
        gte_stlvnl(&tmp->unk0);
        p->vx = tmp->unk0.vx;
        p->vy = tmp->unk0.vy;
        p->vz = z;
        z += 0x100;
    }
    D_8008EBC8.unk0 = saved;
}

void func_80070BE0(UnkStruct_801DFA34 *line) {
    s16 z;
    s32 i;
    s16 step;

    step = 0x100;
    z = 0;
    line->unk1D0 = line->unkC0;
    line->unk1D4 = line->unk148;
    for (i = 0; i < 17; i++) {
        line->unkC0[i].vz = z;
        z += step;
        line->unkC0[i].vx = 0;
        line->unkC0[i].vy = 0;
    }
    line->unk148[0].vx = 0;
    line->unk148[0].vy = 0;
    line->unk148[0].vz = 0;
    line->unk148[16].vx = 0;
    line->unk148[16].vy = 0;
    line->unk148[16].vz = 0x1000;
    func_800708FC(line->unk148, &line->unk148[16], line->unk1D8 >> 1);
    line->unk1D0 = line->unkC0;
    line->unk1D4 = line->unk148;
    line->unk1DA = 0;
}

INCLUDE_ASM("asm/nonmatchings/5DD08", func_80070C94);

INCLUDE_ASM("asm/nonmatchings/5DD08", func_80071150);

void func_80071A0C(UnkStruct_801DFA34 *line) {
    func_80055930(&line->unk0);
    line->unk1D0 = line->unkC0;
    line->unk1D4 = line->unk148;
    func_8005779C(&line->unk98);
}

void func_80071A4C(UnkStruct_801DFA34 *line, s32 anim) {
    UnkStruct_80102C9C *frames;

    frames = &D_80102C9C[anim];
    func_8005779C(&line->unk98);
    line->unk98.unk8 = frames;
    line->unk98.unk10 = D_801F8538;
}

void func_80071AA8(UnkStruct_801DFA34_Pool *pool) {
    s32 i;

    pool->unkF00 = NULL;
    pool->unkF04 = NULL;
    for (i = 0; i < 8; i++) {
        func_80071A0C(&pool->unk0[i]);
    }
    for (i = 0; i < 8; i++) {
        if (pool->unkF04 != NULL) {
            func_800559D0(&pool->unkF04->unk0, &pool->unk0[i].unk0);
        }
        pool->unkF04 = &pool->unk0[i];
    }
}

/* Takes a line off the free list and puts it in the used one. */
void func_80071B38(UnkStruct_801DFA34_Pool *pool, UnkStruct_801DFA34 *line) {
    if (line != NULL) {
        if (pool->unkF04 == line) {
            pool->unkF04 = (UnkStruct_801DFA34 *) line->unk0.unk0;
        }
        func_80055AF8(&line->unk0);
        if (pool->unkF00 != NULL) {
            func_800559D0(&pool->unkF00->unk0, &line->unk0);
        }
        pool->unkF00 = line;
        func_800577DC(&line->unk98);
    }
}

/* Gives a line back to the free list. */
void func_80071BB4(UnkStruct_801DFA34_Pool *pool, UnkStruct_801DFA34 *line) {
    if (line != NULL) {
        if (pool->unkF00 == line) {
            pool->unkF00 = (UnkStruct_801DFA34 *) line->unk0.unk0;
        }
        func_80055AF8(&line->unk0);
        if (pool->unkF04 != NULL) {
            func_800559D0(&pool->unkF04->unk0, &line->unk0);
        }
        pool->unkF04 = line;
        func_8005782C(&line->unk98);
    }
}

/* Counts the lines in both lists (and does nothing with the count). */
void func_80071C30(UnkStruct_801DFA34_Pool *pool) {
    UnkStruct_80055930 *node;
    s32 n;

    n = 0;
    node = &pool->unkF00->unk0;
    while (node != NULL) {
        n++;
        if (n >= 9) {
            break;
        }
        node = node->unk0;
    }
    node = &pool->unkF04->unk0;
    while (node != NULL) {
        n++;
        if (n >= 9) {
            break;
        }
        node = node->unk0;
    }
}

void func_80071CA0(void) {
    func_80071AA8(&D_801DFA34);
}
