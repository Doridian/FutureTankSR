/* 1C4B8: a level's .TUN file and the file names' patterns (include/1C4B8.h). */
#include "common.h"
#include "game/heap.h"
#include "48A24.h"
#include "1C4B8.h"

/* .sdata, reached through $gp */
s32 D_801F8864 = 11;    /* func_8002BDC8's counter, 0-10 */
s32 D_801F8868 = 0;     /* func_8002BE10's slot, 1-15 */
s32 D_801F886C = 0;     /* words in D_801F8870 */
s32 *D_801F8870 = NULL; /* read from the .TUN file, off the heap's bottom */
s32 D_801F8874 = 0;     /* tables in D_801F887C */
s32 D_801F8878 = 0;     /* entries in each of D_800D2180's and D_801F887C's tables */
s16 **D_801F887C = NULL; /* D_801F8874 tables of D_801F8878 halfwords, off the heap's bottom */

/* .data: the level's .TUN file's tables, which func_8002BEA0 reads whole
   (all but D_8008EE4C, elsewhere in .data), one after the other; D924
   uses most of them */
UnkStruct_800D1F5C D_800D1F5C = { 0 };
UnkStruct_800D20E8 D_800D20E8 = { 0 };
s32 *D_800D2180[4] = { 0 };
UnkStruct_800D2190 D_800D2190 = { 0 };
UnkStruct_800D2D18 D_800D2D18 = { 0 };
UnkStruct_800D2F60 D_800D2F60[18] = { 0 };
UnkStruct_800D2FA8 D_800D2FA8 = { 0 };
UnkStruct_800D38B0 D_800D38B0 = { 0 };
UnkStruct_800D6368 D_800D4288[8] = { 0 };
s32 D_800D45C8[5] = { 0 };
UnkStruct_800D45DC D_800D45DC = { 0 };
UnkStruct_800D475C D_800D475C = { 0 };
UnkStruct_800D48DC D_800D48DC = { 0 };
UnkStruct_800D495C D_800D495C = { 0 };
UnkStruct_800D4AB4 D_800D4AB4 = { 0 };
UnkStruct_800D4BD4 D_800D4BD4[17] = { 0 };
UnkStruct_800D50E0 D_800D50E0 = { 0 };
UnkStruct_800D62E0 D_800D62E0 = { 0 };
UnkStruct_800D62E0 D_800D6324 = { 0 };

/* .rodata: func_8002BEA0's file name's pattern */
const char D_80010C18[] = "\\STEEL\\L#\\L-_%.TUN;1";

s32 func_8002BCB8(UnkStruct_800D62E0 *slots) {
    s32 ret = 0;

    if ((slots->unk40 != 0 && D_801F8568 != 0) || D_801014CE == 0xE3) {
        ret = 1;
    }
    return ret;
}

s32 func_8002BCFC(UnkStruct_800D62E0 *slots) {
    s32 ret = 0;

    if (slots->unk41 != 0 || D_801014CE == 0xE3) {
        ret = 1;
    }
    return ret;
}

/* The first slot in use (1-15), 0 if none. */
s32 func_8002BD2C(UnkStruct_800D62E0 *slots) {
    s32 i;

    if (D_801F856C != 0) {
        return 1;
    }
    for (i = 1; i < 16; i++) {
        if (slots->unk0[i] != 0) {
            return i;
        }
    }
    return 0;
}

/* The next slot in use after `slot`, 0 if none. */
s32 func_8002BD74(UnkStruct_800D62E0 *slots, s32 slot) {
    s32 i;

    if (D_801F856C != 0) {
        return 1;
    }
    for (i = slot + 1; i < 16; i++) {
        if (slots->unk0[i] != 0) {
            return i;
        }
    }
    return 0;
}

/* (slots unused: func_80015388 passes them, as to the others) */
s32 func_8002BDC8(UnkStruct_800D62E0 *slots) {
    if (D_801F856C != 0) {
        return 2;
    }
    if (D_801F8864 >= 11 || ++D_801F8864 >= 11) {
        D_801F8864 = 0;
    }
    return D_801F8864;
}

