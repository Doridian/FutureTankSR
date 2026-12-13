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
#include "1C4B8.h"
#include "D924.h"
#include "1F950.h"
#include "28D28.h"
#include "48A24.h"
#include "48EB4.h"
#include "49BA0.h"
#include "4B16C.h"
#include "53738.h"
#include "B9E8.h"
#include "259C4.h"
#include "3370.h"
#include "8E34.h"
#include "34B68.h"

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
s32 D_801F8A04; /* (cleared by func_80016ED0) */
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

/* 3370's .sdata, in the original's order: these, the memory card's
   "bu00:" (func_800175A8's literal: GCC puts a string of 8 bytes or less
   in .sdata, and copies it with a load and a store), then D_801F8530. */
#if VERSION_EU
u32 D_801F8A24_eu = 0; /* eu's own (50 Hz): VSyncs since the counts last skipped one */
#endif
u32 D_801F8510 = 0; /* the frame count when the CD-wait squares blink next; 0: not shown */
s32 D_801F8514[2] = { 0, 0 }; /* (game/globals.h) */
s32 D_801F851C = 0; /* the squares lit */
/* the memory card's files (func_80017500, only by its address: a literal
   there would be the same, but its function isn't C yet) */
char D_801F8520[] = "bu00:*";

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

/* the BIOS's format() (libapi; not named yet, after LIBCARD's FORMAT.OBJ) */
s32 func_8007987C(char *device);

void func_80017850(void);

/* B9E8's func_8001BE0C takes nothing (B9E8 calls it so), but us's
   func_80012C48 passes it the display: its declaration of it had no
   prototype. */
typedef void (*UnprototypedDisplayFn)(UnkStruct_80085CE8 *s);

/* "\STEEL\L0\CF_DVLC.BIN;1", the first of 3370's .rodata strings */
extern char D_80010000[];
/* D_800D8DE8.unkC and the heap's unk4 (D_8010304C.unk4), which most of
   3370 reaches through small inline functions taking the struct's address
   (as 8E34 does): each access gets its own lui, not one CSE shares with
   the struct's other fields */
static inline s32 level_bottom(UnkStruct_800D8DE8 *lvl) {
    return lvl->unkC;
}

static inline void level_set_bottom(UnkStruct_800D8DE8 *lvl, s32 bottom) {
    lvl->unkC = bottom;
}

/* D_8008EBD0.unkC0 (the track numbers' offset), as main reaches it */
static inline void track_set_offset(UnkStruct_8008EBD0 *snd, s16 offset) {
    snd->unkC0 = offset;
}

static inline void heap_set_bottom(UnkStruct_8010304C *heap, s32 bottom) {
    heap->unk4 = bottom;
}

/* "\STEEL\L#\LMAP#A1.TIM;1": a level's map (1C4B8's patterns) */
extern char D_80010018[];
/* "\STEEL\TIM\LMAPDEMO.TIM;1" */
extern char D_80010030[];
/* 3370's .sdata (D924 reads D_801F8558; 1C4B8 has D_801F8560): what
   func_8001524C keeps of them before loading a level */
extern s32 D_801F8558;
extern s32 D_801F855C;
extern s32 D_801F8564;
/* 3370's .sdata: when the attract mode's demo ends, in D_801F853C's
   frames (func_80017EEC) */
extern u32 D_801F8574;

/* 3370's .sdata, by player (main sets them up) */
extern s32 D_801F8594[2];
extern s32 D_801F859C[2];
extern s32 D_801F85B4[3]; /* (D924.h) */
extern s32 D_801F85B8[2];
extern s32 D_801F85C0[2];
extern s32 D_801F85C8[2];
/* 3370's .sdata (main clears or sets them) */
extern s32 D_801F8640;
extern s32 D_801F8644;
extern s32 D_801F8648;
#if VERSION_EU
/* eu's splash screen, before the movie */
extern char D_80010078_eu[];
#endif

/* the pad's buttons for each action by D_801F85C0's (digital) or
   D_801F85C8's (analog) choice (1CCE8's func_8002D324), in 3370's .data */
extern UnkStruct_8002D324_4 *D_800851D0[3];
extern UnkStruct_8002D324_4 *D_80085220[3];
extern UnkStruct_8002D324_4 *D_80085270[3];


/* "\STEEL\TIM\BG.TIM;1" and "\STEEL\TIM\CHANT.TIM;1" */
extern char D_8001004C[];
extern char D_80010060[];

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
    func_8001B424(&D_80085CE8);
    func_8001B248(&D_80085CE8);
#if VERSION_EU
    func_8001BEEC(&D_80085CE8.unk0[0], 0, 0, 0);
#else
#ifdef TARGET_PC
    func_8001BE0C(); /* (it doesn't read the display it is passed) */
#else
    ((UnprototypedDisplayFn)func_8001BE0C)(&D_80085CE8);
#endif
#endif
    SetDispMask(1);
}

void func_80012D48(s32 *arg0) {
}

/* the level's spawn points (D_80101484.unk14) */
static inline UnkStruct_8001D7C4 *lv_spawns(UnkStruct_80101484 *lv) {
    return lv->unk14;
}

/* Forgets a player's controls' unit and the unit it aims at.  Inline, so
   its argument is expanded as an address, (i * 0x60 + game) + 0xB4 */
static inline void ctl_clear_units(UnkStruct_8002D324 *ctl) {
    ctl->unk18 = NULL;
    ctl->unk2C = NULL;
}

void func_80012D50(UnkStruct_8008527C *game) {
    s32 i;
    UnkStruct_800219C4 *unit;
    UnkStruct_8002F184 *ctx;
    s32 j;
    s32 k;
    UnkStruct_8001D7C4 *sp;
    UnkStruct_8001DB40 *ob;

    func_8005B388(&D_801014A4, D_801F8580);
    D_801F8548 = 8;
    game->unk174 = 0;
    D_801F8538 = 0;
    i = 0;
    while (1) {
        if (!(i < 2)) {
            break;
        }
        if (D_801F8514[i] == 0x18) {
            D_801F8514[i] = 0x76;
        }
        func_80012D48(&D_801F8514[i]);
        ctl_clear_units(&game->unkB4[i]);
        i++;
    }
    func_80032E40(&D_800D63D0);
    for (i = 0; i < 2; i++) {
        func_8002C4E8(&game->unk88, &game->unk0[i]);
    }
    k = 0;
    while (1) {
        if (!(k < D_80101484.unk8)) {
            break;
            do { } while (0);
        }
        sp = lv_spawns(&D_80101484);
        sp[k].unk0.unk2C = 0;
        sp[k].unk0.unk28 = D_801F8538;
        sp[k].unk0.unk32 = 0;
        sp[k].unk0.unk30 = 0;
        sp[k].unk58 = 0;
        k++;
    }
    k = 0;
    while (1) {
        if (!(k < D_80101484.unkC)) {
            break;
            do { } while (0);
        }
        ob = D_80101484.unk18;
        ob[k].unk0.unk28 = D_801F8538;
        ob[k].unk0.unk2C = 0;
        ob[k].unk0.unk32 = 0;
        ob[k].unk0.unk30 = 0;
        ob[k].unk44 = 0;
        ob[k].unk40 = 0;
        ob[k].unk42 = 0x7F;
        D_80101484.unk18[k].unk0.unk4.vy = func_8003DF10(&D_800D8DE8, D_80101484.unk18[k].unk0.unk4.vx, D_80101484.unk18[k].unk0.unk4.vz) - 0x5C;
        k++;
    }
    for (j = 1; j >= 0; j--) {
        D_80101484.unk0[j] = NULL;
    }
    func_8002A4A8();
    if (D_801F8570 != 0) {
        D_80101484.unk0[0] = func_8001D310();
    } else {
        i = 0;
        while (1) {
            if (!(i < D_801F8578)) {
                break;
            }
            unit = D_800934AC.unk24304;
            ctx = D_800D82D4;
            func_80021D9C(unit, i + 1, D_801F8514[i], D_800D8DE8.unk5B8[i], D_800D8DE8.unk5BC[i], ctx);
            if (ctx != NULL) {
                func_8002F1B8(ctx, unit);
                func_8002F218(ctx, NULL, 0x16);
                func_80032ED0(&D_800D63D0, ctx);
            }
            func_8002A64C(&D_800934AC, unit);
            D_80101484.unk0[i] = unit;
            i++;
        }
    }
    for (i = 0; i < 2; i++) {
        if (D_801F8514[i] == 0x76) {
            D_801F8514[i] = 0x18;
        }
    }
    if (func_8005B37C(&D_801014A4) != 0) {
        func_8005BB38(&D_801014A4);
    }
    game->unk178 = 0;
    game->unk17C = 0;
}

