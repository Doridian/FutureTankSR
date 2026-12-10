/* 8E34: the pads' directions and buttons as the menus read them, and the
   menus (include/8E34.h). */
#include "common.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "game/display.h"
#include "game/globals.h"
#include "game/pad.h"
#include "3370.h"
#include "49BA0.h"
#include "4B16C.h"
#include "B9E8.h"
#include "8E34.h"

/* The pads' buttons by Psy-Q's bits (16 a pad): 0x1000 up, 0x4000 down,
   0x8000 left, 0x2000 right, 0x40 cross, 0x800 start, 0x10 triangle.  An
   analog pad (func_80017D0C 1 or 2) gives the directions by its axes,
   bytes 5 and 7 (up and down) and 4 and 6 (left and right) of its buffer. */

static inline s32 is_analog(UnkStruct_8008E6AC *pads, s32 i) {
    s32 analog = 0;

    if (func_80017D0C(pads, i) == 1 || func_80017D0C(pads, i) == 2) {
        analog = 1;
    }
    return analog;
}

static inline s32 held(UnkStruct_8008E6AC *pads, s32 i, s32 button) {
    s32 down = pads->unk0;

    return down & (button << (i * 16));
}

/* a button pressed since the last frame (pads->unk4: the buttons seen down) */
static inline s32 pressed(UnkStruct_8008E6AC *pads, s32 i, s32 button) {
    s32 down = pads->unk0;
    s32 mask = button << (i * 16);

    if (down & mask) {
        pads->unk64 = pads->unk4;
        pads->unk4 |= mask;
        if (!(pads->unk64 & mask)) {
            return 1;
        }
    } else {
        pads->unk4 &= ~mask;
    }
    return 0;
}

s32 func_80018634(UnkStruct_8008E6AC *pads, s32 i) {
    if (pads->unk68[i].unk0[0] != 0) {
        return 0;
    }
    if (is_analog(pads, i)) {
        return func_800182AC(pads, i, 5) + func_800182AC(pads, i, 7) < -0x800;
    }
    return held(pads, i, 0x1000);
}

s32 func_80018710(UnkStruct_8008E6AC *pads, s32 i) {
    if (pads->unk68[i].unk0[0] != 0) {
        return 0;
    }
    if (is_analog(pads, i)) {
        return func_800182AC(pads, i, 5) + func_800182AC(pads, i, 7) > 0x800;
    }
    return held(pads, i, 0x4000);
}

s32 func_800187F0(UnkStruct_8008E6AC *pads, s32 i) {
    if (pads->unk68[i].unk0[0] != 0) {
        return 0;
    }
    if (is_analog(pads, i)) {
        return func_800182AC(pads, i, 4) + func_800182AC(pads, i, 6) < -0x800;
    }
    return held(pads, i, 0x8000);
}

s32 func_800188CC(UnkStruct_8008E6AC *pads, s32 i) {
    if (pads->unk68[i].unk0[0] != 0) {
        return 0;
    }
    if (is_analog(pads, i)) {
        return func_800182AC(pads, i, 4) + func_800182AC(pads, i, 6) > 0x800;
    }
    return held(pads, i, 0x2000);
}

s32 func_800189AC(UnkStruct_8008E6AC *pads, s32 i) {
    if (pads->unk68[i].unk0[0] != 0) {
        return 0;
    }
    if (is_analog(pads, i)) {
        if (func_800182AC(pads, i, 5) + func_800182AC(pads, i, 7) < -0x800) {
            s32 was = pads->unk68[i].unk24C;
            pads->unk68[i].unk24C = 1;
            return was == 0;
        }
        pads->unk68[i].unk24C = 0;
        return 0;
    }
    return pressed(pads, i, 0x1000);
}

s32 func_80018B1C(UnkStruct_8008E6AC *pads, s32 i) {
    if (pads->unk68[i].unk0[0] != 0) {
        return 0;
    }
    if (is_analog(pads, i)) {
        if (func_800182AC(pads, i, 5) + func_800182AC(pads, i, 7) > 0x800) {
            s32 was = pads->unk68[i].unk248;
            pads->unk68[i].unk248 = 1;
            return was == 0;
        }
        pads->unk68[i].unk248 = 0;
        return 0;
    }
    return pressed(pads, i, 0x4000);
}

s32 func_80018C8C(UnkStruct_8008E6AC *pads, s32 i) {
    if (pads->unk68[i].unk0[0] != 0) {
        return 0;
    }
    if (is_analog(pads, i)) {
        if (func_800182AC(pads, i, 4) + func_800182AC(pads, i, 6) < -0x800) {
            s32 was = pads->unk68[i].unk250;
            pads->unk68[i].unk250 = 1;
            return was == 0;
        }
        pads->unk68[i].unk250 = 0;
        return 0;
    }
    return pressed(pads, i, 0x8000);
}

s32 func_80018DFC(UnkStruct_8008E6AC *pads, s32 i) {
    if (pads->unk68[i].unk0[0] != 0) {
        return 0;
    }
    if (is_analog(pads, i)) {
        if (func_800182AC(pads, i, 4) + func_800182AC(pads, i, 6) > 0x800) {
            s32 was = pads->unk68[i].unk254;
            pads->unk68[i].unk254 = 1;
            return was == 0;
        }
        pads->unk68[i].unk254 = 0;
        return 0;
    }
    return pressed(pads, i, 0x2000);
}

s32 func_80018F6C(UnkStruct_8008E6AC *pads, s32 i) {
    s32 r;

    if (pads->unk68[i].unk0[0] != 0) {
        return 0;
    }
    r = 0;
    if (pressed(pads, i, 0x40) || pressed(pads, i, 0x800)) {
        r = 1;
    }
    return r;
}

s32 func_8001906C(UnkStruct_8008E6AC *pads, s32 i) {
    if (pads->unk68[i].unk0[0] != 0) {
        return 0;
    }
    return pressed(pads, i, 0x10);
}

INCLUDE_ASM("asm/nonmatchings/8E34", func_800190FC);

INCLUDE_ASM("asm/nonmatchings/8E34", func_80019228);

INCLUDE_ASM("asm/nonmatchings/8E34", func_8001944C);

INCLUDE_ASM("asm/nonmatchings/8E34", func_80019478);

INCLUDE_ASM("asm/nonmatchings/8E34", func_800194A4);

INCLUDE_ASM("asm/nonmatchings/8E34", func_800194E0);

INCLUDE_ASM("asm/nonmatchings/8E34", func_800194E8);

INCLUDE_ASM("asm/nonmatchings/8E34", func_80019D30);

INCLUDE_ASM("asm/nonmatchings/8E34", func_8001A0E4);

INCLUDE_ASM("asm/nonmatchings/8E34", func_8001A460);

INCLUDE_ASM("asm/nonmatchings/8E34", func_8001A544);

INCLUDE_ASM("asm/nonmatchings/8E34", func_8001A624);

INCLUDE_ASM("asm/nonmatchings/8E34", func_8001A68C);

INCLUDE_ASM("asm/nonmatchings/8E34", func_8001AED4);

INCLUDE_ASM("asm/nonmatchings/8E34", func_8001B0CC);

INCLUDE_ASM("asm/nonmatchings/8E34", func_8001B130);
