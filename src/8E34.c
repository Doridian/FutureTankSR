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

/* 8E34's .rdata: the menus' strings (the items' in .data, still asm in the
   3370 piece, reach them as D_80010220 + an offset), then the functions'
   (named, so they come before the jump tables, as in the original) */
#if VERSION_EU
const char D_80010220[] = "SteelReign 1.8";
#else
const char D_80010220[] = "SteelReign 1.4";
#endif
const char D_80010230[] = "Steel Reign";
const char D_8001023C[] = "Lightning";
const char D_80010248[] = "Vanguard";
const char D_80010254[] = "Devastator";
const char D_80010260[] = "Level1Tank";
const char D_8001026C[] = "Level2Tank";
const char D_80010278[] = "Level3Tank";
const char D_80010284[] = "Helicopter";
const char D_80010290[] = "Personnel";
const char D_8001029C[] = "Top/Bottom";
const char D_800102A8[] = "Left/Right";
const char D_800102B4[] = "Super Shields: ";
const char D_800102C4[] = "Split Screen: ";
const char D_800102D4[] = "Super Tank: ";
const char D_800102E4[] = "Test Sound";
const char D_800102F0[] = "Show Vehicles";
const char D_80010300[] = "Compile: ";
const char D_8001030C[] = "Load Level: ";
const char D_8001031C[] = "Build All";
const char D_80010328[] = "Test Movie: ";
const char D_80010338[] = "XA Sound: ";
const char D_80010344[] = "VAB Sound: ";
const char D_80010350[] = "Loop Sound: ";
const char D_80010360[] = "CD Track: ";
const char D_8001036C[] = "XA Volume: ";
const char D_80010378[] = "VAB Volume: ";
const char D_80010388[] = "Loop Volume: ";
const char D_80010398[] = "First Person";
const char D_800103A8[] = "On Turret";
const char D_800103B4[] = "Behind Tank";
const char D_800103C0[] = "Circling";
const char D_800103CC[] = "Free Flying";
const char D_800103D8[] = "<Unused>";
const char D_800103E4[] = "HuntPack1";
const char D_800103F0[] = "HuntPack2";
const char D_800103FC[] = "HuntPack3";
const char D_80010408[] = "HuntPack4";
const char D_80010414[] = "Emplacement";
const char D_80010420[] = "Special1";
const char D_8001042C[] = "Special2";
const char D_80010438[] = "Special3";
const char D_80010444[] = "Special4";
const char D_80010450[] = "PlayerDie";
const char D_8001045C[] = "FixedModelDie";
const char D_8001046C[] = "PlayerNormal";
const char D_8001047C[] = "Differential";
const char D_8001048C[] = "Original";
const char D_80010498[] = "Diff No Models";
const char D_800104A8[] = "Diff No Walls";
const char D_800104B8[] = "Orig No Model";
const char D_800104C8[] = "Orig No Walls";
const char D_800104D8[] = "Enemy AI: ";
const char D_800104E4[] = "Terrain: ";
const char D_800104F0[] = "Show Timing: ";
const char D_80010500[] = "Use Physics: ";
const char D_80010510[] = "Show Memory";
const char D_8001051C[] = "Show Stats";
const char D_80010528[] = "Show Extents: ";
const char D_80010538[] = "Show VRAM";
const char D_80010544[] = "Show Animation";
const char D_80010554[] = "Test Prims";
const char D_80010560[] = "End Game: ";
const char D_8001056C[] = "Chantemar Heap: ";
const char D_80010580[] = "High Alloc: ";
const char D_80010590[] = "Low Alloc: ";
const char D_8001059C[] = "Differential: ";
const char D_800105AC[] = "Non-Diff Prims: ";
const char D_800105C0[] = "Available RAM: ";
const char D_800105D0[] = "Level Total: ";
const char D_800105E0[] = "Buildings: ";
const char D_800105EC[] = "Bridges: ";
const char D_800105F8[] = "Place3D: ";
const char D_80010604[] = "Place2D: ";
const char D_80010610[] = "SkyDome: ";
const char D_8001061C[] = "Generators: ";
const char D_8001062C[] = "Powerups: ";
const char D_80010638[] = "TexLogical: ";
const char D_80010648[] = "TexSET: ";
const char D_80010654[] = "3D Models: ";
const char D_80010660[] = "2D Models: ";
const char D_8001066C[] = "Animations: ";
const char D_8001067C[] = "Polygon Statistics";
const char D_80010690[] = "Test Sounds";
const char D_8001069C[] = "LEVEL 0 MENU";
const char D_800106AC[] = "IN GAME MENU";
const char D_800106BC[] = "ONE PLAYER AI";
const char D_800106CC[] = "ARCADE MENU";
const char D_800106D8[] = "ONE PLAYER TUNE FILE";
const char D_800106F0[] = "TWO PLAYER AI";
const char D_80010700[] = "TWO PLAYER TUNE FILE";
const char D_80010718[] = "Memory Usage";
const char D_80010728[] = "Level Breakdown";

