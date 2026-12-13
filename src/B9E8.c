/* B9E8: the display (include/B9E8.h, game/display.h). */
#include "common.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "game/heap.h"
#include "game/display.h"
#include "B9E8.h"

/* us's value or eu's: eu is PAL, 256 lines to us's 240. */
#if VERSION_EU
#define NTSC_PAL(ntsc, pal) (pal)
#else
#define NTSC_PAL(ntsc, pal) (ntsc)
#endif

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
    s->unk88D8.unk0 = ob->unk0;
    s->unk88D8.unk4 = &ob->unk0[0x7FF];
    ClearOTagR(s->unk88D8.unk0, 0x800);
}

void func_8001B310(UnkStruct_80085CE8 *s) {
    UnkStruct_8001B2A8 *ob = s->unk88D4;

    s->unk88D8.unk0 = ob->unk2000;
    s->unk88D8.unk4 = &ob->unk2000[0x7FF];
    ClearOTagR(s->unk88D8.unk0, 0x800);
}

void func_8001B36C(UnkStruct_80085CE8 *s) {
    UnkStruct_8001B2A8 *ob = s->unk88D4;

    s->unk88D8.unk0 = ob->unk4084;
    s->unk88D8.unk4 = &ob->unk4084[1];
    ClearOTagR(s->unk88D8.unk0, 2);
}

void func_8001B3C8(UnkStruct_80085CE8 *s) {
    UnkStruct_8001B2A8 *ob = s->unk88D4;

    s->unk88D8.unk0 = ob->unk408C;
    s->unk88D8.unk4 = &ob->unk408C[1];
    ClearOTagR(s->unk88D8.unk0, 2);
}

/* (s unused: 3370 passes the display, as to the others) */
void func_8001B424(UnkStruct_80085CE8 *s) {
    D_801F85D8 = NTSC_PAL(0xF0, 0x100);
    D_801F85DC = 0x200;
    D_8008EE2C.m[0][0] = 0x6000;
    D_8008EE2C.m[1][1] = 0x3000;
    D_8008EE2C.m[2][2] = 0x1000;
}

void func_8001B468(UnkStruct_80085CE8 *s) {
    D_801F85D8 = NTSC_PAL(0x76, 0x7E);
    D_801F85DC = 0x200;
    SetDrawEnv(&s->unk88D4->unk4000, &s->unk88D0->unk0[1]);
    SetGeomOffset(0x100, NTSC_PAL(0x3C, 0x3F));
    D_8008EE2C.m[0][0] = 0x6000;
    D_8008EE2C.m[1][1] = 0x3000;
    D_8008EE2C.m[2][2] = 0x1000;
}

void func_8001B4EC(UnkStruct_80085CE8 *s) {
    D_801F85D8 = NTSC_PAL(0x76, 0x7E);
    D_801F85DC = 0x200;
    SetDrawEnv(&s->unk88D4->unk4040, &s->unk88D0->unk0[2]);
    SetGeomOffset(0x100, NTSC_PAL(0x3C, 0x3F));
    D_8008EE2C.m[0][0] = 0x6000;
    D_8008EE2C.m[1][1] = 0x3000;
    D_8008EE2C.m[2][2] = 0x1000;
}

void func_8001B570(UnkStruct_80085CE8 *s) {
    D_801F85D8 = NTSC_PAL(0xF0, 0x100);
    D_801F85DC = 0xFC;
    SetDrawEnv(&s->unk88D4->unk4000, &s->unk88D0->unk0[3]);
    SetGeomOffset(0x80, NTSC_PAL(0x78, 0x7E));
    D_8008EE2C.m[0][0] = 0x6000;
    D_8008EE2C.m[1][1] = 0x3000;
    D_8008EE2C.m[2][2] = 0x1000;
}

