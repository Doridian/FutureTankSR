/* B9E8: the display (include/B9E8.h, game/display.h). */
#include "common.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "game/heap.h"
#include "game/display.h"
#include "B9E8.h"

void func_8001B1E8(UnkStruct_80085CE8 *s) {
    s->unk88D0->unk0[0].isbg = 0;
    s->unk88D0->unk350->unk0[0].isbg = 0;
}

void func_8001B218(UnkStruct_80085CE8 *s) {
    s->unk88D0->unk0[0].isbg = 1;
    s->unk88D0->unk350->unk0[0].isbg = 1;
}

/* Flips the display buffers. */
void func_8001B248(UnkStruct_80085CE8 *s) {
    s->unk88D0 = s->unk88D0->unk350;
    PutDispEnv(&s->unk88D0->unk33C);
    PutDrawEnv(&s->unk88D0->unk0[0]);
}

/* Flips the ordering-table buffers and clears the first table. */
void func_8001B2A8(UnkStruct_80085CE8 *s) {
    UnkStruct_8001B2A8 *ob = s->unk88D4->unk4080;

    s->unk88D4 = ob;
    s->unk88D8 = ob->unk0;
    s->unk88DC = &ob->unk0[0x7FF];
    ClearOTagR(s->unk88D8, 0x800);
}

void func_8001B310(UnkStruct_80085CE8 *s) {
    UnkStruct_8001B2A8 *ob = s->unk88D4;

    s->unk88D8 = ob->unk2000;
    s->unk88DC = &ob->unk2000[0x7FF];
    ClearOTagR(s->unk88D8, 0x800);
}

void func_8001B36C(UnkStruct_80085CE8 *s) {
    UnkStruct_8001B2A8 *ob = s->unk88D4;

    s->unk88D8 = ob->unk4084;
    s->unk88DC = &ob->unk4084[1];
    ClearOTagR(s->unk88D8, 2);
}

void func_8001B3C8(UnkStruct_80085CE8 *s) {
    UnkStruct_8001B2A8 *ob = s->unk88D4;

    s->unk88D8 = ob->unk408C;
    s->unk88DC = &ob->unk408C[1];
    ClearOTagR(s->unk88D8, 2);
}

void func_8001B424(void) {
    D_801F85D8 = 0xF0;
    D_801F85DC = 0x200;
    D_8008EE2C.m[0][0] = 0x6000;
    D_8008EE2C.m[1][1] = 0x3000;
    D_8008EE2C.m[2][2] = 0x1000;
}

void func_8001B468(UnkStruct_80085CE8 *s) {
    D_801F85D8 = 0x76;
    D_801F85DC = 0x200;
    SetDrawEnv(&s->unk88D4->unk4000, &s->unk88D0->unk0[1]);
    SetGeomOffset(0x100, 0x3C);
    D_8008EE2C.m[0][0] = 0x6000;
    D_8008EE2C.m[1][1] = 0x3000;
    D_8008EE2C.m[2][2] = 0x1000;
}

void func_8001B4EC(UnkStruct_80085CE8 *s) {
    D_801F85D8 = 0x76;
    D_801F85DC = 0x200;
    SetDrawEnv(&s->unk88D4->unk4040, &s->unk88D0->unk0[2]);
    SetGeomOffset(0x100, 0x3C);
    D_8008EE2C.m[0][0] = 0x6000;
    D_8008EE2C.m[1][1] = 0x3000;
    D_8008EE2C.m[2][2] = 0x1000;
}

void func_8001B570(UnkStruct_80085CE8 *s) {
    D_801F85D8 = 0xF0;
    D_801F85DC = 0xFC;
    SetDrawEnv(&s->unk88D4->unk4000, &s->unk88D0->unk0[3]);
    SetGeomOffset(0x80, 0x78);
    D_8008EE2C.m[0][0] = 0x6000;
    D_8008EE2C.m[1][1] = 0x3000;
    D_8008EE2C.m[2][2] = 0x1000;
}

void func_8001B5F4(UnkStruct_80085CE8 *s) {
    D_801F85D8 = 0xF0;
    D_801F85DC = 0xFC;
    SetDrawEnv(&s->unk88D4->unk4040, &s->unk88D0->unk0[4]);
    SetGeomOffset(0x80, 0x78);
    D_8008EE2C.m[0][0] = 0x6000;
    D_8008EE2C.m[1][1] = 0x3000;
    D_8008EE2C.m[2][2] = 0x1000;
}

