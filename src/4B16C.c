/* 4B16C: the memory card, the saved game and the menus (include/4B16C.h). */
#include "common.h"
#include "psyq/libapi.h"
#include "psyq/libc.h"
#include "psyq/libetc.h"
#include "4B16C.h"
#include "game/display.h"
#include "game/text.h"
#include "game/heap.h"
#include "game/list.h"
#include "B9E8.h"
#include "1C4B8.h"
#include "46130.h"
#include "48A24.h"
#include "49BA0.h"
#include "D924.h"
#include "28D28.h"
#include "3370.h"
#include "259C4.h"
#include "game/level.h"
#include "game/trig.h"
#include "1F950.h"
#include "1CCE8.h"
#include "game/pad.h"
#include "8E34.h"

/* .sbss the C reaches through $gp: a tentative definition until the
   object's .sbss is C (D_801F8AA8: the menu shown) */
UnkStruct_800609B8 *D_801F8AA8;
/* .sdata after 3370's card events, which follow the object's C .sdata
   (D_801F8A28 = -1; still asm).  The original's func_80060624 reaches these
   with lui and func_800628CC through $gp: what an assembler reading the
   file once does with data defined between the two (48A24's D_801F88F0,
   its own .sdata defined after its uses, is reached with lui).  maspsx
   decides for the whole file, so func_80060624 reaches them under other
   names (a fake, see there). */
s32 D_801F8A28;
s32 D_801F8A2C;

/* .rodata's strings, in the original's order (the compiler emits a file's
   strings before its jump tables).  Global: the asm still refers to them
   (.data's and .sdata's pointers, func_800618B4's messages). */
#if VERSION_EU
const char D_80011C48_eu[] = "BESCES-01023";
#endif
const char D_80011C30[] = "BASCUS-94902";
const char D_80011C40[] = "STEEL REIGN";
const char D_80011C4C[] = " CHARLIE";
const char D_80011C58[] = " FOXTROT";
const char D_80011C64[] = " NOVEMBER";
const char D_80011C70[] = "Overwrite? ";
const char D_80011C7C[] = "Format Memory Card? ";
const char D_80011C94[] = "Formatting";
const char D_80011CA0[] = "No Memory Card";
const char D_80011CB0[] = "Accessing";
const char D_80011CBC[] = "Unformatted Memory Card";
#if VERSION_EU
const char D_80011CFC_eu[] = "Save Successful";
#endif
const char D_80011CD4[] = "Load Failed - Reinsert Card";
const char D_80011CF0[] = "Save Failed - Reinsert Card";
#if VERSION_EU
const char D_80011D0C[] = "No Steel Reign Saved Games";
#else
const char D_80011D0C[] = "No Saved Games";
#endif
const char D_80011D1C[] = "Couldn't find form #";
const char D_80011D34[] = "\\STEEL\\MENU\\MENU0.MNU;1";
const char D_80011D4C[] = "\\STEEL\\L{\\MENU{.MNU;1";
const char D_80011D64[] = "\\STEEL\\MENU\\MENUGAME.MNU;1";

/* .sdata, in the original's order (strings of 8 bytes or less are .sdata):
   the save files' name and title, the short words of the files' titles
   (D_801DECDC's, in .data; the long ones are .rodata's, above), then
   func_8005AC20's "bu00:" and the rest, defined after it. */
#if VERSION_EU
char *D_801F8960 = (char *) D_80011C48_eu;
char *D_801F8E7C_eu = (char *) D_80011C30; /* us's saves, read too */
#else
char *D_801F8960 = (char *) D_80011C30;
#endif
char *D_801F8964 = (char *) D_80011C40;
char D_801F8968[] = " ALPHA";
char D_801F8970[] = " BRAVO";
char D_801F8978[] = " DELTA";
char D_801F8980[] = " ECHO";
char D_801F8988[] = " GOLF";
char D_801F8990[] = " HOTEL";
char D_801F8998[] = " INDIA";
char D_801F89A0[] = " JULIET";
char D_801F89A8[] = " KILO";
char D_801F89B0[] = " LIMA";
char D_801F89B8[] = " MIKE";
char D_801F89C0[] = " OSCAR";
char D_801F89C8[] = " PAPA";
extern char D_801F89D8[]; /* "(Empty)" */
extern char D_801F89E0[]; /* "Saving" */
extern char D_801F89E8[]; /* "Loading" */
extern char D_801F89F0[]; /* "Yes" */
extern char D_801F89F4[]; /* "No" */
extern char *D_801F89F8;
extern char *D_801F89FC;
extern char *D_801F8A00;

/* The next word of a stream. */
static inline s32 stream_word(UnkStruct_800593A0 *stream) {
    u8 *p;

    p = stream->unk4;
    stream->unk4 = p + 4;
#ifdef TARGET_PC
    return (s32) (p[0] | p[1] << 8 | p[2] << 16 | (u32) p[3] << 24); /* (the disc's order) */
#else
    return *(s32 *) p;
#endif
}

/* Moves a text cursor to (x, y), each where it is when < 0 (as
   func_800628CC does). */
static inline void text_moveto(UnkStruct_80062DA0 *t, s16 x, s16 y) {
    if (x >= 0) {
        t->unk0 = x;
        t->unkC = x;
    }
    if (y >= 0) {
        t->unk2 = y;
        t->unkE = y;
    }
}

/* A button pressed since the last frame (pads->unk4: the buttons seen
   down), as 1CCE8 has it. */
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

/* A text cursor's characters' size, unshifted. */
static inline void text_size(UnkStruct_80062DA0 *t, s16 w, s16 h) {
    t->unk8 = 0;
    t->unk4 = w;
    t->unk6 = h;
}

/* A text cursor's colour. */
static inline void text_colour(UnkStruct_80062DA0 *t, u8 r, u8 g, u8 b) {
    t->unk10 = r;
    t->unk12 = g;
    t->unk14 = b;
}

void func_8005A96C(UnkStruct_801DED1C *card) {
    s32 i;

    s32 none;

    func_80016ED0();
    func_8005ACD0(card);
    none = -1;
    card->unk4A8 = 0;
    card->unk0 = 0;
#if VERSION_EU
    card->unk4 = 12;
#else
    card->unk4 = 11;
#endif
    for (i = 14; i >= 0; i--) {
        card->unk46C[i] = none;
    }
    card->unk4EC = 1;
}

void func_8005A9D0(UnkStruct_801DED1C *card) {
#if VERSION_EU
    if (card->unk4 == 4 && D_801F8AA8 != NULL && D_801F8AA8->unkA8 != 0) {
        card->unk4 = 0;
    }
#else
    if (card->unk4 == 4) {
        card->unk4 = 0;
    }
#endif
    if (card->unk4 == 10) {
        card->unk4 = 5;
    }
    if (card->unk4 == 6 || card->unk4 == 7) {
        card->unk4 = 5;
    }
    D_801F8AF0 = 0;
}

void func_8005AA24(UnkStruct_801DED1C *card) {
    func_80017204();
}

void func_8005AA44(UnkStruct_801DED1C *card, s32 file) {
    func_800175A8(card->unkC[file].name);
}

/* Whether file `file`'s name starts with `prefix`. */
s32 func_8005AA74(UnkStruct_801DED1C *card, s32 file, char *prefix) {
    char *name;

    if (file >= card->unk8) {
        return 0;
    }
    name = card->unkC[file].name;
    while (*prefix != 0) {
        if (*name++ != *prefix++) {
            return 0;
        }
    }
    return 1;
}

#if VERSION_EU
/* Whether file `file`'s name starts with `prefix` or D_801F8E7C_eu (eu's
   other product code). */
s32 func_8005ADA4_eu(UnkStruct_801DED1C *card, s32 file, char *prefix) {
    s32 found;

    found = 0;
    if (func_8005AA74(card, file, prefix) || func_8005AA74(card, file, D_801F8E7C_eu)) {
        found = 1;
    }
    return found;
}
#endif

/* Appends the first letter no save file uses yet ("A".."P", or its word
   with as_word). */