void func_8001B5F4(UnkStruct_80085CE8 *s) {
    D_801F85D8 = NTSC_PAL(0xF0, 0x100);
    D_801F85DC = 0xFC;
    SetDrawEnv(&s->unk88D4->unk4040, &s->unk88D0->unk0[4]);
    SetGeomOffset(0x80, NTSC_PAL(0x78, 0x7E));
    D_8008EE2C.m[0][0] = 0x6000;
    D_8008EE2C.m[1][1] = 0x3000;
    D_8008EE2C.m[2][2] = 0x1000;
}

void func_8001B678(UnkStruct_80085CE8 *s) {
    D_801F85D8 = NTSC_PAL(0x78, 0x80);
    D_801F85DC = 0xFC;
    SetDrawEnv(&s->unk88D4->unk4000, &s->unk88D0->unk0[5]);
    SetGeomOffset(0x80, NTSC_PAL(0x3C, 0x3F));
    D_8008EE2C.m[0][0] = 0x3000;
    D_8008EE2C.m[1][1] = 0x1800;
    D_8008EE2C.m[2][2] = 0x1000;
}

void func_8001B6FC(UnkStruct_80085CE8 *s) {
    D_801F85D8 = NTSC_PAL(0x78, 0x80);
    D_801F85DC = 0xFC;
    SetDrawEnv(&s->unk88D4->unk4040, &s->unk88D0->unk0[6]);
    SetGeomOffset(0x80, NTSC_PAL(0x3C, 0x3F));
    D_8008EE2C.m[0][0] = 0x3000;
    D_8008EE2C.m[1][1] = 0x1800;
    D_8008EE2C.m[2][2] = 0x1000;
}

void func_8001B780(UnkStruct_80085CE8 *s) {
    D_801F85D8 = NTSC_PAL(0x78, 0x80);
    D_801F85DC = 0xFC;
    SetDrawEnv(&s->unk88D4->unk4094, &s->unk88D0->unk0[7]);
    SetGeomOffset(0x80, NTSC_PAL(0xB4, 0xBD));
    D_8008EE2C.m[0][0] = 0x3000;
    D_8008EE2C.m[1][1] = 0x1800;
    D_8008EE2C.m[2][2] = 0x1000;
}

void func_8001B804(UnkStruct_80085CE8 *s) {
    D_801F85D8 = NTSC_PAL(0x78, 0x80);
    D_801F85DC = 0xFC;
    SetDrawEnv(&s->unk88D4->unk40D4, &s->unk88D0->unk0[8]);
    SetGeomOffset(0x80, NTSC_PAL(0xB4, 0xBD));
    D_8008EE2C.m[0][0] = 0x3000;
    D_8008EE2C.m[1][1] = 0x1800;
    D_8008EE2C.m[2][2] = 0x1000;
}

/* Links the ordering tables: unk0 after unk2000 after unk4000. */
void func_8001B888(UnkStruct_80085CE8 *s) {
    setaddr(&s->unk88D4->unk4000, &s->unk88D4->unk0[0x7FF]);
    setaddr(&s->unk88D4->unk2000[0], &s->unk88D4->unk4000);
    setaddr(&s->unk88D4->unk4040, &s->unk88D4->unk2000[0x7FF]);
    s->unk88D8.unk4 = (OTTag *) &s->unk88D4->unk4040;
}

void func_8001B930(UnkStruct_80085CE8 *s) {
    setaddr(&s->unk88D4->unk40D4, &s->unk88D4->unk408C[1]);
    setaddr(&s->unk88D4->unk4084[0], &s->unk88D4->unk40D4);
    setaddr(&s->unk88D4->unk4094, &s->unk88D4->unk4084[1]);
    setaddr(&s->unk88D4->unk0[0], &s->unk88D4->unk4094);
    setaddr(&s->unk88D4->unk4000, &s->unk88D4->unk0[0x7FF]);
    setaddr(&s->unk88D4->unk2000[0], &s->unk88D4->unk4000);
    setaddr(&s->unk88D4->unk4040, &s->unk88D4->unk2000[0x7FF]);
    s->unk88D8.unk4 = (OTTag *) &s->unk88D4->unk4040;
}

