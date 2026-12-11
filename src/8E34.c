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
#include "1F950.h"
#include "D924.h"
#include "8E34.h"

/* 8E34's .sbss (a common: the file reaches it through $gp) */
s32 D_801F8A4C; /* a level (the debug menus') */

/* 8E34's .sdata (a common for now: the file reaches it through $gp):
   the debug menu's title, "SteelReign 1.4" */
char *D_801F8658;

/* D_8008EBD0.unkBC (the disc's tracks), which 8E34 reaches as a symbol of
   its own */
extern s16 D_8008EC8C;
/* the primitives drawn last frame, by kind (.data, the 3370 piece) */
extern volatile s32 D_8008E640; /* POLY_GT3 */
extern volatile s32 D_8008E644; /* POLY_GT4 */
extern volatile s32 D_8008E648; /* POLY_FT3 */
extern volatile s32 D_8008E64C; /* POLY_FT4 */
extern volatile s32 D_8008E650; /* POLY_G3 */
extern volatile s32 D_8008E654; /* POLY_G4 */
extern volatile s32 D_8008E658; /* POLY_F3 */
extern volatile s32 D_8008E65C; /* POLY_F4 */
/* D_800D8DE8.unkC (the heap's bottom when the level started loading), the
   same way; the heap's bottom, D_80103050, is include/1F950.h's */
extern s32 D_800D8DF4;
/* the Memory Usage and Level Breakdown menus' first values (D_800906C0[0].unk14,
   D_80090870[0].unk14), which func_8001A0E4 reaches as symbols of their own */
extern s32 D_800906D4;
extern s32 D_80090884;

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
void func_800190FC(void) {
    s32 n;

    n = D_8008E644;
    D_801F8AF8.unk4[0].unk14 = n;
    n = D_8008E640;
    D_801F8AF8.unk4[1].unk14 = n;
    n = D_8008E654;
    D_801F8AF8.unk4[2].unk14 = n;
    n = D_8008E650;
    D_801F8AF8.unk4[3].unk14 = n;
    n = D_8008E64C;
    D_801F8AF8.unk4[4].unk14 = n;
    n = D_8008E648;
    D_801F8AF8.unk4[5].unk14 = n;
    n = D_8008E65C;
    D_801F8AF8.unk4[6].unk14 = n;
    n = D_8008E658;
    D_801F8AF8.unk4[7].unk14 = n;
    D_801F8AF8.unk4[8].unk14 = D_8008E640 + D_8008E644 + D_8008E648 + D_8008E64C + D_8008E650 + D_8008E654 +
                               D_8008E658 + D_8008E65C;
}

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

/* The debug menu before a game (D_8008FF44's items: "Super Shields: ",
   "Split Screen: ", "Super Tank: ", "Test Sound", "Show Vehicles",
   "Compile: ", "Load Level: ", "Build All", "Test Movie: ", "Return"), until
   one starts the game (D_801F8544 7, 8 or 9); the sound test (D_800900D0's
   items: "XA Sound: ", "VAB Sound: ", "Loop Sound: ", "CD Track: ", their
   volumes, "Silence", "Reset", "Quit"); and "Build All": every level's
   menus and files in turn (func_800194E0). */
