/* 3370: the game's first object (include/3370.h). */
#include "common.h"
#include "psyq/libapi.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "48A24.h"
#include "3370.h"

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

/* .sdata, defined elsewhere (reached with lui); 3370's own (0x801F8510-
   0x801F8533) is still asm: what reaches it is too */
extern s32 D_801F8534; /* 1: the frame was drawn already */
extern char D_801F8528[]; /* "bu00:" */

/* the BIOS's format() (libapi; not named yet, after LIBCARD's FORMAT.OBJ) */
s32 func_8007987C(char *device);

void func_80017850(void);

INCLUDE_ASM("asm/nonmatchings/3370", func_80012B70);

INCLUDE_ASM("asm/nonmatchings/3370", func_80012BE8);

INCLUDE_ASM("asm/nonmatchings/3370", func_80012C20);

INCLUDE_ASM("asm/nonmatchings/3370", func_80012C48);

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

INCLUDE_ASM("asm/nonmatchings/3370", func_8001428C);

INCLUDE_ASM("asm/nonmatchings/3370", func_80014360);

INCLUDE_ASM("asm/nonmatchings/3370", func_80014398);

/* While a CD read waits: blinks the three squares every 30 frames. */
INCLUDE_ASM("asm/nonmatchings/3370", func_800144E8);

INCLUDE_ASM("asm/nonmatchings/3370", func_800145CC);

INCLUDE_ASM("asm/nonmatchings/3370", func_80014688);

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

INCLUDE_ASM("asm/nonmatchings/3370", func_80017204);

s32 func_800172F4(void) {
    return D_801F8AF0;
}

INCLUDE_ASM("asm/nonmatchings/3370", func_80017300);

/* The memory card's free blocks (of 15), or -1 without a card. */
INCLUDE_ASM("asm/nonmatchings/3370", func_80017500);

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

INCLUDE_ASM("asm/nonmatchings/3370", func_80017720);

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

INCLUDE_ASM("asm/nonmatchings/3370", func_80017A8C);

INCLUDE_ASM("asm/nonmatchings/3370", func_80017B98);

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