/* Sets the display up: both buffers' environments, the ordering tables'
   links, the scale. */
void func_8001BA78(UnkStruct_80085CE8 *s) {
    func_8001BE0C();
    SetDefDrawEnv(&s->unk0[0].unk0[0], 0, 0, 0x200, NTSC_PAL(0xF0, 0x100));
    SetDefDispEnv(&s->unk0[1].unk33C, 0, 0, 0x200, NTSC_PAL(0xF0, 0x100));
    SetDefDrawEnv(&s->unk0[1].unk0[0], 0, NTSC_PAL(0xF0, 0x100), 0x200, NTSC_PAL(0xF0, 0x100));
    SetDefDispEnv(&s->unk0[0].unk33C, 0, NTSC_PAL(0xF0, 0x100), 0x200, NTSC_PAL(0xF0, 0x100));
    SetDefDrawEnv(&s->unk0[1].unk0[1], 0, 0, 0x200, NTSC_PAL(0x74, 0x7A));
    SetDefDrawEnv(&s->unk0[0].unk0[1], 0, NTSC_PAL(0xF0, 0x100), 0x200, NTSC_PAL(0x74, 0x7A));
    SetDefDrawEnv(&s->unk0[1].unk0[2], 0, NTSC_PAL(0x7A, 0x80), 0x200, NTSC_PAL(0x74, 0x7A));
    SetDefDrawEnv(&s->unk0[0].unk0[2], 0, NTSC_PAL(0x16A, 0x180), 0x200, NTSC_PAL(0x74, 0x7A));
    SetDefDrawEnv(&s->unk0[1].unk0[3], 0, 0, 0xF8, NTSC_PAL(0xF0, 0x100));
    SetDefDrawEnv(&s->unk0[0].unk0[3], 0, NTSC_PAL(0xF0, 0x100), 0xF8, NTSC_PAL(0xF0, 0x100));
    SetDefDrawEnv(&s->unk0[1].unk0[4], 0x104, 0, 0xF8, NTSC_PAL(0xF0, 0x100));
    SetDefDrawEnv(&s->unk0[0].unk0[4], 0x104, NTSC_PAL(0xF0, 0x100), 0xF8, NTSC_PAL(0xF0, 0x100));
    SetDefDrawEnv(&s->unk0[1].unk0[5], 0, 0, 0xF8, NTSC_PAL(0x78, 0x7E));
    SetDefDrawEnv(&s->unk0[0].unk0[5], 0, NTSC_PAL(0xF0, 0x100), 0xF8, NTSC_PAL(0x78, 0x7E));
    SetDefDrawEnv(&s->unk0[1].unk0[8], 0x104, 0, 0xF8, NTSC_PAL(0x78, 0x7E));
    SetDefDrawEnv(&s->unk0[0].unk0[8], 0x104, NTSC_PAL(0xF0, 0x100), 0xF8, NTSC_PAL(0x78, 0x7E));
    SetDefDrawEnv(&s->unk0[1].unk0[7], 0, NTSC_PAL(0x7A, 0x80), 0xF8, NTSC_PAL(0x78, 0x7E));
    SetDefDrawEnv(&s->unk0[0].unk0[7], 0, NTSC_PAL(0x16A, 0x180), 0xF8, NTSC_PAL(0x78, 0x7E));
    SetDefDrawEnv(&s->unk0[1].unk0[6], 0x104, NTSC_PAL(0x7A, 0x80), 0xF8, NTSC_PAL(0x78, 0x7E));
    SetDefDrawEnv(&s->unk0[0].unk0[6], 0x104, NTSC_PAL(0x16A, 0x180), 0xF8, NTSC_PAL(0x78, 0x7E));
    s->unk0[0].unk0[0].dtd = 1;
    s->unk0[1].unk0[0].dtd = 1;
    s->unk0[0].unk0[1].dtd = 1;
    s->unk0[1].unk0[1].dtd = 1;
    s->unk0[0].unk0[2].dtd = 1;
    s->unk0[1].unk0[2].dtd = 1;
    s->unk0[0].unk0[3].dtd = 1;
    s->unk0[1].unk0[3].dtd = 1;
    s->unk0[0].unk0[4].dtd = 1;
    s->unk0[1].unk0[4].dtd = 1;
    s->unk0[0].unk0[0].dfe = 1;
    s->unk0[1].unk0[0].dfe = 1;
    s->unk0[0].unk0[1].dfe = 1;
    s->unk0[1].unk0[1].dfe = 1;
    s->unk0[0].unk0[2].dfe = 1;
    s->unk0[1].unk0[2].dfe = 1;
    s->unk0[0].unk0[3].dfe = 1;
    s->unk0[1].unk0[3].dfe = 1;
    s->unk0[0].unk0[4].dfe = 1;
    s->unk0[1].unk0[4].dfe = 1;
    s->unk0[0].unk0[0].isbg = 1;
    s->unk0[1].unk0[0].isbg = 1;
    s->unk0[0].unk0[1].isbg = 1;
    s->unk0[1].unk0[1].isbg = 1;
    s->unk0[0].unk0[2].isbg = 1;
    s->unk0[1].unk0[2].isbg = 1;
    s->unk0[0].unk0[3].isbg = 1;
    s->unk0[1].unk0[3].isbg = 1;
    s->unk0[0].unk0[4].isbg = 1;
    s->unk0[1].unk0[4].isbg = 1;
#if VERSION_EU
    /* PAL's picture starts lower */
    s->unk0[0].unk33C.screen.x = 0;
    s->unk0[0].unk33C.screen.y = 17;
    s->unk0[0].unk33C.screen.w = 0;
    s->unk0[0].unk33C.screen.h = 0x100;
    s->unk0[1].unk33C.screen.x = 0;
    s->unk0[1].unk33C.screen.y = 17;
    s->unk0[1].unk33C.screen.w = 0;
    s->unk0[1].unk33C.screen.h = 0x100;
#else
    /* a third buffer, past the two: it lies on the first ordering-table
       buffer, which ClearOTagR clears before it is drawn, and nothing
       points at it (the port leaves it out: on the host the buffers are
       larger, and it would be written past unk0's end) */
#ifndef TARGET_PC
    SetDefDrawEnv(&s->unk0[2].unk0[0], 0, 0, 0x200, 0xF0);
    SetDefDispEnv(&s->unk0[2].unk33C, 0, 0, 0x200, 0xF0);
    s->unk0[2].unk350 = &s->unk0[0];
#endif
#endif
    s->unk0[0].unk350 = &s->unk0[1];
    s->unk0[1].unk350 = &s->unk0[0];
    s->unk6A8[0].unk4080 = &s->unk6A8[1];
    s->unk6A8[1].unk4080 = &s->unk6A8[0];
    s->unk88D0 = &s->unk0[0];
    s->unk88D4 = &s->unk6A8[0];
    func_8001B248(s);
    func_8001B2A8(s);
    D_8008EE2C.m[0][0] = 0x6000;
    D_8008EE2C.m[1][1] = 0x3000;
    D_8008EE2C.m[2][2] = 0x1000;
    D_8008EE2C.m[0][1] = D_8008EE2C.m[0][2] = D_8008EE2C.m[1][0] = D_8008EE2C.m[1][2] =
        D_8008EE2C.m[2][0] = D_8008EE2C.m[2][1] = 0;
    D_8008EE2C.t[0] = D_8008EE2C.t[1] = D_8008EE2C.t[2] = 0;
}

