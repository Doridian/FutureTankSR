/* 3370: the game's first object (include/3370.h). */
#include "common.h"
#include "psyq/libapi.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "psyq/libc.h"
#include "psyq/libcard.h"
#include "psyq/libgte.h"
#include "psyq/libsnd.h"
#include "game/display.h"
#include "game/heap.h"
#include "game/level.h"
#include "game/stack.h"
#include "48A24.h"
#include "48EB4.h"
#include "49BA0.h"
#include "4B16C.h"
#include "53738.h"
#include "B9E8.h"
#include "259C4.h"
#include "3370.h"

/* us's value or eu's: eu is PAL, 256 lines to us's 240. */
#if VERSION_EU
#define NTSC_PAL(ntsc, pal) (pal)
#else
#define NTSC_PAL(ntsc, pal) (ntsc)
#endif

/* Commons (tentative definitions, docs/DECOMPILING.md): 3370 reaches them
   through $gp.  The memory card's events (OpenEvent's), software ones
   then hardware ones, by the BIOS's card events: I/O done, error, timeout,
   new card. */
s32 D_801F8A08;
s32 D_801F8A0C;
s32 D_801F8A10;
s32 D_801F8A14;
s32 D_801F8A18;
s32 D_801F8A1C;
s32 D_801F8A20;
s32 D_801F8A24;
/* the memory card's state: 1 once it has been checked */
s32 D_801F8AF0;

/* 3370's .sdata (still asm), reached through $gp: a tentative definition
   here gives the access the original's (docs/DECOMPILING.md, "Data") */
u32 D_801F8510; /* the frame count when the CD-wait squares blink next; 0: not shown */
s32 D_801F851C; /* the squares lit */
char *D_801F8530; /* the ASCII of D_80085C60's first 32, by index (.rodata's D_800101FC) */

/* a run of Shift-JIS codes (full width) that follows ASCII's */
typedef struct UnkStruct_80085C54 {
    /* 0x0 */ u16 unk0; /* its first code */
    /* 0x2 */ u16 unk2; /* the ASCII character it starts at */
} UnkStruct_80085C54;
SIZE_CHECK(UnkStruct_80085C54, 0x4);

/* the digits, the capitals and the small letters, in 3370's .data */
extern UnkStruct_80085C54 D_80085C54[3];
/* the punctuation's Shift-JIS codes, for ' ' to '/', ':' to '@', '[' to
   '`' and '{' to '~' (func_80017A8C), in 3370's .data */
extern u16 D_80085C60[];

/* the CD-wait squares (func_80014398), in 3370's .data */
extern POLY_F4 D_80085400[3];

/* .sdata, defined elsewhere (reached with lui); 3370's own (0x801F8510-
   0x801F8533) is still asm: what reaches it is too */
extern char D_801F8528[]; /* "bu00:" */

/* the BIOS's format() (libapi; not named yet, after LIBCARD's FORMAT.OBJ) */
s32 func_8007987C(char *device);

void func_80017850(void);

/* B9E8's func_8001B424 and func_8001BE0C take nothing, but 3370 calls
   them with the display: its declarations of them had no prototypes. */
typedef void (*UnprototypedDisplayFn)(UnkStruct_80085CE8 *s);

/* "\STEEL\L0\CF_DVLC.BIN;1", the first of 3370's .rodata strings */
extern char D_80010000[];
/* "bu00:*", in 3370's .sdata (still asm) */
extern char D_801F8520[];

void func_80012B70(void) {
    func_800351CC(&D_800D8DE8, &D_80085CE8.unk0[0].unk0[0]);
    func_800351CC(&D_800D8DE8, &D_80085CE8.unk0[1].unk0[0]);
    D_801F8534 = 0;
    VSync(0);
    func_8001B248(&D_80085CE8);
    VSync(0);
    func_8001B248(&D_80085CE8);
}

s32 func_80012BE8(void) {
    return func_800583C4(&D_801F88F0, D_80010000, D_801E7D08);
}

void func_80012C20(void) {
    func_8001C088(&D_80085CE8);
}

