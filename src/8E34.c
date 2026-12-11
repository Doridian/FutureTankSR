/* 8E34: the pads' directions and buttons as the menus read them, and the
   menus (include/8E34.h). */
#include "common.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "game/display.h"
#include "game/heap.h"
#include "game/level.h"
#include "game/globals.h"
#include "game/pad.h"
#include "1C4B8.h"
#include "259C4.h"
#include "28D28.h"
#include "3370.h"
#include "49BA0.h"
#include "4B16C.h"
#include "B9E8.h"
#include "8E34.h"

/* 8E34's .sbss (a common: the file reaches it through $gp) */
s32 D_801F8A4C; /* a level (the debug menus') */

/* 8E34's .bss (still asm): the Polygon Statistics menu */
extern UnkStruct_8001AED4 D_801F8AF8;
/* 8E34's .rdata (still asm) */
extern char D_8001067C[]; /* "Polygon Statistics" */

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

/* Polygon Statistics: the primitives drawn last frame, by kind */
#ifdef NON_MATCHING
/* 8 differing words (us 8, eu 8): each count is loaded after the items' pointer, the original the other way round (v0 and v1 swap) */
typedef struct UnkStruct_8008E640_8E34 {
    /* 0x0 */ s32 unk0;
} UnkStruct_8008E640_8E34;
extern UnkStruct_8008E640_8E34 D_8008E640_8E34 __asm__("D_8008E640"); /* POLY_GT3 */
extern UnkStruct_8008E640_8E34 D_8008E644_8E34 __asm__("D_8008E644"); /* POLY_GT4 */
extern UnkStruct_8008E640_8E34 D_8008E648_8E34 __asm__("D_8008E648"); /* POLY_FT3 */
extern UnkStruct_8008E640_8E34 D_8008E64C_8E34 __asm__("D_8008E64C"); /* POLY_FT4 */
extern UnkStruct_8008E640_8E34 D_8008E650_8E34 __asm__("D_8008E650"); /* POLY_G3 */
extern UnkStruct_8008E640_8E34 D_8008E654_8E34 __asm__("D_8008E654"); /* POLY_G4 */
extern UnkStruct_8008E640_8E34 D_8008E658_8E34 __asm__("D_8008E658"); /* POLY_F3 */
extern UnkStruct_8008E640_8E34 D_8008E65C_8E34 __asm__("D_8008E65C"); /* POLY_F4 */
void func_800190FC(void) {
    D_801F8AF8.unk4[0].unk14 = D_8008E644_8E34.unk0;
    D_801F8AF8.unk4[1].unk14 = D_8008E640_8E34.unk0;
    D_801F8AF8.unk4[2].unk14 = D_8008E654_8E34.unk0;
    D_801F8AF8.unk4[3].unk14 = D_8008E650_8E34.unk0;
    D_801F8AF8.unk4[4].unk14 = D_8008E64C_8E34.unk0;
    D_801F8AF8.unk4[5].unk14 = D_8008E648_8E34.unk0;
    D_801F8AF8.unk4[6].unk14 = D_8008E65C_8E34.unk0;
    D_801F8AF8.unk4[7].unk14 = D_8008E658_8E34.unk0;
    D_801F8AF8.unk4[8].unk14 = D_8008E640_8E34.unk0 + D_8008E644_8E34.unk0 + D_8008E648_8E34.unk0 + D_8008E64C_8E34.unk0 +
                               D_8008E650_8E34.unk0 + D_8008E654_8E34.unk0 + D_8008E658_8E34.unk0 + D_8008E65C_8E34.unk0;
}
#else
INCLUDE_ASM("asm/nonmatchings/8E34", func_800190FC);
#endif