/* Clears VRAM to black, 64x256 at a time. */
void func_8001BE0C(void) {
    DRAWENV env;
    BLK_FILL fill;
    u16 i;

    DrawSync(0);
    for (i = 0; i < 32; i++) {
        SetDefDrawEnv(&env, (i & 0xF) << 6, (i & 0x10) << 4, 0x40, 0x100);
        PutDrawEnv(&env);
        setBlockFill(&fill);
        setRGB0(&fill, 0, 0, 0);
        fill.x0 = env.clip.x;
        fill.y0 = env.clip.y;
        fill.w = env.clip.w;
        fill.h = env.clip.h;
        DrawPrim(&fill);
        DrawSync(0);
    }
}

/* Both buffers' background colour. */
void func_8001BEC4(UnkStruct_8001B248 *db, s32 r, s32 g, s32 b) {
    s32 i;

    for (i = 0; i < 2; i++) {
        db[i].unk0[0].r0 = r;
        db[i].unk0[0].g0 = g;
        db[i].unk0[0].b0 = b;
    }
}

void func_8001BEEC(UnkStruct_8001B248 *db, s32 r, s32 g, s32 b) {
#if VERSION_EU
    RECT rect[2];

    rect[0].x = 0;
    rect[0].y = 0;
    rect[0].w = 0x200;
    rect[0].h = 0x100;
    rect[1].x = 0;
    rect[1].y = 0x100;
    rect[1].w = 0x200;
    rect[1].h = 0x100;
    VSync(0);
    ResetGraph(1);
    ClearImage(&rect[0], r, g, b);
    DrawSync(0);
    ClearImage(&rect[1], r, g, b);
    DrawSync(0);
#else
    VSync(0);
    ResetGraph(1);
    ClearImage(&db[0].unk0[0].clip, r, g, b);
    DrawSync(0);
    ClearImage(&db[1].unk0[0].clip, r, g, b);
    DrawSync(0);
#endif
}