#ifdef NON_MATCHING
/* 0 differing words (us 0, eu 0): its jump tables are 8E34's .rdata, still asm */
void func_800194E8(s32 *level) {
    UnkStruct_8001AED4 menu;
    UnkStruct_8001AED4 sounds;
    s32 movie = 0;
    s32 i;
    s32 j;
    s32 missing;

    if (*level <= 0) {
        *level = 1;
    } else if (*level >= 12) {
        *level = 11;
    }
    D_801F8A4C = 1;
    while (1) {
        UnkStruct_8001A460 *items = D_8008FF44;

        if (D_801F8544 == 7 || D_801F8544 == 8 || D_801F8544 == 9) {
            break;
        }
        func_80059A14(&D_8008EBD0);
        switch (D_801F8544) {
        case 25:
        case 26:
            menu.unk8 = D_801F8658;
            menu.unk4 = items;
            menu.unk0 = 0;
            menu.unkC = 1;
            items[1].unk14 = 0;
            items[0].unk14 = D_801F8554;
            items[2].unk14 = D_801F8550;
            items[5].unk14 = D_801F8A4C;
            items[6].unk14 = *level;
            items[8].unk14 = movie;
            D_801F8544 = func_8001B130(&menu, 0);
            D_801F8554 = menu.unk4[0].unk14;
            D_801F8550 = menu.unk4[2].unk14;
            D_801F8A4C = menu.unk4[5].unk14;
            *level = menu.unk4[6].unk14;
            movie = menu.unk4[8].unk14;
            break;
        case 45:
            D_801F8580 = -1;
            D_80103050 = D_800D8DF4;
            func_80012C48(movie);
            D_801F8544 = 7;
            break;
        case 38: {
            s32 xa = 0;
            s32 vab = 0;
            s32 track = 0;
            s32 loopsfx = 0;
            s32 loopvol = 0x7F;
            s32 xavol;
            s32 vabvol;

            sounds.unk8 = "Test Sounds";
            sounds.unk4 = D_800900D0;
            sounds.unk0 = 0;
            sounds.unkC = 0;
            while (1) {
                if (D_801F8544 == 48) {
                    break;
                }
                sounds.unk4[0].unk14 = xa;
                sounds.unk4[1].unk14 = vab;
                sounds.unk4[2].unk14 = loopsfx;
                D_800900D0[3].unk1C = D_8008EC8C;
                sounds.unk4[3].unk14 = track;
                xavol = D_8008EBD0.unk6;
                sounds.unk4[4].unk14 = xavol;
                vabvol = D_8008EBD0.unk2;
                sounds.unk4[5].unk14 = vabvol;
                sounds.unk4[6].unk14 = loopvol;
                D_801F8544 = func_8001B130(&sounds, 0);
                xa = sounds.unk4[0].unk14;
                vab = sounds.unk4[1].unk14;
                loopsfx = sounds.unk4[2].unk14;
                track = sounds.unk4[3].unk14;
                D_8008EBD0.unk6 = sounds.unk4[4].unk14;
                D_8008EBD0.unk2 = sounds.unk4[5].unk14;
                loopvol = sounds.unk4[6].unk14;
                func_800599B0(&D_8008EBD0);
                switch (D_801F8544) {
                case 42:
                    func_80059D40(&D_8008EBD0, track, 1, 1);
                    break;
                case 39:
                    func_8005A408(&D_8008EBD0);
                    func_8005A500(&D_8008EBD0, xa, 1);
                    func_8005A458(&D_8008EBD0, 1, 0x1E0);
                    func_8005A438(&D_8008EBD0);
                    break;
                case 40:
                    func_8005A1CC(&D_8008EBD0, vab, 0xFF, 0xFF);
                    break;
                case 41:
                    func_8005A280(&D_8008EBD0, loopsfx, loopvol);
                    break;
                case 43:
                    func_80059F64(&D_8008EBD0);
                    func_80059E24(&D_8008EBD0);
                    break;
                case 44:
                    func_80059F64(&D_8008EBD0);
                    func_80059E24(&D_8008EBD0);
                    func_8005A438(&D_8008EBD0);
                    break;
                }
            }
            D_801F8544 = 25;
        }
            /* fallthrough */
        case 27:
            while (D_801F8544 == 27) {
                func_8002C340();
            }
            D_801F8544 = 25;
            break;
        case 34:
            if (func_800351C4(D_801F8A4C, D_801F8584, D_801F8578)) {
                D_801F8544 = 8;
                *level = D_801F8A4C;
                break;
            }
            D_801F8544 = 25;
            break;
        case 35:
            D_801F8584 = 0;
            D_801F8558 = 0;
            func_800194E0(!func_80062424(&D_801DF20C, 0), 0, "LEVEL 0 MENU", 0, D_801F8584, 1);
            D_801F8580 = -1;
            D_80103050 = D_800D8DF4;
            func_800194E0(!func_80062424(&D_801DF20C, 1), 0, "IN GAME MENU", 1, D_801F8584, 1);
            D_801F8580 = -1;
            D_80103050 = D_800D8DF4;
            i = 1;
            while (1) {
                if (i >= 16) {
                    break;
                }
                if (D_800D62E0.unk0[i] != 0 || i == 11) {
                    D_801F8584 = 0;
                    j = 0;
                    while (1) {
                        if (j >= D_800D62E0.unk20[i]) {
                            break;
                        }
                        func_800194E0(!func_800351C4(i, j, 1), 0, "ONE PLAYER AI", i, j, 1);
                        D_801F8580 = -1;
                        D_80103050 = D_800D8DF4;
                        j++;
                    }
                }
                i++;
            }
            D_801F8558 = 1;
            i = 1;
            while (1) {
                if (i >= 16) {
                    break;
                }
                if (D_800D62E0.unk0[i] != 0 || i == 11) {
                    missing = !func_80062424(&D_801DF20C, 0);
                    D_801F8560 = i;
                    func_800194E0(missing, 0, "ARCADE MENU", i, D_801F8584, 1);
                    D_801F8580 = -1;
                    D_80103050 = D_800D8DF4;
                }
                i++;
            }
            D_801F8558 = 0;
            i = 1;
            while (1) {
                if (i >= 16) {
                    break;
                }
                if (D_800D62E0.unk0[i] != 0 || i == 11) {
                    func_800194E0(!func_8002BEA0(i, 1), 0, "ONE PLAYER TUNE FILE", i, D_801F8584, 1);
                    D_801F8580 = -1;
                    D_80103050 = D_800D8DF4;
                }
                i++;
            }
            D_801F8584 = 0;
            i = 1;
            while (1) {
                if (i >= 16) {
                    break;
                }
                if (D_800D6324.unk0[i] != 0) {
                    func_800194E0(!func_800351C4(i, D_801F8584, 2), 0, "TWO PLAYER AI", i, D_801F8584, 2);
                    D_801F8580 = -1;
                    D_80103050 = D_800D8DF4;
                }
                i++;
            }
            i = 1;
            while (1) {
                if (i >= 16) {
                    break;
                }
                if (D_800D6324.unk0[i] != 0) {
                    func_800194E0(!func_8002BEA0(i, 2), i == 8, "TWO PLAYER TUNE FILE", i, D_801F8584, 2);
                    D_801F8580 = -1;
                    D_80103050 = D_800D8DF4;
                }
                i++;
            }
            D_801F8584 = 0;
            D_801F8558 = 1;
            func_800385B8(&D_800D8DE8, 0, 1);
            D_801F8544 = 25;
            break;
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/8E34", func_800194E8);
#endif

/* The debug menu in a game (D_80090318's items: "View: ", "Enemy AI: ",
   "Terrain: ", "Show Timing: ", "Use Physics: ", ..., "Show Extents: ",
   ..., "End Game: ", "Show Vehicles", "Load Level: ", "Compile: "): the
   first player's view (its unkC), the settings; then, when D_801F8544 is
   13, the units "End Game: " (D_801F8548) says are destroyed, and for 0x24
   ("Enemy AI: ") a unit of that kind put on the map. */
#ifdef NON_MATCHING
/* 0 differing words (us 0, eu 0): its jump table is 8E34's .rdata, still asm */
void func_80019D30(s32 *level) {
    UnkStruct_8001AED4 menu;
    s32 kind = 0x20;

    if (*level <= 0) {
        *level = 1;
    } else if (*level >= 12) {
        *level = 11;
    }
    menu.unk8 = D_801F8658;
    menu.unk4 = D_80090318;
    menu.unk0 = 0;
    menu.unkC = 1;
    menu.unk4[0].unk14 = D_80101484.unk0[0]->unkC;
    menu.unk4[1].unk14 = kind;
    menu.unk4[2].unk14 = D_801F8648;
    menu.unk4[3].unk14 = D_801F863C;
    menu.unk4[4].unk14 = D_801F8644;
    menu.unk4[7].unk14 = D_801F8640;
    menu.unk4[11].unk14 = 8;
    menu.unk4[13].unk14 = *level;
    menu.unk4[14].unk14 = *level;
    D_801F8544 = func_8001B130(&menu, 0);
    D_80101484.unk0[0]->unkC = menu.unk4[0].unk14;
    kind = menu.unk4[1].unk14;
    D_801F8648 = menu.unk4[2].unk14;
    D_801F863C = menu.unk4[3].unk14;
    D_801F8644 = menu.unk4[4].unk14;
    D_801F8640 = menu.unk4[7].unk14;
    D_801F8548 = menu.unk4[11].unk14;
    *level = menu.unk4[13].unk14;
    D_801F8A4C = menu.unk4[14].unk14;
    if (D_801F8544 == 13) {
        switch (D_801F8548) {
        case 5:
        case 6: {
            UnkStruct_800219C4 *unit = D_800B77AC;
            UnkStruct_800219C4 *next;

            while (1) {
                if (unit == NULL) {
                    break;
                }
                next = unit->next;
                if (unit->unk564 != NULL && (u32) (unit->unk564->unk0.unk0 - 500) < 6) {
                    func_800292A8(unit, 10, 0);
                }
                unit = next;
            }
            break;
        }
        case 0:
            func_800292A8(D_80101484.unk0[1], 10, 0);
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 7:
            func_800292A8(D_80101484.unk0[0], 10, 0);
            break;
        case 8:
            break;
        }
    }
    if (D_801F8544 == 0x24) {
        UnkStruct_8002F184 *ctx;
        UnkStruct_8002F184 *nextctx;
        UnkStruct_800219C4 *unit;
        UnkStruct_800219C4 *next;
        s32 how;

        ctx = D_800D82D0;
        D_801F8544 = 13;
        while (1) {
            if (ctx == NULL) {
                break;
            }
            nextctx = (UnkStruct_8002F184 *) ctx->unk0.unk0;
            func_80032F44(&D_800D63D0, ctx);
            ctx = nextctx;
        }
        unit = D_800B77AC;
        while (1) {
            if (unit == NULL) {
                break;
            }
            next = unit->next;
            if ((unit->unk540 & 8) && unit != D_80101484.unk0[0]) {
                func_8002A6E4(&D_800934AC, unit);
            }
            unit = next;
        }
        ctx = D_800D82D4;
        unit = D_800934AC.unk24304;
        D_80101484.unk8 = 0;
        if (unit != NULL && ctx != NULL) {
            switch (kind) {
            case 11:
                how = 0x19;
                break;
            case 13:
                how = 0x18;
                break;
            case 6:
                how = 0x13;
                break;
            default:
                how = 0x10;
                break;
            }
            func_80021D9C(unit, 0, how, D_800D8DE8.unk1C >> 1, D_800D8DE8.unk1E >> 1, ctx);
            func_8002A64C(&D_800934AC, unit);
            func_8002F1B8(ctx, unit);
            func_8002F218(ctx, D_80101484.unk0[0], kind);
            func_80032ED0(&D_800D63D0, ctx);
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/8E34", func_80019D30);
#endif

#ifdef NON_MATCHING
/* 30 differing words (us 30, eu 30): the Memory Usage menu's loads and stores are scheduled in another order */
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

            menu.unk0 = 0;
            menu.unk4 = D_800906C0;
            menu.unk8 = "Memory Usage";
            menu.unkC = 1;
            D_800906D4 = 0x36DB8 * 4;
            D_800906C0[1].unk14 = (0x36DB8 - D_8010304C.unk0) * 4;
            D_800906C0[4].unk14 = D_801F85E8 * 4;
            D_800906C0[2].unk14 = D_80103050 * 4;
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

            D_80090884 = D_801F8618 * 4;
            menu.unk0 = 0;
            menu.unk8 = "Level Breakdown";
            menu.unkC = 1;
            menu.unk4 = D_80090870;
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
/* 21 differing words (us 21, eu 21): &menu->unk10 is computed first, with s1 saved before the other registers; the original computes it after the text's first fields */
void func_8001AED4(UnkStruct_8001AED4 *menu, s16 y) {
    char buf[16];
    s32 i;
    UnkStruct_80062DA0 *text;
    s32 full;
    s32 dim;
    s32 pale;

    text = &menu->unk10;
    text->unk28 = &D_80085CD0;
    text->unk4 = 2;
    text->unk6 = 1;
    text->unk10 = 200;
    text->unk12 = 200;
    text->unk14 = 200;
    text->unk0 = 0x20;
    text->unkC = 0x20;
    text->unk8 = 0;
    if (y >= 0) {
        text->unk2 = y;
        text->unkE = y;
    }
    func_800628CC(text, menu->unk8, -1, -1);
    func_800625FC(text);
    text->unk0 = 0x40;
    text->unkC = 0x40;
    i = 0;
    full = 0xFF;
    dim = 0x40;
    pale = 0x80;
    while (1) {
        if (menu->unk4[i].unk8 == NULL) {
            break;
        }
        if (i == menu->unk0) {
            menu->unk10.unk10 = full;
            menu->unk10.unk12 = dim;
            menu->unk10.unk14 = dim;
        } else {
            menu->unk10.unk10 = full;
            menu->unk10.unk12 = pale;
            menu->unk10.unk14 = pale;
        }
        text = &menu->unk10;
        text->unk28 = &D_80085CC4;
        text->unk4 = 2;
        text->unk6 = 1;
        text->unk8 = 0;
        func_800628CC(text, menu->unk4[i].unk8, -1, -1);
        text->unk4 = 1;
        text->unk6 = 1;
        text->unk8 = 0;
        switch (menu->unk4[i].unk4) {
        case 0:
            func_8005C6CC(menu->unk4[i].unk14, buf);
            func_800628CC(text, buf, -1, -1);
            break;
        case 1:
            func_800628CC(text, menu->unk4[i].unkC[menu->unk4[i].unk14], -1, -1);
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