void func_80012C48(s32 movie) {
    func_80059F64(&D_8008EBD0);
    func_80059E24(&D_8008EBD0);
    D_801F8580 = -1;
    D_8010304C.unk4 = D_800D8DE8.unkC;
    func_800599B0(&D_8008EBD0);
    func_80059A14(&D_8008EBD0);
    func_80059A14(&D_8008EBD0);
    func_80059A14(&D_8008EBD0);
    D_8008EBD0.unk12 = 1;
    SsSetMVol(0x7F, 0x7F);
    SsSetSerialVol(0, 0x7F, 0x7F);
#if VERSION_EU
    func_8001BEEC(&D_80085CE8.unk0[0], 0, 0, 0);
#endif
    if (func_80012BE8() != 0) {
        func_80058ECC(movie);
        func_80012C20();
    }
    D_8008EBD0.unk12 = 0;
    SetDispMask(0);
    ((UnprototypedDisplayFn)func_8001B424)(&D_80085CE8);
    func_8001B248(&D_80085CE8);
#if VERSION_EU
    func_8001BEEC(&D_80085CE8.unk0[0], 0, 0, 0);
#else
    ((UnprototypedDisplayFn)func_8001BE0C)(&D_80085CE8);
#endif
    SetDispMask(1);
}

void func_80012D48(void) {
}

INCLUDE_ASM("asm/nonmatchings/3370", func_80012D50);

INCLUDE_ASM("asm/nonmatchings/3370", func_800130C8);

void func_800141C8(void) {
    D_801F8534 = 1;
}

#if VERSION_EU
/* eu's own (50 Hz): VSyncs since the counts last skipped one.  eu's
   3370 .sdata starts with it (still asm); a common gives the $gp access. */
u32 D_801F8A24_eu;
#endif

/* The VSync callback: steps the frame counts; eu steps them by one more
   every fifth VSync (50 Hz to us's 60). */
void func_800141DC(void) {
#if VERSION_EU
    s32 b;
    s32 a;

    a = D_801F8538;
    b = D_801F853C;
    D_801F8538 = a + 1;
    D_801F853C = b + 1;
    if (++D_801F8A24_eu >= 5) {
        D_801F8538 = a + 2;
        D_801F8A24_eu = 0;
        D_801F853C = b + 2;
    }
#else
    D_801F8538++;
    D_801F853C++;
#endif
}

void func_8001420C(void) {
    ResetCallback();
    func_80058224(&D_801F88F0);
    PadInit(0);
    ResetGraph(0);
    SetGraphDebug(0);
}

void func_80014254(void) {
    CdInit();
    StopCallback();
    PadStop();
    ResetGraph(3);
}

void func_8001428C(void) {
    func_80017C84(&D_8008E6AC);
    func_8005A96C(&D_801DED1C);
    D_8010304C.unk0 = 0x36DB8;
    D_8008EBC8.unk0 = 0x100;
    D_8008EBC4 = (s32 *)0x1F800000;
    D_80103040.unk8 = D_801E7D08;
    D_801DE738 = 0;
    D_8010304C.unk4 = 0;
    D_801DE734 = 0xC0C0C0C0;
    D_8008EBC8.unk4 = 0;
    D_80103040.unk0 = 0x4000;
    D_80103040.unk4 = 0;
    func_80063150();
    srand(0x17);
    VSyncCallback(func_800141DC);
    InitGeom();
}

void func_80014360(void) {
    func_8005AA24(&D_801DED1C);
    func_8005947C(&D_8008EBD0);
}

void func_80014398(void) {
#if VERSION_EU
    s32 i;

#endif
    D_801F851C = 0;
    D_801F8510 = D_801F8538;
    SetPolyF4(&D_80085400[0]);
    D_80085400[0].x0 = D_80085400[0].x2 = 0x16E;
    D_80085400[0].x1 = D_80085400[0].x3 = 0x176;
    D_80085400[0].y0 = D_80085400[0].y1 = 0xD5;
    D_80085400[0].y2 = D_80085400[0].y3 = 0xDD;
    SetPolyF4(&D_80085400[1]);
    D_80085400[1].x0 = D_80085400[1].x2 = 0x16C;
    D_80085400[1].x1 = D_80085400[1].x3 = 0x178;
    D_80085400[1].y0 = D_80085400[1].y1 = 0xD6;
    D_80085400[1].y2 = D_80085400[1].y3 = 0xDC;
    SetPolyF4(&D_80085400[2]);
    D_80085400[2].x0 = D_80085400[2].x2 = 0x16B;
    D_80085400[2].x1 = D_80085400[2].x3 = 0x179;
    D_80085400[2].y0 = D_80085400[2].y1 = 0xD7;
    D_80085400[2].y2 = D_80085400[2].y3 = 0xDB;
#if VERSION_EU
    for (i = 0; i < 3; i++) {
        D_80085400[i].y0 += 8;
        D_80085400[i].y1 += 8;
        D_80085400[i].y2 += 8;
        D_80085400[i].y3 += 8;
    }
#endif
    func_8001B1E8(&D_80085CE8);
}

