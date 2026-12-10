/* 4B16C: the memory card, the saved game and the menus (include/4B16C.h). */
#include "common.h"
#include "psyq/libapi.h"
#include "psyq/libc.h"
#include "4B16C.h"

/* .sdata and .sbss the C reaches through $gp: tentative definitions until
   the object's data is C (D_801F8960 "BASCUS-94902", D_801F8964 "STEEL
   REIGN": the save files' name and title; D_801F8AA8, .sbss: the menu
   shown) */
char *D_801F8960;
char *D_801F8964;
#if VERSION_EU
char *D_801F8E7C_eu;
#endif
UnkStruct_800609B8 *D_801F8AA8;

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

#if VERSION_EU
/* eu also leaves state 4 alone while the menu's unkA8 is 0 (the menu's
   struct isn't typed yet) */
INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005A9D0);
#else
void func_8005A9D0(UnkStruct_801DED1C *card) {
    if (card->unk4 == 4) {
        card->unk4 = 0;
    }
    if (card->unk4 == 10) {
        card->unk4 = 5;
    }
    if (card->unk4 == 6 || card->unk4 == 7) {
        card->unk4 = 5;
    }
    D_801F8AF0 = 0;
}
#endif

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

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005AC20);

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

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005AD24);

s8 func_8005B090(UnkStruct_801DED1C *card, s32 file, void *buf, s32 size) {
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

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005B208);

s32 func_8005B37C(UnkStruct_801014A4 *save) {
    return save->unk2C > 0;
}

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005B388);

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

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005B4AC);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005B750);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005B8C4);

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

u16 func_8005BA4C(UnkStruct_801014A4 *save) {
    return save->unk238[D_801F8588];
}

u16 func_8005BA6C(UnkStruct_801014A4 *save) {
    return save->unk258[D_801F8588];
}

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005BA8C);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005BB38);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005BCE0);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005C12C);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005C3F0);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005C564);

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

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005C79C);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005C8A0);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005C8D4);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005C924);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005C9B0);

void func_8005CB98(void) {
}

void func_8005CBA0(void) {
}

void func_8005CBA8(void) {
}

void func_8005CBB0(void) {
}

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005CBB8);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005CC60);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005CD3C);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005CD84);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005CF9C);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005D15C);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005D328);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005D514);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005D814);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005DC38);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005DE90);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005E1B4);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005E528);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005F134);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005F314);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005F4F0);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005F810);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005F8D0);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005FC30);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005FCC0);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005FD88);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005FE8C);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005FF90);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8005FFE8);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80060040);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8006004C);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8006006C);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_800600A8);

void func_8006031C(void) {
}

void func_80060324(void) {
}

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8006032C);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80060624);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_800606B8);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_800606E0);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80060720);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8006078C);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_800608F8);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_800609B8);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80060A90);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80060BD8);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80060C00);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80060E68);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80060F78);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80061038);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80061148);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8006126C);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80061804);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_800618B4);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80061A38);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80061AF8);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80061D68);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80061DA0);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80061DEC);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80061E1C);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80061E3C);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80061E70);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8006213C);

void func_800621D4(void) {
}

INCLUDE_ASM("asm/nonmatchings/4B16C", func_800621DC);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_8006241C);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80062424);

#if VERSION_EU
INCLUDE_ASM("asm/nonmatchings/4B16C", func_80062920_eu);
#endif

void func_800624C4(void) {
}

INCLUDE_ASM("asm/nonmatchings/4B16C", func_800624CC);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_800625A0);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_800625D0);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_800625FC);

void func_80062658(void) {
}

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80062660);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_800626F0);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80062794);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80062868);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_800628CC);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80062DA0);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80062DDC);

INCLUDE_ASM("asm/nonmatchings/4B16C", func_80062DFC);