/* 8E34's .sbss (D_801F8A48 before it stays asm: crt0 keeps its return
   address there) */
static s32 D_801F8A4C; /* a level (the debug menus') */

/* 8E34's .sdata (a common for now: the file reaches it through $gp):
   the debug menu's title, "SteelReign 1.4" (eu 1.8) */
char *D_801F8658;

/* the primitives drawn last frame, by kind (.data, the 3370 piece) */
extern volatile s32 D_8008E640; /* POLY_GT3 */
extern volatile s32 D_8008E644; /* POLY_GT4 */
extern volatile s32 D_8008E648; /* POLY_FT3 */
extern volatile s32 D_8008E64C; /* POLY_FT4 */
extern volatile s32 D_8008E650; /* POLY_G3 */
extern volatile s32 D_8008E654; /* POLY_G4 */
extern volatile s32 D_8008E658; /* POLY_F3 */
extern volatile s32 D_8008E65C; /* POLY_F4 */

/* 8E34's .bss: the Polygon Statistics menu */
static UnkStruct_8001AED4 D_801F8AF8;

/* Fields read and written through small inline functions: the original
   reaches D_8008EBD0.unkBC, D_800D8DE8.unkC and the menus' first items
   with an address of their own (lui/lw of the field), where a plain
   D_8008EBD0.unkBC is computed from a register CSE already holds for the
   struct (func_800194E8 then differs in 369 words). */

/* the disc's tracks */
static inline s16 tracks(UnkStruct_8008EBD0 *snd) {
    return snd->unkBC;
}

/* the heap's bottom when the level started loading */
static inline s32 level_bottom(UnkStruct_800D8DE8 *lvl) {
    return lvl->unkC;
}

/* an item's value */
static inline void set_value(UnkStruct_8001A460 *item, s32 value) {
    item->unk14 = value;
}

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
void func_800194E0(s32 missing, s32 arg1, const char *title, s32 level, s32 arg4, s32 players) {
}