/* Blinks the CD-wait squares every 30 frames: polled while a CD read
   waits (48A24); never gives up on it. */
s32 func_800144E8(void) {
    s32 i;

    if (D_801F8510 != 0) {
        if (D_801F8510 < D_801F8538) {
            D_801F8510 += 30;
            D_801F851C = D_801F851C == 0;
        }
        for (i = 0; i < 3; i++) {
            POLY_F4 *p = &D_80085400[i];
            s32 dim = 0x20;

            if (D_801F851C != 0) {
                D_80085400[i].r0 = 0xFF;
            } else {
                D_80085400[i].r0 = dim;
            }
            D_80085400[i].g0 = D_80085400[i].b0 = 0x20;
            DrawPrim(p);
        }
        DrawSync(0);
        func_8001B248(&D_80085CE8);
    }
    return 0;
}

void func_800145CC(void) {
    UnkStruct_800609B8 *form = func_8006213C(&D_801DF20C, 0x3E7);

    func_80060C00(form, 1);
    VSync(0);
    func_8001B2A8(&D_80085CE8);
    func_8001CABC(&D_80085CE8);
    func_8006078C(form);
    DrawOTag(D_80085CE8.unk88D8.unk4);
    VSync(0);
    if (D_801F8534 == 0) {
        DrawSync(0);
    }
    D_801F8534 = 0;
    func_8001B248(&D_80085CE8);
    func_80060624(form);
}

/* Takes words off the heap's top, NULL (and D_801DE738 set) when there
   isn't room: game/heap.h's heap_alloc_top counted in words, with one
   return (as 28D28's). */
static inline void *heap_alloc_top_words(UnkStruct_8010304C *heap, u32 words) {
    u32 *p;

    if ((u32) (heap->unk0 - heap->unk4) < words) {
        D_801DE738 = 1;
        p = NULL;
    } else {
        heap->unk0 -= words;
        p = &heap->unk8[heap->unk0];
    }
    return p;
}

/* Takes size bytes, in words, off the heap's top: heap_alloc_top through
   heap_alloc_top_words. */
static inline void *heap_alloc_top_bytes(UnkStruct_8010304C *heap, s32 size) {
    return heap_alloc_top_words(heap, (u32) (size + 3) >> 2);
}

/* Loads a TIM (a CD file, read into the heap's top) twice into VRAM, at
   y 0 and 240: both display buffers.  1 when it did. */
s32 func_80014688(char *name) {
    TIM_IMAGE tim;
    s32 loaded = 0;
    s32 size = func_80058244(&D_801F88F0, name);
    s32 mark;
    u32 *data;

    if (heap_free(&D_8010304C) >= size) {
        mark = heap_mark(&D_8010304C);
        data = heap_alloc_top_bytes(&D_8010304C, size);
        if (func_800583C4(&D_801F88F0, name, data) != 0) {
#if VERSION_EU
            func_8001BEEC(&D_80085CE8.unk0[0], 0, 0, 0);
#endif
            DrawSync(0);
            VSync(0);
            func_80059A14(&D_8008EBD0);
            if (OpenTIM(data) == 0) {
                ReadTIM(&tim);
                tim.prect->x = 0;
                tim.prect->y = NTSC_PAL(0, 8);
                loaded = 1;
                LoadImage(tim.prect, tim.paddr);
                DrawSync(0);
                VSync(0);
                func_80059A14(&D_8008EBD0);
                tim.prect->x = 0;
                tim.prect->y = NTSC_PAL(240, 264);
                LoadImage(tim.prect, tim.paddr);
                DrawSync(0);
                VSync(0);
                func_80059A14(&D_8008EBD0);
            }
        }
        D_8010304C.unk0 = mark;
    }
    return loaded;
}

INCLUDE_ASM("asm/nonmatchings/3370", func_8001482C);

INCLUDE_ASM("asm/nonmatchings/3370", func_80014A0C);

INCLUDE_ASM("asm/nonmatchings/3370", func_80014C30);

INCLUDE_ASM("asm/nonmatchings/3370", func_80014E70);

INCLUDE_ASM("asm/nonmatchings/3370", func_800150BC);

INCLUDE_ASM("asm/nonmatchings/3370", func_8001524C);

INCLUDE_ASM("asm/nonmatchings/3370", func_80015388);