s32 func_8002BE10(UnkStruct_800D62E0 *slots) {
    s32 i;

    if (D_801F856C != 0) {
        return 1;
    }
    for (i = 0; i < 17; i++) {
        if (++D_801F8868 >= 16) {
            D_801F8868 = 1;
        }
        if (D_801F8868 <= 0) {
            D_801F8868 = 1;
        }
        if (slots->unk10[D_801F8868] != 0) {
            return D_801F8868;
        }
    }
    return 0;
}

/* heap_alloc_bottom (game/heap.h) as two inlines, the bytes rounded to
   words by one and handed to the other: func_8002BEA0's second loop has
   it so (its words copied to a register of their own); its other
   allocations are heap_alloc_bottom's. */
static inline void *heap_alloc_bottom_w(UnkStruct_8010304C *heap, u32 words) {
#ifdef TARGET_PC
    words = heap_words_pc(heap, words);
#endif
    if ((u32) (heap->unk0 - heap->unk4) < words) {
        heap->unkDB6EC = 1;
        return NULL;
    }
    heap->unk4 += words;
    return &heap->unk8[heap->unk4] - words;
}

static inline void *heap_alloc_bottom_b(UnkStruct_8010304C *heap, s32 size) {
    return heap_alloc_bottom_w(heap, (u32) (size + 3) >> 2);
}

/* Reads the level's .TUN file into its tables; 0 if it isn't there or
   isn't version 0x1012. */
s32 func_8002BEA0(s32 at, s32 percent) {
    char name[40];
    UnkStruct_800584B8 file;
    u8 unused[8]; /* not used: the frame has room for it */
    s32 version;
    s32 i;

    func_8002C43C(D_80010C18, name, at, D_801F8584, percent);
    if (func_800584B8(&file, name) != 0) {
        func_800585B4(&file, &version, 4);
#ifdef TARGET_PC
        port_le32(&version, 1); /* (the disc's words: the host's order, as each arrives) */
#endif
        if (version == 0x1012) {
            func_800585B4(&file, &D_800D62E0, 0x42);
#ifdef TARGET_PC
            port_le_var(&D_800D62E0);
#endif
            func_800585B4(&file, &D_800D6324, 0x42);
#ifdef TARGET_PC
            port_le_var(&D_800D6324);
#endif
            func_800585B4(&file, &D_800D20E8, 0x98);
#ifdef TARGET_PC
            port_le_var(&D_800D20E8);
#endif
            func_800585B4(&file, &D_800D48DC, 0x80);
#ifdef TARGET_PC
            port_le_var(&D_800D48DC);
#endif
            func_800585B4(&file, &D_800D45DC, 0x180);
#ifdef TARGET_PC
            port_le_var(&D_800D45DC);
#endif
            func_800585B4(&file, &D_800D475C, 0x180);
#ifdef TARGET_PC
            port_le_var(&D_800D475C);
#endif
            func_800585B4(&file, &D_800D495C, 0x156);
#ifdef TARGET_PC
            port_le_var(&D_800D495C);
#endif
            func_800585B4(&file, &D_800D4AB4, 0x120);
#ifdef TARGET_PC
            port_le_var(&D_800D4AB4);
#endif
            func_800585B4(&file, &D_800D38B0, 0x9D8);
#ifdef TARGET_PC
            port_le_var(&D_800D38B0);
#endif
            func_800585B4(&file, &D_800D2F60, 0x48);
#ifdef TARGET_PC
            port_le_var(&D_800D2F60);
#endif
            func_800585B4(&file, &D_800D2FA8, 0x908);
#ifdef TARGET_PC
            port_le_var(&D_800D2FA8);
#endif
            func_800585B4(&file, &D_800D2190, 0xB88);
#ifdef TARGET_PC
            port_le_var(&D_800D2190);
#endif
            func_800585B4(&file, &D_800D2D18, 0x248);
#ifdef TARGET_PC
            port_le_var(&D_800D2D18);
#endif
            func_800585B4(&file, &D_800D4BD4, 0x50C);
#ifdef TARGET_PC
            port_le_var(&D_800D4BD4);
#endif
            func_800585B4(&file, &D_800D4288, 0x340);
#ifdef TARGET_PC
            port_le_var(&D_800D4288);
#endif
            func_800585B4(&file, &D_800D50E0, 0x1200);
#ifdef TARGET_PC
            port_le_var(&D_800D50E0);
#endif
            func_800585B4(&file, &D_800D45C8, 0x14);
#ifdef TARGET_PC
            port_le_var(&D_800D45C8);
#endif
            func_800585B4(&file, &D_801F886C, 4);
#ifdef TARGET_PC
            port_le32(&D_801F886C, 1);
#endif
            D_801F8870 = heap_alloc_bottom(&D_8010304C, D_801F886C * 4);
            func_800585B4(&file, D_801F8870, D_801F886C * 4); /* (CVECTORs: bytes, 34B68) */
            func_800585B4(&file, &D_801F8878, 4);
#ifdef TARGET_PC
            port_le32(&D_801F8878, 1);
#endif
            i = 0;
            while (1) {
                if (i >= 4) {
                    break;
                }
                D_800D2180[i] = heap_alloc_bottom(&D_8010304C, D_801F8878 * 4);
                func_800585B4(&file, D_800D2180[i], D_801F8878 * 4);
#ifdef TARGET_PC
                port_le32(D_800D2180[i], D_801F8878);
#endif
                i++;
            }
            func_800585B4(&file, &D_801F8874, 4);
#ifdef TARGET_PC
            port_le32(&D_801F8874, 1);
#endif
            D_801F887C = heap_alloc_bottom(&D_8010304C, D_801F8874 * sizeof(s16 *));
            i = 0;
            while (1) {
                if (i >= D_801F8874) {
                    break;
                }
                D_801F887C[i] = heap_alloc_bottom_b(&D_8010304C, D_801F8878 * 2);
                func_800585B4(&file, D_801F887C[i], D_801F8878 * 2);
#ifdef TARGET_PC
                port_le16(D_801F887C[i], D_801F8878);
#endif
                i++;
            }
            func_800585B4(&file, &D_800D1F5C, 0x18C);
#ifdef TARGET_PC
            port_le_var(&D_800D1F5C);
#endif
            func_800585B4(&file, &D_8008EE4C, 0x84);
#ifdef TARGET_PC
            port_le_var(&D_8008EE4C);
#endif
            func_80058618(&file);
            return 1;
        }
    }
    return 0;
}