void func_8005AADC(UnkStruct_801DED1C *card, char *dst, s32 as_word) {
    s32 used[16];
    s32 i;
    char *end;
    s32 letter;

    for (i = 15; i >= 0; i--) {
        used[i] = 0;
    }
    for (i = 0; i < card->unk8; i++) {
#if VERSION_EU
        if (func_8005ADA4_eu(card, i, D_801F8960)) {
#else
        if (func_8005AA74(card, i, D_801F8960)) {
#endif
            letter = card->unkC[i].name[strlen(D_801F8960)] - 'A';
            used[letter] = 1;
        }
    }
    for (i = 0; i < 16; i++) {
        if (!used[i]) {
            if (as_word) {
                strcat(dst, D_801DECDC[i]);
            } else {
                end = dst + strlen(dst);
                end[0] = 'A' + i;
                end[1] = 0;
            }
            return;
        }
    }
}

/* The save file's path: "bu00:", the name and a free letter. */
char *func_8005AC20(UnkStruct_801DED1C *card) {
    strcpy(card->unk4AC, "bu00:");
    strcat(card->unk4AC, D_801F8960);
    func_8005AADC(card, card->unk4AC, 0);
    return card->unk4AC;
}

/* The rest of the .sdata, after func_8005AC20's literal: the words the
   menus show and the menus' files (MENU0.MNU, the level's, MENUGAME.MNU). */
char D_801F89D8[] = "(Empty)";
char D_801F89E0[] = "Saving";
char D_801F89E8[] = "Loading";
char D_801F89F0[] = "Yes";
char D_801F89F4[] = "No";
char *D_801F89F8 = (char *) D_80011D34;
char *D_801F89FC = (char *) D_80011D4C;
char *D_801F8A00 = (char *) D_80011D64;

char *func_8005AC80(UnkStruct_801DED1C *card) {
    strcpy(card->unk4CA, D_801F8964);
    func_8005AADC(card, card->unk4CA, 1);
    return card->unk4CA;
}

void func_8005ACD0(UnkStruct_801DED1C *card) {
    s32 i;

    s32 none;

    none = -1;
    card->unk4A8 = 0;
    card->unk8 = 0;
    for (i = 14; i >= 0; i--) {
        card->unk46C[i] = none;
    }
    if (D_801F8AA8 != NULL) {
        func_800609B8(D_801F8AA8, none);
    }
}

/* Reads the card's files: their headers, each file of several blocks
   taking as many slots, the icons into VRAM (when unk4EC is set and the
   level has room for them) and the titles, from Shift-JIS. */
void func_8005AD24(UnkStruct_801DED1C *card) {
    UnkStruct_8005C12C file[2]; /* only [0]: the original's buffer is 0x1000 bytes */
    s32 more[15];
    RECT rect;
    UnkStruct_8005C12C *f;
    s32 m;
    s32 n;
    s32 i;
    s32 j;
    s32 k;
    s32 frames;
    s32 frame;
    u8 *src;
    char *dst;
    u8 c;

    f = &file[0];
    card->unk8 = func_800175F0(card->unkC, NULL);
    if (card->unk8 >= 16) {
        card->unk8 = 15;
    }
    card->unk4A8 = 1;
    for (m = 14; m >= 0; m--) {
        more[m] = 0;
    }
    i = 0;
    while (1) {
        if (i >= card->unk8) {
            break;
        }
        func_800179AC(card->unkC[i].name, f, 0x200);
        if (f->file.unk2 >= 20) {
            f->file.unk2 = 17;
        }
        if (f->file.unk3 >= 2 && more[i] == 0) {
            j = 1;
            while (1) {
                if (j >= f->file.unk3 || card->unk8 >= 15) {
                    break;
                }
                for (n = 15; n > i; n--) {
                    card->unkC[n] = card->unkC[n - 1];
                }
                more[i + j] = 1;
                card->unk8++;
                j++;
            }
        }
        src = f->file.unk4;
        if (card->unk4EC != 0 && D_800D8DE8.unkBA >= 0) {
            frame = 0;
            rect.h = 1;
            rect.w = 16;
            rect.x = D_800D8DE8.unk568[i][0];
            rect.y = D_800D8DE8.unk568[i][1];
            LoadImage(&rect, (u32 *) f->file.unk60);
            frames = (f->file.unk2 & 0xF) - 1;
            rect.w = 4;
            rect.h = 16;
            for (k = 0; k < 3; k++) {
                rect.x = D_800D8DE8.unk5A4[0] + i * 4;
                rect.y = D_800D8DE8.unk5A4[1] + k * 16;
                LoadImage(&rect, (u32 *) f->file.unk80[frame]);
                if (k < frames) {
                    frame++;
                }
            }
            src = f->file.unk4;
        }
        dst = card->unk28C[i];
        for (k = 0; k < 32; k++) {
            c = *src;
            if (c == 0) {
                break;
            }
            if (c & 0x80) {
                src++;
                *dst = func_80017B98((c << 8) | *src++);
            } else {
                *dst = c;
                src++;
            }
            dst++;
        }
        *dst = 0;
        i++;
    }
    for (m = 0; m < 15; m++) {
        card->unk46C[m] = m < card->unk8 ? m : -1;
    }
}

s32 func_8005B090(UnkStruct_801DED1C *card, s32 file, void *buf, s32 size) {
    return func_800179AC(card->unkC[file].name, buf, size);
}

/* Writes a save file, trying 7 times. */
s32 func_8005B0CC(UnkStruct_801DED1C *card, char *name, void *buf, s32 size) {
    s32 tries;
    s32 ok;
    s32 fd;
    s32 i;
    s32 blocks;

    tries = 7;
    ok = 0;
    blocks = 1;
    if (func_80017300() == blocks) {
        while (1) {
            if (tries-- <= 0 || ok) {
                break;
            }
            fd = open(name, (blocks << 16) | FCREAT);
            if (fd >= 0) {
                close(fd);
                fd = open(name, FWRITE);
                if (fd >= 0) {
                    if (write(fd, buf, size) == size) {
                        ok = close(fd) == fd;
                    }
                    if (ok) {
                        continue;
                    }
                    func_800175A8(name);
                }
            }
            if (ok) {
                continue;
            }
            D_801F8AF0 = 0;
            for (i = 0; i < 7; i++) {
                if (func_80017300() == 1) {
                    break;
                }
            }
        }
    }
    return ok;
}

/* The card's state machine, once a frame. */
void func_8005B208(UnkStruct_801DED1C *card) {
    if (card->unk4EC != 0 && card->unk0 > 0) {
        card->unk0--;
        return;
    }
    switch (func_80017300()) {
    case 4:
        card->unk4 = 3;
        func_8005ACD0(card);
        card->unk0 = 2;
        break;
    case 2:
        func_8005ACD0(card);
        switch (card->unk4) {
        case 1:
            func_800176E4();
            card->unk4 = 3;
            break;
        case 0:
        case 4:
            break;
        default:
#if VERSION_EU
            if (D_801F8AA8 == NULL || D_801F8AA8->unkAC != 0) {
                card->unk4 = 4;
            } else {
                card->unk4 = 0;
            }
#else
            card->unk4 = 0;
#endif
            break;
        }
        break;
    case 1:
        switch (card->unk4) {
        case 0:
        case 4:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
#if VERSION_EU
        case 11:
#endif
            break;
        case 1:
#if !VERSION_EU
            func_800176E4();
#endif
            card->unk4 = 3;
            break;
        case 2:
            func_8005ACD0(card);
            break;
        case 3:
            func_8005AD24(card);
            if (D_801F8AA8 != NULL) {
                func_800609B8(D_801F8AA8);
            }
            card->unk4 = 5;
            break;
        case 5:
            if (card->unk4A8 == 0) {
                card->unk4 = 3;
                card->unk0 = 2;
            }
            break;
        }
        break;
    case -1:
    case 0:
    case 3:
    default:
        card->unk4 = 2;
        func_8005ACD0(card);
        break;
    }
}

s32 func_8005B37C(UnkStruct_801014A4 *save) {
    return save->unk2C > 0;
}

/* Clears spawn points 500 to 505's counts and player `player`'s. */
void func_8005B388(UnkStruct_801014A4 *save, s32 player) {
    UnkStruct_800D1EFC *p;
    s32 i;

    i = 0;
    p = D_800D1EFC;
    while (1) {
        if (i >= 6) {
            break;
        }
        i++;
        p->unk4 = 0;
        p->unk0 = 0;
        p++;
    }
    save->unk238[player] = 0;
    save->unk258[player] = 0;
}

void func_8005B3C4(UnkStruct_801014A4 *save) {
    s32 i;

    for (i = 0; i < 16; i++) {
        save->unk278[i] = (i < 3 || D_801F8550 != 0) ? 1 : 0;
    }
    func_8005B434(save);
    save->unk2A = 0;
}

void func_8005B434(UnkStruct_801014A4 *save) {
    s32 i;
    s32 j;

    save->unk2C = 0;
    for (i = 0; i < 16; i++) {
        for (j = 5; j >= 0; j--) {
            save->unk1D8[i][j] = 0;
        }
        save->unk238[i] = 0;
        save->unk258[i] = 0;
    }
}

/* The sum of the saved game's words before unk288. */
s32 func_8005B47C(UnkStruct_801014A4 *save) {
    s32 *p;
    s32 sum;

    sum = 0;
    for (p = (s32 *) save; p < &save->unk288; p++) {
        sum += *p;
    }
    return sum;
}

/* Fills the saved game: the settings, then the first player's unit (its
   unk10, armour, shields and gauges), and drops the items 500 to 505 held
   whose spawn points still have objects out. */
void func_8005B4AC(UnkStruct_801014A4 *save) {
    UnkStruct_800219C4 *unit;
    s32 i;

    save->unk0 = 0x1002;
    for (i = 0; i < 2; i++) {
        save->unk4[i] = D_801F85C0[i];
        save->unkC[i] = D_801F85C8[i];
        save->unk18[i] = D_801F8594[i];
    }
    save->unk14 = D_801F8558;
    save->unk20 = D_801F854C;
    save->unk24 = D_8008EBD0.unk2;
    save->unk26 = D_8008EBD0.unk4;
    save->unk28 = D_8008EBD0.unk6;
    save->unk2C = D_801F8580;
    unit = D_80101484.unk0[0];
    save->unk30 = unit->unk8;
    save->unk34 = unit->unk10;
    save->unk6C = unit->unk6B4;
    save->unk74 = unit->unk6BC;
    save->unk7C = unit->unk6C4;
    save->unk84 = unit->unk6CC;
    save->unk8C = unit->unk7A0;
    save->unk90 = unit->unk7A4;
    for (i = 0; i < 18; i++) {
        save->unk94[i] = unit->unk7A8[i];
    }
    for (i = 0; i < 6; i++) {
        if (save->unk1D8[D_801F8588][i] != 0 && !func_8005B8C4(save, i + 500)) {
            save->unk1D8[D_801F8588][i] = 0;
        }
    }
}

/* Item `item` (500 to 505) taken by D_801F8588's player: counts it and,
   once func_8005B8C4 says it is held, keeps where its spawn points' units
   are and plays message 0x19. */
void func_8005B750(UnkStruct_801014A4 *save, s32 item) {
    UnkStruct_800219C4 *unit;
    s32 i;

    item -= 500;
    if ((u32) item < 6) {
        save->unk1D8[D_801F8588][item]++;
        if (func_8005B8C4(save, item + 500)) {
            if (D_801F8580 > 0) {
                i = 0;
                while (1) {
                    if (i >= D_80101484.unk8) {
                        break;
                    }
                    if (D_80101498[i].unk0.unk0 == item + 500) {
                        for (unit = D_800B77AC; unit != NULL; unit = unit->next) {
                            if (unit->unk564 == &D_80101484.unk14[i]) {
                                D_800D1EFC[item].unk8 = unit->unk6C.unkBC;
                            }
                        }
                    }
                    i++;
                }
            }
            D_800D1EFC[item].unk0 = 0;
            func_8005A644(&D_8008EBD0, 0x19, D_801F857C + 1, 0);
        }
    }
}

/* Whether item `item` (500 to 505) is held by D_801F8588's player and, when
   D_801F8580 is set, none of its spawn points' objects is out. */
s32 func_8005B8C4(UnkStruct_801014A4 *save, s32 item) {
    s32 i;
    s32 n;

    item -= 500;
    if ((u32) item < 6) {
        if (save->unk1D8[D_801F8588][item] == 0) {
            return 0;
        }
        if (D_801F8580 == 0) {
            return 1;
        }
        n = 0;
        for (i = 0; i < D_8010148C; i++) {
            if (D_80101498[i].unk0.unk0 == item + 500) {
                n += D_80101498[i].unk58;
            }
        }
        return n == 0;
    }
    return 0;
}

void func_8005B98C(UnkStruct_801014A4 *save, s32 item) {
    if (item >= 0) {
        save->unk238[D_801F8588]++;
    }
}

void func_8005B9C0(UnkStruct_801014A4 *save, s32 item) {
    if ((u32) (item - 500) < 51) {
        save->unk258[D_801F8588]++;
    }
}

s32 func_8005B9FC(UnkStruct_801014A4 *save) {
    s32 i;
    s32 n;

    n = 0;
    for (i = 0; i < 6; i++) {
        if (save->unk1D8[D_801F8588][i] != 0) {
            n++;
        }
    }
    return n;
}

s32 func_8005BA4C(UnkStruct_801014A4 *save) {
    return save->unk238[D_801F8588];
}

s32 func_8005BA6C(UnkStruct_801014A4 *save) {
    return save->unk258[D_801F8588];
}

/* Takes the saved game's settings: each player's, the volumes, the vehicle. */
void func_8005BA8C(UnkStruct_801014A4 *save) {
    s32 i;

    for (i = 0; i < 2; i++) {
        D_801F85C0[i] = save->unk4[i];
        D_801F85C8[i] = save->unkC[i];
        D_801F8594[i] = save->unk18[i];
    }
    D_801F854C = save->unk20;
    D_801F8558 = save->unk14;
    D_8008EBD0.unk2 = save->unk24;
    D_8008EBD0.unk4 = save->unk26;
    D_8008EBD0.unk6 = save->unk28;
    D_801F8514[0] = D_801014A4.unk30;
}

/* Takes the saved game: the settings (func_8005BA8C) and, unless
   D_801F8558 is set, the first player's unit's unk10, armour, shields and
   gauges (all but gauge 9 when unk2C is 9).  Returns unk2C. */
s32 func_8005BB38(UnkStruct_801014A4 *save) {
    UnkStruct_800219C4 *unit;
    s32 i;

    func_8005BA8C(save);
    if (D_801F8558 == 0) {
        unit = D_80101484.unk0[0];
        unit->unk10 = save->unk34;
        unit->unk6B4 = save->unk6C;
        unit->unk6BC = save->unk74;
        unit->unk6C4 = save->unk7C;
        unit->unk6CC = save->unk84;
        unit->unk7A0 = save->unk8C;
        unit->unk7A4 = save->unk90;
        for (i = 0; i < 18; i++) {
            if (save->unk2C != 9 || i != 9) {
                unit->unk7A8[i] = save->unk94[i];
            }
        }
    }
    return save->unk2C;
}

/* A form item's id: `n` of the block `base` (func_8005BCE0: as an inline,
   base + n doesn't become an induction variable of its own). */
static inline s32 item_id(s32 base, s32 n) {
    return base + n;
}

/* Shows the saved game in a form: the percentages, the gauges, the
   counts, and for each player the items 500 to 505 it holds. */
void func_8005BCE0(UnkStruct_801014A4 *save, UnkStruct_800609B8 *form) {
    s32 i;
    s32 value;
    s32 player;
    s32 base;

    for (i = 0; i < 4; i++) {
        func_80060720(form, i + 100, save->unk84.unk0[i] != 0 ? save->unk7C.unk0[i] * 100 / save->unk84.unk0[i] : 0);
        func_80060720(form, i + 200, save->unk74.unk0[i] != 0 ? save->unk6C.unk0[i] * 100 / save->unk74.unk0[i] : 0);
    }
    i = 0;
    while (1) {
        if (i >= 18) {
            break;
        }
        value = 0;
        if (save->unk94[i].unk0 != 0 && save->unk94[i].unkA > 0) {
            value = save->unk94[i].unkC * 100 / save->unk94[i].unkA;
        }
        switch (i) {
        case 0:
            if (func_800606B8(form, 0x130) != NULL) {
                func_800606B8(form, 0x130)->unk20_11 = 1;
                func_80060720(form, 0x130, value);
            }
            break;
        case 1:
            if (func_800606B8(form, 0x131) != NULL) {
                func_800606B8(form, 0x131)->unk20_11 = 1;
                func_80060720(form, 0x131, value);
            }
            break;
        case 5:
            func_80060720(form, 0x12E, save->unk94[i].unkC);
            break;
        case 6:
            func_80060720(form, 0x12D, save->unk94[i].unkC);
            break;
        case 9:
            func_80060720(form, 0x12F, save->unk94[i].unkC);
            break;
        case 10:
            func_80060720(form, 0x12C, save->unk94[i].unkC);
            break;
        case 7:
            func_80060720(form, 0x132, save->unk94[i].unkC);
            break;
        case 2:
        case 3:
        case 4:
        case 8:
            break;
        }
        i++;
    }
    func_80060720(form, 400, func_8005BA4C(&D_801014A4));
    func_80060720(form, 401, func_8005BA6C(&D_801014A4));
    if (D_801F8588 == 9) {
        func_80060720(form, 402, 1);
    } else {
        func_80060720(form, 402, func_8005B9FC(&D_801014A4));
    }
    player = 1;
    while (1) {
        if (player >= 17) {
            break;
        }
        base = player * 1000;
        for (i = 0; i < D_80101484.unk10; i++) {
            if (D_80101484.unk1C[i].unkA != 0) {
                func_80060720(form, item_id(base, 499), 1);
                break;
            }
        }
        for (i = 0; i < 6; i++) {
            if (D_801F8588 != player) {
                func_80060720(form, item_id(base, i + 500), 0);
                func_80060720(form, item_id(base, i + 600), 0);
            } else if (func_8005B8C4(&D_801014A4, i + 500) != 0 || D_801F8588 == 9) {
                func_80060720(form, item_id(base, i + 500), 0);
                func_80060720(form, item_id(base, i + 600), 1);
            } else {
                func_80060720(form, item_id(base, i + 500), 1);
                func_80060720(form, item_id(base, i + 600), 0);
            }
        }
        player++;
    }
}

/* Writes `save` to the memory card in a new file, or over the list's file
   `slot` once the player says so; 0 when it doesn't (the card's state 9:
   it failed). */
s32 func_8005C12C(UnkStruct_801014A4 *save, s32 slot) {
    UnkStruct_8005C12C file;
    RECT rect;
    s32 i;
    s32 j;
    s32 k;
    s32 n;
#if VERSION_EU
    s32 m;
#endif
    char *title;
    u32 c;
    UnkStruct_8005C12C *p;

    if (D_801DED1C.unk4 != 5) {
        return 0;
    }
    for (k = sizeof(file) - 1; k >= 0; k--) {
        file.bytes[k] = 0;
    }
    if (slot < D_801DED1C.unk8) {
        if (D_801F8AA8 == NULL) {
            return 0;
        }
        if (!func_80061AF8(D_801F8AA8, D_80011C70)) {
            return 0;
        }
        func_8005AA44(&D_801DED1C, slot);
    }
    file.file.unk0[0] = 'S';
    file.file.unk0[1] = 'C';
#if VERSION_EU
    file.file.unk2 = 0x11;
#else
    file.file.unk2 = 0x13;
#endif
    file.file.unk3 = 1;
    p = &file;
    title = func_8005AC80(&D_801DED1C);
    for (n = 0, j = 0; n < 32; n++, j += 2) {
        c = func_80017A8C(title[n]);
        p->file.unk4[j] = c >> 8;
        p->file.unk4[j + 1] = c;
        if (title[n] == 0) {
            break;
        }
    }
    for (k = j + 2; k < 64; k++) {
        p->file.unk4[k] = 0;
    }
    rect.h = 1;
    rect.w = 16;
    rect.x = D_800D8DE8.unk5A8[0];
    rect.y = D_800D8DE8.unk5A8[1];
    StoreImage(&rect, (u32 *) p->file.unk60);
    rect.w = 4;
    rect.h = 16;
    for (i = 0; i < 3; i++) {
        rect.x = D_800D8DE8.unk5AC[i][0];
        rect.y = D_800D8DE8.unk5AC[i][1];
        StoreImage(&rect, (u32 *) p->file.unk80[i]);
        DrawSync(0);
    }
    save->unk288 = func_8005B47C(save);
    file.file.unk200 = *save;
    D_801DED1C.unk4 = 6;
    if (D_801F8AA8 != NULL) {
        func_80061A38(D_801F8AA8);
        func_80061A38(D_801F8AA8);
    }
#if VERSION_EU
    if (func_8005B0CC(&D_801DED1C, func_8005AC20(&D_801DED1C), &file, sizeof(file)) != 0) {
        /* "Saved", shown for up to 2 seconds or until a button */
        D_801DED1C.unk4 = 11;
        if (D_801F8AA8 != NULL) {
            func_80061A38(D_801F8AA8);
            func_80061A38(D_801F8AA8);
            m = 0;
            while (1) {
                if (m >= 120) {
                    break;
                }
                VSync(0);
                func_80017EEC(&D_8008E6AC);
                if (func_80018F6C(&D_8008E6AC, 0)) {
                    func_8005A1CC(&D_8008EBD0, 27, 255, 255);
                    break;
                }
                m++;
            }
        }
        D_801DED1C.unk4 = 3;
        return 1;
    }
    D_801DED1C.unk4 = 9;
    return 0;
#else
    if (func_8005B0CC(&D_801DED1C, func_8005AC20(&D_801DED1C), &file, sizeof(file)) == 0) {
        D_801DED1C.unk4 = 9;
        return 0;
    }
    D_801DED1C.unk4 = 3;
    return 1;
#endif
}

/* Loads the first saved game the memory card has into `save` (each
   player's settings too), trying 7 times; 0 when there is none. */
s32 func_8005C3F0(UnkStruct_801014A4 *save) {
    s32 i;
    s32 ok;

    ok = 0;
    D_801DED1C.unk4EC = 0;
    i = 0;
    while (1) {
        if (i >= 7) {
            break;
        }
        func_8005B208(&D_801DED1C);
        if (D_801DED1C.unk4 == 5) {
            for (i = 0; i < D_801DED1C.unk8; i++) {
#if VERSION_EU
                if (func_8005ADA4_eu(&D_801DED1C, i, D_801F8960) && func_8005C564(save, i)) {
#else
                if (func_8005AA74(&D_801DED1C, i, D_801F8960) && func_8005C564(save, i)) {
#endif
                    for (i = 0; i < 2; i++) {
                        D_801F85C0[i] = save->unk4[i];
                        D_801F85C8[i] = save->unkC[i];
                    }
                    ok = 1;
                    break;
                }
            }
            break;
        }
        i++;
    }
    D_801DED1C.unk4EC = 1;
    if (D_801DED1C.unk4 == 5) {
        D_801DED1C.unk4 = 3;
    }
    D_801F8AF0 = 0;
    return ok;
}

/* Reads the saved game of the list's file `slot` into `save`; 0 when it
   can't (the card's state 8: it failed). */
s32 func_8005C564(UnkStruct_801014A4 *save, s32 slot) {
    UnkStruct_8005C12C file;

    if (D_801DED1C.unk4 != 5) {
        return 0;
    }
    slot = D_801DED1C.unk46C[slot];
    D_801DED1C.unk4 = 7;
    if (D_801F8AA8 != NULL) {
        func_80061A38(D_801F8AA8);
        func_80061A38(D_801F8AA8);
    }
    if (slot < 0) {
        return 0;
    }
    if (slot >= D_801DED1C.unk8) {
        return 0;
    }
#if VERSION_EU
    if (!func_8005ADA4_eu(&D_801DED1C, slot, D_801F8960)) {
#else
    if (!func_8005AA74(&D_801DED1C, slot, D_801F8960)) {
#endif
        return 0;
    }
    if (func_8005B090(&D_801DED1C, slot, &file, sizeof(file)) != 0) {
        if (file.file.unk200.unk288 == func_8005B47C(&file.file.unk200) && file.file.unk200.unk0 == 0x1002) {
            *save = file.file.unk200;
            D_801DED1C.unk4 = 5;
            return 1;
        }
    }
    D_801DED1C.unk4 = 8;
    return 0;
}

/* n in decimal, with a '-' when negative. */
void func_8005C6CC(s32 n, char *dst) {
    char digits[16];
    s32 len;
    s32 i;

    len = 0;
    i = 0;
    if (n == 0) {
        len = 1;
        digits[0] = '0';
        digits[1] = 0;
    } else {
        if (n < 0) {
            dst[0] = '-';
            i = 1;
            n = -n;
        }
        while (n > 0) {
            digits[len++] = n % 10 + '0';
            n /= 10;
            digits[len] = 0;
        }
    }
    for (len--; len >= 0; len--) {
        dst[i++] = digits[len];
    }
    dst[i] = 0;
}

void func_8005C79C(UnkStruct_8005C79C *item) {
    func_80055930(&item->unk0);
    item->unk8 = 16;
    item->unkB = 0;
    item->unkA = 35;
    item->unk9 = 1;
    item->unk18 = 1;
    item->unk1C = -1;
    item->unk1A = 1;
    item->unk20_0 = 0;
    item->unk28[0].r = item->unk28[0].g = item->unk28[0].b = 127;
    item->unk28[1].r = item->unk28[1].g = item->unk28[1].b = 127;
    item->unk28[2].r = item->unk28[2].g = item->unk28[2].b = 127;
    item->unk28[3].r = item->unk28[3].g = item->unk28[3].b = 127;
    item->unkC.vx = item->unkC.vy = item->unk10 = item->unk12 = 0;
    item->unk14 = NULL;
    item->unk38.unk38 = NULL;
    item->unk44 = 0;
    item->unk3C = item->unk3E = item->unk40 = item->unk42 = 0;
    item->unk20_8 = 0;
    item->unk20_9 = 0;
    item->unk20_10 = 0;
    item->unk20_11 = 0;
    item->unk20_12 = 0;
    item->unk45 = 0;
    item->unk46 = 0;
    item->unk47 = 0;
    item->unk1E = -1;
    item->unk24 = NULL;
    item->unk48 = NULL;
}

void func_8005C8A0(UnkStruct_8005C79C *item) {
    func_80055930(&item->unk0);
    item->unk14 = NULL;
    item->unk38.unk38 = NULL;
    item->unk24 = NULL;
}

#ifdef TARGET_PC
/* The forms file's records are the PlayStation's structures, with 4-byte
   pointers among their fields; the port's structures are its own.  So the
   port copies each run of fields from its PlayStation offset, and a
   pointer field keeps the file's word as a value: only whether it is 0 is
   read before the code sets it (unk48), and it is never followed. */
static inline void *form_ptr(const u8 *rec, s32 offset) {
    u32 w;

    memcpy(&w, rec + offset, 4);
    return (void *) (uintptr_t) w;
}
#endif

void func_8005C8D4(UnkStruct_8005C8D4 *pic, UnkStruct_800593A0 *stream) {
#ifdef TARGET_PC
    /* 0x14 bytes: the list node (set below), then unk8..unk12 */
    memcpy(&pic->unk8, stream->unk4 + 0x8, 0xC);
    port_le32(&pic->unk8, 1);
    port_le16(&pic->unkC, 4);
    stream->unk4 += 0x14;
#else
    memcpy(pic, stream->unk4, sizeof(UnkStruct_8005C8D4));
    stream->unk4 += sizeof(UnkStruct_8005C8D4);
#endif
    func_80055930(&pic->unk0);
}

void func_8005C924(UnkStruct_8005C924 *text, UnkStruct_800593A0 *stream) {
    s32 offset;

#ifdef TARGET_PC
    /* 0x14 bytes: the list node and unkC (set below), unk8, unkA, unk10..unk13 */
    memcpy(&text->unk8, stream->unk4 + 0x8, 4);
    memcpy(&text->unk10, stream->unk4 + 0x10, 4);
    port_le16(&text->unk8, 2);
    stream->unk4 += 0x14;
#else
    memcpy(text, stream->unk4, sizeof(UnkStruct_8005C924));
    stream->unk4 += sizeof(UnkStruct_8005C924);
#endif
    func_80055930(&text->unk0);
    offset = stream_word(stream);
    if (offset >= 0) {
        text->unkC = D_801DF20C.unkAC + offset;
    } else {
        text->unkC = NULL;
    }
}

void func_8005C9B0(UnkStruct_8005C79C *item, UnkStruct_800593A0 *stream) {
    s32 offset;
    s32 n;
    s32 i;

#ifdef TARGET_PC
    /* 0x4C bytes: the list node, unk14, unk24 and unk38 (set below), and
       unk8..unk12, unk18..unk20's bits, unk28, unk3C..unk47, unk48 (whether
       there is one) */
    memcpy(&item->unk8, stream->unk4 + 0x8, 0xC);
    memcpy(&item->unk18, stream->unk4 + 0x18, 0xC);
    memcpy(item->unk28, stream->unk4 + 0x28, 0x10);
    memcpy(&item->unk3C, stream->unk4 + 0x3C, 0xC);
    item->unk48 = form_ptr(stream->unk4, 0x48);
    port_le16(&item->unkC, 4);
    port_le16(&item->unk18, 4);
    port_le32((u8 *) &item->unk18 + 8, 1); /* (unk20's bits: 4B16C.h has them by value) */
    port_le16(&item->unk3C, 4);
    stream->unk4 += 0x4C;
#else
    memcpy(item, stream->unk4, sizeof(UnkStruct_8005C79C));
    stream->unk4 += sizeof(UnkStruct_8005C79C);
#endif
    func_8005C8A0(item);
    offset = stream_word(stream);
    if (offset >= 0) {
        item->unk14 = D_801DF20C.unkAC + offset;
    } else {
        item->unk14 = NULL;
    }
    n = stream_word(stream);
    if (n != 0) {
        item->unk38.unk38 = heap_alloc_bottom(&D_8010304C, n * sizeof(char *));
        i = 0;
        while (1) {
            if (i >= n) {
                break;
            }
            offset = stream_word(stream);
            item->unk38.unk38[i] = (offset >= 0) ? D_801DF20C.unkAC + offset : NULL;
            i++;
        }
    }
    if (item->unk48 != NULL) {
        item->unk48 = heap_alloc_bottom(&D_8010304C, sizeof(UnkStruct_8005C9B0));
#ifdef TARGET_PC
        /* 0x58 bytes: unk0, unk8, unk10 (the unit: a value, set when it
           is shown), the camera unk14 */
        memcpy(&item->unk48->unk0, stream->unk4, 0x10);
        item->unk48->unk10 = form_ptr(stream->unk4, 0x10);
        memcpy(&item->unk48->unk14, stream->unk4 + 0x14, 0x44);
        port_le16(&item->unk48->unk0, 8);
        port_le_array(&item->unk48->unk14, 1, UnkStruct_80043310);
        stream->unk4 += 0x58;
#else
        memcpy(item->unk48, stream->unk4, sizeof(UnkStruct_8005C9B0));
        stream->unk4 += sizeof(UnkStruct_8005C9B0);
#endif
    }
}

void func_8005CB98(void) {
}

void func_8005CBA0(void) {
}

void func_8005CBA8(void) {
}

void func_8005CBB0(void) {
}

/* An item of kind 8: turns its unit and passes it to func_800367C0 with
   the item's camera. */
void func_8005CBB8(UnkStruct_8005C79C *item) {
    UnkStruct_800219C4 *unit;

    if (item->unk48->unk10 != NULL) {
        item->unk48->unk14.unk0.vy += 12;
        unit = item->unk48->unk10;
        if (unit->unk248.unk0.unk0.unk2A == 0) {
            unit->unk248.unk0.unk0.unk20 = unit->unk248.unk0.unk0.unk24 = 0;
        }
        unit = item->unk48->unk10;
        if (unit->unk20C.unk0.unk0.unk2A == 0) {
            unit->unk20C.unk0.unk0.unk20 = unit->unk20C.unk0.unk0.unk24 = 0;
        }
        func_800367C0(&D_800D8DE8, item->unk48->unk10, &item->unk48->unk14);
    }
}

/* Draws the arrows either side of an item's value, `dx` apart. */
/* Draws the arrows either side of an item's value, `dx` apart. */
void func_8005CC60(UnkStruct_8005C79C *item, s32 dx) {
    UnkStruct_8005C79C arrow;
    UnkStruct_801F85A4 *img;
    s16 i;
    s16 x;

    i = D_800D8DE8.unk70[13];
    if (i >= 0) {
        img = &D_801F85A4[i];
        func_8005C79C(&arrow);
        arrow.unk8 = 7;
        arrow.unkA = 24;
        arrow.unk45 = 8;
        arrow.unkC.vx = item->unkC.vx - img->unk2C - 8;
        arrow.unkC.vy = item->unkC.vy;
        arrow.unk12 = item->unk12;
        func_8005F8D0(&arrow);
        x = item->unkC.vx;
        arrow.unkA = 25;
        arrow.unkC.vx = x + dx + arrow.unk45;
        func_8005F8D0(&arrow);
    }
}

void func_8005CD3C(UnkStruct_8005C79C *item) {
    func_8005CD84(item);
    func_8005CC60(item, (item->unk10 + item->unk45) * item->unk44);
}

/* Draws a bar item: unk44 boxes, the first ones (its value's share) in its
   first colour, the others in its second. */
void func_8005CD84(UnkStruct_8005C79C *item) {
    POLY_F4 *p;
    POLY_F4 *q; /* fake: see the limit test */
    OTTag *ot;
    s32 lit;
    s32 i;
    s16 x;
    s16 y;

    lit = item->unk3C * item->unk44 / (item->unk40 - item->unk3E);
    x = item->unkC.vx;
    y = item->unkC.vy;
    for (i = 0; i < item->unk44; i++) {
        /* fake: q, never read, makes the cursor's address live one insn longer, so
           loop.c hoists &D_8008E5C0.unkA4.unk1C out of the loop as the original does
           (the original keeps it in a register, lit on the stack) */
        if ((p = (q = D_8008E5C0.unkA4.unk1C)) >= D_8008E5C0.unkC8.unk1C) {
            return;
        }
        SetSemiTrans(p, item->unk20_10);
        setXYWH(p, x, y, item->unk10, item->unk12);
        if (i < lit) {
            setRGB0(p, item->unk28[0].r, item->unk28[0].g, item->unk28[0].b);
        } else {
            setRGB0(p, item->unk28[1].r, item->unk28[1].g, item->unk28[1].b);
        }
        x += item->unk10 + item->unk45;
        ot = D_8008E5C0.unk0 + 1;
        addPrim(ot, p);
        D_8008E5C0.unkA4.unk1C++;
    }
}

/* Draws an item's box, shaded from its four colours. */
void func_8005CF9C(UnkStruct_8005C79C *item) {
    POLY_G4 *p;
    OTTag *ot;

    p = D_8008E5C0.unkA4.unk14;
    if (p < D_8008E5C0.unkC8.unk14) {
        SetSemiTrans(p, item->unk20_10);
        p->x0 = item->unkC.vx;
        p->y0 = item->unkC.vy;
        p->x1 = item->unkC.vx + item->unk10;
        p->y1 = item->unkC.vy;
        p->x2 = item->unkC.vx;
        p->y2 = item->unkC.vy + item->unk12;
        p->x3 = item->unkC.vx + item->unk10;
        p->y3 = item->unkC.vy + item->unk12;
        setRGB0(p, item->unk28[0].r, item->unk28[0].g, item->unk28[0].b);
        setRGB1(p, item->unk28[1].r, item->unk28[1].g, item->unk28[1].b);
        setRGB2(p, item->unk28[2].r, item->unk28[2].g, item->unk28[2].b);
        setRGB3(p, item->unk28[3].r, item->unk28[3].g, item->unk28[3].b);
        ot = D_8008E5C0.unk0 + 2;
        addPrim(ot, p);
        D_8008E5C0.unkA4.unk14++;
    }
}

/* Draws a picture: kinds 12..23 one of the level's images, kinds 0..11
   one sized as image 0, then image 0 over it. */
void func_8005D15C(UnkStruct_8005C8D4 *pic) {
    s32 one;
    s32 sized;
    s32 frame;
    UnkStruct_801F85A4 *img;

    one = -1;
    sized = 53;
    frame = 0;
    switch (pic->unk8) {
    case 12:
        one = 7;
        break;
    case 13:
        one = 8;
        break;
    case 14:
        one = 6;
        break;
    case 15:
        one = 5;
        break;
    case 16:
        one = 10;
        break;
    case 17:
        one = 11;
        break;
    case 18:
        one = 12;
        break;
    case 19:
        one = 9;
        break;
    case 20:
        one = 1;
        break;
    case 21:
        one = 2;
        break;
    case 22:
        one = 3;
        break;
    case 23:
        one = 4;
        break;
    case 0:
        sized = 7;
        break;
    case 1:
        sized = 8;
        break;
    case 2:
        sized = 6;
        break;
    case 3:
        sized = 5;
        break;
    case 4:
        sized = 10;
        break;
    case 5:
        sized = 11;
        break;
    case 6:
        sized = 12;
        break;
    case 7:
        sized = 9;
        break;
    case 8:
        sized = 1;
        break;
    case 9:
        sized = 2;
        break;
    case 10:
        sized = 3;
        break;
    case 11:
        sized = 4;
        break;
    }
    if (one >= 0) {
        func_8005D328(pic, LEVEL_IMAGES(&D_800D8DE8)[one]);
    }
    if (sized != 53) {
        if (D_800D8DE8.unk70[0] >= 0) {
            img = &D_801F85A4[D_800D8DE8.unk70[0]];
            pic->unk10 = img->unk2C;
            pic->unk12 = img->unk32;
        }
        func_8005D328(pic, LEVEL_IMAGES(&D_800D8DE8)[sized]);
        func_8005D328(pic, LEVEL_IMAGES(&D_800D8DE8)[frame]);
    }
}

/* Draws image `image` (D_801F85A4's) in a picture's box, centred. */
void func_8005D328(UnkStruct_8005C8D4 *pic, s16 image) {
    POLY_FT4 *p;
    UnkStruct_801F85A4 *img;
    s32 centre;
    s32 w;
    s32 h;
    s32 x;
    s32 y;
    OTTag *ot;

    centre = 1;
    if (image < 0) {
        return;
    }
    p = D_8008E5C0.unkA4.unkC;
    if (p >= D_8008E5C0.unkC8.unkC) {
        return;
    }
    SetSemiTrans(p, 0);
    img = &D_801F85A4[image];
    p->clut = img->unk0[0];
    p->tpage = img->unk20;
    w = pic->unk10 != 0 ? pic->unk10 : img->unk2C;
    h = pic->unk12 != 0 ? pic->unk12 : img->unk32;
    x = pic->unkC;
    y = pic->unkE;
    if (centre) {
        x += (w - img->unk2C) >> 1;
        y += (h - img->unk32) >> 1;
        w = img->unk2C;
        h = img->unk32;
    }
    p->x0 = x;
    p->y0 = y;
    p->x1 = x + w;
    p->y1 = y;
    p->x2 = x;
    p->y2 = y + h;
    p->x3 = x + w;
    p->y3 = y + h;
    p->u0 = img->unk24[0];
    p->u1 = img->unk24[2];
    p->u2 = img->unk24[4];
    p->u3 = img->unk24[6];
    p->v0 = img->unk24[1];
    p->v1 = img->unk24[3];
    p->v2 = img->unk24[5];
    p->v3 = img->unk24[7];
    setRGB0(p, 127, 127, 127);
    ot = D_8008E5C0.unk0 + 1;
    addPrim(ot, p);
    D_8008E5C0.unkA4.unkC++;
}

/* Draws image `image` (D_801F85A4's) in an item's box, in its colour:
   centred in it, turned `turns` quarters, flipped, or centred on its
   corner. */
void func_8005D514(UnkStruct_8005C79C *item, s16 image, s32 centre, s32 turns, s32 flip, s32 on_corner) {
    POLY_FT4 *p;
    UnkStruct_801F85A4 *img;
    s32 w;
    s32 h;
    s32 x;
    s32 y;
    u8 a;
    u8 b;
    u8 c;
    u8 d;
    OTTag *ot;

    if (image < 0) {
        return;
    }
    p = D_8008E5C0.unkA4.unkC;
    if (p >= D_8008E5C0.unkC8.unkC) {
        return;
    }
    SetSemiTrans(p, item->unk20_10);
    img = &D_801F85A4[image];
    p->clut = img->unk0[0];
    p->tpage = img->unk20;
    w = item->unk10 != 0 ? item->unk10 : img->unk2C;
    h = item->unk12 != 0 ? item->unk12 : img->unk32;
    x = item->unkC.vx;
    y = item->unkC.vy;
    if (centre) {
        x += (w - img->unk2C) >> 1;
        y += (h - img->unk32) >> 1;
        w = img->unk2C;
        h = img->unk32;
    }
    if (on_corner) {
        x -= img->unk2C >> 1;
        y -= img->unk32 >> 1;
    }
    p->x0 = x;
    p->y0 = y;
    p->x1 = x + w;
    p->y1 = y;
    p->x2 = x;
    p->y2 = y + h;
    p->x3 = x + w;
    p->y3 = y + h;
    p->u0 = img->unk24[0];
    p->u1 = img->unk24[2];
    p->u2 = img->unk24[4];
    p->u3 = img->unk24[6];
    p->v0 = img->unk24[1];
    p->v1 = img->unk24[3];
    p->v2 = img->unk24[5];
    p->v3 = img->unk24[7];
    while (--turns != -1) {
        a = p->u1;
        b = p->u3;
        c = p->u0;
        d = p->u2;
        p->u0 = a;
        p->u1 = b;
        p->u2 = c;
        p->u3 = d;
        a = p->v1;
        b = p->v3;
        c = p->v0;
        d = p->v2;
        p->v0 = a;
        p->v1 = b;
        p->v2 = c;
        p->v3 = d;
    }
    if (flip) {
        a = p->u1;
        b = p->u0;
        c = p->u3;
        d = p->u2;
        p->u0 = a;
        p->u1 = b;
        p->u2 = c;
        p->u3 = d;
        a = p->v1;
        b = p->v0;
        c = p->v3;
        d = p->v2;
        p->v0 = a;
        p->v1 = b;
        p->v2 = c;
        p->v3 = d;
    }
    setRGB0(p, item->unk28[0].r, item->unk28[0].g, item->unk28[0].b);
    ot = D_8008E5C0.unk0 + 1;
    addPrim(ot, p);
    D_8008E5C0.unkA4.unkC++;
}

/* Draws a grid over an item: lines at its edges and middle in unk28[0]
   (down) and unk28[1] (across), and every eighth in unk28[2], unk28[3]. */
void func_8005D814(UnkStruct_8005C79C *item) {
    LINE_G2 *p;
    s32 i;
    OTTag *ot;

    if (D_8008E5C0.unkA4.unkC >= D_8008E5C0.unkC8.unkC) {
        return;
    }
    if (D_8008E5C0.unkA4.unk20 + 20 >= D_8008E5C0.unkC8.unk20) {
        return;
    }
    for (i = 0; i <= item->unk10; i += item->unk10 >> 1) {
        p = D_8008E5C0.unkA4.unk20;
        p->x0 = p->x1 = item->unkC.vx + i;
        p->y0 = item->unkC.vy;
        p->y1 = item->unkC.vy + item->unk12;
        p->r0 = p->r1 = item->unk28[0].r;
        p->g0 = p->g1 = item->unk28[0].g;
        p->b0 = p->b1 = item->unk28[0].b;
        ot = D_8008E5C0.unk0 + 1;
        addPrim(ot, p);
        D_8008E5C0.unkA4.unk20++;
    }
    for (i = 0; i <= item->unk12; i += item->unk12 >> 1) {
        p = D_8008E5C0.unkA4.unk20;
        p->x0 = item->unkC.vx;
        p->x1 = item->unkC.vx + item->unk10;
        p->y0 = p->y1 = item->unkC.vy + i;
        p->r0 = p->r1 = item->unk28[1].r;
        p->g0 = p->g1 = item->unk28[1].g;
        p->b0 = p->b1 = item->unk28[1].b;
        ot = D_8008E5C0.unk0 + 1;
        addPrim(ot, p);
        D_8008E5C0.unkA4.unk20++;
    }
    for (i = item->unk10 >> 3; i <= item->unk10; i += item->unk10 >> 3) {
        p = D_8008E5C0.unkA4.unk20;
        p->x0 = p->x1 = item->unkC.vx + i;
        p->y0 = item->unkC.vy;
        p->y1 = item->unkC.vy + item->unk12;
        p->r0 = p->r1 = item->unk28[2].r;
        p->g0 = p->g1 = item->unk28[2].g;
        p->b0 = p->b1 = item->unk28[2].b;
        ot = D_8008E5C0.unk0 + 1;
        addPrim(ot, p);
        D_8008E5C0.unkA4.unk20++;
    }
    for (i = item->unk12 >> 3; i <= item->unk12; i += item->unk12 >> 3) {
        p = D_8008E5C0.unkA4.unk20;
        p->x0 = item->unkC.vx;
        p->x1 = item->unkC.vx + item->unk10;
        p->y0 = p->y1 = item->unkC.vy + i;
        p->r0 = p->r1 = item->unk28[3].r;
        p->g0 = p->g1 = item->unk28[3].g;
        p->b0 = p->b1 = item->unk28[3].b;
        ot = D_8008E5C0.unk0 + 1;
        addPrim(ot, p);
        D_8008E5C0.unkA4.unk20++;
    }
}

/* The choosing player's pad's byte `byte` and analog axis (func_8005DC38). */
static inline s32 pad_byte(s32 byte) {
    return func_80018284(&D_8008E6AC, D_801F8AA8->unk20 - 1, byte);
}

static inline s32 pad_axis(s32 byte) {
    return func_800182AC(&D_8008E6AC, D_801F8AA8->unk20 - 1, byte);
}

/* Draws an item of kind 15: its picture (kind unkA, or unk9 once unk3C
   is set) moved by the choosing player's pad, an analog stick's bytes
   (unk44: 0 the right stick, 1 the left), then the item as kind 1. */
void func_8005DC38(UnkStruct_8005C79C *item) {
    UnkStruct_8005C79C pic;

    func_8005C79C(&pic);
    pic.unkC = item->unkC;
    if (item->unk3C == 0) {
        pic.unkA = item->unkA;
        if (item->unk44 == 0) {
            pic.unkC.vx = item->unkC.vx + ((pad_byte(6) * item->unk10) >> 8);
            pic.unkC.vy = item->unkC.vy + ((pad_byte(7) * item->unk12) >> 8);
        } else if (item->unk44 == 1) {
            pic.unkC.vx = item->unkC.vx + ((pad_byte(4) * item->unk10) >> 8);
            pic.unkC.vy = item->unkC.vy + ((pad_byte(5) * item->unk12) >> 8);
        }
    } else {
        pic.unkA = item->unk9;
        if (item->unk44 == 0) {
            pic.unkC.vx = item->unkC.vx + (((pad_axis(6) + 0x1000) * item->unk10) >> 13);
            pic.unkC.vy = item->unkC.vy + (((pad_axis(7) + 0x1000) * item->unk12) >> 13);
        } else if (item->unk44 == 1) {
            pic.unkC.vx = item->unkC.vx + (((pad_axis(4) + 0x1000) * item->unk10) >> 13);
            pic.unkC.vy = item->unkC.vy + (((pad_axis(5) + 0x1000) * item->unk12) >> 13);
        }
    }
    func_8005E1B4(&pic, 1);
    func_8005D814(item);
}

/* The screen's height (PAL's in eu) */
#if VERSION_EU
#define SCREEN_H 256
#else
#define SCREEN_H 240
#endif

/* Draws an item of kind 29..34: one of the level's images, tiled over
   the screen from the item's place. */
void func_8005DE90(UnkStruct_8005C79C *item) {
    POLY_FT4 *p;
    UnkStruct_801F85A4 *img;
    s32 image;
    s32 x0;
    s32 x;
    s32 y0;
    s32 y;
    OTTag *ot;

    image = -1;
    switch (item->unkA) {
    case 29:
        image = 45;
        break;
    case 30:
        image = 46;
        break;
    case 31:
        image = 47;
        break;
    case 32:
        image = 48;
        break;
    case 33:
        image = 49;
        break;
    case 34:
        image = 50;
        break;
    }
    if (image < 0) {
        return;
    }
    image = LEVEL_IMAGES(&D_800D8DE8)[image];
    if (image < 0) {
        return;
    }
    x0 = item->unkC.vx - (item->unk10 >> 1);
    y0 = item->unkC.vy - (item->unk12 >> 1);
    while (x0 > 0) {
        x0 -= item->unk10;
    }
    while (y0 > 0) {
        y0 -= item->unk12;
    }
    for (y = y0; y < SCREEN_H; y += item->unk12) {
        for (x = x0; x < 512; x += item->unk10) {
            p = D_8008E5C0.unkA4.unkC;
            if (p >= D_8008E5C0.unkC8.unkC) {
                return;
            }
            SetSemiTrans(p, item->unk20_10);
            img = &D_801F85A4[image];
            p->clut = img->unk0[0];
            p->tpage = img->unk20;
            p->x0 = x;
            p->y0 = y;
            p->x1 = x + item->unk10;
            p->y1 = y;
            p->x2 = x;
            p->y2 = y + item->unk12;
            p->x3 = x + item->unk10;
            p->y3 = y + item->unk12;
            p->u0 = img->unk24[0];
            p->u1 = img->unk24[2];
            p->u2 = img->unk24[4];
            p->u3 = img->unk24[6];
            p->v0 = img->unk24[1];
            p->v1 = img->unk24[3];
            p->v2 = img->unk24[5];
            p->v3 = img->unk24[7];
            setRGB0(p, item->unk28[0].r, item->unk28[0].g, item->unk28[0].b);
            ot = D_8008E5C0.unk4;
            addPrim(ot, p);
            D_8008E5C0.unkA4.unkC++;
        }
    }
}

/* Draws an item of kind 0..34's picture: an animation (26), an arrow
   (24, 25), one of the level's images (12..23, 27..34), or one sized as
   image 0 with image 0 over it (0..11). */
void func_8005E1B4(UnkStruct_8005C79C *item, s32 on_corner) {
    s32 plain;
    s32 one;
    s32 sized;
    s32 frame;
    UnkStruct_80102C9C *anim;
    UnkStruct_801F85A4 *img;

    plain = -1;
    one = -1;
    sized = 53;
    frame = 0;
    switch (item->unkA) {
    case 26:
        anim = &D_80102C9C[4];
        if (D_801F8538 >= item->unk38.time || D_801F8538 < item->unk38.time - item->unk46) {
            item->unk3C++;
            if (item->unk3C >= anim->unk0) {
                item->unk3C = 0;
            }
            item->unk38.time = D_801F8538 + item->unk46;
        }
        func_8005D514(item, anim->unkC[item->unk3C], 0, item->unk47, 0, 0);
        break;
    case 24:
        func_8005D514(item, D_800D8DE8.unk70[13], 1, 0, 0, 0);
        break;
    case 25:
        func_8005D514(item, D_800D8DE8.unk70[13], 1, 0, 1, 0);
        break;
    case 27:
        plain = item->unk3C + 21;
        break;
    case 28:
        plain = item->unk3C + 29;
        break;
    case 29:
        plain = 45;
        break;
    case 30:
        plain = 46;
        break;
    case 31:
        plain = 47;
        break;
    case 32:
        plain = 48;
        break;
    case 33:
        plain = 49;
        break;
    case 34:
        plain = 50;
        break;
    case 12:
        one = 7;
        break;
    case 13:
        one = 8;
        break;
    case 14:
        one = 6;
        break;
    case 15:
        one = 5;
        break;
    case 16:
        one = 10;
        break;
    case 17:
        one = 11;
        break;
    case 18:
        one = 12;
        break;
    case 19:
        one = 9;
        break;
    case 20:
        one = 1;
        break;
    case 21:
        one = 2;
        break;
    case 22:
        one = 3;
        break;
    case 23:
        one = 4;
        break;
    case 0:
        sized = 7;
        break;
    case 1:
        sized = 8;
        break;
    case 2:
        sized = 6;
        break;
    case 3:
        sized = 5;
        break;
    case 4:
        sized = 10;
        break;
    case 5:
        sized = 11;
        break;
    case 6:
        sized = 12;
        break;
    case 7:
        sized = 9;
        break;
    case 8:
        sized = 1;
        break;
    case 9:
        sized = 2;
        break;
    case 10:
        sized = 3;
        break;
    case 11:
        sized = 4;
        break;
    }
    if (plain >= 0) {
        func_8005D514(item, LEVEL_IMAGES(&D_800D8DE8)[plain], 0, 0, 0, on_corner);
    }
    if (one >= 0) {
        func_8005D514(item, LEVEL_IMAGES(&D_800D8DE8)[one], 1, 0, 0, on_corner);
    }
    if (sized != 53) {
        if (D_800D8DE8.unk70[0] >= 0) {
            img = &D_801F85A4[D_800D8DE8.unk70[0]];
            item->unk10 = img->unk2C;
            item->unk12 = img->unk32;
        }
        func_8005D514(item, LEVEL_IMAGES(&D_800D8DE8)[sized], 1, 0, 0, on_corner);
        func_8005D514(item, LEVEL_IMAGES(&D_800D8DE8)[frame], 1, 0, 0, on_corner);
    }
}

/* A POLY_G3's corners. */
static inline void g3_xy(POLY_G3 *p, s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2) {
    p->x0 = x0;
    p->y0 = y0;
    p->x1 = x1;
    p->y1 = y1;
    p->x2 = x2;
    p->y2 = y2;
}

/* Draws the map: a frame (D_8008EE84[0] its sides, [1] its top and
   bottom); in a level with a map (D_801F8580), the first player as an
   arrow turned his way, spawn points 500..505 still to take (a blinking
   triangle where they or their units are; the menu's item for the one to
   take first), the places the scripts flag, and the map's image. */
void func_8005E528(UnkStruct_8005C79C *item) {
    UnkStruct_801F85A4 *img;
    SVECTOR pos;
    s32 x;
    s32 y;
    s32 w;
    s32 h;
    s32 i;
    s32 j;
    OTTag *ot;
    /* fake: t holds the arrow's vz >> 8 and, at the end, SetSemiTrans's
       argument.  Set in two blocks, it isn't a temporary sched1 births
       first (which pulled y + h - t below the green), and global-alloc
       gives it the argument's a1, where the original has vz >> 8. */
    s32 t;

    x = item->unkC.vx;
    y = item->unkC.vy;
    if (D_801F8580 > 0) {
        img = &D_801F85A4[D_800D8DE8.unkBC];
        w = (img->unk2C - 32) * 2;
        h = img->unk32 - 32;
    } else {
        w = item->unk10;
        h = item->unk12;
    }
    if (D_8008E5C0.unkA4.unk20 + 4 < D_8008E5C0.unkC8.unk20) {
        LINE_G2 *l;

        l = D_8008E5C0.unkA4.unk20;
        l->x0 = l->x1 = x;
        l->y0 = y;
        l->y1 = y + h;
        l->r0 = l->r1 = D_8008EE84[0].r;
        l->g0 = l->g1 = D_8008EE84[0].g;
        l->b0 = l->b1 = D_8008EE84[0].b;
        ot = D_8008E5C0.unk0 + 1;
        addPrim(ot, l);
        D_8008E5C0.unkA4.unk20++;
        l = D_8008E5C0.unkA4.unk20;
        l->x0 = l->x1 = x + w;
        l->y0 = y;
        l->y1 = y + h;
        l->r0 = l->r1 = D_8008EE84[0].r;
        l->g0 = l->g1 = D_8008EE84[0].g;
        l->b0 = l->b1 = D_8008EE84[0].b;
        ot = D_8008E5C0.unk0 + 1;
        addPrim(ot, l);
        D_8008E5C0.unkA4.unk20++;
        l = D_8008E5C0.unkA4.unk20;
        l->x0 = x;
        l->x1 = x + w;
        l->y0 = l->y1 = y;
        l->r0 = l->r1 = D_8008EE84[1].r;
        l->g0 = l->g1 = D_8008EE84[1].g;
        l->b0 = l->b1 = D_8008EE84[1].b;
        ot = D_8008E5C0.unk0 + 1;
        addPrim(ot, l);
        D_8008E5C0.unkA4.unk20++;
        l = D_8008E5C0.unkA4.unk20;
        l->x0 = x;
        l->x1 = x + w;
        l->y0 = l->y1 = y + h;
        l->r0 = l->r1 = D_8008EE84[1].r;
        l->g0 = l->g1 = D_8008EE84[1].g;
        l->b0 = l->b1 = D_8008EE84[1].b;
        ot = D_8008E5C0.unk0 + 1;
        addPrim(ot, l);
        D_8008E5C0.unkA4.unk20++;
    }
    if (D_801F8580 > 0 && D_8008E5C0.unkA4.unk10 < D_8008E5C0.unkC8.unk10) {
        POLY_G3 *p;
        s32 cx;
        /* fake: s16 sets cy through a subreg, which sched1 doesn't count as
           a birth (as s32 it moves y + h - t below the green) */
        s16 cy;
        s16 a;

        p = D_8008E5C0.unkA4.unk10;
        cx = D_80101484.unk0[0]->unk6C.unkBC.vx >> 7;
        t = D_80101484.unk0[0]->unk6C.unkBC.vz >> 8;
        a = D_80101484.unk0[0]->unk6C.unkB4.vy;
        p->r0 = p->r1 = p->r2 = 8;
        cx += x;
        cy = y + h - t;
        p->g0 = p->g1 = p->g2 = (D_801F8538 & 0x3F) * 4;
        p->b0 = p->b1 = p->b2 = 8;
        p->x0 = cx - ((trig_sin(a) * 5 + 0x400) >> 11);
        p->y0 = cy - ((trig_cos(a) * 5 + 0x800) >> 12);
        p->x1 = cx - ((trig_sin(a + 0x600) * 3 + 0x400) >> 11);
        p->y1 = cy - ((trig_cos(a + 0x600) * 3 + 0x800) >> 12);
        p->x2 = cx - ((trig_sin(a - 0x600) * 3 + 0x400) >> 11);
        p->y2 = cy - ((trig_cos(a - 0x600) * 3 + 0x800) >> 12);
        ot = D_8008E5C0.unk0 + 1;
        addPrim(ot, p);
        D_8008E5C0.unkA4.unk10++;
    }
    i = 0;
    while (1) {
        s32 dx;
        s32 dy;

        j = 0;
        if (i >= 6) {
            break;
        }
        if (D_800D1EFC[i].unk4 == 0) {
            i++;
            continue;
        }
        pos = D_800D1EFC[i].unk8;
        if (D_801F8580 > 0) {
            while (1) {
                if (j >= D_80101484.unk8) {
                    break;
                }
                if (D_80101484.unk14[j].unk0.unk0 == i + 500) {
                    UnkStruct_800219C4 *unit;

                    for (unit = D_800B77AC; unit != NULL; unit = unit->next) {
                        if (unit->unk564 == &D_80101484.unk14[j]) {
                            pos = unit->unk6C.unkBC;
                        }
                    }
                }
                j++;
            }
        }
        dx = pos.vx * w / (D_801F85E0 << 8);
        dy = pos.vz * h / (D_801F85E4 << 8);
        if (D_800D1EFC[i].unk0 == 0) {
            UnkStruct_8005C79C *mark;

            mark = D_801F8AA8->unk14;
            if (mark != NULL) {
                mark->unkC.vx = dx + x - (mark->unk10 >> 1);
                mark = D_801F8AA8->unk14;
                mark->unkC.vy = y + h - dy - (mark->unk12 >> 1);
                func_8005F8D0(D_801F8AA8->unk14);
            }
        } else if (D_8008E5C0.unkA4.unk10 < D_8008E5C0.unkC8.unk10) {
            POLY_G3 *p;

            p = D_8008E5C0.unkA4.unk10;
            dx += x;
            dy = y + h - dy;
            p->r0 = p->r1 = p->r2 = (D_801F8538 & 0x3F) * 4;
            p->g0 = p->g1 = p->g2 = 8;
            p->b0 = p->b1 = p->b2 = 8;
            g3_xy(p, dx - 3, dy, dx + 3, dy + 3, dx - 3, dy + 3);
            ot = D_8008E5C0.unk0 + 1;
            addPrim(ot, p);
            D_8008E5C0.unkA4.unk10++;
        }
        i++;
    }
    j = 0;
    while (1) {
        if (j >= D_80101484.unk10) {
            break;
        }
        if (D_80101484.unk1C[j].unkA != 0) {
            POLY_G3 *p;
            s32 cx;
            s32 cy;

            cx = (D_80101484.unk1C[j].unk0.vx >> 7) + x;
            cy = y + h - (D_80101484.unk1C[j].unk0.vz >> 8);
            p = D_8008E5C0.unkA4.unk10;
            p->r0 = p->r1 = p->r2 = (D_801F8538 & 0x3F) * 4;
            p->g0 = p->g1 = p->g2 = (D_801F8538 & 0x3F) * 4;
            g3_xy(p, cx - 3, cy, cx + 3, cy + 3, cx - 3, cy + 3);
            p->b0 = p->b1 = p->b2 = (D_801F8538 & 0x3F) * 4;
            ot = D_8008E5C0.unk0 + 1;
            addPrim(ot, p);
            D_8008E5C0.unkA4.unk10++;
        }
        j++;
    }
    {
        POLY_FT4 *q;

        q = D_8008E5C0.unkA4.unkC;
        if (D_801F8580 > 0 && q < D_8008E5C0.unkC8.unkC) {
            t = item->unk20_10; /* fake: see t */
            SetSemiTrans(q, t);
            q->clut = img->unk0[0];
            q->tpage = img->unk20;
            q->x0 = x;
            q->y0 = y;
            q->x1 = x + w;
            q->y1 = y;
            q->x2 = x;
            q->y2 = y + h;
            q->x3 = x + w;
            q->y3 = y + h;
            q->u0 = img->unk24[0] + 16;
            q->u1 = img->unk24[2] - 16;
            q->u2 = img->unk24[4] + 16;
            q->u3 = img->unk24[6] - 16;
            q->v0 = img->unk24[1] + 16;
            q->v1 = img->unk24[3] + 16;
            q->v2 = img->unk24[5] - 16;
            q->v3 = img->unk24[7] - 16;
            q->r0 = item->unk28[0].r;
            q->g0 = item->unk28[0].g;
            q->b0 = item->unk28[0].b;
            ot = D_8008E5C0.unk0 + 1;
            addPrim(ot, q);
            D_8008E5C0.unkA4.unkC++;
        }
    }
}

/* Draws a memory card file's title in an item (kind 9), up to 3 lines
   broken at spaces, brighter when player 1 has it selected; "(Empty)" for
   none. */
void func_8005F134(UnkStruct_8005C79C *item) {
    UnkStruct_80062DA0 t TEXT_ON_STACK;
    char line[40];
    char *s;
    char *end;
    char *d;
    s32 n;
    s32 lines;

    func_80062DA0(&t, 0);
    t.unk4 = 1;
    t.unk6 = 1;
    t.unk8 = 0;
    t.unk28 = &D_80085CC4;
    if (D_801F8AA8->unkC[0] == item) {
        t.unk10 = 0xC0;
        t.unk12 = 0xC0;
        t.unk14 = 0xC0;
    } else {
        t.unk10 = 0x7F;
        t.unk12 = 0x7F;
        t.unk14 = 0x7F;
    }
    text_moveto(&t, item->unkC.vx + 16, item->unkC.vy + 18);
    if (item->unk1C >= D_801DED1C.unk8) {
        func_800626F0(&t, D_801F89D8, 0, 2);
        return;
    }
    s = D_801DED1C.unk28C[D_801DED1C.unk46C[item->unk1C]];
    end = s + 32;
    d = line;
    n = 0;
    lines = 0;
    while (1) {
        if ((*s == ' ' && n >= 3) || n >= 9) {
            *d = 0;
            if (*s == ' ') {
                s++;
            }
            func_800626F0(&t, line, 0, 2);
            func_800625FC(&t);
            lines++;
            if (lines >= 3) {
                return;
            }
            d = line;
            n = 0;
            continue;
        }
        if (*s == 0 || s >= end) {
            *d = 0;
            func_800626F0(&t, line, 0, 2);
            return;
        }
        *d++ = *s++;
        n++;
    }
}

/* An item of kind 9, a save file: lists the card's save files (none: the
   card's state 10), steps the item's icon every unk46 frames and draws it
   with the file's title. */
void func_8005F314(UnkStruct_8005C79C *item) {
    s32 i;
    s32 n;
    s16 image;
    s32 none;

    if (D_801DED1C.unk4 != 5) {
        return;
    }
    none = -1;
    for (i = 14; i >= 0; i--) {
        D_801DED1C.unk46C[i] = none;
    }
    n = 0;
    for (i = 0; i < D_801DED1C.unk8; i++) {
#if VERSION_EU
        if (func_8005ADA4_eu(&D_801DED1C, i, D_801F8960)) {
#else
        if (func_8005AA74(&D_801DED1C, i, D_801F8960)) {
#endif
            D_801DED1C.unk46C[n] = i;
            n++;
        }
    }
    if (n == 0) {
        D_801DED1C.unk4 = 10;
        D_801DED1C.unk0 = 60;
    }
    func_800609B8(D_801F8AA8);
    if (D_801F8538 >= item->unk38.time || D_801F8538 < item->unk38.time - item->unk46) {
        item->unk3C++;
        if (item->unk3C >= 3) {
            item->unk3C = 0;
        }
        item->unk38.time = D_801F8538 + item->unk46;
    }
    image = -1;
    if (D_801DED1C.unk46C[item->unk1C] >= 0) {
        image = D_800D8DE8.unk90[item->unk3C];
    }
    if (image >= 0) {
        func_8005D514(item, image, 0, item->unk47, 0, 0);
        func_8005F134(item);
    }
}

/* An item of kind 10, a slot of the memory card: which slots have a file
   (none while the form's unk34 is set), the slot's icon (D_800D8DE8.unkBA's
   column, stepped every unk46 frames) or an empty one, and the file's
   title. */
void func_8005F4F0(UnkStruct_8005C79C *item) {
    POLY_FT4 *p;
    UnkStruct_801F85A4 *img;
    OTTag *ot;
    s32 i;
    s32 none;
    s32 x;
    s32 y;

    if (D_801F8AA8->unk34 != 0) {
        none = -1;
        for (i = 14; i >= 0; i--) {
            D_801DED1C.unk46C[i] = none;
        }
        func_800609B8(D_801F8AA8);
        return;
    }
    for (i = 0; i < 15; i++) {
        D_801DED1C.unk46C[i] = i < D_801DED1C.unk8 ? i : -1;
    }
    func_800609B8(D_801F8AA8);
    if (D_801DED1C.unk4 != 5) {
        return;
    }
    if (D_801F8538 >= item->unk38.time || D_801F8538 < item->unk38.time - item->unk46) {
        item->unk3C++;
        if (item->unk3C >= 3) {
            item->unk3C = 0;
        }
        item->unk38.time = D_801F8538 + item->unk46;
    }
    if (item->unk1C >= D_801DED1C.unk8) {
        func_8005D514(item, D_800D8DE8.unk96, 0, item->unk47, 0, 0);
    } else if (D_800D8DE8.unkBA >= 0) {
        img = &D_801F85A4[D_800D8DE8.unkBA];
        p = D_8008E5C0.unkA4.unkC;
        if (p >= D_8008E5C0.unkC8.unkC) {
            return;
        }
        SetSemiTrans(p, item->unk20_10);
        p->clut = img->unk0[item->unk1C + 1];
        p->tpage = img->unk20;
        x = item->unkC.vx;
        y = item->unkC.vy;
        if (item->unk10 != 0) {
            x += (item->unk10 - 32) >> 1;
        }
        p->x0 = x;
        p->y0 = y;
        p->x1 = x + 31;
        p->y1 = y;
        p->x2 = x;
        p->y2 = y + 16;
        p->x3 = x + 31;
        p->y3 = y + 16;
        x = img->unk24[0] + item->unk1C * 16;
        y = img->unk24[1] + item->unk3C * 16;
        p->u0 = x;
        p->u1 = x + 15;
        p->u2 = x;
        p->u3 = x + 15;
        p->v0 = y;
        p->v1 = y;
        p->v2 = y + 15;
        p->v3 = y + 15;
        setRGB0(p, item->unk28[0].r, item->unk28[0].g, item->unk28[0].b);
        ot = D_8008E5C0.unk0 + 1;
        addPrim(ot, p);
        D_8008E5C0.unkA4.unkC++;
    }
    func_8005F134(item);
}

/* Draws a text of a form, at its place or the cursor's. */
void func_8005F810(UnkStruct_8005C924 *text) {
    UnkStruct_80062DA0 t TEXT_ON_STACK;
    DVECTOR size;

    func_80062DA0(&t, 0);
    t.unk28 = &D_80085CC4;
    t.unk4 = 1;
    t.unk6 = 1;
    t.unk8 = 0;
    text_colour(&t, text->unk10, text->unk11, text->unk12);
    text_moveto(&t, text->unk8, text->unkA);
    size.vy = func_800625D0(&t);
    size.vx = 0;
    func_800626F0(&t, text->unkC, 0, 0);
}

/* Draws an item, by its kind. */
void func_8005F8D0(UnkStruct_8005C79C *item) {
    UnkStruct_80062DA0 t TEXT_ON_STACK;
    char buf[16];
    s32 n;

    if (item->unk20_12) {
        return;
    }
    func_80062DA0(&t, 0);
    switch (item->unk9) {
    case 0:
        t.unk28 = &D_80085CDC;
        break;
    case 1:
        t.unk28 = &D_80085CD0;
        break;
    case 2:
        t.unk28 = &D_80085CC4;
        break;
    }
    text_size(&t, item->unk18, item->unk1A);
    text_colour(&t, item->unk28[0].r, item->unk28[0].g, item->unk28[0].b);
    text_moveto(&t, item->unkC.vx, item->unkC.vy);
    switch (item->unk8) {
    case 0:
    case 1:
        if (item->unk12 == 0) {
            item->unk12 = func_800625D0(&t);
        }
        if (func_8002BCB8(&D_800D62E0) != 0 || item->unk1C >= -1) {
            func_800626F0(&t, item->unk14, item->unk10, item->unkB);
        }
        if (item->unk8 == 1 && item->unk1C < -1) {
            item->unk20_8 = func_8002BCB8(&D_800D62E0);
        }
        break;
    case 3:
    case 4:
        func_8005C6CC(item->unk3C, buf);
        if (item->unk20_11) {
            n = strlen(buf);
            buf[n] = '%';
            buf[n + 1] = 0;
        }
        func_800628CC(&t, buf, -1, -1);
        break;
    case 6:
        if (item->unk12 == 0) {
            item->unk12 = func_800625D0(&t);
        }
        func_800626F0(&t, item->unk38.unk38[item->unk3C], item->unk10, item->unkB);
        if (item->unk20_9) {
            func_8005CC60(item, item->unk10);
        }
        break;
    case 2:
        func_8005CD84(item);
        break;
    case 5:
        func_8005CD3C(item);
        break;
    case 14:
        func_8005DE90(item);
        break;
    case 15:
        func_8005DC38(item);
        break;
    case 12:
        if (D_801F8AA8->unk34 != 0) {
            break;
        }
    case 7:
        func_8005E1B4(item, 0);
        break;
    case 13:
        func_8005E528(item);
        break;
    case 8:
        func_8005CBB8(item);
        break;
    case 9:
        func_8005F4F0(item);
        break;
    case 10:
        func_8005F314(item);
        break;
    case 11:
        func_8005CF9C(item);
        break;
    }
}

/* Kind 8: shows the vehicle its paired item's value names, if it is loaded. */
void func_8005FC30(UnkStruct_8005C79C *item) {
    s16 kind;

    if (item->unk8 == 8) {
        kind = item->unk24->unk3C;
        if (D_80091304[kind].unk8 != NULL && item->unk48->unk10 != NULL) {
            func_80021D9C(item->unk48->unk10, 0, kind, 0, 0, NULL);
        }
    }
}

/* Keeps the value within its least and most (kind 6 wraps around); 0 when
   it had to be clamped. */
s32 func_8005FCC0(UnkStruct_8005C79C *item) {
    if (item->unk8 == 6) {
        if (item->unk3C > item->unk40) {
            item->unk3C = item->unk3E;
        }
        if (item->unk3C < item->unk3E) {
            item->unk3C = item->unk40;
        }
    } else if (item->unk3C > item->unk40) {
        item->unk3C = item->unk40;
        return 0;
    } else if (item->unk3C < item->unk3E) {
        item->unk3C = item->unk3E;
        return 0;
    }
    if (item->unk24 != NULL) {
        func_8005FC30(item->unk24);
    }
    return 1;
}

/* Steps the value up: a vehicle's choice (the form's unk24 and unk28) to
   the next one D_801014A4.unk278 allows. */
s32 func_8005FD88(UnkStruct_8005C79C *item) {
    s32 i;

    if (item->unk1C == D_801F8AA8->unk24 || item->unk1C == D_801F8AA8->unk28) {
        for (i = item->unk3E; i <= item->unk40; i++) {
            item->unk3C++;
            func_8005FCC0(item);
            if (D_801014A4.unk278[item->unk3C] != 0 || (D_801F8578 == 2 && item->unk3C != 11)) {
                break;
            }
        }
    } else {
        item->unk3C += item->unk42;
    }
    return func_8005FCC0(item);
}

/* Steps the value down (func_8005FD88's other way). */
s32 func_8005FE8C(UnkStruct_8005C79C *item) {
    s32 i;

    if (item->unk1C == D_801F8AA8->unk24 || item->unk1C == D_801F8AA8->unk28) {
        for (i = item->unk3E; i <= item->unk40; i++) {
            item->unk3C--;
            func_8005FCC0(item);
            if (D_801014A4.unk278[item->unk3C] != 0 || (D_801F8578 == 2 && item->unk3C != 11)) {
                break;
            }
        }
    } else {
        item->unk3C -= item->unk42;
    }
    return func_8005FCC0(item);
}

/* Steps the value of the item, or of the next one, up. */
s32 func_8005FF90(UnkStruct_8005C79C *item) {
    if (item->unk20_9 || ((item = (UnkStruct_8005C79C *) item->unk0.unk0) != NULL && item->unk20_9)) {
        return func_8005FD88(item);
    }
    return 0;
}

/* Steps the value of the item, or of the next one, down. */
s32 func_8005FFE8(UnkStruct_8005C79C *item) {
    if (item->unk20_9 || ((item = (UnkStruct_8005C79C *) item->unk0.unk0) != NULL && item->unk20_9)) {
        return func_8005FE8C(item);
    }
    return 0;
}

s32 func_80060040(UnkStruct_8005C79C *item) {
    return item->unk3C;
}

void func_8006004C(UnkStruct_8005C79C *item, s32 value) {
    item->unk3C = value;
    func_8005FCC0(item);
}

void func_8006006C(UnkStruct_800600A8 *form) {
    func_80055930(&form->unk0);
    form->unkC = NULL;
    form->unk10 = NULL;
    form->unk14 = NULL;
    form->unk18 = NULL;
    form->unk1C = NULL;
}

void func_800600A8(UnkStruct_800600A8 *form, UnkStruct_800593A0 *stream) {
    UnkStruct_8005C79C *item;
    UnkStruct_8005C924 *text;
    UnkStruct_8005C8D4 *pic;
    s32 n;

    func_8006006C(form);
    form->unk8 = stream_word(stream);
    func_800593A0(stream, (void **) &form->unk18);
    func_800593A0(stream, (void **) &form->unk1C);
    n = stream_word(stream);
    while (1) {
        if (--n == -1) {
            break;
        }
        item = heap_alloc_bottom(&D_8010304C, sizeof(UnkStruct_8005C79C));
        func_8005C9B0(item, stream);
        if (form->unkC != NULL) {
            func_8005595C(&form->unkC->unk0, &item->unk0);
        } else {
            form->unkC = item;
        }
    }
    n = stream_word(stream);
    while (1) {
        if (--n == -1) {
            break;
        }
        text = heap_alloc_bottom(&D_8010304C, sizeof(UnkStruct_8005C924));
        func_8005C924(text, stream);
        if (form->unk10 != NULL) {
            func_8005595C(&form->unk10->unk0, &text->unk0);
        } else {
            form->unk10 = text;
        }
    }
    n = stream_word(stream);
    while (1) {
        if (--n == -1) {
            break;
        }
        pic = heap_alloc_bottom(&D_8010304C, sizeof(UnkStruct_8005C8D4));
        func_8005C8D4(pic, stream);
        if (form->unk14 != NULL) {
            func_8005595C(&form->unk14->unk0, &pic->unk0);
        } else {
            form->unk14 = pic;
        }
    }
}

void func_8006031C(void) {
}

void func_80060324(void) {
}

/* Sets the form up from def: its items, texts and pictures, its
   background (read off the heap's top unless it is the one there), the
   players' pad timers, and the greatest of the 16 vehicles' values. */
void func_8006032C(UnkStruct_800609B8 *form, UnkStruct_800600A8 *def) {
    char *name;
    s32 size;
    s32 i;

    form->unk0 = NULL;
    form->unk4 = NULL;
    form->unk8 = NULL;
    for (i = 1; i >= 0; i--) {
        form->unkC[i] = NULL;
    }
    form->unk0 = def->unkC;
    form->unk4 = def->unk10;
    form->unk8 = def->unk14;
    form->unk38 = 0;
    form->unk34 = 0;
    form->unk24 = 0xFFFF;
    form->unk28 = 0xFFFF;
    if (def->unk18 != NULL) {
        form->unk38 = 1;
        name = def->unk1C;
        if (def->unk18 != NULL && name != NULL) {
            func_8002C348(def->unk18, name);
            if (strcmp(name, form->unk3C) != 0 || form->unk68 == NULL) {
                size = func_80058244(&D_801F88F0, def->unk1C);
                if (size != 0 && heap_free(&D_8010304C) >= size) {
                    form->unk68 = heap_alloc_top(&D_8010304C, size);
                    if (func_800583C4(&D_801F88F0, def->unk1C, form->unk68) == 0) {
                        D_8010304C.unk0 = form->unk64;
                        form->unk68 = NULL;
                    } else if (OpenTIM(form->unk68) == 0) {
#if VERSION_EU
                        func_8001BEEC(&D_80085CE8.unk0[0], 0, 0, 0);
#endif
                        ReadTIM(&form->unk50);
                        strcpy(form->unk3C, name);
                    } else {
                        form->unk68 = NULL;
                        D_8010304C.unk0 = form->unk64;
                    }
                }
            }
        }
    }
    for (i = 0; i < D_801F8578; i++) {
        form->unk6C[i][0] = 0;
        form->unk6C[i][1] = 0;
        form->unk6C[i][2] = 0;
        form->unk6C[i][3] = 0;
    }
    form->unk8C = 20;
    form->unk90 = 4;
    form->unkA4 = 0;
#if VERSION_EU
    form->unkA8 = 0;
    form->unkAC = 0;
#endif
    D_801DED1C.unk4A8 = 0;
    form->unk94 = 1;
    form->unk98 = 1;
    form->unk9C = 1;
    form->unkA0 = 1;
    for (i = 0; i < 16; i++) {
        if (form->unk94 < D_800D38B0.unk0[i].unk4) {
            form->unk94 = D_800D38B0.unk0[i].unk4;
        }
        if (form->unk98 < D_800D38B0.unk0[i].unk24.unk0[0]) {
            form->unk98 = D_800D38B0.unk0[i].unk24.unk0[0];
        }
        if (form->unk9C < D_800D38B0.unk0[i].unk2C.unk0[0]) {
            form->unk9C = D_800D38B0.unk0[i].unk2C.unk0[0];
        }
        if (form->unkA0 < D_800D38B0.unk0[i].unk36) {
            form->unkA0 = D_800D38B0.unk0[i].unk36;
        }
    }
}

/* Puts the units the items of kind 8 show back in D_800934AC's pool. */
void func_80060624(UnkStruct_800609B8 *form) {
#ifndef TARGET_PC
    /* fake: D_801F8A28 and D_801F8A2C again, under the names "sym+0".  The original
       reaches them with lui here and through $gp in func_800628CC (an assembler reading
       the file once, the two defined between them: see their definitions); maspsx
       decides per symbol for the whole file, but leaves a common's "sym+offset" to the
       assembler, which expands it with lui.  Unsized, so GCC writes no `.extern
       sym+0, 4` (which as rejects). */
    extern s32 limit[] __asm__("D_801F8A28+0");
    extern s32 count[] __asm__("D_801F8A2C+0");
#endif
    UnkStruct_8005C79C *item;

    for (item = form->unk0; item != NULL; item = (UnkStruct_8005C79C *) item->unk0.unk0) {
        if (item->unk8 == 8 && item->unk48->unk10 != NULL) {
            func_8002A6E4(&D_800934AC, item->unk48->unk10);
        }
    }
#ifdef TARGET_PC
    D_801F8A2C = 0;
    D_801F8A28 = -1;
#else
    count[0] = 0;  /* fake: D_801F8A2C = 0, see above */
    limit[0] = -1; /* fake: D_801F8A28 = -1, see above */
#endif
}

/* The item `id`. */
UnkStruct_8005C79C *func_800606B8(UnkStruct_800609B8 *form, s32 id) {
    UnkStruct_8005C79C *item;

    for (item = form->unk0; item != NULL; item = (UnkStruct_8005C79C *) item->unk0.unk0) {
        if (item->unk1C == id) {
            return item;
        }
    }
    return NULL;
}

/* The value of item `id`; -1 when there is none. */
s32 func_800606E0(UnkStruct_800609B8 *form, s32 id) {
    UnkStruct_8005C79C *item;

    for (item = form->unk0; item != NULL; item = (UnkStruct_8005C79C *) item->unk0.unk0) {
        if (item->unk1C == id) {
            return func_80060040(item);
        }
    }
    return -1;
}

/* Sets the value of the items `id`. */
void func_80060720(UnkStruct_800609B8 *form, s32 id, s32 value) {
    UnkStruct_8005C79C *item;

    for (item = form->unk0; item != NULL; item = (UnkStruct_8005C79C *) item->unk0.unk0) {
        if (item->unk1C == id) {
            func_8006004C(item, value);
        }
    }
}

/* Draws the form: the cursor (kind 12) by the selected item, the texts,
   the pictures, the items. */
void func_8006078C(UnkStruct_800609B8 *form) {
    UnkStruct_8005C79C *item;
    UnkStruct_8005C924 *text;
    UnkStruct_8005C8D4 *pic;
    s32 shown;

    shown = 0;
    if (form->unk14 != NULL) {
        for (item = form->unk0; item != NULL; item = (UnkStruct_8005C79C *) item->unk0.unk0) {
            if (form->unk14 != NULL && item->unk20_8 && !item->unk20_9
                && (item == form->unkC[0] || item == form->unkC[1])) {
                form->unk14->unkC.vx = item->unkC.vx - form->unk14->unk10 - 2;
                form->unk14->unkC.vy = item->unkC.vy - ((form->unk14->unk12 - item->unk12) >> 1);
                shown = 1;
            }
        }
        if (!shown) {
            form->unk14->unkC.vx = 0x201;
        }
    }
    for (text = form->unk4; text != NULL; text = (UnkStruct_8005C924 *) text->unk0.unk0) {
        func_8005F810(text);
    }
    for (pic = form->unk8; pic != NULL; pic = (UnkStruct_8005C8D4 *) pic->unk0.unk0) {
        func_8005D15C(pic);
    }
    for (item = form->unk0; item != NULL; item = (UnkStruct_8005C79C *) item->unk0.unk0) {
        func_8005F8D0(item);
    }
}

/* Shows the frame drawn, over the form's background. */
void func_800608F8(UnkStruct_800609B8 *form) {
    VSync(0);
    DrawSync(0);
    func_8001B248(&D_80085CE8);
    D_801F8534 = 0;
    if (form->unk38 != 0 && form->unk68 != NULL) {
        form->unk50.prect->x = D_80085CE8.unk88D0->unk0[0].clip.x;
        form->unk50.prect->y = D_80085CE8.unk88D0->unk0[0].clip.y;
#if VERSION_EU
        form->unk50.prect->y += 8;
#endif
        LoadImage(form->unk50.prect, form->unk50.paddr);
        DrawSync(0);
    }
    DrawOTag(D_80085CE8.unk88D8.unk4);
}

/* Updates which items can be selected (kinds 9 and 10). */
void func_800609B8(UnkStruct_800609B8 *form, s32 arg1) {
    UnkStruct_8005C79C *item;

    for (item = form->unk0; item != NULL; item = (UnkStruct_8005C79C *) item->unk0.unk0) {
        switch (item->unk8) {
        case 9:
            item->unk20_8 = 1;
            break;
        case 10:
            item->unk20_8 = D_801DED1C.unk46C[item->unk1C] >= 0;
            break;
        }
    }
    if (form->unkC[0] == NULL || !form->unkC[0]->unk20_8) {
        func_80060A90(form);
    }
}

/* Selects each player's first item: one for that player, else one for
   either. */
void func_80060A90(UnkStruct_800609B8 *form) {
    UnkStruct_8005C79C *item;
    s32 i;

    for (i = 1; i >= 0; i--) {
        form->unkC[i] = NULL;
    }
    for (item = form->unk0; item != NULL; item = (UnkStruct_8005C79C *) item->unk0.unk0) {
        if (item->unk20_8) {
            if (item->unk20_0 == 1 && form->unkC[0] == NULL) {
                form->unkC[0] = item;
            } else if (item->unk20_0 == 2 && form->unkC[1] == NULL) {
                form->unkC[1] = item;
            }
        }
    }
    for (item = form->unk0; item != NULL; item = (UnkStruct_8005C79C *) item->unk0.unk0) {
        if (item->unk20_8) {
            if (item->unk20_0 == 0) {
                if (form->unkC[0] == NULL) {
                    form->unkC[0] = item;
                }
                if (form->unkC[1] == NULL) {
                    form->unkC[1] = item;
                }
            }
        }
    }
    if (form->unk14 != NULL && form->unkC[0] == NULL && form->unkC[1] == NULL) {
        form->unk14->unkC.vx = 0x201;
    }
}

void func_80060BD8(UnkStruct_800609B8 *form) {
    s32 i;

    for (i = 0; i < 2; i++) {
        form->unk18[i] = 0;
        form->unk2C[i] = 5;
    }
}

/* Starts the form for `players` (0 both, or the one). */
void func_80060C00(UnkStruct_800609B8 *form, s32 players) {
    UnkStruct_8002C4E8 view;
    UnkStruct_8005C79C *item;
    UnkStruct_800219C4 *unit;
    s32 i;
    s16 kind;

    form->unk20 = players;
    for (i = 0; i < 2; i++) {
        form->unkC[i] = NULL;
        form->unk18[i] = 0;
        form->unk2C[i] = 5;
    }
    form->unk14 = NULL;
    for (item = form->unk0; item != NULL; item = (UnkStruct_8005C79C *) item->unk0.unk0) {
        item->unk24 = func_800606B8(form, item->unk1E);
        if (item->unk24 != NULL) {
            item->unk24->unk24 = item;
        }
    }
    item = form->unk0;
    while (1) {
        if (item == NULL) {
            break;
        }
        switch (item->unk8) {
#if VERSION_EU
        case 9:
            form->unkA8 = 1;
            form->unkA4 = 1;
            func_8005A9D0(&D_801DED1C);
            break;
        case 10:
            form->unkAC = 1;
            form->unkA4 = 1;
            func_8005A9D0(&D_801DED1C);
            break;
#else
        case 9:
        case 10:
            form->unkA4 = 1;
            func_8005A9D0(&D_801DED1C);
            break;
#endif
        case 12:
            item->unk38.time = D_801F8538;
            form->unk14 = item;
            break;
        case 8:
            item->unk48->unk10 = NULL;
            if (item->unk24 == NULL) {
                item->unk24 = item;
                item->unk3C = 1;
            }
            func_8002CF00(&view, &item->unk48->unk14);
            item->unk24->unk1E = item->unk1C;
            kind = item->unk24->unk3C;
            if (D_80091304[kind].unk8 != NULL) {
                unit = D_800934AC.unk24304;
                item->unk48->unk10 = unit;
                func_80021D9C(item->unk48->unk10, 0, kind, 0, 0, NULL);
                func_8002A64C(&D_800934AC, item->unk48->unk10);
                item->unk48->unk14.unk8.vx = item->unk48->unk0.vx;
                item->unk48->unk14.unk8.vy = item->unk48->unk0.vy;
                item->unk48->unk14.unk8.vz = item->unk48->unk0.vz;
                item->unk48->unk14.unk0 = item->unk48->unk8;
            }
            break;
        }
        item = (UnkStruct_8005C79C *) item->unk0.unk0;
    }
    func_80060A90(form);
    func_800181AC(&D_8008E6AC);
}

/* Selects the item before player `player`'s with the same x; 0 when there is none. */
s32 func_80060E68(UnkStruct_800609B8 *form, s32 player) {
    UnkStruct_8005C79C *cur;
    UnkStruct_8005C79C *item;
    s16 x;

    cur = item = form->unkC[player];
    if (item != NULL) {
        x = item->unkC.vx;
        item = (UnkStruct_8005C79C *) item->unk0.unk4;
        if (item == NULL) {
            item = (UnkStruct_8005C79C *) func_80055BB0(&form->unk0->unk0);
        }
    }
    while (1) {
        if (item == NULL || item == cur) {
            break;
        }
        if (item->unk20_8 && x == item->unkC.vx && (item->unk20_0 == 0 || item->unk20_0 == player - 1)) {
            form->unkC[player] = item;
            return 1;
        }
        item = (UnkStruct_8005C79C *) item->unk0.unk4;
        if (item == NULL) {
            item = (UnkStruct_8005C79C *) func_80055BB0(&form->unk0->unk0);
        }
    }
    return 0;
}

/* Selects the item after player `player`'s with the same x. */
#ifdef TARGET_PC
s32 func_80060F78(UnkStruct_800609B8 *form, s32 player) {
    /* The port's: where the C falls off the end (nothing selected), the
       PlayStation returns what $v0 holds there, which its callers test:
       player * 4 with no item, the item's x << 16 when the walk ends at
       once, else what the last item's tests left (0 when it can't be
       selected, its x when that differs, its player when that does). */
    UnkStruct_8005C79C *cur;
    UnkStruct_8005C79C *item;
    s16 x;
    s32 v0;

    v0 = player * 4;
    cur = item = form->unkC[player];
    if (item != NULL) {
        x = item->unkC.vx;
        v0 = (s32) ((u32) (u16) x << 16);
        item = (UnkStruct_8005C79C *) item->unk0.unk0;
        if (item == NULL) {
            item = form->unk0;
        }
    }
    while (1) {
        if (item == NULL || item == cur) {
            return v0;
        }
        if (!item->unk20_8) {
            v0 = 0;
        } else if (x != item->unkC.vx) {
            v0 = item->unkC.vx;
        } else if (item->unk20_0 == 0 || item->unk20_0 == player - 1) {
            form->unkC[player] = item;
            return 1;
        } else {
            v0 = item->unk20_0;
        }
        item = (UnkStruct_8005C79C *) item->unk0.unk0;
        if (item == NULL) {
            item = form->unk0;
        }
    }
}
#else
s32 func_80060F78(UnkStruct_800609B8 *form, s32 player) {
    UnkStruct_8005C79C *cur;
    UnkStruct_8005C79C *item;
    s16 x;

    cur = item = form->unkC[player];
    if (item != NULL) {
        x = item->unkC.vx;
        item = (UnkStruct_8005C79C *) item->unk0.unk0;
        if (item == NULL) {
            item = form->unk0;
        }
    }
    while (1) {
        if (item == NULL || item == cur) {
            break;
        }
        if (item->unk20_8 && x == item->unkC.vx && (item->unk20_0 == 0 || item->unk20_0 == player - 1)) {
            form->unkC[player] = item;
            return 1;
        }
        item = (UnkStruct_8005C79C *) item->unk0.unk0;
        if (item == NULL) {
            item = form->unk0;
        }
    }
}
#endif

/* Steps player `player`'s item's value up, or selects the next item with
   the same y; 0 when it can't. */
s32 func_80061038(UnkStruct_800609B8 *form, s32 player) {
    UnkStruct_8005C79C *cur;
    UnkStruct_8005C79C *item;
    s16 y;

    cur = item = form->unkC[player];
    if (item == NULL) {
        return 0;
    }
    if (func_8005FF90(item)) {
        return 1;
    }
    y = item->unkC.vy;
    item = (UnkStruct_8005C79C *) item->unk0.unk0;
    if (item == NULL) {
        item = form->unk0;
    }
    while (1) {
        if (item == NULL || item == cur) {
            break;
        }
        if (item->unk20_8 && y == item->unkC.vy && (item->unk20_0 == 0 || item->unk20_0 == player - 1)) {
            form->unkC[player] = item;
            return 1;
        }
        item = (UnkStruct_8005C79C *) item->unk0.unk0;
        if (item == NULL) {
            item = form->unk0;
        }
    }
    return 0;
}

/* Steps player `player`'s item's value down, or selects the item before
   with the same y; 0 when it can't. */
s32 func_80061148(UnkStruct_800609B8 *form, s32 player) {
    UnkStruct_8005C79C *cur;
    UnkStruct_8005C79C *item;
    s16 y;

    cur = item = form->unkC[player];
    if (item == NULL) {
        return 0;
    }
    if (func_8005FFE8(item)) {
        return 1;
    }
    y = item->unkC.vy;
    item = (UnkStruct_8005C79C *) item->unk0.unk4;
    if (item == NULL) {
        item = (UnkStruct_8005C79C *) func_80055BB0(&form->unk0->unk0);
    }
    while (1) {
        if (item == NULL || item == cur) {
            break;
        }
        if (item->unk20_8 && y == item->unkC.vy && (item->unk20_0 == 0 || item->unk20_0 == player - 1)) {
            form->unkC[player] = item;
            return 1;
        }
        item = (UnkStruct_8005C79C *) item->unk0.unk4;
        if (item == NULL) {
            item = (UnkStruct_8005C79C *) func_80055BB0(&form->unk0->unk0);
        }
    }
    return 0;
}

/* Player `player`'s pad on a form: start, cross and triangle say what
   was pressed (unk2C), the directions move the selection (up, down: a
   sound 28; left, right: 29), held ones repeating after unk8C frames,
   then every unk90 (the timers unk6C[player]: left, right, up, down). */
void func_8006126C(UnkStruct_800609B8 *form, s32 player) {
    if (pressed(&D_8008E6AC, player, 0x800)) {
        form->unk2C[player] = 0;
        func_8005A1CC(&D_8008EBD0, 27, 255, 255);
    } else if (func_80018F6C(&D_8008E6AC, player)) {
        form->unk2C[player] = 1;
        form->unk18[player] = D_801F8538;
        func_8005A1CC(&D_8008EBD0, 27, 255, 255);
    } else if (func_8001906C(&D_8008E6AC, player)) {
        form->unk2C[player] = 2;
        func_8005A1CC(&D_8008EBD0, 27, 255, 255);
    }
    if (func_800189AC(&D_8008E6AC, player)) {
        if (func_80060E68(form, player)) {
            func_8005A1CC(&D_8008EBD0, 28, 255, 255);
        }
        form->unk6C[player][2] = 0;
    } else if (func_80018634(&D_8008E6AC, player)) {
        if (form->unk6C[player][2] == 0) {
            form->unk6C[player][2] = D_801F8538 + form->unk8C;
        } else if (form->unk6C[player][2] < D_801F8538 || D_801F8538 < form->unk6C[player][2] - form->unk8C) {
            if (func_80060E68(form, player)) {
                func_8005A1CC(&D_8008EBD0, 28, 255, 255);
            }
            form->unk6C[player][2] = D_801F8538 + form->unk90;
        }
    } else {
        form->unk6C[player][2] = 0;
    }
    if (func_80018B1C(&D_8008E6AC, player)) {
        if (func_80060F78(form, player)) {
            func_8005A1CC(&D_8008EBD0, 28, 255, 255);
        }
        form->unk6C[player][3] = 0;
    } else if (func_80018710(&D_8008E6AC, player)) {
        if (form->unk6C[player][3] == 0) {
            form->unk6C[player][3] = D_801F8538 + form->unk8C;
        } else if (form->unk6C[player][3] < D_801F8538 || D_801F8538 < form->unk6C[player][3] - form->unk8C) {
            if (func_80060F78(form, player)) {
                func_8005A1CC(&D_8008EBD0, 28, 255, 255);
            }
            form->unk6C[player][3] = D_801F8538 + form->unk90;
        }
    } else {
        form->unk6C[player][3] = 0;
    }
    if (func_80018C8C(&D_8008E6AC, player)) {
        form->unk2C[player] = 3;
        if (func_80061148(form, player)) {
            func_8005A1CC(&D_8008EBD0, 29, 255, 255);
        }
        form->unk6C[player][0] = 0;
    } else if (func_800187F0(&D_8008E6AC, player)) {
        if (form->unk6C[player][0] == 0) {
            form->unk6C[player][0] = D_801F8538 + form->unk8C;
        } else if (form->unk6C[player][0] < D_801F8538 || D_801F8538 < form->unk6C[player][0] - form->unk8C) {
            if (func_80061148(form, player)) {
                func_8005A1CC(&D_8008EBD0, 29, 255, 255);
            }
            form->unk6C[player][0] = D_801F8538 + form->unk90;
        }
    } else {
        form->unk6C[player][0] = D_801F8538 + form->unk8C;
    }
    if (func_80018DFC(&D_8008E6AC, player)) {
        form->unk2C[player] = 4;
        if (func_80061038(form, player)) {
            func_8005A1CC(&D_8008EBD0, 29, 255, 255);
        }
        form->unk6C[player][1] = 0;
    } else if (func_800188CC(&D_8008E6AC, player)) {
        if (form->unk6C[player][1] == 0) {
            form->unk6C[player][1] = D_801F8538 + form->unk8C;
        } else if (form->unk6C[player][1] < D_801F8538 || D_801F8538 < form->unk6C[player][1] - form->unk8C) {
            if (func_80061038(form, player)) {
                func_8005A1CC(&D_8008EBD0, 29, 255, 255);
            }
            form->unk6C[player][1] = D_801F8538 + form->unk90;
        }
    } else {
        form->unk6C[player][1] = D_801F8538 + form->unk8C;
    }
}

/* Reads the pads and lets each player (or the one) move through the form. */
void func_80061804(UnkStruct_800609B8 *form) {
    s32 i;

    func_80017EEC(&D_8008E6AC);
    if (form->unk20 == 0) {
        func_8006126C(form, 0);
        func_8006126C(form, 1);
        return;
    }
    func_8006126C(form, form->unk20 - 1);
    if (form->unk20 == 1) {
        i = func_80017D6C(&D_8008E6AC, 1);
    } else {
        i = func_80017D6C(&D_8008E6AC, 0);
    }
    if (i) {
        func_8005A1CC(&D_8008EBD0, 30, 255, 255);
    }
}

/* The memory card's state as a message on the screen; in state 0 asks
   whether to format the card. */
void func_800618B4(UnkStruct_800609B8 *form) {
    UnkStruct_80062DA0 t TEXT_ON_STACK;
    const char *msg;

    msg = NULL;
    switch (D_801DED1C.unk4) {
    case 0:
        if (func_80061AF8(form, D_80011C7C)) {
            D_801DED1C.unk4 = 1;
            D_801DED1C.unk0 = 3;
        } else {
            D_801DED1C.unk4 = 4;
        }
        break;
    case 1:
        msg = D_80011C94;
        break;
    case 2:
        msg = D_80011CA0;
        break;
    case 3:
        msg = D_80011CB0;
        break;
    case 4:
        msg = D_80011CBC;
        break;
    case 6:
        msg = D_801F89E0;
        break;
    case 7:
        msg = D_801F89E8;
        break;
#if VERSION_EU
    case 11:
        msg = D_80011CFC_eu;
        break;
#endif
    case 8:
        msg = D_80011CD4;
        break;
    case 9:
        msg = D_80011CF0;
        break;
    case 10:
        msg = D_80011D0C;
        break;
    }
    if (msg != NULL) {
        func_80062DA0(&t, 0);
        t.unk4 = 1;
        t.unk6 = 1;
        t.unk28 = &D_80085CD0;
        t.unk8 = 0;
        text_colour(&t, 0x80, 0x80, 0x80);
        func_80062DDC(&t);
        func_80062794(&t, msg);
        func_80062DFC(&t);
    }
}

/* A frame of the form: its sound, the memory card, the pads, drawing. */
void func_80061A38(UnkStruct_800609B8 *form) {
    func_8005A14C(&D_8008EBD0, 26, 540);
    if (form->unk20 != 0) {
        func_80060BD8(form);
    }
    if (form->unkA4 != 0) {
        func_8005B208(&D_801DED1C);
    }
    func_8001B2A8(&D_80085CE8);
    func_8001CABC(&D_80085CE8);
    func_80061804(form);
    if (form->unkA4 != 0) {
        func_800618B4(form);
    }
    func_8006078C(form);
    func_800608F8(form);
}

/* Asks player 1 the question till cross or start (the answer: 1 for
   yes) or triangle (0); left or right switches it, from no. */
s32 func_80061AF8(UnkStruct_800609B8 *form, const char *question) {
    UnkStruct_80062DA0 t TEXT_ON_STACK;
    s32 yes;
    s32 ret;
    s32 turn;
    s32 x;
    s32 c;
    UnkStruct_80062DA0 *tp;

    yes = 0;
    form->unk34 = 1;
    form->unk2C[1] = 5;
    form->unk2C[0] = 5;
    func_80062DA0(&t, 0);
    t.unk28 = &D_80085CD0;
    t.unk4 = 1;
    t.unk6 = 1;
    t.unk8 = 0;
    while (1) {
        func_8005A14C(&D_8008EBD0, 26, 540);
        func_8001B2A8(&D_80085CE8);
        func_8001CABC(&D_80085CE8);
        func_80017EEC(&D_8008E6AC);
        if (func_80018F6C(&D_8008E6AC, 0)) {
            func_8005A1CC(&D_8008EBD0, 29, 255, 255);
            ret = yes;
            break;
        }
        if (func_8001906C(&D_8008E6AC, 0)) {
            func_8005A1CC(&D_8008EBD0, 29, 255, 255);
            ret = 0;
            break;
        }
        turn = 0;
        if (func_80018C8C(&D_8008E6AC, 0) || func_80018DFC(&D_8008E6AC, 0)) {
            turn = 1;
        }
        if (turn) {
            func_8005A1CC(&D_8008EBD0, 29, 255, 255);
            yes = !yes;
        }
        x = (448 - func_80062660(&t, (char *) question)) >> 1;
        func_80062DDC(&t);
        tp = &t;
        c = 200;
        tp->unk10 = c;
        tp->unk12 = c;
        tp->unk14 = c;
        func_800628CC(tp, (char *) question, x, SCREEN_H / 2);
        if (yes) {
            tp->unk10 = c;
            tp->unk12 = 92;
            tp->unk14 = 92;
            func_800628CC(tp, D_801F89F0, -1, -1);
        } else {
            tp->unk10 = 92;
            tp->unk12 = c;
            tp->unk14 = 92;
            func_800628CC(tp, D_801F89F4, -1, -1);
        }
        func_80062DFC(&t);
        func_8006078C(form);
        VSync(0);
        DrawSync(0);
        func_8001B248(&D_80085CE8);
        D_801F8534 = 0;
        DrawOTag(D_8008E5C0.unk4);
    }
    form->unk34 = 0;
    return ret;
}

/* The id of the item player `player` (0 or 1: the first) has selected; -1 for none. */
s32 func_80061D68(UnkStruct_800609B8 *form, s32 player) {
    UnkStruct_8005C79C *item;
    s32 i;

    i = 0;
    if (player != 0) {
        i = player - 1;
    }
    item = form->unkC[i];
    if (item != NULL) {
        return item->unk1C;
    }
    return -1;
}

/* Selects item `id` for player `player` (1 or 2). */
void func_80061DA0(UnkStruct_800609B8 *form, s32 player, s32 id) {
    UnkStruct_8005C79C *item;

    item = func_800606B8(form, id);
    if (item != NULL) {
        form->unkC[player - 1] = item;
    }
}

s32 func_80061DEC(UnkStruct_800609B8 *form) {
    if (form->unk2C[0] == form->unk2C[1]) {
        return form->unk2C[1];
    }
    if (form->unk2C[0] == 2 || form->unk2C[1] == 2) {
        return 2;
    }
    return 5;
}

s32 func_80061E1C(UnkStruct_800609B8 *form, s32 player) {
    s32 i;

    i = 0;
    if (player != 0) {
        i = player - 1;
    }
    return form->unk2C[i];
}

s32 func_80061E3C(UnkStruct_800609B8 *form) {
    if (form->unk18[1] == 0) {
        return 0;
    }
    if (form->unk18[0] == 0) {
        return 1;
    }
    return (u32) form->unk18[1] < (u32) form->unk18[0];
}

/* Fills in the items after `id` from the vehicle item `id` shows (its
   number in D_800D38B0): four of its values against the greatest
   (unk94..unkA0), and its index, twice. */
void func_80061E70(UnkStruct_800609B8 *form, s32 id) {
    UnkStruct_8005C79C *item;
    s32 vehicle;
    s32 i;

    i = func_800606E0(form, id);
    if (i < 0) {
        return;
    }
    vehicle = i;
    for (i = 0; D_800D38B0.unk0[i].unk0 != 0x7A; i++) {
        if (D_800D38B0.unk0[i].unk0 != vehicle) {
            continue;
        }
        item = func_800606B8(form, id + 1);
        if (item != NULL) {
            if (form->unk94 > 0) {
                item->unk3C = D_800D38B0.unk0[i].unk4 * item->unk40 / form->unk94;
            } else {
                item->unk3C = 0;
            }
        }
        item = func_800606B8(form, id + 2);
        if (item != NULL) {
            if (form->unk98 > 0) {
                item->unk3C = D_800D38B0.unk0[i].unk24.unk0[0] * item->unk40 / form->unk98;
            } else {
                item->unk3C = 0;
            }
        }
        item = func_800606B8(form, id + 3);
        if (item != NULL) {
            if (form->unk9C > 0) {
                item->unk3C = D_800D38B0.unk0[i].unk2C.unk0[0] * item->unk40 / form->unk9C;
            } else {
                item->unk3C = 0;
            }
        }
        item = func_800606B8(form, id + 4);
        if (item != NULL) {
            if (form->unkA0 > 0) {
                item->unk3C = D_800D38B0.unk0[i].unk36 * item->unk40 / form->unkA0;
            } else {
                item->unk3C = 0;
            }
        }
        func_80060720(form, id + 5, i);
        func_80060720(form, id + 6, i);
        return;
    }
}

/* Shows form `n` of the file's. */
UnkStruct_800609B8 *func_8006213C(UnkStruct_801DF20C *forms, s32 n) {
    UnkStruct_800600A8 *form;

    func_800624C4(forms);
    for (form = forms->unk0; form != NULL; form = (UnkStruct_800600A8 *) form->unk0.unk0) {
        if (form->unk8 == n) {
            DrawSync(0);
            VSync(0);
            func_8006032C(&forms->unk4, form);
            D_801F8AA8 = &forms->unk4;
            return &forms->unk4;
        }
    }
    return NULL;
}

void func_800621D4(void) {
}

/* Reads the forms of file `name`; 0 when it can't. */
s32 func_800621DC(UnkStruct_801DF20C *forms, char *name) {
    UnkStruct_800593A0 stream;
    s32 mark;
    UnkStruct_800600A8 *form;
    s32 size;
    u32 *buf;
    s32 ok;
    s32 len;
    s32 n;

    ok = 1;
    forms->unk0 = NULL;
    mark = heap_mark(&D_8010304C);
    size = func_80058244(&D_801F88F0, name);
    if (size != 0) {
        buf = heap_alloc_top(&D_8010304C, size);
        if (buf != NULL && func_800583C4(&D_801F88F0, name, buf) != 0) {
            stream.unk0 = stream.unk4 = (u8 *) buf;
            if (stream_word(&stream) == 0x1005) {
                len = stream_word(&stream);
                forms->unkAC = heap_alloc_bottom(&D_8010304C, len);
                if (forms->unkAC != NULL) {
                    memcpy(forms->unkAC, stream.unk4, len);
                    stream.unk4 += len;
                    n = stream_word(&stream);
                    while (1) {
                        if (--n == -1) {
                            ok = 1;
                            break;
                        }
                        form = heap_alloc_bottom(&D_8010304C, sizeof(UnkStruct_800600A8));
                        func_800600A8(form, &stream);
                        if (forms->unk0 != NULL) {
                            func_8005595C(&forms->unk0->unk0, &form->unk0);
                        } else {
                            forms->unk0 = form;
                        }
                        func_800624C4(forms);
                    }
                } else {
                    ok = 0;
                }
            } else {
                ok = 0;
            }
        } else {
            ok = 0;
        }
    } else {
        ok = 0;
    }
    D_8010304C.unk0 = mark;
    func_800624C4(forms);
    return ok;
}

void func_8006241C(UnkStruct_801DF20C *forms) {
    forms->unk4.unk68 = NULL;
}

/* Reads the forms' file (`which` 0: the game's, its name a pattern when
   D_801F8558; 1: the other); 0 when it can't. */
s32 func_80062424(UnkStruct_801DF20C *forms, s32 which) {
    char name[40];
    char *file;
    s32 ok;

    forms->unk0 = NULL;
    if (which == 0) {
        if (D_801F8558 != 0) {
            func_8002C348(D_801F89FC, name);
            file = name;
        } else {
            file = D_801F89F8;
        }
    } else {
        file = D_801F8A00;
    }
    ok = func_800621DC(forms, file);
    if (forms->unk4.unk68 != NULL) {
        D_8010304C.unk0 = forms->unk4.unk64;
    }
    forms->unk4.unk3C[0] = 0;
    forms->unk4.unk68 = NULL;
    forms->unk4.unk64 = D_8010304C.unk0;
#if VERSION_EU
    if (ok) {
        func_80062920_eu(forms, 8);
    }
#endif
    return ok;
}

#if VERSION_EU
/* Moves every form's items, texts and pictures down by `dy` (PAL's taller
   screen). */
void func_80062920_eu(UnkStruct_801DF20C *forms, s32 dy) {
    UnkStruct_800600A8 *form;
    UnkStruct_8005C79C *item;
    UnkStruct_8005C924 *text;
    UnkStruct_8005C8D4 *pic;

    for (form = forms->unk0; form != NULL; form = (UnkStruct_800600A8 *) form->unk0.unk0) {
        for (item = form->unkC; item != NULL; item = (UnkStruct_8005C79C *) item->unk0.unk0) {
            item->unkC.vy += dy;
        }
        for (text = form->unk10; text != NULL; text = (UnkStruct_8005C924 *) text->unk0.unk0) {
            text->unkA += dy;
        }
        for (pic = form->unk14; pic != NULL; pic = (UnkStruct_8005C8D4 *) pic->unk0.unk0) {
            pic->unkE += dy;
        }
    }
}
#endif

void func_800624C4(UnkStruct_801DF20C *forms) {
}

/* Shows `s` alone, in the middle of the screen, at once. */
void func_800624CC(char *s) {
    UnkStruct_80062DA0 text TEXT_ON_STACK;

    func_8001B2A8(&D_80085CE8);
    func_8001CABC(&D_80085CE8);
    func_80062DA0(&text, 0);
    text.unk28 = &D_80085CC4;
    text.unk4 = 2;
    text.unk6 = 1;
    text.unk8 = 0;
    text.unk10 = 200;
    text.unk12 = 200;
    text.unk14 = 200;
    func_80062794(&text, s);
    VSync(0);
    DrawSync(0);
    func_8001B248(&D_80085CE8);
    DrawOTag(D_80085CE8.unk88D8.unk4);
    VSync(0);
    DrawSync(0);
    func_8001B248(&D_80085CE8);
    VSync(0);
}

/* Sets a font up from its file and its image. */
void func_800625A0(UnkStruct_80085CC4 *font, UnkStruct_800625A0 *file, s16 image) {
    font->unk0 = file->unk0;
    font->unk1 = file->unk1;
    font->unk2 = file->unk2;
    font->unk4 = file->unk3;
    font->unk8 = image;
}

/* The height of a line. */
s32 func_800625D0(UnkStruct_80062DA0 *text) {
    return ((text->unk6 * text->unk28->unk1) >> text->unk8) + text->unkA;
}

void func_800625FC(UnkStruct_80062DA0 *text) {
    if (text->unk28 != NULL) {
        text->unk0 = text->unkC;
        text->unk2 += text->unkA + ((text->unk6 * text->unk28->unk1) >> text->unk8);
    }
}

void func_80062658(void) {
}

/* The width of `s`. */
s16 func_80062660(UnkStruct_80062DA0 *text, char *s) {
    UnkStruct_80085CC4 *font;
    s32 width;
    u8 c;

    width = 0;
    if (text->unk28 != NULL) {
        for (; *s != 0; s++) {
            font = text->unk28;
            c = *s;
            if (c >= font->unk0) {
                width = width + ((text->unk4 * font->unk4[c - font->unk0].unk2) >> text->unk8) + 1;
            }
        }
    }
    return width;
}

/* Draws `s` at the cursor, aligned in `width` (0 left, 1 right, 2 centred). */
void func_800626F0(UnkStruct_80062DA0 *text, char *s, s16 width, s32 align) {
    s16 w;
    s16 x;

    w = func_80062660(text, s);
    x = text->unk0;
    switch (align) {
    case 2:
        x += (width - w) >> 1;
        break;
    case 1:
        x += width - w;
        break;
    }
    func_800628CC(text, s, x, text->unk2);
}

/* Draws `s` in the middle of the screen. */
void func_80062794(UnkStruct_80062DA0 *text, char *s) {
    s16 x;
    s16 y;
    s16 w;
    u32 dx;
    u32 dy;

    x = text->unkC;
    y = text->unkE;
    w = func_80062660(text, s);
    dx = (u32) (0x200 - w) >> 1;
    if (text->unk28 != NULL) {
#if VERSION_EU
        dy = (u32) (256 - text->unk28->unk1) >> 1;
    } else {
        dy = 128;
    }
#else
        dy = (u32) (240 - text->unk28->unk1) >> 1;
    } else {
        dy = 120;
    }
#endif
    text->unk0 = 0;
    text->unkC = 0;
    text->unk2 = 0;
    text->unkE = 0;
    func_800628CC(text, s, dx, dy);
    if (x >= 0) {
        text->unk0 = x;
        text->unkC = x;
    }
    if (y >= 0) {
        text->unk2 = y;
        text->unkE = y;
    }
}

/* Draws `n` in decimal. */
void func_80062868(UnkStruct_80062DA0 *text, s32 n, s16 x, s16 y) {
    char buf[24];

    func_8005C6CC(n, buf);
    func_800628CC(text, buf, x, y);
}

/* Draws `s` from (x, y) (each kept where it is when < 0), a POLY_FT4 a
   character; a character below the font's first starts a new line. */
void func_800628CC(UnkStruct_80062DA0 *text, char *s, s16 x, s16 y) {
    POLY_FT4 *p;
    UnkStruct_801F85A4 *img;
    u32 c;
    s32 i;

    if (text->unk28 == NULL || text->unk28->unk8 < 0) {
        return;
    }
    if (x >= 0) {
        text->unk0 = x;
    }
    if (y >= 0) {
        text->unk2 = y;
    }
    for (; *s != 0; s++) {
        c = (u8) *s;
        if (c >= text->unk28->unk0) {
        i = c - text->unk28->unk0;
        if (c != ' ') {
            p = D_8008E5C0.unkA4.unkC;
            if (p >= D_8008E5C0.unkC8.unkC) {
                return;
            }
            img = &D_801F85A4[text->unk28->unk8];
            p->clut = img->unk0[0];
            p->tpage = img->unk20;
            SetSemiTrans(p, text->unk18 != 0);
            p->x0 = text->unk0;
            p->y0 = text->unk2;
            p->x1 = text->unk0 + ((text->unk4 * text->unk28->unk4[i].unk2) >> text->unk8);
            p->y1 = text->unk2;
            p->x2 = text->unk0;
            p->y2 = text->unk2 + ((text->unk6 * text->unk28->unk1) >> text->unk8);
            p->x3 = text->unk0 + ((text->unk4 * text->unk28->unk4[i].unk2) >> text->unk8);
            p->y3 = text->unk2 + ((text->unk6 * text->unk28->unk1) >> text->unk8);
            if (p->x0 < text->unk20) {
                text->unk20 = p->x0;
            }
            if (p->x1 > text->unk24) {
                text->unk24 = p->x1;
            }
            if (p->y0 < text->unk22) {
                text->unk22 = p->y0;
            }
            if (p->y2 > text->unk26) {
                text->unk26 = p->y2;
            }
            p->u0 = img->unk24[0] + text->unk28->unk4[i].unk0;
            p->u1 = img->unk24[0] + text->unk28->unk4[i].unk0 + text->unk28->unk4[i].unk2 - 1;
            p->u2 = img->unk24[0] + text->unk28->unk4[i].unk0;
            p->u3 = img->unk24[0] + text->unk28->unk4[i].unk0 + text->unk28->unk4[i].unk2 - 1;
            p->v0 = img->unk24[1] + text->unk28->unk4[i].unk1;
            p->v1 = img->unk24[1] + text->unk28->unk4[i].unk1;
            p->v2 = img->unk24[1] + text->unk28->unk4[i].unk1 + text->unk28->unk1;
            p->v3 = img->unk24[1] + text->unk28->unk4[i].unk1 + text->unk28->unk1;
            setRGB0(p, text->unk10, text->unk12, text->unk14);
            if (D_801F8A28 < 0 || D_801F8A2C++ < D_801F8A28) {
                OTTag *ot = D_8008E5C0.unk0 + text->unk1C;
                addPrim(ot, p);
                D_8008E5C0.unkA4.unkC++;
            }
        }
        text->unk0 += (text->unk4 * text->unk28->unk4[i].unk2 + 1) >> text->unk8;
        } else {
            func_800625FC(text);
        }
    }
}

void func_80062DA0(UnkStruct_80062DA0 *text, s32 ot) {
    text->unk2 = 16;
    text->unk0 = 16;
    text->unkE = 16;
    text->unkC = 16;
    text->unk4 = 2;
    text->unk6 = 1;
    text->unk8 = 0;
    text->unkA = 1;
    text->unk28 = NULL;
    text->unk18 = 0;
    text->unk1C = ot;
}

void func_80062DDC(UnkStruct_80062DA0 *text) {
    text->unk18 = 1;
    text->unk20 = 0x7FFF;
    text->unk22 = 0x7FFF;
    text->unk24 = 0;
    text->unk26 = 0;
}

/* Draws a dark box around what was drawn since func_80062DDC. */
void func_80062DFC(UnkStruct_80062DA0 *text) {
    POLY_F4 *p;

    text->unk18 = 0;
    p = D_8008E5C0.unkA4.unk1C;
    if (p < D_8008E5C0.unkC8.unk1C) {
        SetSemiTrans(p, 1);
        setXY4(p, text->unk20 - 4, text->unk22 - 2, text->unk24 + 4, text->unk22 - 2,
               text->unk20 - 4, text->unk26 + 2, text->unk24 + 4, text->unk26 + 2);
        setRGB0(p, 0, 0, 0);
        {
            OTTag *ot = D_8008E5C0.unk0 + text->unk1C;
            addPrim(ot + 1, p);
        }
        D_8008E5C0.unkA4.unk1C++;
    }
}
