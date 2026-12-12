/* 48EB4: the movie player (include/48EB4.h). */
#include "common.h"
#include "psyq/libapi.h"
#include "psyq/libc.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "psyq/libpress.h"
#include "psyq/libsnd.h"
#include "game/heap.h"
#include "48EB4.h"

/* .sdata, reached through $gp */
s32 D_801F88F4 = 0;     /* the screen buffer being drawn: 0 or 1 */
s16 D_801F88F8 = 0;     /* set once the movie's file is open */
s16 D_801F88FA = 0;     /* set to stop the movie */
s16 D_801F88FC = 0;
s32 D_801F8900 = 0;     /* the largest run-level buffer seen, in bytes */
u32 *D_801F8904 = NULL; /* the player's buffers, off the heap's top */
s32 D_801F8908 = 0;     /* the movie's frames */

/* .rodata: the movies' file names.  Named, not literals in D_80102EAC's
   initializer: our GCC 2.7.2 emits an initializer's literals last to
   first, the original's first to last (docs/DECOMPILING.md, "Pitfalls"). */
static const char D_8001151C[] = "\\STEEL\\MOVIES\\STEEL.STR;1";
static const char D_80011538[] = "\\STEEL\\MOVIES\\VICTORY.STR;1";
static const char D_80011554[] = "\\STEEL\\MOVIES\\CREDITS.STR;1";
static const char D_80011570[] = "\\STEEL\\MOVIES\\STORY1.STR;1";
static const char D_8001158C[] = "\\STEEL\\MOVIES\\STORY2.STR;1";
static const char D_800115A8[] = "\\STEEL\\MOVIES\\STORY3.STR;1";
static const char D_800115C4[] = "\\STEEL\\MOVIES\\STORY4.STR;1";

/* .data: the movies (func_80058ECC's argument), their frames */
char *D_80102EAC[7] = {
    (char *) D_8001151C, (char *) D_80011538, (char *) D_80011554, (char *) D_80011570,
    (char *) D_8001158C, (char *) D_800115A8, (char *) D_800115C4,
};
s32 D_80102EC8[7] = { 2529, 3482, 2537, 380, 520, 515, 532 };
UnkStruct_80102EE4 D_80102EE4[2] = { 0 };
char D_80103004[0x3C] = { 0 };

static UnkStruct_801F8C28 D_801F8C28;

/* the movie's height: NTSC's 240 lines, PAL's 248 */
#if VERSION_EU
#define SCREEN_H 248
#else
#define SCREEN_H 240
#endif

/* Opens a movie: 0 if its file isn't there. */
s32 func_800586B4(char *name, s32 frames, s16 arg2, s16 arg3) {
    D_801F8C28.unk0 = frames;
    D_801F8C28.unk4 = arg2;
    D_801F8C28.unk6 = arg3;
    D_801F8C28.unk60 = 0;
    D_801F8C28.unk64 = 0;
    D_801F8C28.unk8 = 0;
    if (CdSearchFile(&D_801F8C28.unk14, name) == NULL) {
        return 0;
    }
    D_801F8C28.unk68 = D_801F8904;
    D_801F8C28.unk6C = D_801F8904 + 0x4000;
    D_801F8C28.unk70 = D_801F8904 + 0x8000;
    D_801F8C28.unk74 = D_801F8904 + 0x8800;
#if VERSION_EU
    func_800588EC(0, 0, 0, 256);
#else
    func_800588EC(0, 0, 320, 0);
#endif
    func_80058DA4();
    func_80058E04();
    return 1;
}

/* Stops the stream and the decoder. */
void func_80058784(void) {
    D_801F8C28.unk2C[0] = CdlModeSpeed;
    CdControlB(CdlSetmode, D_801F8C28.unk2C, NULL);
    DecDCToutCallback(NULL);
    CdDataCallback(NULL);
    CdReadyCallback(NULL);
    CdControlB(CdlPause, NULL, NULL);
    D_80102EE4[0].unk5C.disp.w = D_801F8C28.unkC;
    D_80102EE4[1].unk5C.disp.w = D_801F8C28.unkE;
}