void func_8002C31C(void) {
    D_801F8544 = 7;
}

void func_8002C330(struct UnkStruct_800D8DE8 *level) {
}

void func_8002C338(void) {
}

void func_8002C340(void) {
}

/* Copies a file name's pattern, its characters #^{@$% replaced by the
   fields they stand for. */
void func_8002C348(char *pattern, char *dst) {
    char c;

    while ((c = *pattern) != 0) {
        if (c == '#') {
            *dst = D_801F8588 != 0 ? D_801F8588 + '@' : '0';
        } else if (c == '^') {
            *dst = D_801F858C + 'A';
        } else if (c == '{') {
            *dst = D_801F8560 + '@';
        } else if (c == '@') {
            *dst = D_801F8580 != 0 ? D_801F8580 + '@' : '0';
        } else if (c == '$') {
            *dst = D_801F8584 + 'A';
        } else if (c == '%') {
            *dst = D_801F8578 + '0';
        } else {
            *dst = c;
        }
        pattern++;
        dst++;
    }
    *dst = 0;
}

/* The same, with #@ (the same field), $ and % given; - is # when
   percent is 1, _ otherwise. */
void func_8002C43C(const char *pattern, char *dst, s32 at, s32 dollar, s32 percent) {
    char c;
    char a = at != 0 ? at + '@' : '0';

    while ((c = *pattern) != 0) {
        if (c == '#') {
            *dst = a;
        } else if (c == '$') {
            *dst = dollar + 'A';
        } else if (c == '-') {
            if (percent == 1) {
                *dst = a;
            } else {
                *dst = '_';
            }
        } else if (c == '%') {
            *dst = percent + '0';
        } else {
            *dst = c;
        }
        pattern++;
        dst++;
    }
    *dst = 0;
}