/* The bytes both frames' primitive pools take. */
s32 func_8001BF88(UnkStruct_80085CE8 *s) {
    return (s->unk88D8.unk5C.unk0 * sizeof(POLY_GT3) + s->unk88D8.unk5C.unk4 * sizeof(POLY_GT4) +
            s->unk88D8.unk5C.unk8 * sizeof(POLY_FT3) + s->unk88D8.unk5C.unkC * sizeof(POLY_FT4) +
            s->unk88D8.unk5C.unk10 * sizeof(POLY_G3) + s->unk88D8.unk5C.unk14 * sizeof(POLY_G4) +
            s->unk88D8.unk5C.unk18 * sizeof(POLY_F3) + s->unk88D8.unk5C.unk1C * sizeof(POLY_F4) +
            s->unk88D8.unk5C.unk20 * sizeof(LINE_G2)) * 2;
}

/* Sets every primitive of the pools up (SetPolyGT3, ...). */
void func_8001C088(UnkStruct_80085CE8 *s) {
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < s->unk88D8.unk5C.unk0; j++) {
            SetPolyGT3(&s->unk88D8.unk8[i].unk4.unk0[j]);
        }
        for (j = 0; j < s->unk88D8.unk5C.unk4; j++) {
            SetPolyGT4(&s->unk88D8.unk8[i].unk4.unk4[j]);
        }
        for (j = 0; j < s->unk88D8.unk5C.unk8; j++) {
            SetPolyFT3(&s->unk88D8.unk8[i].unk4.unk8[j]);
        }
        for (j = 0; j < s->unk88D8.unk5C.unkC; j++) {
            SetPolyFT4(&s->unk88D8.unk8[i].unk4.unkC[j]);
        }
        for (j = 0; j < s->unk88D8.unk5C.unk10; j++) {
            SetPolyG3(&s->unk88D8.unk8[i].unk4.unk10[j]);
        }
        for (j = 0; j < s->unk88D8.unk5C.unk14; j++) {
            SetPolyG4(&s->unk88D8.unk8[i].unk4.unk14[j]);
        }
        for (j = 0; j < s->unk88D8.unk5C.unk18; j++) {
            SetPolyF3(&s->unk88D8.unk8[i].unk4.unk18[j]);
        }
        for (j = 0; j < s->unk88D8.unk5C.unk1C; j++) {
            SetPolyF4(&s->unk88D8.unk8[i].unk4.unk1C[j]);
        }
        for (j = 0; j < s->unk88D8.unk5C.unk20; j++) {
            SetLineG2(&s->unk88D8.unk8[i].unk4.unk20[j]);
        }
    }
}