INCLUDE_ASM("asm/nonmatchings/3370", main);

INCLUDE_ASM("asm/nonmatchings/3370", func_80016ED0);

INCLUDE_ASM("asm/nonmatchings/3370", func_800170CC);

void func_80017204(void) {
    StopCARD();
    EnterCriticalSection();
    DisableEvent(D_801F8A08);
    DisableEvent(D_801F8A0C);
    DisableEvent(D_801F8A10);
    DisableEvent(D_801F8A14);
    DisableEvent(D_801F8A18);
    DisableEvent(D_801F8A1C);
    DisableEvent(D_801F8A20);
    DisableEvent(D_801F8A24);
    CloseEvent(D_801F8A08);
    CloseEvent(D_801F8A0C);
    CloseEvent(D_801F8A10);
    CloseEvent(D_801F8A14);
    CloseEvent(D_801F8A18);
    CloseEvent(D_801F8A1C);
    CloseEvent(D_801F8A20);
    CloseEvent(D_801F8A24);
    ExitCriticalSection();
}

s32 func_800172F4(void) {
    return D_801F8AF0;
}

INCLUDE_ASM("asm/nonmatchings/3370", func_80017300);

/* The memory card's free blocks (of 15), or -1 without a card. */
#ifdef NON_MATCHING
/* 39 differing words (us 39, eu 39): the original keeps 7 in $s2 and the card's state in $v1 */
s32 func_80017500(void) {
    struct DIRENTRY dir;
    struct DIRENTRY *found;
    s32 used = 0;
    u8 tries;

    if (func_80017300() != 1) {
        return -1;
    }
    for (tries = 0; tries < 7; tries++) {
        if ((found = firstfile2(D_801F8520, &dir)) != NULL) {
            break;
        }
    }
    if (found != NULL) {
        do {
            used += dir.size >> 13;
        } while (nextfile(&dir) != NULL);
    }
    return 15 - used;
}
#else
INCLUDE_ASM("asm/nonmatchings/3370", func_80017500);
#endif

INCLUDE_ASM("asm/nonmatchings/3370", func_800175A8);

/* Lists the memory card's files (name: a pattern after "bu00:", or NULL)
   into dirs, 15 at most: how many, or -1 without a card. */
INCLUDE_ASM("asm/nonmatchings/3370", func_800175F0);

s32 func_800176E4(void) {
    if (func_8007987C(D_801F8528) == 1) {
        return 1;
    }
    return -1;
}

s32 func_80017720(void) {
    u8 buf[0x80];

    bzero(buf, sizeof(buf));
    func_80017964();
    _new_card();
    _card_read(0, 0, buf);
    if (func_800178A8() != 0) {
        return -1;
    }
    if (buf[0] == 'M' && buf[1] == 'C') {
        return 1;
    }
    return 2;
}

s32 func_800177A0(void) {
    while (1) {
        if (TestEvent(D_801F8A08) == 1) {
            func_80017850();
            return 0;
        }
        if (TestEvent(D_801F8A0C) == 1) {
            func_80017850();
            return 1;
        }
        if (TestEvent(D_801F8A10) == 1) {
            func_80017850();
            return 2;
        }
        if (TestEvent(D_801F8A14) == 1) {
            func_80017850();
            return 3;
        }
    }
}

void func_80017850(void) {
    UnDeliverEvent(0xF4000001, 0x0004);
    UnDeliverEvent(0xF4000001, 0x8000);
    UnDeliverEvent(0xF4000001, 0x0100);
    UnDeliverEvent(0xF4000001, 0x2000);
}

s32 func_800178A8(void) {
    while (1) {
        if (TestEvent(D_801F8A18) == 1) {
            return 0;
        }
        if (TestEvent(D_801F8A1C) == 1) {
            return 1;
        }
        if (TestEvent(D_801F8A20) == 1) {
            return 2;
        }
        if (TestEvent(D_801F8A24) == 1) {
            return 3;
        }
    }
}

void func_8001791C(void) {
    TestEvent(D_801F8A08);
    TestEvent(D_801F8A0C);
    TestEvent(D_801F8A10);
    TestEvent(D_801F8A14);
}

void func_80017964(void) {
    TestEvent(D_801F8A18);
    TestEvent(D_801F8A1C);
    TestEvent(D_801F8A20);
    TestEvent(D_801F8A24);
}

/* Reads a memory card file ("bu00:" + name) into buf, trying 7 times. */
INCLUDE_ASM("asm/nonmatchings/3370", func_800179AC);