#ifdef NON_MATCHING
/* 0 differing words (us 0, eu 0): its jump table is 8E34's .rdata, still asm */
s32 func_80019228(s32 *seq, s32 *level) {
    s32 state;
    s32 code;
    s32 i;

    if (!func_8002BCFC(&D_800D62E0)) {
        return 0;
    }
    state = D_801F8544;
    code = func_800181CC(&D_8008E6AC, seq);
    if (code != -1) {
        func_8005A1CC(&D_8008EBD0, 0x1F, 0xFF, 0xFF);
        switch (code) {
        case 1:
            if (++D_801F863C >= 3) {
                D_801F863C = 0;
            }
            break;
        case 2:
            D_801F8568 = !D_801F8568;
            func_8005A1CC(&D_8008EBD0, 0x13, 0xFF, 0xFF);
            break;
        case 3:
            D_801F8550 = !D_801F8550;
            break;
        case 4:
            D_801F8554 = !D_801F8554;
            break;
        case 5:
            D_801F8570 = 1;
            D_801F8544 = 4;
            break;
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
            D_801F8544 = 8;
            *level = code - 9;
            break;
        case 20:
            D_801F8544 = 5;
            break;
        case 30:
            for (i = 0; i < 16; i++) {
                if (D_801014A4.unk278[i] == 0) {
                    D_801014A4.unk278[i] = 1;
                    break;
                }
            }
            break;
        case 31:
            for (i = 0; i < 16; i++) {
                D_801014A4.unk278[i] = 1;
            }
            break;
        }
    }
    return state != D_801F8544;
}
#else
INCLUDE_ASM("asm/nonmatchings/8E34", func_80019228);
#endif

/* The cheat codes (D_80090A68's sequences) */
s32 func_8001944C(s32 *level) {
    return func_80019228(D_80090A68, level);
}

s32 func_80019478(s32 *level) {
    return func_80019228(D_80090B3C, level);
}

void func_800194A4(void) {
    D_801F8AF8.unk8 = D_8001067C;
    D_801F8AF8.unk4 = D_80090558;
    D_801F8AF8.unk0 = 0;
    D_801F8AF8.unkC = 1;
}

/* Empty: func_800194E8 calls it for each level's menus, with whether the
   level's files are missing, the menu's title and the level. */
void func_800194E0(s32 missing, s32 arg1, char *title, s32 level, s32 arg4, s32 players) {
}

INCLUDE_ASM("asm/nonmatchings/8E34", func_800194E8);

INCLUDE_ASM("asm/nonmatchings/8E34", func_80019D30);