void func_8001B678(UnkStruct_80085CE8 *s) {
    D_801F85D8 = 0x78;
    D_801F85DC = 0xFC;
    SetDrawEnv(&s->unk88D4->unk4000, &s->unk88D0->unk0[5]);
    SetGeomOffset(0x80, 0x3C);
    D_8008EE2C.m[0][0] = 0x3000;
    D_8008EE2C.m[1][1] = 0x1800;
    D_8008EE2C.m[2][2] = 0x1000;
}

void func_8001B6FC(UnkStruct_80085CE8 *s) {
    D_801F85D8 = 0x78;
    D_801F85DC = 0xFC;
    SetDrawEnv(&s->unk88D4->unk4040, &s->unk88D0->unk0[6]);
    SetGeomOffset(0x80, 0x3C);
    D_8008EE2C.m[0][0] = 0x3000;
    D_8008EE2C.m[1][1] = 0x1800;
    D_8008EE2C.m[2][2] = 0x1000;
}

void func_8001B780(UnkStruct_80085CE8 *s) {
    D_801F85D8 = 0x78;
    D_801F85DC = 0xFC;
    SetDrawEnv(&s->unk88D4->unk4094, &s->unk88D0->unk0[7]);
    SetGeomOffset(0x80, 0xB4);
    D_8008EE2C.m[0][0] = 0x3000;
    D_8008EE2C.m[1][1] = 0x1800;
    D_8008EE2C.m[2][2] = 0x1000;
}

void func_8001B804(UnkStruct_80085CE8 *s) {
    D_801F85D8 = 0x78;
    D_801F85DC = 0xFC;
    SetDrawEnv(&s->unk88D4->unk40D4, &s->unk88D0->unk0[8]);
    SetGeomOffset(0x80, 0xB4);
    D_8008EE2C.m[0][0] = 0x3000;
    D_8008EE2C.m[1][1] = 0x1800;
    D_8008EE2C.m[2][2] = 0x1000;
}

/* Links the ordering tables: unk0 after unk2000 after unk4000. */
void func_8001B888(UnkStruct_80085CE8 *s) {
    setaddr(&s->unk88D4->unk4000, &s->unk88D4->unk0[0x7FF]);
    setaddr(&s->unk88D4->unk2000[0], &s->unk88D4->unk4000);
    setaddr(&s->unk88D4->unk4040, &s->unk88D4->unk2000[0x7FF]);
    s->unk88DC = (u32 *) &s->unk88D4->unk4040;
}

void func_8001B930(UnkStruct_80085CE8 *s) {
    setaddr(&s->unk88D4->unk40D4, &s->unk88D4->unk408C[1]);
    setaddr(&s->unk88D4->unk4084[0], &s->unk88D4->unk40D4);
    setaddr(&s->unk88D4->unk4094, &s->unk88D4->unk4084[1]);
    setaddr(&s->unk88D4->unk0[0], &s->unk88D4->unk4094);
    setaddr(&s->unk88D4->unk4000, &s->unk88D4->unk0[0x7FF]);
    setaddr(&s->unk88D4->unk2000[0], &s->unk88D4->unk4000);
    setaddr(&s->unk88D4->unk4040, &s->unk88D4->unk2000[0x7FF]);
    s->unk88DC = (u32 *) &s->unk88D4->unk4040;
}

INCLUDE_ASM("asm/nonmatchings/B9E8", func_8001BA78);

INCLUDE_ASM("asm/nonmatchings/B9E8", func_8001BE0C);

INCLUDE_ASM("asm/nonmatchings/B9E8", func_8001BEC4);

INCLUDE_ASM("asm/nonmatchings/B9E8", func_8001BEEC);

INCLUDE_ASM("asm/nonmatchings/B9E8", func_8001BF88);

INCLUDE_ASM("asm/nonmatchings/B9E8", func_8001C088);

INCLUDE_ASM("asm/nonmatchings/B9E8", func_8001C3DC);

INCLUDE_ASM("asm/nonmatchings/B9E8", func_8001CABC);

INCLUDE_ASM("asm/nonmatchings/B9E8", func_8001CE44);

INCLUDE_ASM("asm/nonmatchings/B9E8", func_8001D078);