/* An ASCII character's Shift-JIS code (full width), or 0 for one it has
   none for. */
s32 func_80017A8C(u8 c) {
    u8 run = 0;
    u8 punct = 0;

    if (c >= 0x20 && c < 0x30) {
        punct = 0x01;
    } else if (c >= '0' && c <= '9') {
    } else if (c >= 0x3A && c < 0x41) {
        punct = 0x0B;
    } else if (c >= 'A' && c <= 'Z') {
        run = 1;
    } else if (c >= 0x5B && c < 0x61) {
        punct = 0x25;
    } else if (c >= 'a' && c <= 'z') {
        run = 2;
    } else if (c >= 0x7B && c < 0x7F) {
        punct = 0x3F;
    } else {
        return 0;
    }
    if (punct == 0) {
        return D_80085C54[run].unk0 + c - D_80085C54[run].unk2;
    }
    return D_80085C60[(c - 0x1F) - punct];
}

/* A Shift-JIS code's ASCII character (func_80017A8C's other way), or a
   space. */
u8 func_80017B98(u32 code) {
    s32 i;
    u8 hi = code >> 8;
    u8 lo = code;

    if (hi == 0x81) {
        for (i = 0; i < 32; i++) {
            if (code == D_80085C60[i]) {
                return D_801F8530[i];
            }
        }
        return ' ';
    }
    if (hi == 0x82) {
        if (lo < 0x60) {
            return code + 0xE1;
        }
        if (lo < 0x81) {
            return code + 0xE1;
        }
        return code + 0xE0;
    }
    return ' ';
}

void func_80017C34(UnkStruct_80018284 *pad) {
    s32 i;

    pad->unk24 = 0x22;
    for (i = 0; i < 0x22; i++) {
        pad->unk28[i] = 0;
        pad->unkB0[i] = 0x60;
        pad->unk1C0[i] = 0xA0;
        pad->unk138[i] = 0xFF;
    }
    pad->unk248 = 0;
    pad->unk24C = 0;
    pad->unk250 = 0;
    pad->unk254 = 0;
}

void func_80017C84(UnkStruct_8008E6AC *pads) {
    pads->unk4 = 0;
    pads->unk0 = 0;
    pads->unk8 = 0;
    func_80017C34(&pads->unk68[0]);
    func_80017C34(&pads->unk68[1]);
    InitPAD(pads->unk68[0].unk0, pads->unk68[0].unk24, pads->unk68[1].unk0, pads->unk68[1].unk24);
    func_800181AC(pads);
    pads->unkC = 0;
    pads->unk10 = 0;
    pads->unk14 = 0;
    pads->unk18 = 0;
    pads->unk1C = 0;
}

s32 func_80017D0C(UnkStruct_8008E6AC *pads, s32 i) {
    u8 type = pads->unk68[i].unk0[1];

    if (type == 0x41) {
        return 0;
    }
    if (type == 0x53) {
        return 1;
    }
    if (type == 0x73) {
        return 2;
    }
    return type == 0 ? 3 : 0;
}

INCLUDE_ASM("asm/nonmatchings/3370", func_80017D6C);

INCLUDE_ASM("asm/nonmatchings/3370", func_80017EEC);

void func_800181AC(UnkStruct_8008E6AC *pads) {
    s32 i;

    for (i = 15; i >= 0; i--) {
        pads->unk20[i] = 0;
    }
    pads->unk60 = 0;
}

/* Looks the last buttons pressed up in a list of sequences, each its
   buttons, 0 and what it gives; the list ends with a 0.  -1: none. */
s32 func_800181CC(UnkStruct_8008E6AC *pads, s32 *seq) {
    s32 i = 0;

next:
    if (*seq == 0) {
        func_800181AC(pads);
        return seq[1];
    }
again:
    if (i < 16 && *seq == pads->unk20[i]) {
        i++;
        seq++;
        goto next;
    }
    i = 0;
    while (*seq != 0) {
        seq++;
    }
    seq += 2;
    if (*seq != 0) {
        goto again;
    }
    return -1;
}

s32 func_80018284(UnkStruct_8008E6AC *pads, s32 i, s32 byte) {
    return pads->unk68[i].unk0[byte];
}