/* Takes size bytes, in words, off the heap's bottom. */
static inline void *func_8001C3DC_alloc(UnkStruct_8010304C *heap, u32 size) {
    u32 words = size >> 2;

#ifdef TARGET_PC
    words = heap_words_pc(heap, words);
#endif
    if ((u32) (heap->unk0 - heap->unk4) < words) {
        heap->unkDB6EC = 1;
        return NULL;
    }
    heap->unk4 += words;
    return &heap->unk8[heap->unk4] - words;
}

/* Takes size bytes, in words, off D_80103040's bottom, unchecked. */
static inline void *func_8001C3DC_alloc2(UnkStruct_80103040 *arena, u32 size) {
    u32 words = size >> 2;

    arena->unk4 += words;
    return &arena->unk8[arena->unk4] - words;
}

/* Allocates both frames' primitive pools and sets them up; 0 if the heap
   ran out or over. */
s32 func_8001C3DC(UnkStruct_80085CE8 *s) {
    s32 i;

    s->unk88D8.unk58 = &s->unk88D8.unk8[0];
    s->unk88D8.unk8[0].unk0 = &s->unk88D8.unk8[1];
    s->unk88D8.unk8[1].unk0 = &s->unk88D8.unk8[0];
    if (D_801F8580 == 0) {
        s->unk88D8.unk5C.unk0 = 0x200;
        s->unk88D8.unk5C.unk4 = 0x200;
        s->unk88D8.unk5C.unkC = 0x200;
        s->unk88D8.unk5C.unk14 = 0x10;
        s->unk88D8.unk5C.unk1C = 0x80;
        s->unk88D8.unk5C.unk8 = 0;
        s->unk88D8.unk5C.unk10 = 0;
        s->unk88D8.unk5C.unk18 = 0;
        s->unk88D8.unk5C.unk20 = 0x40;
    } else {
        s->unk88D8.unk5C.unk0 = 0x64;
        s->unk88D8.unk5C.unk4 = 0x258;
        s->unk88D8.unk5C.unkC = 0x400;
        s->unk88D8.unk5C.unk10 = 0x84;
        s->unk88D8.unk5C.unk14 = 0x80;
        s->unk88D8.unk5C.unk1C = 0x5C;
        s->unk88D8.unk5C.unk20 = 0x40;
        s->unk88D8.unk5C.unk8 = 0;
        s->unk88D8.unk5C.unk18 = 0;
        D_80103040.unk8 = D_801E7D08;
        D_80103040.unk0 = 0x4000;
        D_80103040.unk4 = 0;
    }
    for (i = 0;; i++) {
        if (i >= 2) {
            goto done;
        }
        s->unk88D8.unk8[i].unk4.unk0 = func_8001C3DC_alloc(&D_8010304C, s->unk88D8.unk5C.unk0 * sizeof(POLY_GT3));
        if (D_801F8580 == 0) {
            s->unk88D8.unk8[i].unk4.unk4 = func_8001C3DC_alloc(&D_8010304C, s->unk88D8.unk5C.unk4 * sizeof(POLY_GT4));
        } else {
            s->unk88D8.unk8[i].unk4.unk4 = func_8001C3DC_alloc2(&D_80103040, s->unk88D8.unk5C.unk4 * sizeof(POLY_GT4));
        }
        s->unk88D8.unk8[i].unk4.unk8 = func_8001C3DC_alloc(&D_8010304C, s->unk88D8.unk5C.unk8 * sizeof(POLY_FT3));
        s->unk88D8.unk8[i].unk4.unkC = func_8001C3DC_alloc(&D_8010304C, s->unk88D8.unk5C.unkC * sizeof(POLY_FT4));
        s->unk88D8.unk8[i].unk4.unk10 = func_8001C3DC_alloc(&D_8010304C, s->unk88D8.unk5C.unk10 * sizeof(POLY_G3));
        s->unk88D8.unk8[i].unk4.unk14 = func_8001C3DC_alloc(&D_8010304C, s->unk88D8.unk5C.unk14 * sizeof(POLY_G4));
        s->unk88D8.unk8[i].unk4.unk18 = func_8001C3DC_alloc(&D_8010304C, s->unk88D8.unk5C.unk18 * sizeof(POLY_F3));
        s->unk88D8.unk8[i].unk4.unk1C = func_8001C3DC_alloc(&D_8010304C, s->unk88D8.unk5C.unk1C * sizeof(POLY_F4));
        s->unk88D8.unk8[i].unk4.unk20 = func_8001C3DC_alloc(&D_8010304C, s->unk88D8.unk5C.unk20 * sizeof(LINE_G2));
    }
done:
    func_8001C088(s);
    if (D_8010304C.unk0 - D_8010304C.unk4 >= 0) {
        return D_8010304C.unkDB6E8 == 0xC0C0C0C0;
    }
    return 0;
}