/* Decodes the next frame. */
void func_80058800(void) {
    D_801F8C28.unk34.unk28 = D_801F88F4;
    if (D_801F8C28.unk6 != 0) {
        if (D_801F8C28.unk8 != 0) {
            func_80058DA4();
            D_801F8C28.unk8 = 0;
        }
    }
    if (D_801F8C28.unk8 != 0) {
        D_801F88FA = 1;
    }
    DecDCTin(D_801F8C28.unk34.unk0[D_801F8C28.unk34.unk8], 2);
    DecDCTout(D_801F8C28.unk34.unkC, D_801F8C28.unk34.unk20.w * D_801F8C28.unk34.unk20.h / 2);
    if (func_80058B14() == -1) {
        D_801F8C28.unk8 = 1;
    }
    func_80058CB0();
}

void func_800588EC(s16 x0, s16 y0, s16 x1, s16 y1) {
    D_801F8C28.unk34.unk20.x = D_801F8C28.unk34.unk10[0].x = x0;
#if VERSION_EU
    /* PAL: 248 lines, 8 down */
    D_801F8C28.unk34.unk20.y = D_801F8C28.unk34.unk10[0].y = y0 + 8;
    D_801F8C28.unk34.unk10[1].x = x1;
#else
    D_801F8C28.unk34.unk20.y = D_801F8C28.unk34.unk10[0].y = y0;
    D_801F8C28.unk34.unk10[1].x = x1;
    D_801F8C28.unk34.unk10[1].y = y1;
#endif
    D_801F8C28.unk34.unk10[1].w = D_801F8C28.unk34.unk10[0].w = 640;
#if VERSION_EU
    D_801F8C28.unk34.unk10[1].y = y1 + 8;
#endif
    D_801F8C28.unk34.unk28 = 0;
    D_801F8C28.unk34.unk2A = 0;
    D_801F8C28.unk34.unk10[1].h = D_801F8C28.unk34.unk10[0].h = SCREEN_H;
    D_801F8C28.unk34.unk20.w = 16;
    D_801F8C28.unk34.unk20.h = SCREEN_H;
    D_801F8C28.unk34.unk0[0] = D_801F8C28.unk68;
    D_801F8C28.unk34.unk0[1] = D_801F8C28.unk6C;
    D_801F8C28.unk34.unk8 = D_801F88F4;
    D_801F8C28.unk34.unkC = D_801F8C28.unk70;
}

void func_800589AC(void (*callback)(void)) {
    DecDCTReset(0);
    DecDCToutCallback(callback);
    StSetRing(D_801F8C28.unk74, 32);
    StSetStream(0, 1, -1, NULL, NULL);
    func_80058D58();
}

/* DecDCTout's callback: sends the decoded slice and decodes the next one,
   or marks the frame done. */
void func_80058A10(void) {
    RECT *slice = &D_801F8C28.unk34.unk20;

    LoadImage(slice, D_801F8C28.unk34.unkC);
    slice->x += slice->w;
    if (slice->x < D_801F8C28.unk34.unk10[D_801F8C28.unk34.unk28].x
                       + D_801F8C28.unk34.unk10[D_801F8C28.unk34.unk28].w) {
        DecDCTout(D_801F8C28.unk34.unkC, slice->w * D_801F8C28.unk34.unk20.h / 2);
    } else {
        D_801F8C28.unk34.unk2A = 1;
        D_801F8C28.unk34.unk28 = D_801F8C28.unk34.unk28 == 0;
        slice->x = D_801F8C28.unk34.unk10[D_801F8C28.unk34.unk28].x;
        D_801F8C28.unk34.unk20.y = D_801F8C28.unk34.unk10[D_801F8C28.unk34.unk28].y;
    }
}

/* Takes the next frame off the ring into a run-level buffer: -1 when
   none comes. */
s32 func_80058B14(void) {
    u32 *frame;
    s32 timeout = 0x800000;
    s32 size;

    while ((frame = func_80058BC0()) == NULL) {
        if (--timeout == 0) {
            return -1;
        }
    }
    D_801F8C28.unk34.unk8 = D_801F8C28.unk34.unk8 == 0;
    DecDCTvlc(frame, D_801F8C28.unk34.unk0[D_801F8C28.unk34.unk8]);
    size = DecDCTBufSize(frame);
    if (D_801F8900 >> 2 < size) {
        D_801F8900 = size << 2;
    }
    StFreeRing(frame);
    return 0;
}

/* The next frame on the ring, its size taken from its header; NULL when
   none comes. */