#ifdef NON_MATCHING
/* 124 differing words (us 124, eu 124): the loop keeps &D_801F8AF8 in a register the original doesn't use, and each list's first value is stored through the list's address in a register, the original's by its symbol */
void func_8001A0E4(s32 *level) {
    while (1) {
        if (D_801F8544 == 13 || D_801F8544 == 14 || D_801F8544 == 8 || D_801F8544 == 9) {
            break;
        }
        switch (D_801F8544) {
        case 25:
        case 26:
            func_80019D30(level);
            break;
        case 31:
            D_801F8544 = func_8001B130(&D_801F8AF8, 0);
            break;
        case 27:
            while (D_801F8544 == 27) {
                func_8002C340();
            }
            D_801F8544 = 26;
            break;
        case 32: {
            UnkStruct_8001AED4 menu;

            D_800906C0[0].unk14 = 0x36DB8 * 4;
            menu.unk8 = "Memory Usage";
            menu.unk4 = D_800906C0;
            menu.unk0 = 0;
            menu.unkC = 1;
            D_800906C0[1].unk14 = (0x36DB8 - D_8010304C.unk0) * 4;
            D_800906C0[4].unk14 = D_801F85E8 * 4;
            D_800906C0[2].unk14 = D_8010304C.unk4 * 4;
            D_800906C0[6].unk14 = D_801F8618 * 4;
            D_800906C0[5].unk14 = D_801F85EC * 4;
            D_800906C0[7].unk14 = D_801F8630 * 4;
            D_800906C0[8].unk14 = D_801F8634 * 4;
            D_800906C0[10].unk14 = (0x36DB8 - (D_801F861C + D_801F8630)) * 4;
            D_800906C0[9].unk14 = D_801F8628 * 4;
            D_801F8544 = func_8001B130(&menu, 0);
            break;
        }
        case 33: {
            UnkStruct_8001AED4 menu;

            menu.unk8 = "Level Breakdown";
            menu.unkC = 1;
            menu.unk4 = D_80090870;
            menu.unk0 = 0;
            D_80090870[0].unk14 = D_801F8618 * 4;
            D_80090870[1].unk14 = D_801F85F0 * 4;
            D_80090870[2].unk14 = D_801F85F4 * 4;
            D_80090870[3].unk14 = D_801F85F8 * 4;
            D_80090870[4].unk14 = D_801F85FC * 4;
            D_80090870[5].unk14 = D_801F8600 * 4;
            D_80090870[6].unk14 = D_801F8604 * 4;
            D_80090870[7].unk14 = D_801F8608 * 4;
            D_80090870[8].unk14 = D_801F860C * 4;
            D_80090870[9].unk14 = D_801F8610 * 4;
            D_80090870[10].unk14 = D_801F8614 * 4;
            D_80090870[11].unk14 = D_801F8620 * 4;
            D_80090870[12].unk14 = D_801F8624 * 4;
            D_80090870[13].unk14 = D_801F862C * 4;
            D_801F8544 = func_8001B130(&menu, 0);
            break;
        }
        case 28:
        case 29:
            func_8002C31C();
            D_801F8544 = 26;
            break;
        case 46:
            func_8002C338();
            D_801F8544 = 26;
            break;
        case 37:
            func_8002C330(&D_800D8DE8);
            D_801F8544 = 26;
            break;
        case 34:
            func_800351C4(D_801F8A4C, D_801F8584, D_801F8578);
            *level = D_801F8A4C;
            D_801F8544 = 8;
            break;
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/8E34", func_8001A0E4);
#endif

/* An item's value down: by its step to its least, or round. */
void func_8001A460(UnkStruct_8001A460 *item, s32 sound) {
    if (item->unk4 == 0 && item->unk14 > item->unk18) {
        item->unk14 -= item->unk20;
        if (item->unk14 < item->unk18) {
            item->unk14 = item->unk18;
        }
        if (sound) {
            func_8005A1CC(&D_8008EBD0, 0x1D, 0xFF, 0xFF);
        }
    }
    if (item->unk4 == 1) {
        item->unk14--;
        if (item->unk14 < item->unk18) {
            item->unk14 = item->unk1C;
        }
        if (sound) {
            func_8005A1CC(&D_8008EBD0, 0x1D, 0xFF, 0xFF);
        }
    }
}

/* An item's value up: by its step to its most, or round. */
void func_8001A544(UnkStruct_8001A460 *item, s32 sound) {
    if (item->unk4 == 0 && item->unk14 < item->unk1C) {
        item->unk14 += item->unk20;
        if (item->unk14 > item->unk1C) {
            item->unk14 = item->unk1C;
        }
        if (sound) {
            func_8005A1CC(&D_8008EBD0, 0x1D, 0xFF, 0xFF);
        }
    }
    if (item->unk4 == 1) {
        item->unk14++;
        if (item->unk14 > item->unk1C) {
            item->unk14 = item->unk18;
        }
        if (sound) {
            func_8005A1CC(&D_8008EBD0, 0x1D, 0xFF, 0xFF);
        }
    }
}

void func_8001A624(UnkStruct_8001AED4 *menu) {
    menu->unk5C = 0x14;
    menu->unk60 = 4;
    menu->unk4C = 0;
    menu->unk50 = 0;
    menu->unk54 = 0;
    menu->unk58 = 0;
    menu->unk64 = 0x10;
    menu->unk68 = 0;
    menu->unk3C = D_801F8538;
    menu->unk40 = D_801F8538;
    menu->unk44 = D_801F8538;
    menu->unk48 = D_801F8538;
    func_80062DA0(&menu->unk10, 0);
}

s32 func_8001A68C(UnkStruct_8001AED4 *menu, s32 i) {
    s32 chosen = 0;

    if (pressed(&D_8008E6AC, i, 0x100) || pressed(&D_8008E6AC, i, 0x800) || pressed(&D_8008E6AC, i, 0x40)) {
        chosen = 1;
    }
    if (chosen && menu->unk4[menu->unk0].unk0 == 0) {
        if (menu->unkC != 0) {
            func_8005A1CC(&D_8008EBD0, 0x1B, 0xFF, 0xFF);
        }
        return menu->unk4[menu->unk0].unk10;
    }

    if (func_800189AC(&D_8008E6AC, i)) {
        if (menu->unk0 > 0) {
            if (menu->unkC != 0) {
                func_8005A1CC(&D_8008EBD0, 0x1C, 0xFF, 0xFF);
            }
            while (menu->unk0 > 0) {
                menu->unk0--;
                if (menu->unk4[menu->unk0].unk0 != 1) {
                    break;
                }
            }
        }
        menu->unk54 = 0;
    } else if (func_80018634(&D_8008E6AC, i)) {
        if (menu->unk54 != 0) {
            if (D_801F8538 - menu->unk44 > menu->unk5C && D_801F8538 % menu->unk60 == 0 && menu->unk0 > 0) {
                if (menu->unkC != 0) {
                    func_8005A1CC(&D_8008EBD0, 0x1C, 0xFF, 0xFF);
                }
                if (menu->unk0 > 0) {
                    do {
                        menu->unk0--;
                    } while (menu->unk4[menu->unk0].unk0 == 1 && menu->unk0 > 0);
                }
            }
        } else {
            menu->unk54 = 1;
            menu->unk44 = D_801F8538;
        }
    } else {
        menu->unk54 = 0;
    }

    if (func_80018B1C(&D_8008E6AC, i)) {
        menu->unk0++;
        while (menu->unk4[menu->unk0].unk0 == 1) {
            menu->unk0++;
        }
        if (menu->unk4[menu->unk0].unk8 == NULL) {
            menu->unk0--;
        } else if (menu->unkC != 0) {
            func_8005A1CC(&D_8008EBD0, 0x1C, 0xFF, 0xFF);
        }
        menu->unk58 = 0;
    } else if (func_80018710(&D_8008E6AC, i)) {
        if (menu->unk58 != 0) {
            if (D_801F8538 - menu->unk48 > menu->unk5C && D_801F8538 % menu->unk60 == 0) {
                menu->unk0++;
                while (menu->unk4[menu->unk0].unk0 == 1) {
                    menu->unk0++;
                }
                if (menu->unk4[menu->unk0].unk8 == NULL) {
                    menu->unk0--;
                } else if (menu->unkC != 0) {
                    func_8005A1CC(&D_8008EBD0, 0x1C, 0xFF, 0xFF);
                }
            }
        } else {
            menu->unk58 = 1;
            menu->unk48 = D_801F8538;
        }
    } else {
        menu->unk58 = 0;
    }

    if (func_80018C8C(&D_8008E6AC, i)) {
        func_8001A460(&menu->unk4[menu->unk0], menu->unkC);
        menu->unk4C = 0;
    } else if (func_800187F0(&D_8008E6AC, i)) {
        if (menu->unk4C != 0) {
            if ((D_801F8538 - menu->unk3C > menu->unk5C && D_801F8538 % menu->unk60 == 0) || menu->unk68 > menu->unk64) {
                func_8001A460(&menu->unk4[menu->unk0], menu->unk68 <= menu->unk64 && menu->unkC != 0);
                menu->unk68++;
            }
        } else {
            menu->unk4C = 1;
            menu->unk68 = 0;
            menu->unk3C = D_801F8538;
        }
    } else {
        menu->unk4C = 0;
    }

    if (func_80018DFC(&D_8008E6AC, i)) {
        func_8001A544(&menu->unk4[menu->unk0], menu->unkC);
        menu->unk50 = 0;
    } else if (func_800188CC(&D_8008E6AC, i)) {
        if (menu->unk50 != 0) {
            if ((D_801F8538 - menu->unk40 > menu->unk5C && D_801F8538 % menu->unk60 == 0) || menu->unk68 > menu->unk64) {
                func_8001A544(&menu->unk4[menu->unk0], menu->unk68 <= menu->unk64 && menu->unkC != 0);
                menu->unk68++;
            }
        } else {
            menu->unk50 = 1;
            menu->unk68 = 0;
            menu->unk40 = D_801F8538;
        }
    } else {
        menu->unk50 = 0;
    }
    return -1;
}

/* Draws a menu: its title at y (unless y has bit 15), then its items, the
   one at the cursor in red. */
#ifdef NON_MATCHING
/* 120 differing words (us 120, eu 120): the original keeps the colours 0xFF, 0x40 and 0x80 in registers through the loop, and recomputes the text's address */
void func_8001AED4(UnkStruct_8001AED4 *menu, s16 y) {
    char buf[16];
    s32 i;

    menu->unk10.unk28 = &D_80085CD0;
    menu->unk10.unk4 = 2;
    menu->unk10.unk6 = 1;
    menu->unk10.unk10 = 200;
    menu->unk10.unk12 = 200;
    menu->unk10.unk14 = 200;
    menu->unk10.unk0 = 0x20;
    menu->unk10.unkC = 0x20;
    menu->unk10.unk8 = 0;
    if (y >= 0) {
        menu->unk10.unk2 = y;
        menu->unk10.unkE = y;
    }
    func_800628CC(&menu->unk10, menu->unk8, -1, -1);
    func_800625FC(&menu->unk10);
    menu->unk10.unk0 = 0x40;
    menu->unk10.unkC = 0x40;
    i = 0;
    while (1) {
        if (menu->unk4[i].unk8 == NULL) {
            break;
        }
        if (i == menu->unk0) {
            menu->unk10.unk10 = 0xFF;
            menu->unk10.unk12 = 0x40;
            menu->unk10.unk14 = 0x40;
        } else {
            menu->unk10.unk10 = 0xFF;
            menu->unk10.unk12 = 0x80;
            menu->unk10.unk14 = 0x80;
        }
        menu->unk10.unk28 = &D_80085CC4;
        menu->unk10.unk4 = 2;
        menu->unk10.unk6 = 1;
        menu->unk10.unk8 = 0;
        func_800628CC(&menu->unk10, menu->unk4[i].unk8, -1, -1);
        menu->unk10.unk4 = 1;
        menu->unk10.unk6 = 1;
        menu->unk10.unk8 = 0;
        switch (menu->unk4[i].unk4) {
        case 0:
            func_8005C6CC(menu->unk4[i].unk14, buf);
            func_800628CC(&menu->unk10, buf, -1, -1);
            break;
        case 1:
            func_800628CC(&menu->unk10, menu->unk4[i].unkC[menu->unk4[i].unk14], -1, -1);
            break;
        }
        func_800625FC(&menu->unk10);
        i++;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/8E34", func_8001AED4);
#endif

/* Shows the frame drawn. */
void func_8001B0CC(UnkStruct_8001AED4 *menu) {
    VSync(0);
    if (D_801F8534 == 0) {
        DrawSync(0);
    }
    func_8001B248(&D_80085CE8);
    D_801F8534 = 0;
    DrawOTag(D_80085CE8.unk88D8.unk4);
}

/* Runs a menu with pad i until an item is chosen: what it gives. */
s32 func_8001B130(UnkStruct_8001AED4 *menu, s32 i) {
    s32 r;

    func_8001A624(menu);
    func_80012B70();
    if (menu->unkC != 0) {
        func_8005A1CC(&D_8008EBD0, 0x1A, 0xFF, 0xFF);
    }
    do {
        func_8001B2A8(&D_80085CE8);
        func_8001CABC(&D_80085CE8);
        func_8001AED4(menu, 0x20);
        func_8001B0CC(menu);
        func_80017EEC(&D_8008E6AC);
    } while ((r = func_8001A68C(menu, i)) < 0);
    return r;
}