/* The debug menu before a game (D_8008FF44's items: "Super Shields: ",
   "Split Screen: ", "Super Tank: ", "Test Sound", "Show Vehicles",
   "Compile: ", "Load Level: ", "Build All", "Test Movie: ", "Return"), until
   one starts the game (D_801F8544 7, 8 or 9); the sound test (D_800900D0's
   items: "XA Sound: ", "VAB Sound: ", "Loop Sound: ", "CD Track: ", their
   volumes, "Silence", "Reset", "Quit"); and "Build All": every level's
   menus and files in turn (func_800194E0). */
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
            D_80103050 = level_bottom(&D_800D8DE8);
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

            sounds.unk8 = D_80010690;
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
                D_800900D0[3].unk1C = tracks(&D_8008EBD0);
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
            func_800194E0(!func_80062424(&D_801DF20C, 0), 0, D_8001069C, 0, D_801F8584, 1);
            D_801F8580 = -1;
            D_80103050 = level_bottom(&D_800D8DE8);
            func_800194E0(!func_80062424(&D_801DF20C, 1), 0, D_800106AC, 1, D_801F8584, 1);
            D_801F8580 = -1;
            D_80103050 = level_bottom(&D_800D8DE8);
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
                        func_800194E0(!func_800351C4(i, j, 1), 0, D_800106BC, i, j, 1);
                        D_801F8580 = -1;
                        D_80103050 = level_bottom(&D_800D8DE8);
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
                    func_800194E0(missing, 0, D_800106CC, i, D_801F8584, 1);
                    D_801F8580 = -1;
                    D_80103050 = level_bottom(&D_800D8DE8);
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
                    func_800194E0(!func_8002BEA0(i, 1), 0, D_800106D8, i, D_801F8584, 1);
                    D_801F8580 = -1;
                    D_80103050 = level_bottom(&D_800D8DE8);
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
                    func_800194E0(!func_800351C4(i, D_801F8584, 2), 0, D_800106F0, i, D_801F8584, 2);
                    D_801F8580 = -1;
                    D_80103050 = level_bottom(&D_800D8DE8);
                }
                i++;
            }
            i = 1;
            while (1) {
                if (i >= 16) {
                    break;
                }
                if (D_800D6324.unk0[i] != 0) {
                    func_800194E0(!func_8002BEA0(i, 2), i == 8, D_80010700, i, D_801F8584, 2);
                    D_801F8580 = -1;
                    D_80103050 = level_bottom(&D_800D8DE8);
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

/* The debug menu in a game (D_80090318's items: "View: ", "Enemy AI: ",
   "Terrain: ", "Show Timing: ", "Use Physics: ", ..., "Show Extents: ",
   ..., "End Game: ", "Show Vehicles", "Load Level: ", "Compile: "): the
   first player's view (its unkC), the settings; then, when D_801F8544 is
   13, the units "End Game: " (D_801F8548) says are destroyed, and for 0x24
   ("Enemy AI: ") a unit of that kind put on the map. */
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

#ifdef NON_MATCHING
/* 18 differing words (us 18, eu 18): the Memory Usage menu's loads and stores are scheduled in another order */
/* Decided (2026-12-12): a debug menu, so this need not match before the
   port; the port compiles this C (functionally equivalent: only the
   schedule differs), the PlayStation build keeps the asm.  Drafts that got
   to 12 words with fakes: scratch/8E34/w10/. */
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

            menu.unk4 = D_800906C0;
            menu.unk0 = 0;
            menu.unk8 = D_80010718;
            menu.unkC = 1;
            set_value(&D_800906C0[0], HEAP_WORDS * 4);
            D_800906C0[1].unk14 = (HEAP_WORDS - D_8010304C.unk0) * 4;
            D_800906C0[7].unk14 = D_801F8630 * 4;
            D_800906C0[4].unk14 = D_801F85E8 * 4;
            D_800906C0[2].unk14 = D_80103050 * 4;
            D_800906C0[6].unk14 = D_801F8618 * 4;
            D_800906C0[5].unk14 = D_801F85EC * 4;
            D_800906C0[8].unk14 = D_801F8634 * 4;
            D_800906C0[10].unk14 = (HEAP_WORDS - (D_801F861C + D_801F8630)) * 4;
            D_800906C0[9].unk14 = D_801F8628 * 4;
            D_801F8544 = func_8001B130(&menu, 0);
            break;
        }
        case 33: {
            UnkStruct_8001AED4 menu;

            set_value(&D_80090870[0], D_801F8618 * 4);
            menu.unk8 = D_80010728;
            menu.unkC = 1;
            menu.unk4 = D_80090870;
            menu.unk0 = 0;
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

/* A menu's text, before its title: the font, the size, the colour and where
   (y, as a short, unless it is negative). */
static inline void text_setup(UnkStruct_80062DA0 *t, s32 arg) {
    s16 y = arg;

    t->unk28 = &D_80085CD0;
    t->unk4 = 2;
    t->unk6 = 1;
    t->unk10 = 200;
    t->unk12 = 200;
    t->unk14 = 200;
    t->unk0 = 0x20;
    t->unkC = 0x20;
    t->unk8 = 0;
    if (y >= 0) {
        t->unk2 = y;
        t->unkE = y;
    }
}

/* Draws a menu: its title at y (unless y has bit 15), then its items, the
   one at the cursor in red. */
void func_8001AED4(UnkStruct_8001AED4 *menu, s32 y) {
    char buf[16];
    s32 i;
    UnkStruct_80062DA0 *text;
    s32 full;
    s32 dim;
    s32 pale;

    text_setup(&menu->unk10, y);
    func_800628CC(&menu->unk10, menu->unk8, -1, -1);
    func_800625FC(&menu->unk10);
    menu->unk10.unk0 = 0x40;
    menu->unk10.unkC = 0x40;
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

#ifdef TARGET_PC
/* The items' string lists, named here so that the port's copy of the
   executable's data (port/tools/exe_data.py) defines them as what they are,
   arrays of pointers, each resolved to the host's string: data no C names
   is copied as bytes, 4-byte pointers a 64-bit host would read as 8. */
char **const port_8E34_strings[] = {
    D_8008FF04, D_8008FF28, D_8009025C, D_80090270, D_800902F4, D_8009030C, D_801F8668, D_801F8694,
};
#endif