void func_800130C8(UnkStruct_8008527C *game) {
    s32 i;
    s32 j;
    s32 n;
    s32 any;
    s32 hold;
    u32 last;
    UnkStruct_800219C4 *unit;
    UnkStruct_800219C4 *next;
    UnkStruct_800219C4 *other;
    s32 drop;
    s32 snd1;
    s32 snd2;
    s32 snd0;
    s32 snd12;
    s32 split;
    s32 running;
    s32 first;
    u16 d;

    func_8005A57C(&D_8008EBD0);
    func_80059EFC(&D_8008EBD0);
    D_801F8588 = D_801F8580;
    D_801F8560 = func_8002BD74(&D_800D62E0, D_801F8580);
    D_801F858C = D_801F8514[0];
    if (game->unk17C != 0) {
        D_801F8544 = game->unk180;
    }
    func_80012B70();
    func_80036E20(&D_800D8DE8);
    if (D_801F8570 == 0) {
        i = 0;
        while (1) {
            if (!(i < D_801F8578)) {
                break;
            }
            if (D_801F8578 == 1) {
                other = NULL;
            } else if (i == 0) {
                other = D_80101484.unk0[1];
            } else if (i == 1) {
                other = D_80101484.unk0[0];
            } else {
                other = NULL;
            }
            func_8002D324(&game->unkB4[i], i != 0, D_800851D0[D_801F85C0[i]], D_80085220[D_801F85C8[i]],
                          D_80085270[D_801F85C8[i]], D_801F85C8[i], D_80101484.unk0[i], other);
            i++;
        }
    }
    running = 1;
    first = 1;
    {
        u32 t = game->unk174;

        D_801F8590[0] = 0;
        last = t;
        D_801F8538 = t;
    }
    func_80062F68();
    while (1) {
        if (!running) {
            break;
        }
        func_800632F8(5);
        any = 0;
        if (D_8008E6AC.unk68[0].unk0[0] != 0 || (D_801F8578 == 2 && D_8008E6AC.unk68[1].unk0[0] != 0)) {
            any = 1;
        }
        if (any && D_801F8570 == 0) {
            D_801F8544 = 0x16;
            D_801F8590[0] = D_8008E6AC.unk68[0].unk0[0] == 0;
        } else {
            func_80017EEC(&D_8008E6AC);
            any = 0;
            if (D_8008E6AC.unk14 != 0 || D_8008E6AC.unk18 != 0 || D_8008E6AC.unk1C != 0) {
                any = 1;
            }
            if (any) {
                running = 0;
            }
        }
        if (D_801F8570 == 0) {
            for (i = 0; i < D_801F8578; i++) {
                if (game->unk17C != 0) {
                    func_8002EC98(&game->unkB4[i]);
                } else if (D_80101484.unk0[i]->unkC == 4) {
                    func_8002C59C(&game->unk88, &game->unk0[i]);
                } else {
                    func_8002ED00(&game->unkB4[i], &game->unk0[i]);
                }
            }
        }
        if (D_800D8DE8.unk5CC != 0 && D_800D8DE8.unk5D8 < D_801F8538) {
            func_80038300(&D_800D8DE8);
        }
        if (game->unk17C == 0) {
            func_80032DE0();
        } else if (first) {
            func_80032DE0();
            first = 0;
        }
        for (i = 0; i < D_801F8578; i++) {
            for (j = 0; j < D_80101484.unk8; j++) {
                func_8001DA78(&D_80101484.unk14[j], D_80101484.unk0[i]);
            }
        }
        for (j = 0; j < D_80101484.unkC; j++) {
            func_8001DB40(&D_80101484.unk18[j], D_80101484.unk0[0], game->unk0);
            for (i = 0; i < D_801F8578; i++) {
                func_8001DC80(&D_80101484.unk18[j], D_80101484.unk0[i]);
            }
        }
        func_80029FA0();
        func_800575C0();
        func_80056914();
        func_8002A398();
        func_80029CC0(game->unk0);
        func_80029E2C(0xC00);
        for (i = 0; i < D_801F8578; i++) {
            if (D_80101484.unk0[i]->unkC == 4) {
                func_80042DC8(&D_800D8DE8, &game->unk0[i], (s16)game->unk88.unk1C, game->unk88.unk20, game->unk88.unk24,
                              game->unk88.unk28);
            }
        }
        snd1 = 0;
        snd2 = 0;
        snd0 = 0;
        snd12 = 0;
        unit = D_800934AC.unk24300;
        hold = 0x168;
        while (1) {
            if (unit == NULL) {
                break;
            }
            drop = 0;
            next = unit->next;
            if (unit->unk2B6 != 0) {
                if (!(unit->unk540 & 0x40)) {
                    unit->unk5C0[0].unk34 = unit->unk5C0[0].unk36;
                    if (func_8003E80C(&D_800D8DE8, unit->unk2B8.unk48.vx, unit->unk2B8.unk48.vz, unit->unk2B8.unk48.vy,
                                      &unit->unk5C0[0].unk36) < unit->unk2B8.unk48.vy
                        || unit->unk5C0[0].unk36 * unit->unk5C0[0].unk34 == -1) {
                        if (unit->unk568 != 0) {
                            func_800296AC(unit);
                        } else {
                            drop = 1;
                        }
                    }
                    unit->unk6C.unkBC = unit->unk2B8.unk48;
                    unit->unk6C.unkB4.vx = unit->unk310[0].unk0.unk2C >> 12;
                    unit->unk6C.unkB4.vy = unit->unk310[1].unk0.unk2C >> 12;
                    unit->unk6C.unkB4.vz = unit->unk310[2].unk0.unk2C >> 12;
                    if (unit->unk8 == 0x4D || (unit->unk540 & 0x400)) {
                        unit->unk6C.unkBC.vy -= 0x20;
                    }
                }
            } else {
                func_80042860(&D_800D8DE8, unit);
                if (unit->unk540 & 1) {
                    unit->unk6C.unkBC.vy -= unit->unk2B4;
                    if (unit->unk6C.unkBC.vy > unit->unk2B0 + unit->unk2B4) {
                        unit->unk6C.unkBC.vy = unit->unk2B0 + unit->unk2B4;
                    }
                }
                if (unit->unk584 & 0x100) {
                    snd1++;
                }
                if (unit->unk584 & 0x200) {
                    snd2++;
                }
                if (unit->unk584 & 0x80) {
                    snd0++;
                }
                if (unit->unk584 & 0x400) {
                    snd12++;
                }
                {
                    s32 f = unit->unk584;

                    f &= ~0x400;
                    f &= ~0x80;
                    f &= ~0x200;
                    f &= ~0x100;
                    unit->unk584 = f;
                }
            }
            if (game->unk178 == 0 && unit->unk568 != 0) {
                if (unit->unk2B6 != 0) {
                    D_801F8544 = 0xE;
                    if (D_801F8578 == 1) {
                        if (D_801F8548 != 4 && D_801F8548 != 2) {
                            D_801F8548 = 3;
                        }
                    } else if (unit->unk568 == 1) {
                        D_801F8548 = 1;
                        D_801F859C[1]++;
                    } else {
                        D_801F8548 = 0;
                        D_801F859C[0]++;
                    }
                }
                if (game->unk178 == 0 && D_801F8544 == 0xE) {
                    if (unit->unk6C.unk8.unk2A == 0) {
                        unit->unk6C.unk8.unk24 = 0;
                        unit->unk6C.unk8.unk20 = 0;
                    }
                    if (unit->unk6C.unk34.unk2A == 0) {
                        unit->unk6C.unk34.unk24 = 0;
                        unit->unk6C.unk34.unk20 = 0;
                    }
                    if (unit->unk6C.unk60.unk0.unk0.unk2A == 0) {
                        unit->unk6C.unk60.unk0.unk0.unk24 = 0;
                        unit->unk6C.unk60.unk0.unk0.unk20 = 0;
                    }
                    unit->unk6C.unk8.unk2A = hold;
                    unit->unk6C.unk34.unk2A = hold;
                    unit->unk6C.unk60.unk0.unk0.unk2A = hold;
                    game->unk178 = D_801F8538 + 0x168;
                }
            }
            if (drop) {
                func_800296F0(unit);
            }
            unit = next;
        }
        if (snd1) {
            func_8005A280(&D_8008EBD0, 1, 0x7F);
        } else {
            func_8005A280(&D_8008EBD0, 1, 0);
        }
        if (snd2) {
            func_8005A280(&D_8008EBD0, 2, 0x7F);
        } else {
            func_8005A280(&D_8008EBD0, 2, 0);
        }
        if (snd0) {
            func_8005A280(&D_8008EBD0, 0, 0x7F);
        } else {
            func_8005A280(&D_8008EBD0, 0, 0);
        }
        if (snd12) {
            func_8005A280(&D_8008EBD0, 0x12, 0x7F);
        } else {
            func_8005A280(&D_8008EBD0, 0x12, 0);
        }
        func_80057180();
        func_800423D8(&D_800D8DE8);
        func_8006D75C();
        func_800426F0(&D_800D8DE8);
        for (i = 0; i < D_801F8578; i++) {
            if (D_80101484.unk0[i]->unkC != 4) {
                func_80043310(&D_800D8DE8, D_80101484.unk0[i], &game->unk0[i]);
            }
        }
        func_8001B2A8(&D_80085CE8);
        func_8001CABC(&D_80085CE8);
        func_80063344(5);
        D_801F8654 = D_801F8654 == 0;
        func_8006433C(&D_800D8DE8.unk285F8);
        if (D_801F8578 == 2) {
            switch (D_80085CA0[D_801F8580]) {
            case 0:
                func_8001B468(&D_80085CE8);
                split = 0;
                break;
            case 1:
                func_8001B570(&D_80085CE8);
                split = 1;
                break;
            case 2:
                func_8001B678(&D_80085CE8);
                split = 0;
                break;
            }
            func_80037164(&D_800D8DE8, 0, &game->unk0[0]);
            func_800547B8(&D_800D8DE8, D_80101484.unk0[0]);
            if (D_80085CA0[D_801F8580] == 2) {
                func_8001B804(&D_80085CE8);
                func_8001B3C8(&D_80085CE8);
            }
            func_80055514(&D_800D8DE8, D_80101484.unk0[0], split);
            func_8001B310(&D_80085CE8);
            switch (D_80085CA0[D_801F8580]) {
            case 0:
                func_8001B4EC(&D_80085CE8);
                split = 1;
                break;
            case 1:
                func_8001B5F4(&D_80085CE8);
                split = 1;
                break;
            case 2:
                func_8001B6FC(&D_80085CE8);
                split = 1;
                break;
            }
            func_80037164(&D_800D8DE8, 1, &game->unk0[1]);
            func_800547B8(&D_800D8DE8, D_80101484.unk0[1]);
            if (D_80085CA0[D_801F8580] == 2) {
                func_8001B780(&D_80085CE8);
                func_8001B36C(&D_80085CE8);
            }
            func_80055514(&D_800D8DE8, D_80101484.unk0[1], split);
            if (D_80085CA0[D_801F8580] == 2) {
                func_8001B930(&D_80085CE8);
            } else {
                func_8001B888(&D_80085CE8);
            }
#ifdef TARGET_PC
            port_own_view(&D_800D8DE8, D_80101484.unk0, game->unk0); /* --view: one player's own, full screen */
#endif
        } else {
            D_8008EE2C.m[0][0] = 0x6000;
            D_8008EE2C.m[1][1] = 0x3000;
            D_8008EE2C.m[2][2] = 0x1000;
            func_80037164(&D_800D8DE8, 0, &game->unk0[0]);
            func_800547B8(&D_800D8DE8, D_80101484.unk0[0]);
            func_80055514(&D_800D8DE8, D_80101484.unk0[0], 1);
        }
        unit = D_800934AC.unk24300;
        while (1) {
            if (unit == NULL) {
                break;
            }
            {
                s32 f = unit->unk584;

                f &= ~0x10;
                f &= ~8;
                f &= ~4;
                f &= ~2;
                f &= ~1;
                unit->unk584 = f;
            }
            unit = unit->next;
        }
#ifdef TARGET_PC
        port_timing_now(); /* the step is the frame's time, which the port's work doesn't take */
#endif
        if (last < D_801F8538) {
            d = D_801F8538 - last;
        } else {
            d = 1;
        }
        D_801F8540 = d;
        D_801F8542 = d;
        if (d >= 5) {
            D_801F8540 = 4;
        }
#ifdef TARGET_PC
        port_interp_step(D_801F8540);
#endif
        last = D_801F8538;
        if (D_801F863C == 1) {
            func_800631A0(D_8008E5C0.unk0);
            func_8001CE44(&D_80085CE8);
        }
        if (DrawSync(1) != 0) {
            DrawSync(0);
        }
        func_800573B0(&D_80102C30);
        VSync(0);
        func_80063344(0);
        func_800632F8(0);
        func_8001B248(&D_80085CE8);
        D_801F8534 = 0;
        DrawOTag(D_8008E5C0.unk4);
        if (D_801F8544 != 0xD) {
            if (D_801F8578 == 1) {
                n = D_80101484.unk0[0]->unkC;
                if (n != 3) {
                    D_801F85B4[0] = n;
                }
            } else {
                for (i = 0; i < D_801F8578; i++) {
                    if (D_80101484.unk0[i]->unkC != 3) {
                        D_801F85B8[i] = D_80101484.unk0[i]->unkC;
                    }
                }
            }
            if (game->unk178 == 0) {
                if (D_801F8570 != 0) {
                    any = 0;
                    if (D_8008E6AC.unk14 != 0 || D_8008E6AC.unk18 != 0 || D_8008E6AC.unk1C != 0) {
                        any = 1;
                    }
                    running = !any;
                } else {
                    running = 0;
                }
            } else {
                running = D_801F8538 < game->unk178;
                for (i = 0; i < D_801F8578; i++) {
                    D_80101484.unk0[i]->unkC = 3;
                }
                game->unk17C = 1;
                game->unk180 = D_801F8544;
            }
        }
        if (D_8010304C.unkDB6EC != 0) {
            running = 0;
            D_8010304C.unkDB6EC = 0;
            D_801F8544 = 0x2F;
        }
    }
    if (D_801F8630 < (u32)(heap_bottom(&D_8010304C) - D_801F861C)) {
        D_801F8630 = heap_bottom(&D_8010304C) - D_801F861C;
    }
    if (D_801F8534 == 0) {
        DrawSync(0);
    }
    VSync(0);
    func_8001B424(&D_80085CE8);
    func_80037F38(&D_800D8DE8);
    game->unk174 = D_801F8538;
}