#ifdef NON_MATCHING
/* 6 differing words (us 6, eu 6): the pad's byte is loaded after the four limits, not before */
s32 func_800182AC(UnkStruct_8008E6AC *pads, s32 i, s32 byte) {
    s32 v = pads->unk68[i].unk0[byte];
    s32 lo = pads->unk68[i].unk28[byte];
    s32 dlo = pads->unk68[i].unkB0[byte];
    s32 dhi = pads->unk68[i].unk1C0[byte];
    s32 hi = pads->unk68[i].unk138[byte];
    s32 below = lo - dlo;
    s32 above = hi - dhi;
    s32 r;

    if (below < -31 && above >= 32) {
        if (v < lo) {
            r = -0x1000;
        } else if (v < dlo) {
            r = ((dlo - v) << 12) / below;
        } else if (hi < v) {
            r = 0x1000;
        } else if (dhi < v) {
            r = ((v - dhi) << 12) / above;
        } else {
            r = 0;
        }
    } else {
        r = 0;
    }
    return r;
}
#else
INCLUDE_ASM("asm/nonmatchings/3370", func_800182AC);
#endif

void func_800183C0(UnkStruct_8008E6AC *pads, s32 i) {
    pads->unk68[i].unk28[6] = pads->unk68[i].unk0[6];
    pads->unk68[i].unk28[7] = pads->unk68[i].unk0[7];
}

void func_800183EC(UnkStruct_8008E6AC *pads, s32 i) {
    pads->unk68[i].unkB0[6] = pads->unk68[i].unk0[6] - 2;
    pads->unk68[i].unkB0[7] = pads->unk68[i].unk0[7] - 2;
}

void func_80018420(UnkStruct_8008E6AC *pads, s32 i) {
    pads->unk68[i].unk138[6] = pads->unk68[i].unk0[6];
    pads->unk68[i].unk138[7] = pads->unk68[i].unk0[7];
}

void func_8001844C(UnkStruct_8008E6AC *pads, s32 i) {
    pads->unk68[i].unk1C0[6] = pads->unk68[i].unk0[6] + 2;
    pads->unk68[i].unk1C0[7] = pads->unk68[i].unk0[7] + 2;
}

void func_80018480(UnkStruct_8008E6AC *pads, s32 i) {
    pads->unk68[i].unk28[4] = pads->unk68[i].unk0[4];
    pads->unk68[i].unk28[5] = pads->unk68[i].unk0[5];
}

void func_800184AC(UnkStruct_8008E6AC *pads, s32 i) {
    pads->unk68[i].unkB0[4] = pads->unk68[i].unk0[4] - 2;
    pads->unk68[i].unkB0[5] = pads->unk68[i].unk0[5] - 2;
}

void func_800184E0(UnkStruct_8008E6AC *pads, s32 i) {
    pads->unk68[i].unk138[4] = pads->unk68[i].unk0[4];
    pads->unk68[i].unk138[5] = pads->unk68[i].unk0[5];
}

void func_8001850C(UnkStruct_8008E6AC *pads, s32 i) {
    pads->unk68[i].unk1C0[4] = pads->unk68[i].unk0[4] + 2;
    pads->unk68[i].unk1C0[5] = pads->unk68[i].unk0[5] + 2;
}

void func_80018540(UnkStruct_8008E6AC *pads, s32 i) {
    s32 j;

    for (j = 0; j < 0x22; j++) {
        pads->unk68[i].unk28[j] = 0;
        pads->unk68[i].unkB0[j] = 0x60;
        pads->unk68[i].unk1C0[j] = 0xA0;
        pads->unk68[i].unk138[j] = 0xFF;
    }
}

void func_80018590(UnkStruct_8008E6AC *pads, s32 i) {
    s32 j = 0;
    s32 lo;
    s32 below;
    s32 dlo;
    s32 dhi;
    s32 above;

    while (1) {
        if (j >= 0x22) {
            break;
        }
        lo = pads->unk68[i].unk28[j];
        dlo = pads->unk68[i].unkB0[j];
        below = dlo - lo;
        dhi = pads->unk68[i].unk1C0[j];
        above = pads->unk68[i].unk138[j] - dhi;
        if (dhi + 2 < dlo) {
            pads->unk68[i].unkB0[j] = dhi - 4;
            pads->unk68[i].unk1C0[j] = dlo + 4;
        }
        if (below < 16 || above < 16) {
            pads->unk68[i].unk28[j] = 0;
            pads->unk68[i].unkB0[j] = 0x60;
            pads->unk68[i].unk1C0[j] = 0xA0;
            pads->unk68[i].unk138[j] = 0xFF;
        }
        j++;
    }
}