/* Starts a frame's primitives: the other frame's pools, nothing used. */
void func_8001CABC(UnkStruct_80085CE8 *s) {
    s->unk88D8.unk58 = s->unk88D8.unk58->unk0;
    s->unk88D8.unk80.unk0 = 0;
    s->unk88D8.unk80.unk4 = 0;
    s->unk88D8.unk80.unk8 = 0;
    s->unk88D8.unk80.unkC = 0;
    s->unk88D8.unk80.unk10 = 0;
    s->unk88D8.unk80.unk14 = 0;
    s->unk88D8.unk80.unk18 = 0;
    s->unk88D8.unk80.unk1C = 0;
    s->unk88D8.unk80.unk20 = 0;
    s->unk88D8.unkA4.unk0 = s->unk88D8.unk58->unk4.unk0;
    s->unk88D8.unkA4.unk4 = s->unk88D8.unk58->unk4.unk4;
    s->unk88D8.unkA4.unk8 = s->unk88D8.unk58->unk4.unk8;
    s->unk88D8.unkA4.unkC = s->unk88D8.unk58->unk4.unkC;
    s->unk88D8.unkA4.unk10 = s->unk88D8.unk58->unk4.unk10;
    s->unk88D8.unkA4.unk14 = s->unk88D8.unk58->unk4.unk14;
    s->unk88D8.unkA4.unk18 = s->unk88D8.unk58->unk4.unk18;
    s->unk88D8.unkA4.unk1C = s->unk88D8.unk58->unk4.unk1C;
    s->unk88D8.unkA4.unk20 = s->unk88D8.unk58->unk4.unk20;
    s->unk88D8.unkC8.unk0 = s->unk88D8.unkA4.unk0 + s->unk88D8.unk5C.unk0 - 1;
    s->unk88D8.unkC8.unk4 = s->unk88D8.unkA4.unk4 + s->unk88D8.unk5C.unk4 - 1;
    s->unk88D8.unkC8.unk8 = s->unk88D8.unkA4.unk8 + s->unk88D8.unk5C.unk8 - 1;
    s->unk88D8.unkC8.unkC = s->unk88D8.unkA4.unkC + s->unk88D8.unk5C.unkC - 1;
    s->unk88D8.unkC8.unk10 = s->unk88D8.unkA4.unk10 + s->unk88D8.unk5C.unk10 - 1;
    s->unk88D8.unkC8.unk14 = s->unk88D8.unkA4.unk14 + s->unk88D8.unk5C.unk14 - 1;
    s->unk88D8.unkC8.unk18 = s->unk88D8.unkA4.unk18 + s->unk88D8.unk5C.unk18 - 1;
    s->unk88D8.unkC8.unk1C = s->unk88D8.unkA4.unk1C + s->unk88D8.unk5C.unk1C - 1;
    s->unk88D8.unkC8.unk20 = s->unk88D8.unkA4.unk20 + s->unk88D8.unk5C.unk20 - 1;
}