u32 *func_80058BC0(void) {
    u32 *frame;
    UnkStruct_80058BC0 *header;
    s32 timeout = 0x800000;

    while (StGetNext(&frame, (u32 **) &header) != 0) {
        if (--timeout == 0) {
            return NULL;
        }
    }
    if (header->unk8 >= D_801F8C28.unk0 - 1) {
        D_801F8C28.unk8 = 1;
    }
    if (D_801F8C28.unk60 != header->unk10 || D_801F8C28.unk64 != header->unk12) {
        D_801F8C28.unk60 = header->unk10;
        D_801F8C28.unk64 = header->unk12;
    }
    D_801F8C28.unk34.unk10[0].w = D_801F8C28.unk34.unk10[1].w = D_801F8C28.unk60;
    D_801F8C28.unk34.unk10[0].h = D_801F8C28.unk34.unk10[1].h = D_801F8C28.unk64;
    D_801F8C28.unk34.unk20.h = D_801F8C28.unk64;
    return frame;
}

/* Waits for the frame to be decoded (or gives up on it). */
void func_80058CB0(void) {
    volatile s32 timeout = 0x800000;

    while (D_801F8C28.unk34.unk2A == 0) {
        if (--timeout == 0) {
            D_801F8C28.unk34.unk2A = 1;
            D_801F8C28.unk34.unk28 = D_801F8C28.unk34.unk28 == 0;
            D_801F8C28.unk34.unk20.x = D_801F8C28.unk34.unk10[D_801F8C28.unk34.unk28].x;
            D_801F8C28.unk34.unk20.y = D_801F8C28.unk34.unk10[D_801F8C28.unk34.unk28].y;
        }
    }
    D_801F8C28.unk34.unk2A = 0;
}

/* Seeks to the stream's start and reads on. */
void func_80058D58(void) {
    VSync(3);
    while (CdControl(CdlSeekL, (u8 *) &D_801F8C28.unk10, NULL) == 0) {
    }
    while (CdRead2(CdlModeStream | CdlModeSpeed | CdlModeRT) == 0) {
    }
}

/* (Re)starts the stream from the file's start. */
void func_80058DA4(void) {
    D_801F8C28.unk10.minute = D_801F8C28.unk14.pos.minute;
    D_801F8C28.unk10.second = D_801F8C28.unk14.pos.second;
    D_801F8C28.unk10.sector = D_801F8C28.unk14.pos.sector;
    func_800589AC(func_80058A10);
    func_80058B14();
}

/* Decodes the first frame. */
void func_80058E04(void) {
    D_801F8C28.unk34.unk28 ^= D_801F88F4;
    D_801F8C28.unk34.unk20.x = D_801F8C28.unk34.unk10[D_801F8C28.unk34.unk28].x;
    D_801F8C28.unk34.unk20.y = D_801F8C28.unk34.unk10[D_801F8C28.unk34.unk28].y;
    DecDCTin(D_801F8C28.unk34.unk0[D_801F8C28.unk34.unk8], 2);
    DecDCTout(D_801F8C28.unk34.unkC, D_801F8C28.unk34.unk20.w * D_801F8C28.unk34.unk20.h / 2);
    func_80058B14();
    func_80058CB0();
}

/* Plays movie `movie` (0-6) until it ends or a button skips it, then
   fades the sound out. */
void func_80058ECC(s32 movie) {
    s32 skipped = 0;
    s16 volume = 0x7F;
    s32 mark;
    UnkStruct_8008E6AC *pad;
    UnkStruct_8008E6AC *pad2;

    if (movie >= 7) {
        return;
    }
    func_800591E0();
    DrawSync(0);
    VSync(0);
    D_801F8908 = D_80102EC8[movie];
    strcpy(D_80103004, D_80102EAC[movie]);
    if (heap_free(&D_8010304C) < 0x32000) {
        return;
    }
    SetDispMask(1);
    mark = heap_mark(&D_8010304C);
    D_801F8904 = heap_alloc_top(&D_8010304C, 0x32000);
    pad = &D_8008E6AC;
    func_80017EEC(pad);
    if (D_8008E6AC_48EB4.unk0 & 0x40) {
        D_801F88FA = 1;
    }
#ifdef TARGET_PC
    if (movie == 0 && port_skip_intro(2)) { /* --skip-intro: as CROSS held at its start */
        D_801F88FA = 1;
    }
#endif
    pad2 = pad;
    while (1) {
        if (D_801F88FA != 0) {
            break;
        }
        func_80059160();
        ClearOTagR(D_80102EE4[D_801F88F4].unk80, 4);
        DrawOTag(&D_80102EE4[D_801F88F4].unk80[3]);
        DrawSync(0);
        if (skipped == 0) {
            func_80017EEC(pad2);
            if (func_80018F6C(pad2, 0) != 0) {
                func_8005A1CC(&D_8008EBD0, 0x1B, 0xFF, 0xFF);
                skipped = 1;
            }
        }
        if (skipped != 0) {
            volume -= 8;
            if (volume <= 0) {
                break;
            }
            SsSetSerialVol(0, volume, volume);
        }
        VSync(2);
        D_801F88F4 ^= 1;
        PutDrawEnv(&D_80102EE4[D_801F88F4].unk0);
        PutDispEnv(&D_80102EE4[D_801F88F4].unk5C);
    }
    D_8010304C.unk0 = mark;
    func_80058784();
}