void func_800141C8(void) {
    D_801F8534 = 1;
}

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
    D_8010304C.unk0 = HEAP_WORDS;
    D_8008EBC8.unk0 = 0x100;
    D_8008EBC4 = SCRATCHPAD;
    D_80103040.unk8 = D_801E7D08;
    D_8010304C.unkDB6EC = 0;
    D_8010304C.unk4 = 0;
    D_8010304C.unkDB6E8 = 0xC0C0C0C0;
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

/* Takes words off the heap's top, NULL (and unkDB6EC set) when there
   isn't room: game/heap.h's heap_alloc_top counted in words, with one
   return (as 28D28's). */
static inline void *heap_alloc_top_words(UnkStruct_8010304C *heap, u32 words) {
    u32 *p;

#ifdef TARGET_PC
    words = heap_words_pc(heap, words);
#endif
    if ((u32) (heap->unk0 - heap->unk4) < words) {
        heap->unkDB6EC = 1;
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

/* Plays one of the sound effects (an inline function: the original passes
   &D_8008EBD0 as a constant each time, where calls of their own share a
   register for it) */
/* Plays one of the sound effects: an inline function, as the original's
   code shows (it passes &D_8008EBD0 as a constant each time, where calls
   of their own share one register for it, as the briefing's do). */
static inline void play_sound(UnkStruct_8008EBD0 *snd, s32 id) {
    func_8005A1CC(snd, id, 0xFF, 0xFF);
}

/* Shows the level's map (its TIM, LMAPDEMO.TIM in a demo) while the level
   loads, its briefing if it has one, then waits for a button. */
void func_8001482C(s32 level) {
    char name[40];

    func_8002C43C(D_80010018, name, level, D_801F8584, 1);
    D_801F8580 = -1;
    heap_set_bottom(&D_8010304C, level_bottom(&D_800D8DE8));
    if (D_801F8570 != 0) {
        func_80014688(D_80010030);
    } else {
        func_80014688(name);
    }
    func_80014398();
    play_sound(&D_8008EBD0, 0x1A);
    func_800385B8(&D_800D8DE8, level, D_801F8578);
    if (D_801F856C == 0 && D_801F8570 == 0 && level >= 1 && level <= 13) {
        /* the briefing (an XA channel), which a button may cut short */
        func_8005A408(&D_8008EBD0);
        func_8005A500(&D_8008EBD0, level, 0);
        func_8005A458(&D_8008EBD0, 1, 0x1E0);
        func_8005A438(&D_8008EBD0);
    }
    play_sound(&D_8008EBD0, 0x1A);
    func_800145CC();
    func_80059D40(&D_8008EBD0, D_800D62E0.unk30[D_801F8580], 1, 1);
    if (D_801F8570 == 0) {
        do {
            VSync(0);
            func_80017EEC(&D_8008E6AC);
        } while (func_80018F6C(&D_8008E6AC, 0) == 0);
        play_sound(&D_8008EBD0, 0x1B);
    }
    func_8001B218(&D_80085CE8);
    D_801F8510 = 0;
}

/* 1 when any of the pads' unk14, unk18, unk1C is set (they cut the
   title pictures short). */
static inline s32 func_80014A0C_pads(void) {
    s32 set = 0;

    if (D_8008E6AC.unk14 != 0 || D_8008E6AC.unk18 != 0 || D_8008E6AC.unk1C != 0) {
        set = 1;
    }
    return set;
}

/* The title pictures: BG.TIM then CHANT.TIM, each for 600 frames (180 in
   a demo) or until a button. */
void func_80014A0C(void) {
    s32 time;
    s32 i;

    if (func_80014A0C_pads()) {
        return;
    }
#ifdef TARGET_PC
    if (port_skip_intro(3)) { /* --skip-intro: as the line above leaves them out */
        return;
    }
#endif
    time = 180;
    if (D_801F8570 == 0 && D_801F856C == 0) {
        time = 600;
    }
    i = 0;
    func_80014688(D_8001004C);
    play_sound(&D_8008EBD0, 0x1A);
    while (1) {
        if (i >= time) {
            break;
        }
        VSync(0);
        func_80017EEC(&D_8008E6AC);
        if (func_80014A0C_pads()) {
            play_sound(&D_8008EBD0, 0x1B);
            return;
        }
        if (func_80018F6C(&D_8008E6AC, 0) != 0) {
            play_sound(&D_8008EBD0, 0x1B);
            break;
        }
        i++;
    }
    i = 0;
    func_80014688(D_80010060);
    play_sound(&D_8008EBD0, 0x1A);
    while (1) {
        if (i >= time) {
            break;
        }
        VSync(0);
        func_80017EEC(&D_8008E6AC);
        if (func_80014A0C_pads()) {
            play_sound(&D_8008EBD0, 0x1B);
            return;
        }
        if (func_80018F6C(&D_8008E6AC, 0) != 0) {
            play_sound(&D_8008EBD0, 0x1B);
            return;
        }
        i++;
    }
}

/* A player's controls (form 100-102 with a digital pad, 200-202 or
   300-301 with an analog one, its value D_801F85C0's or D_801F85C8's):
   non-zero when it is done. */
s32 func_80014C30(s32 player) {
    s32 done = 0;
    s32 again = 1;
    s32 d = D_801F85C0[player - 1];
    s32 a = D_801F85C8[player - 1];
    s32 kind;
    s32 lo;
    s32 hi;
    s32 id;
    UnkStruct_800609B8 *form;

    do {
        kind = func_80017D0C(&D_8008E6AC, player - 1);
        switch (kind) {
        case 0:
            lo = 100;
            hi = 102;
            id = d + 100;
            break;
        case 1:
            lo = 200;
            hi = 202;
            id = a + 200;
            break;
        case 2:
            lo = 300;
            hi = 301;
            id = a + 300;
            break;
        }
        if (id < lo) {
            id = lo;
        }
        if (id > hi) {
            id = hi;
        }
        form = func_8006213C(&D_801DF20C, id);
        if (form == NULL) {
            /* (a do-while: GCC then ranks again above player, as the
               original's registers have them) */
            do {
                again = 0;
            } while (0);
        } else {
            func_80060C00(form, player);
            func_80061A38(form);
            switch (func_80061E1C(form, player)) {
            case 0:
                done = 1;
            case 1:
                switch (kind) {
                case 0:
                    D_801F85C0[player - 1] = d;
                    break;
                case 1:
                case 2:
                    D_801F85C8[player - 1] = a;
                    break;
                }
            case 2:
                again = 0;
                break;
            case 3:
                id--;
                if (id < lo) {
                    id = hi;
                }
                break;
            case 4:
                id++;
                if (id > hi) {
                    id = lo;
                }
                break;
            }
            switch (kind) {
            case 0:
                d = id - lo;
                break;
            case 1:
            case 2:
                a = id - lo;
                break;
            }
            func_80060624(form);
        }
    } while (again);
    return done;
}

/* A player's analog calibration (form 0x5A): eight steps (func_800183C0
   to func_8001850C), checked by func_80018590.  Non-zero when it is done
   (and reset, func_80018540). */
s32 func_80014E70(s32 player) {
    UnkStruct_800609B8 *form;
    s32 done = 0;
    s32 step = 0;
    s32 again = 1;

    form = func_8006213C(&D_801DF20C, 0x5A);
    if (form != NULL) {
    func_80060C00(form, player);
    do {
        func_80060720(form, 10, step);
        func_80060720(form, 20, step >= 4);
        func_80060720(form, 30, step >= 8);
        func_80061A38(form);
        if (func_80061E1C(form, player) == 0) {
            func_80018540(&D_8008E6AC, player - 1);
            done = 1;
            again = 0;
        } else if (func_80061E1C(form, player) == 1) {
            switch (step) {
            case 0:
                func_800183C0(&D_8008E6AC, player - 1);
                break;
            case 1:
                func_800183EC(&D_8008E6AC, player - 1);
                break;
            case 2:
                func_80018420(&D_8008E6AC, player - 1);
                break;
            case 3:
                func_8001844C(&D_8008E6AC, player - 1);
                break;
            case 4:
                func_80018480(&D_8008E6AC, player - 1);
                break;
            case 5:
                func_800184AC(&D_8008E6AC, player - 1);
                break;
            case 6:
                func_800184E0(&D_8008E6AC, player - 1);
                break;
            case 7:
                func_8001850C(&D_8008E6AC, player - 1);
                break;
            }
            step++;
            if (step >= 9) {
                func_80018590(&D_8008E6AC, player - 1);
                again = 0;
            }
        } else if (func_80061E1C(form, player) == 2) {
            if (step == 8) {
                step = 0;
            } else {
                again = 0;
            }
            func_80018540(&D_8008E6AC, player - 1);
        }
    } while (again);
    func_80060624(form);
    }
    return done;
}

/* A player's controls set-up: with an analog pad, form 0x59 (4B16C) picks
   one of two set-ups (func_80014C30, func_80014E70) until one is done;
   with a digital one, func_80014C30's.  Non-zero when it is done. */
s32 func_800150BC(s32 player) {
    UnkStruct_800609B8 *form;
    s32 done = 0;
    s32 again = 1;
    s32 analog;
    s32 kind;
    s32 r;

    while (1) {
        if (!again) {
            break;
        }
        analog = 0;
        if (func_80017D0C(&D_8008E6AC, player - 1) == 1 || func_80017D0C(&D_8008E6AC, player - 1) == 2) {
            analog = 1;
        }
        if (analog) {
            form = func_8006213C(&D_801DF20C, 0x59);
            if (form == NULL) {
                again = 0;
            } else {
                func_80060C00(form, player);
                while (1) {
                    func_80061A38(form);
                    if (func_80061E1C(form, player) == 0) {
                        done = 1;
                        again = 0;
                        break;
                    }
                    if (func_80061E1C(form, player) == 1) {
                        break;
                    }
                    if (func_80061E1C(form, player) == 2) {
                        again = 0;
                        break;
                    }
                }
                func_80060624(form);
            }
            if (again) {
                kind = func_80061D68(form, player);
                if (kind == 1) {
                    r = func_80014C30(player);
                } else if (kind == 2) {
                    r = func_80014E70(player);
                } else {
                    continue;
                }
                if (r != 0) {
                    done = 1;
                    again = 0;
                }
            }
        } else {
            done = func_80014C30(player);
            again = 0;
        }
    }
    return done;
}

/* Loads a level (28D28's func_800385B8) unless it is the one loaded,
   showing LMAPDEMO.TIM and the CD-wait squares meanwhile when asked: 1
   when it is loaded, 0 (and the game's state 7) when not. */
s32 func_8001524C(s32 level, s32 show) {
    s32 ok;

    if (D_801F8580 == level) {
        ok = 1;
    } else {
        D_801F855C = D_801F8558;
        D_801F8564 = D_801F8560;
        if (D_801F8560 == 0) {
            D_801F8560 = func_8002BD2C(&D_800D62E0);
        }
        D_801F8580 = -1;
        heap_set_bottom(&D_8010304C, level_bottom(&D_800D8DE8));
        if (show) {
            func_80014688(D_80010030);
            func_80014398();
        }
        play_sound(&D_8008EBD0, 0x1A);
        if (func_800385B8(&D_800D8DE8, level, 1) == 0 || D_801F8580 != level) {
            D_801F8544 = 7;
            ok = 0;
        } else {
            ok = 1;
        }
        if (show) {
            func_8001B218(&D_80085CE8);
            D_801F8510 = 0;
        }
    }
    return ok;
}

/* The front end: D_801F8544 is the state (the menus' forms, 4B16C; a
   level loaded and played, func_8001482C, func_80012D50, func_800130C8),
   until it is 0x15. */
void func_80015388(void) {
    s32 level;
    s32 show;
    s32 back;
    s32 choice;
    s32 i;
    s32 n;
    s32 loop;
    s32 apply;
    s32 players;
    UnkStruct_800609B8 *form;
    UnkStruct_8005C79C *item;

    DrawSyncCallback(func_800141C8);
    func_800194A4();
    if (D_801F856C == 0 && func_8005C3F0(&D_801014A4) != 0) {
        func_8005BA8C(&D_801014A4);
    }
    while (1) {
        if (D_801F8544 == 0x15) {
            break;
        }
        func_8001B424(&D_80085CE8);
        switch (D_801F8544) {
        case 0:
            func_80014A0C();
            if (D_801F8570 != 0) {
                D_801F8544 = 4;
            } else {
                D_801F8544 = 7;
            }
            break;
        case 2:
            func_80012C48(1);
            D_801F8544 = 7;
            break;
        case 1:
            func_80012C48(2);
            D_801F8544 = 7;
            break;
        case 3:
            func_8005B434(&D_801014A4);
            func_800599B0(&D_8008EBD0);
            func_8001482C(level);
            if (D_801F8580 != level) {
                D_801F8544 = 7;
                break;
            }
            if (D_801F856C == 0) {
                D_801F8574 = D_801F853C + 0xA8C;
            } else {
                D_801F8574 += D_801F853C;
            }
            func_80012D50(&D_8008527C);
            func_800130C8(&D_8008527C);
            if (D_801F8544 != 0x15) {
                D_801F8544 = 7;
            }
            func_80059F64(&D_8008EBD0);
            func_80059E24(&D_8008EBD0);
            break;
        case 4:
            D_8008E6AC.unk1C = 0;
            D_8008E6AC.unk18 = 0;
            D_8008E6AC.unk14 = 0;
            D_801F8578 = 1;
            D_801F8584 = 0;
            D_801F8558 = 1;
            level = func_8002BE10(&D_800D62E0);
            D_801F8560 = level;
            D_801F8514[0] = func_8002BDC8(&D_800D62E0);
            if (level == 0) {
                if (D_801F856C != 0) {
                    D_801F8544 = 0x15;
                } else {
                    D_801F8544 = 7;
                }
            } else {
                D_801F8544 = 3;
            }
            break;
        case 19:
            if (D_801F856C != 0) {
                D_801F8544 = 0x15;
                break;
            }
            if (func_8001524C(0, show) != 0) {
                show = 0;
                form = func_8006213C(&D_801DF20C, 0x3E8);
                if (form != NULL) {
                    func_8005BCE0(&D_801014A4, form);
                    func_80060C00(form, 1);
                    while (1) {
                        func_80061A38(form);
                        if (func_80061E1C(form, 0) == 1) {
                            if (D_801014A4.unk2C != 0) {
                                D_801F8544 = 9;
                                level = D_801014A4.unk2C;
                            } else {
                                level = func_8002BD2C(&D_800D62E0);
                                D_801F8544 = 2;
                            }
                            break;
                        }
                        if (func_80061E1C(form, 0) == 2) {
                            D_801F8544 = 0x12;
                            back = 0x13;
                            break;
                        }
                    }
                    func_80060624(form);
                }
            }
            break;
        case 20:
            if (D_801F856C != 0) {
                D_801F8544 = 0x15;
                break;
            }
            if (func_8001524C(0, show) != 0) {
                show = 0;
                form = func_8006213C(&D_801DF20C, 0x3E9);
                if (form != NULL) {
                    func_8005BCE0(&D_801014A4, form);
                    func_80060C00(form, 1);
                    while (1) {
                        func_80061A38(form);
                        if (func_80061E1C(form, 0) == 1) {
                            if (D_801F8558 == 0) {
                                D_801F8544 = 0x13;
                            } else {
                                D_801F8544 = 8;
                                level = D_801014A4.unk2C;
                                if (level == 0) {
                                    level = func_8002BD2C(&D_800D62E0);
                                    D_801F8544 = 2;
                                }
                            }
                            break;
                        }
                        if (func_80061E1C(form, 0) == 2) {
                            back = 0x14;
                            D_801F8544 = 0x12;
                            break;
                        }
                    }
                    func_80060624(form);
                }
            }
            break;
        case 22:
            form = func_8006213C(&D_801DF20C, 0x32);
            if (form == NULL) {
                break;
            }
            func_80059EB4(&D_8008EBD0);
            func_80060C00(form, D_801F8590[0] + 1);
            if (D_801F8578 == 2) {
                item = func_800606B8(form, 4);
                item->unk20_8 = 0;
                item->unk20_12 = 1;
            }
            while (1) {
                func_80061A38(form);
                if (func_8001944C(&level) != 0) {
                    if (level == 0xB) {
                        D_801F8544 = 5;
                    }
                    break;
                }
                if (func_80061E1C(form, D_801F8590[0] + 1) == 0) {
                    D_801F8544 = 0xD;
                    break;
                }
                if (func_80061E1C(form, D_801F8590[0] + 1) == 1) {
                    switch (func_80061D68(form, D_801F8590[0] + 1)) {
                    case -2:
                        D_801F8544 = 0x1A;
                        break;
                    case 0:
                        D_801F8544 = 0x11;
                        back = 0x16;
                        break;
                    case 1:
                        D_801F8544 = 0x17;
                        break;
                    case 2:
                        D_801F8544 = 7;
                        break;
                    case 3:
                        D_801F8544 = 0xD;
                        break;
                    case 4:
                        D_801F8544 = 0x18;
                        break;
                    }
                    break;
                }
                if (func_80061E1C(form, D_801F8590[0] + 1) == 2) {
                    D_801F8544 = 0xD;
                    break;
                }
            }
            func_80060624(form);
            break;
        case 23:
            if (D_801F856C != 0) {
                D_801F8544 = 0xD;
                break;
            }
            loop = 1;
            apply = 0;
            form = func_8006213C(&D_801DF20C, D_801F8578 == 2 ? 0x34 : 0x33);
            if (form == NULL) {
                break;
            }
            back = D_801F8544;
            func_80060720(form, 0xC, D_8008EBD0.unk2);
            func_80060720(form, 0xD, D_8008EBD0.unk4);
            func_80060720(form, 0xE, D_8008EBD0.unk6);
            func_80060720(form, 0x14, D_80101484.unk0[D_801F8590[0]]->unkC);
            func_80060720(form, 0x15, D_801F8594[D_801F8590[0]]);
            if (D_801F8578 == 2) {
                func_80060720(form, 0x17, D_80085CA0[D_801F8580]);
            }
            func_80060C00(form, D_801F8590[0] + 1);
            while (1) {
                if (!loop) {
                    break;
                }
                func_80061A38(form);
                D_8008EBD0.unk2 = func_800606E0(form, 0xC);
                D_8008EBD0.unk4 = func_800606E0(form, 0xD);
                D_8008EBD0.unk6 = func_800606E0(form, 0xE);
                func_800599B0(&D_8008EBD0);
                if (func_80061E1C(form, D_801F8590[0] + 1) == 0) {
                    D_801F8544 = 0xD;
                    apply = 1;
                    loop = 0;
                }
                if (func_80061E1C(form, D_801F8590[0] + 1) == 1) {
                    switch (func_80061D68(form, D_801F8590[0] + 1)) {
                    case 1:
                        D_801F8544 = 0x10;
                        choice = func_80061E3C(form) + 1;
                        loop = 0;
                        break;
                    case 5:
                    case 6:
                    case 7:
                    case 8:
                        apply = 1;
                        D_801F8544 = 0xD;
                        loop = 0;
                        break;
                    }
                }
                if (func_80061E1C(form, D_801F8590[0] + 1) == 2) {
                    apply = 0;
                    D_801F8544 = 0x16;
                    break;
                }
            }
            if (apply) {
                D_80101484.unk0[D_801F8590[0]]->unkC = func_800606E0(form, 0x14);
                D_801F8594[D_801F8590[0]] = func_800606E0(form, 0x15);
                if (D_801F8578 == 2) {
                    D_80085CA0[D_801F8580] = func_800606E0(form, 0x17);
                }
            }
            func_80060624(form);
            break;
        case 24: {
            /* This block runs on to case 10: case 24's saved game and case
               10's last selections share one stack slot, after level's
               (GCC 2.7.2 gives every block variable a slot of its own, and
               level's comes when case 22 first takes its address). */
            union {
                UnkStruct_801014A4 save;
                s32 sel[2];
            } buf;

#ifdef TARGET_PC
            /* func_8005B4AC doesn't fill the items held (unk1D8): it reads
               them, and clears those whose spawn points have objects out.
               On the PlayStation they are what the stack held, but nothing
               reads them after (func_8005BCE0 takes D_801014A4's), so on
               the port they are 0, not whatever the host's stack held. */
            memset(&buf, 0, sizeof(buf));
#endif
            form = func_8006213C(&D_801DF20C, 0x3C);
            if (form != NULL) {
                func_8005B4AC(&buf.save);
                func_8005BCE0(&buf.save, form);
                func_80060C00(form, D_801F8590[0] + 1);
                while (1) {
                    func_80061A38(form);
                    if (func_80061E1C(form, D_801F8590[0] + 1) == 0) {
                        break;
                    }
                    if (func_80061E1C(form, D_801F8590[0] + 1) == 1) {
                        break;
                    }
                }
                func_80060624(form);
            }
            D_801F8544 = 0xD;
            break;
        case 17:
            form = func_8006213C(&D_801DF20C, 0x1F);
            if (form == NULL) {
                D_801F8544 = 7;
                break;
            }
            func_80060C00(form, 1);
            while (1) {
                func_80061A38(form);
                if (func_80061E1C(form, 1) == 1) {
                    if (func_8005C564(&D_801014A4, func_80061D68(form, 1)) != 0) {
                        func_8005BA8C(&D_801014A4);
                        level = D_801014A4.unk2C;
                        if (D_801F8558 != 0) {
                            D_801F8544 = 8;
                        } else {
                            D_801F8544 = 9;
                        }
                    }
                    break;
                }
                if (func_80061DEC(form) == 2) {
                    D_801F8544 = back;
                    break;
                }
            }
            func_80060624(form);
            break;
        case 18:
            form = func_8006213C(&D_801DF20C, 0x1E);
            if (form == NULL) {
                D_801F8544 = 7;
                break;
            }
            func_80060C00(form, 1);
            while (1) {
                func_80061A38(form);
                if (func_80061E1C(form, 1) == 1) {
                    func_8005C12C(&D_801014A4, func_80061D68(form, 1));
                }
                if (func_80061DEC(form) == 2) {
                    D_801F8544 = back;
                    break;
                }
            }
            func_80060624(form);
            break;
        case 16:
            if (func_800150BC(choice) != 0) {
                if (back == 0x17) {
                    back = 0xD;
                } else {
                    back = 7;
                }
            }
            D_801F8544 = back;
            break;
        case 6:
            if (func_8001524C(0, 1) == 0) {
                break;
            }
            loop = 1;
            form = func_8006213C(&D_801DF20C, 0xC);
            if (form == NULL) {
                break;
            }
            back = D_801F8544;
            func_80060720(form, 0xA, D_801F854C);
            func_80060720(form, 0xC, D_8008EBD0.unk2);
            func_80060720(form, 0xD, D_8008EBD0.unk4);
            func_80060720(form, 0xE, D_8008EBD0.unk6);
            func_80060720(form, 0xF, D_801F8558);
            func_80060C00(form, 1);
            while (1) {
                if (!loop) {
                    break;
                }
                func_80061A38(form);
                D_801F854C = func_800606E0(form, 0xA);
                D_8008EBD0.unk2 = func_800606E0(form, 0xC);
                D_8008EBD0.unk4 = func_800606E0(form, 0xD);
                D_8008EBD0.unk6 = func_800606E0(form, 0xE);
                func_800599B0(&D_8008EBD0);
                D_801F8558 = func_800606E0(form, 0xF);
                if (func_80061E1C(form, 0) == 0) {
                    D_801F8544 = 7;
                    loop = 0;
                }
                if (func_80061E1C(form, 0) == 1) {
                    switch (func_80061D68(form, 0)) {
                    case 1:
                        D_801F8544 = 0x10;
                        choice = func_80061E3C(form) + 1;
                        loop = 0;
                        break;
                    case 5:
                        D_801F8544 = 1;
                        loop = 0;
                        break;
                    }
                }
                if (func_80061E1C(form, 0) == 2) {
                    D_801F8544 = 7;
                    loop = 0;
                }
            }
            func_80060624(form);
            break;
        case 7:
            func_80059E24(&D_8008EBD0);
            func_8005B434(&D_801014A4);
            func_800599B0(&D_8008EBD0);
            if (D_801F856C != 0) {
                if (D_801F8570 != 0) {
                    D_801F8544 = 4;
                    break;
                }
                D_801F8544 = 8;
                level = func_8002BD2C(&D_800D62E0);
                D_801F8560 = level;
                break;
            }
            if (func_8001524C(0, 1) == 0) {
                break;
            }
            func_8002A4A8();
#ifdef TARGET_PC
            if (port_debug_menu()) {
                /* --debug-menu: state 0x19 (what the main menu's item -2
                   gives, below), with what makes func_8002BCB8 true */
                D_801014CE = 0xE3;
                D_801F8544 = 0x19;
                break;
            }
#endif
            form = func_8006213C(&D_801DF20C, 1);
            if (form == NULL) {
                break;
            }
            func_80060C00(form, 1);
            D_8008E6AC.unk10 = D_801F853C;
            while (1) {
                func_80061A38(form);
                if (func_80019478(&level) != 0) {
                    if (level == 0xB) {
                        D_801F8544 = 5;
                    }
                    break;
                }
                if (func_80061E1C(form, 0) == 1) {
                    switch (func_80061D68(form, 0)) {
                    case -2:
                        D_801F8544 = 0x19;
                        break;
                    case 0:
                        D_801F8544 = 8;
                        level = func_8002BD2C(&D_800D62E0);
                        D_801F8560 = level;
                        break;
                    case 1:
                        D_801F8544 = 0xA;
                        break;
                    case 2:
                        D_801F8544 = 0x11;
                        back = 7;
                        break;
                    case 3:
                        D_801F8544 = 6;
                        break;
                    }
                    break;
                }
                if (D_801F853C - D_8008E6AC.unk10 >= 0x709) {
                    D_801F8570 = 1;
                    D_801F8544 = 4;
                    break;
                }
            }
            func_80060624(form);
            break;
        case 8:
            D_801F8578 = 1;
            if (func_8001524C(0, 1) == 0) {
                break;
            }
            func_8002A4A8();
            form = func_8006213C(&D_801DF20C, 0xB);
            if (form == NULL) {
                D_801F8544 = 7;
                break;
            }
            D_801F8514[0] = 0;
            func_80060720(form, 0xA, 0);
            func_80060C00(form, 1);
            if (D_801F8550 == 0) {
                form->unk24 = 0xA;
                form->unk28 = 0xFFFF;
            }
            while (1) {
                func_80061E70(form, 0xA);
                func_80061E70(form, 0x14);
                func_80056914();
                func_80057180();
                func_80061A38(form);
                if (func_80014A0C_pads()) {
                    D_801F8544 = 0x15;
                    break;
                }
                if (func_80061E1C(form, 1) == 1) {
                    D_801F8514[0] = func_800606E0(form, 0xA);
                    D_801F8544 = 9;
                    break;
                }
                if (func_80061DEC(form) == 2) {
                    if (D_801F856C != 0) {
                        D_801F8544 = 0x15;
                    } else {
                        D_801F8544 = 7;
                    }
                    break;
                }
            }
            func_80060624(form);
            break;
        case 5:
            D_801F8514[0] = 1;
            D_801F8578 = 1;
            level = 0xB;
            func_8001482C(0xB);
            if (D_801F8580 != level) {
                D_801F8544 = 7;
                break;
            }
            func_80012D50(&D_8008527C);
            D_801F8544 = 0xD;
            break;
        case 9:
            D_801F8578 = 1;
            func_8001482C(level);
            if (D_801F8580 != level) {
                D_801F8544 = 7;
                break;
            }
            func_80012D50(&D_8008527C);
            D_801F8544 = 0xD;
            break;
        case 10:
            buf.sel[1] = 0;
            buf.sel[0] = 0;
            form = func_8006213C(&D_801DF20C, 0x15);
            if (form == NULL) {
                D_801F8544 = 7;
                break;
            }
            D_801F859C[1] = 0;
            D_801F859C[0] = 0;
            D_801F8514[1] = 0;
            D_801F8514[0] = 0;
            if (D_801F8550 == 0) {
                form->unk24 = 0xA;
                form->unk28 = 0x14;
            }
            players = D_801F8578;
            D_801F8578 = 2;
            func_80060720(form, 0xA, D_801F8514[0]);
            func_80060720(form, 0x14, D_801F8514[1]);
            func_80060C00(form, 0);
            while (1) {
                func_80061E70(form, 0xA);
                func_80061E70(form, 0x14);
                func_80056914();
                func_80057180();
                func_80061A38(form);
                if (form->unk18[0] != buf.sel[0] || form->unk18[1] != buf.sel[1]) {
                    play_sound(&D_8008EBD0, 0x1F);
                    buf.sel[0] = form->unk18[0];
                    buf.sel[1] = form->unk18[1];
                }
                if (func_80061DEC(form) == 1) {
                    D_801F8514[0] = func_800606E0(form, 0xA);
                    D_801F8514[1] = func_800606E0(form, 0x14);
                    choice = func_80061E3C(form) + 1;
                    D_801F8544 = 0xB;
                    break;
                }
                if (func_80061DEC(form) == 2) {
                    D_801F8544 = 7;
                    break;
                }
            }
            D_801F8578 = players;
            func_80060624(form);
            break;
        } /* (case 24's block) */
        case 11:
            if (func_8001524C(0, 1) == 0) {
                break;
            }
            form = func_8006213C(&D_801DF20C, 0x14);
            func_8002A4A8();
            if (form == NULL) {
                D_801F8544 = 7;
            } else {
                func_80060C00(form, choice);
                while (1) {
                    func_80061A38(form);
                    level = func_80061D68(form, choice);
                    func_80060720(form, 0xC8, level - 1);
                    func_80060720(form, 0x64, level - 1);
                    if (func_80061E1C(form, choice) == 1) {
                        if (D_800D6324.unk0[level] != 0) {
                            D_801F8544 = 0xC;
                            play_sound(&D_8008EBD0, 0x1F);
                            break;
                        }
                        play_sound(&D_8008EBD0, 5);
                    }
                    if (func_80061E1C(form, choice) == 2) {
                        D_801F8544 = 0xA;
                        break;
                    }
                }
                func_80060624(form);
            }
            if (D_801F8544 == 0xC) {
                form = func_8006213C(&D_801DF20C, 0x1D);
                if (form != NULL) {
                    func_80060C00(form, choice);
                    func_80061DA0(form, choice, level);
                    func_80060720(form, 0xC8, level - 1);
                    func_80060720(form, 0x64, level - 1);
                    func_80061A38(form);
                    VSync(0);
                    func_80061A38(form);
                }
            }
            break;
        case 12:
            func_8005B434(&D_801014A4);
            D_801F8580 = -1;
            heap_set_bottom(&D_8010304C, level_bottom(&D_800D8DE8));
            func_80014398();
            func_800385B8(&D_800D8DE8, level, 2);
            func_8001B218(&D_80085CE8);
            D_801F8510 = 0;
            func_80059D40(&D_8008EBD0, D_800D6324.unk30[D_801F8580], 1, 1);
            if (D_801F8580 != level) {
                D_801F8544 = 7;
                break;
            }
            func_80012D50(&D_8008527C);
            D_801F8544 = 0xD;
            break;
        case 13:
            func_800130C8(&D_8008527C);
            func_80059F64(&D_8008EBD0);
            if (D_801F856C != 0) {
                D_801F8544 = 0x15;
            }
            break;
        case 47:
            D_801F8544 = 0xD;
            break;
        case 48:
            break;
        case 14:
            play_sound(&D_8008EBD0, 0x1A);
            n = 5;
            while (1) {
                if (!(n < 0x28)) {
                    break;
                }
                play_sound(&D_8008EBD0, 3);
                play_sound(&D_8008EBD0, 8);
                for (i = 0; i < n; i++) {
                    VSync(0);
                }
                func_80059A14(&D_8008EBD0);
                n += n / 3;
            }
            for (i = 0; i < 0x3C; i++) {
                VSync(0);
                func_80059A14(&D_8008EBD0);
            }
            func_80059F64(&D_8008EBD0);
            func_80059E24(&D_8008EBD0);
            if (D_801F8580 == 0xB) {
                D_801F8544 = 7;
                break;
            }
            switch (D_801F8548) {
            case 2:
            case 3:
            case 4:
                if (D_801F8558 != 0) {
                    D_801F8544 = 8;
                } else {
                    D_801F8544 = 9;
                }
                D_801F8584 = 0;
                break;
            case 5:
            case 6:
                func_8005B4AC(&D_801014A4);
                if (++D_801F8584 >= D_800D62E0.unk20[D_801014A4.unk2C]) {
                    show = 0;
                    if (D_801F856C == 0 && D_801F8570 == 0) {
                        switch (D_801014A4.unk2C) {
                        case 1:
                            func_80012C48(3);
                            show = 1;
                            break;
                        case 3:
                            func_80012C48(4);
                            show = 1;
                            break;
                        case 5:
                            func_80012C48(5);
                            show = 1;
                            break;
                        case 8:
                            func_80012C48(6);
                            show = 1;
                            break;
                        case 10:
                            D_801F8544 = 2;
                            show = 1;
                            break;
                        case 11:
                            D_801F8544 = 7;
                            break;
                        }
                    }
                    if (D_801F8544 == 0xE) {
                        D_801014A4.unk2C = func_8002BD74(&D_800D62E0, D_801014A4.unk2C);
                        D_801F8584 = 0;
                        D_801F8544 = 0x14;
                    }
                } else {
                    D_801F8544 = 9;
                }
                break;
            case 0:
                choice = 1;
                D_801F8544 = 0xB;
                break;
            case 1:
                choice = 2;
                D_801F8544 = 0xB;
                break;
            }
            break;
        case 25:
            if (func_8002BCB8(&D_800D62E0) == 0) {
                D_801F8544 = 7;
                break;
            }
            func_800194E8(&level);
            if (level == 0xB) {
                D_801F8544 = 5;
            }
            D_801F8560 = level;
            break;
        case 26:
            if (func_8002BCB8(&D_800D62E0) != 0) {
                func_8001A0E4(&level);
                if (level == 0xB) {
                    D_801F8544 = 5;
                }
                D_801F8560 = level;
            } else {
                D_801F8544 = 0x16;
            }
            break;
        }
    }
    func_80014688(D_8001004C);
    func_80059F64(&D_8008EBD0);
    func_80059E24(&D_8008EBD0);
    for (i = 0; i < 10; i++) {
        func_80059A14(&D_8008EBD0);
        VSync(0);
    }
}

/* The game: set-up, the movie, the front end (func_80015388), shut-down. */
#ifdef TARGET_PC
/* (the host has the program's main, port/host/main.c, which calls this) */
#define main sr_main
#endif
s32 main(void) {
    s32 i;
#if VERSION_EU
    s32 frame;
#endif

#if VERSION_EU
    SetVideoMode(MODE_PAL);
    frame = 0;
#endif
    func_8001420C();
    SetDispMask(0);
    D_80085C50 = D_80085448;
    D_80085C48 = 0x200;
    D_80085C4C = 0;
    SetMem(2);
    func_8001428C();
    func_8001BA78(&D_80085CE8);
    D_801F85E8 = heap_bottom(&D_8010304C);
    func_80059588(&D_8008EBD0);
    func_8006241C(&D_801DF20C);
    D_801F85E8 = heap_bottom(&D_8010304C) - D_801F85E8;
    level_set_bottom(&D_800D8DE8, heap_bottom(&D_8010304C));
    func_800599B0(&D_8008EBD0);
    func_80059A14(&D_8008EBD0);
    func_80059A14(&D_8008EBD0);
    func_80059A14(&D_8008EBD0);
    D_801F856C = 0;
    D_801F8570 = 0;
    D_801F8574 = -1;
    track_set_offset(&D_8008EBD0, 0);
#if VERSION_EU
#ifdef TARGET_PC
    if (!port_skip_intro(1)) { /* --skip-intro: not the anti-piracy screen */
#endif
    SetDispMask(1);
    func_80014688(D_80010078_eu);
    do {
        VSync(0);
        frame++;
    } while (frame < 200);
    SetDispMask(0);
#ifdef TARGET_PC
    }
#endif
#endif
    func_80012C48(0);
    SetDispMask(0);
    func_80012B70();
    D_801F863C = 0;
    D_801F8644 = 1;
    D_801F854C = 1;
    D_801F8648 = 0;
    D_801F8550 = 0;
    D_801F8554 = 0;
    D_801F8640 = 0;
    D_801F8568 = 0;
    func_800573B0(&D_80102C30);
    D_80085CA0[1] = 2;
    D_80085CA0[2] = 2;
    D_80085CA0[3] = 2;
    D_80085CA0[4] = 2;
    D_80085CA0[5] = 2;
    D_80085CA0[6] = 2;
    D_80085CA0[7] = 2;
    D_80085CA0[8] = 2;
    for (i = 0; i < 2; i++) {
        D_801F8594[i] = 1;
        D_801F8514[i] = 0;
        D_801F85C0[i] = 1;
        D_801F85C8[i] = 1;
        D_801F859C[i] = 0;
        D_801F85B8[i] = 0;
    }
    D_801F855C = 1;
    D_801F8558 = 1;
    D_801F8564 = 1;
    D_801F853C = 0;
    D_801F8538 = 0;
    D_801F8544 = 0;
    D_801F8580 = -1;
    D_801F8560 = 1; /* fake: set after the -1, so the 1 stays in $v0 while the -1 is loaded (into $v1, early); the scheduler still stores it fourth */
    D_801F8588 = 0;
    D_801F85B4[0] = 2;
    func_8005B3C4(&D_801014A4);
    SetDispMask(1);
    func_80015388();
    CdControl(CdlStop, NULL, NULL);
    DrawSyncCallback(NULL);
    VSyncCallback(NULL);
    func_80014360();
    func_80014254();
    DrawSync(0);
    return 0;
}

/* Opens the memory card's events, software (func_800177A0) then hardware
   (func_800178A8), starts the card and enables them: 0 when one fails. */
s32 func_80016ED0(void) {
    D_801F8A04 = 0;
    EnterCriticalSection();
    if ((D_801F8A08 = OpenEvent(0xF4000001, 0x0004, 0x2000, NULL)) == -1) {
        return 0;
    }
    if ((D_801F8A0C = OpenEvent(0xF4000001, 0x8000, 0x2000, NULL)) == -1) {
        return 0;
    }
    if ((D_801F8A10 = OpenEvent(0xF4000001, 0x0100, 0x2000, NULL)) == -1) {
        return 0;
    }
    if ((D_801F8A14 = OpenEvent(0xF4000001, 0x2000, 0x2000, NULL)) == -1) {
        return 0;
    }
    if ((D_801F8A18 = OpenEvent(0xF0000011, 0x0004, 0x2000, NULL)) == -1) {
        return 0;
    }
    if ((D_801F8A1C = OpenEvent(0xF0000011, 0x8000, 0x2000, NULL)) == -1) {
        return 0;
    }
    if ((D_801F8A20 = OpenEvent(0xF0000011, 0x0100, 0x2000, NULL)) == -1) {
        return 0;
    }
    if ((D_801F8A24 = OpenEvent(0xF0000011, 0x2000, 0x2000, NULL)) == -1) {
        return 0;
    }
    ExitCriticalSection();
    InitCARD(1);
    StartCARD();
    _bu_init();
    ChangeClearPAD(0);
    if (EnableEvent(D_801F8A08) == 0) {
        return 0;
    }
    if (EnableEvent(D_801F8A0C) == 0) {
        return 0;
    }
    if (EnableEvent(D_801F8A10) == 0) {
        return 0;
    }
    if (EnableEvent(D_801F8A14) == 0) {
        return 0;
    }
    if (EnableEvent(D_801F8A18) == 0) {
        return 0;
    }
    if (EnableEvent(D_801F8A1C) == 0) {
        return 0;
    }
    if (EnableEvent(D_801F8A20) == 0) {
        return 0;
    }
    if (EnableEvent(D_801F8A24) == 0) {
        return 0;
    }
    return 1;
}

/* Opens and enables the memory card's software events (func_800177A0's):
   0 when one fails, still in the critical section. */
s32 func_800170CC(void) {
    EnterCriticalSection();
    CloseEvent(D_801F8A08);
    CloseEvent(D_801F8A0C);
    CloseEvent(D_801F8A10);
    CloseEvent(D_801F8A14);
    if ((D_801F8A08 = OpenEvent(0xF4000001, 0x0004, 0x2000, NULL)) == -1) {
        return 0;
    }
    if ((D_801F8A0C = OpenEvent(0xF4000001, 0x8000, 0x2000, NULL)) == -1) {
        return 0;
    }
    if ((D_801F8A10 = OpenEvent(0xF4000001, 0x0100, 0x2000, NULL)) == -1) {
        return 0;
    }
    if ((D_801F8A14 = OpenEvent(0xF4000001, 0x2000, 0x2000, NULL)) == -1) {
        return 0;
    }
    if (EnableEvent(D_801F8A08) == 0) {
        return 0;
    }
    if (EnableEvent(D_801F8A0C) == 0) {
        return 0;
    }
    if (EnableEvent(D_801F8A10) == 0) {
        return 0;
    }
    if (EnableEvent(D_801F8A14) == 0) {
        return 0;
    }
    ExitCriticalSection();
#ifdef TARGET_PC
    /* the PlayStation returns ExitCriticalSection's $v0 (its caller
       doesn't look) */
    return 1;
#endif
}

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

/* Checks the memory card in slot 1 (func_800177A0's events: 0 I/O done,
   1 error, 2 timeout, 3 new card), until it gets an answer: 1 the card
   already loaded, 4 a card it loaded (_card_load), 2 one whose load ended
   in a new-card event, 3 none (a timeout), -1 an error.  D_801F8AF0 is 1
   while a card is loaded. */
s32 func_80017300(void) {
    while (1) {
        _new_card();
        _card_info(0);
        switch (func_800177A0()) {
        case 1:
            return -1;
        case 2:
            D_801F8AF0 = 0;
            return 3;
        case 0:
            if (D_801F8AF0 == 0) {
                TestEvent(D_801F8A18);
                TestEvent(D_801F8A1C);
                TestEvent(D_801F8A20);
                TestEvent(D_801F8A24);
                _card_clear(0);
                if (func_800178A8() != 0) {
                    break;
                }
                func_8001791C();
                func_800170CC();
                _card_load(0);
                switch (func_800177A0()) {
                case 0:
                    D_801F8AF0 = 1;
                    return 4;
                case 1:
                    break;
                case 2:
                    break;
                case 3:
                    D_801F8AF0 = 0;
                    return 2;
                }
            } else {
                D_801F8AF0 = 1;
                return 1;
            }
            break;
        case 3:
            TestEvent(D_801F8A18);
            TestEvent(D_801F8A1C);
            TestEvent(D_801F8A20);
            TestEvent(D_801F8A24);
            _card_clear(0);
            if (func_800178A8() != 0) {
                break;
            }
            func_8001791C();
            _card_load(0);
            switch (func_800177A0()) {
            case 0:
                D_801F8AF0 = 1;
                return 4;
            case 1:
                break;
            case 2:
                break;
            case 3:
                D_801F8AF0 = 0;
                return 2;
            }
            break;
        }
    }
}

/* The memory card's free blocks (of 15), or -1 without a card. */
s32 func_80017500(void) {
    struct DIRENTRY dir;
    struct DIRENTRY *found;
    s32 used;
    u8 i;
    u32 tries;
    s32 state;

    used = 0;
    state = func_80017300();
    if (state != 1) {
        return -1;
    }
#ifndef TARGET_PC
    /* fake: an empty asm reading state keeps it live past the test, so GCC
       keeps func_80017300's result in a register of its own ($v1, copied
       from $v0, with 1 in $v0), as the original does; without a later use
       combine folds the copy into the test.  No C use that emits no code
       survives to flow, and none other matches */
    __asm__ volatile("" : : "r"(state));
#endif
    i = 0;
    tries = 7;
    while ((found = firstfile2(D_801F8520, &dir)) == NULL) {
        i++;
        if (i >= tries) {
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

/* Deletes a memory card file ("bu00:" + name). */
void func_800175A8(char *name) {
    char path[32];

    strcpy(path, "bu00:");
    strcat(path, name);
    erase(path);
}

/* Lists the memory card's files (name: a pattern after "bu00:", or NULL)
   into dirs, 15 at most: how many, or -1 without a card. */
s32 func_800175F0(struct DIRENTRY *dirs, char *name) {
    char path[32];
    s32 n = 0;
    u8 i;
    u32 tries;
    struct DIRENTRY *found;
    s32 state;

    state = func_80017300();
    if (state == 1) {
#ifndef TARGET_PC
        /* fake: as in func_80017500, an empty asm reading state keeps
           func_80017300's result in $v1 past the test (1 in $v0) */
        __asm__ volatile("" : : "r"(state));
#endif
        strcpy(path, "bu00:");
        if (name != NULL) {
            strcat(path, name);
        }
        i = 0;
        tries = 7;
        while ((found = firstfile2(path, dirs)) == NULL) {
            i++;
            if (i >= tries) {
                break;
            }
        }
        if (found != NULL) {
            do {
                n++;
                found = nextfile(&dirs[n]);
                if (n == 15) {
                    break;
                }
            } while (found != NULL);
        }
    } else {
        n = -1;
    }
    return n;
}

s32 func_800176E4(void) {
    if (func_8007987C("bu00:") == 1) {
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

/* Reads a memory card file ("bu00:" + name) into buf, trying 7 times: 1
   when it did, -1 when not. */
s8 func_800179AC(char *name, void *buf, s32 size) {
    char path[32];
    s32 fd;
    s32 i;
    s32 err;
    s32 tries;

    strcpy(path, "bu00:");
    strcat(path, name);
    i = 0;
    err = -1; /* fake: -1 in a variable set before the 7, so its register is loaded first (a literal is hoisted out of the loop after it) */
    for (tries = 7; i < tries; i++) {
        fd = open(path, 1);
        if (fd == err) {
            close(-1); /* fake: the -1 itself, not fd (equal here): close(fd) keeps fd in a0 */
            continue;
        }
        if (read(fd, buf, size) != size) {
            close(fd);
            continue;
        }
        if (close(fd) != err) {
            return 1;
        }
    }
    return -1;
}

/* the ASCII of D_80085C60's first 32, by index (func_80017B98): " !\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~".
   The string is 3370's last .rodata, after func_80015388's jump tables
   (the piece objects.<v>.txt calls 9FC): this literal's, once all of
   3370's .rodata is C; extern until then, so the jump tables before it
   can be C one function at a time. */
extern char D_800101FC[];
char *D_801F8530 = D_800101FC;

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

/* 1 when pad i has something new: a button pressed since the last read,
   or (analog) a stick pushed more than half way. */
s32 func_80017D6C(UnkStruct_8008E6AC *pads, s32 i) {
    if (pads->unk68[i].unk0[0] == 0) {
        s32 mask = 0xFFFF << (i * 16);

        if ((pads->unk0 & mask) && !(pads->unk8 & mask)) {
            return 1;
        }
        if (func_80017D0C(pads, i) != 0) {
            s32 pushed = 0;

            if (func_800182AC(pads, i, 5) > 0x800 || func_800182AC(pads, i, 5) < -0x800 ||
                func_800182AC(pads, i, 4) > 0x800 || func_800182AC(pads, i, 4) < -0x800 ||
                func_800182AC(pads, i, 7) > 0x800 || func_800182AC(pads, i, 7) < -0x800 ||
                func_800182AC(pads, i, 6) > 0x800 || func_800182AC(pads, i, 6) < -0x800) {
                pushed = 1;
            }
            return pushed;
        }
    }
    return 0;
}

/* 1 when pad 1's buttons down are exactly these. */
static inline s32 func_80017EEC_only(UnkStruct_8008E6AC *pads, s32 buttons) {
    return (pads->unk0 & 0xFFFF) == buttons;
}

/* Reads the pads (each frame): the buttons down (InitPAD's buffers hold
   them inverted, high byte first), the sequence of buttons pressed
   (func_800181CC), and in a demo or the attract mode what ends it. */
void func_80017EEC(UnkStruct_8008E6AC *pads) {
    u8 *down = (u8 *) &pads->unk0; /* the word's bytes, low first */
    s32 any;

    pads->unk8 = pads->unk0;
#ifdef TARGET_PC
    /* (by value: the host's byte order may be big-endian) */
    (void) down;
    pads->unk0 = pads->unk68[0].unk0[3] | pads->unk68[0].unk0[2] << 8 | pads->unk68[1].unk0[3] << 16
               | (u32) pads->unk68[1].unk0[2] << 24;
#else
    down[0] = pads->unk68[0].unk0[3];
    down[1] = pads->unk68[0].unk0[2];
    down[2] = pads->unk68[1].unk0[3];
    down[3] = pads->unk68[1].unk0[2];
#endif
    pads->unk0 = ~pads->unk0;
    if (func_80017EEC_only(pads, 0xF)) {
        if (pads->unk60 != 0) {
            play_sound(&D_8008EBD0, 0x1F);
        }
        func_800181AC(pads);
    }
    if (!func_80017EEC_only(pads, 0x900)) {
        pads->unkC = D_801F853C;
    }
    func_80059A14(&D_8008EBD0);
    if (func_80017D6C(pads, 0) != 0 && pads->unk60 < 16) {
        pads->unk20[pads->unk60++] = pads->unk0 & 0xFFFF;
    }
    if (D_801F856C != 0) {
        pads->unk18 = 0;
        if (D_801F8570 != 0) {
            if (D_801F853C > D_801F8574) {
                pads->unk14 = 1;
            } else {
                any = 0;
                if (func_80017D6C(pads, 0) != 0 || func_80017D6C(pads, 1) != 0) {
                    any = 1;
                }
                if (any) {
                    pads->unk14 = 1;
                }
            }
        } else {
            if (func_80017D6C(pads, 0) != 0) {
                pads->unk10 = D_801F853C;
            } else if (pads->unk10 + D_801F8574 < D_801F853C) {
                pads->unk14 = 1;
            }
            if (pads->unk0 & 0x100) {
                pads->unk14 = 1;
            }
        }
    } else {
        if (func_80017D6C(pads, 0) != 0) {
            pads->unk10 = D_801F853C;
        }
        if (D_801F8570 != 0) {
            if (func_80017D6C(pads, 0) != 0) {
                pads->unk18 = 1;
                pads->unk1C = 0;
            } else if (D_801F853C > D_801F8574) {
                pads->unk1C = 1;
            }
        } else {
            pads->unk18 = 0;
        }
    }
    if (pads->unk14 != 0) {
        D_801F8544 = 0x15;
    }
    if (pads->unk18 != 0) {
        D_801F8570 = 0;
        D_801F8544 = 7;
    }
    if (pads->unk1C != 0) {
        D_801F8544 = 4;
    }
}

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

s32 func_800182AC(UnkStruct_8008E6AC *pads, s32 i, s32 byte) {
    s32 v = pads->unk68[i].unk0[byte];
    s32 lo = pads->unk68[i].unk28[byte];
    s32 dlo = pads->unk68[i].unkB0[byte];
    s32 dhi = pads->unk68[i].unk1C0[byte];
    s32 hi = pads->unk68[i].unk138[byte];
    s32 below = lo - dlo;
    s32 above = hi - dhi;

    if (below < -31 && above >= 32) {
        if (v < lo) {
            v = -0x1000;
        } else if (v < dlo) {
            v = ((dlo - v) << 12) / below;
        } else if (hi < v) {
            v = 0x1000;
        } else if (dhi < v) {
            v = ((v - dhi) << 12) / above;
        } else {
            v = 0;
        }
    } else {
        v = 0;
    }
    return v;
}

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