/* Counts the primitives this frame used of each pool. */
void func_8001CE44(UnkStruct_80085CE8 *s) {
    s->unk88D8.unk80.unk0 = ((uintptr_t) s->unk88D8.unkA4.unk0 - (uintptr_t) s->unk88D8.unk58->unk4.unk0) / sizeof(POLY_GT3);
    s->unk88D8.unk80.unk4 = ((uintptr_t) s->unk88D8.unkA4.unk4 - (uintptr_t) s->unk88D8.unk58->unk4.unk4) / sizeof(POLY_GT4);
    s->unk88D8.unk80.unk8 = ((uintptr_t) s->unk88D8.unkA4.unk8 - (uintptr_t) s->unk88D8.unk58->unk4.unk8) / sizeof(POLY_FT3);
    s->unk88D8.unk80.unkC = ((uintptr_t) s->unk88D8.unkA4.unkC - (uintptr_t) s->unk88D8.unk58->unk4.unkC) / sizeof(POLY_FT4);
    s->unk88D8.unk80.unk10 = ((uintptr_t) s->unk88D8.unkA4.unk10 - (uintptr_t) s->unk88D8.unk58->unk4.unk10) / sizeof(POLY_G3);
    s->unk88D8.unk80.unk14 = ((uintptr_t) s->unk88D8.unkA4.unk14 - (uintptr_t) s->unk88D8.unk58->unk4.unk14) / sizeof(POLY_G4);
    s->unk88D8.unk80.unk18 = ((uintptr_t) s->unk88D8.unkA4.unk18 - (uintptr_t) s->unk88D8.unk58->unk4.unk18) / sizeof(POLY_F3);
    s->unk88D8.unk80.unk1C = ((uintptr_t) s->unk88D8.unkA4.unk1C - (uintptr_t) s->unk88D8.unk58->unk4.unk1C) / sizeof(POLY_F4);
    s->unk88D8.unk80.unk20 = ((uintptr_t) s->unk88D8.unkA4.unk20 - (uintptr_t) s->unk88D8.unk58->unk4.unk20) / sizeof(LINE_G2);
}

/* the ordering-table entry an entry links to */
#ifdef TARGET_PC
#define OT_NEXT(p) ((OTTag *) (p)->addr)
#else
#define OT_NEXT(p) ((OTTag *) ((*(p) & 0xFFFFFF) | 0x80000000))
#endif

/* Unlinks the ordering table's runs of empty entries. */
void func_8001D078(UnkStruct_80085CE8 *s) {
    OTTag *p;
    OTTag *q;
    OTTag *r;
    OTTag *end;

    p = s->unk88D8.unk4;
    for (;;) {
        if (p == (OTTag *) s->unk88D4) {
            return;
        }
        q = OT_NEXT(p);
        if (p - q == 1) {
            end = (OTTag *) s->unk88D4;
            for (;;) {
                if (q == end) {
                    goto done;
                }
                r = OT_NEXT(q);
                if (r == end) {
                    continue;
                }
                if (q - r != 1) {
                    continue;
                }
                q = r;
                break;
            }
        done:
#ifdef TARGET_PC
            setaddr(p, q);
#else
            *p = (*p & 0xFF000000) | ((u32) q & 0xFFFFFF);
#endif
        }
        p = q;
    }
}