/* Opens the movie, trying four times, or decodes its next frame. */
void func_80059160(void) {
    s32 tries = 4;
    s32 ok = 0;

    if (D_801F88F8 == 0) {
    retry:
        if (--tries != -1) {
            ok = func_800586B4(D_80103004, D_801F8908, 0, 0);
            if (ok == 0) {
                goto retry;
            }
            D_801F88F8 = 1;
        }
        if (ok == 0) {
            D_801F88FA = 1;
        }
    } else {
        func_80058800();
    }
}

/* Sets up the screen's two buffers for the movie, cleared to black. */
void func_800591E0(void) {
    POLY_F4 black;

    D_801F88F8 = 0;
    D_801F88F4 = 0;
    D_801F88FC = 0;
    D_801F88FA = 0;
    SetDispMask(0);
    SetGeomOffset(160, 120);
    SetGeomScreen(256);
    SetBackColor(0, 0, 0);
    DrawSync(0);
    VSync(2);
    SetPolyF4(&black);
    black.x1 = black.x3 = 320;
    black.x0 = black.x2 = 0;
    black.y0 = black.y1 = 0;
    black.y2 = black.y3 = 240;
    black.r0 = black.g0 = black.b0 = 0;
#if VERSION_EU
    SetDefDrawEnv(&D_80102EE4[0].unk0, 0, 8, 320, 248);
    SetDefDrawEnv(&D_80102EE4[1].unk0, 0, 264, 320, 248);
    SetDefDispEnv(&D_80102EE4[0].unk5C, 0, 264, 320, 248);
    SetDefDispEnv(&D_80102EE4[1].unk5C, 0, 8, 320, 248);
    D_80102EE4[0].unk0.dfe = 0;
    D_80102EE4[1].unk0.dfe = 0;
    D_80102EE4[0].unk5C.isrgb24 = 0;
    D_80102EE4[1].unk5C.isrgb24 = 0;
    /* PAL: the picture 17 lines down, 256 high */
    D_80102EE4[0].unk5C.screen.x = 0;
    D_80102EE4[0].unk5C.screen.y = 17;
    D_80102EE4[0].unk5C.screen.w = 0;
    D_80102EE4[0].unk5C.screen.h = 256;
    D_80102EE4[1].unk5C.screen.x = 0;
    D_80102EE4[1].unk5C.screen.y = 17;
    D_80102EE4[1].unk5C.screen.w = 0;
    D_80102EE4[1].unk5C.screen.h = 256;
#else
    SetDefDrawEnv(&D_80102EE4[0].unk0, 0, 0, 320, 240);
    SetDefDrawEnv(&D_80102EE4[1].unk0, 320, 0, 320, 240);
    SetDefDispEnv(&D_80102EE4[0].unk5C, 320, 0, 320, 240);
    SetDefDispEnv(&D_80102EE4[1].unk5C, 0, 0, 320, 240);
    D_80102EE4[0].unk0.dfe = 0;
    D_80102EE4[1].unk0.dfe = 0;
    D_80102EE4[0].unk5C.isrgb24 = 0;
    D_80102EE4[1].unk5C.isrgb24 = 0;
    PutDispEnv(&D_80102EE4[1].unk5C);
    PutDrawEnv(&D_80102EE4[1].unk0);
    DrawPrim(&black);
    DrawSync(0);
    PutDispEnv(&D_80102EE4[0].unk5C);
    PutDrawEnv(&D_80102EE4[0].unk0);
    DrawPrim(&black);
    DrawSync(0);
#endif
    ClearOTagR(D_80102EE4[0].unk80, 4);
    ClearOTagR(D_80102EE4[1].unk80, 4);
}

void func_80059398(void) {
}
