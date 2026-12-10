/* 53F38: the ground's patches and their primitives' pools (include/53F38.h). */
#include "common.h"
#include "psyq/libgpu.h"
#include "game/heap.h"
#include "53F38.h"

/* Takes words off the heap's bottom. */
static inline void *func_80063A60_alloc(UnkStruct_8010304C *heap, u32 words) {
    u32 *p;

    if ((u32) (heap->unk0 - heap->unk4) < words) {
        D_801DE738 = 1;
        p = NULL;
    } else {
        heap->unk4 += words;
        p = &heap->unk8[heap->unk4] - words;
    }
    return p;
}


void func_80063738(UnkStruct_80063738 *p) {
    s32 i;

    p->unk0 = NULL;
    for (i = 0; i < 4; i++) {
        SetPolyGT3(&p->unk4[i]);
    }
}

void func_80063790(UnkStruct_80063790 *p) {
    s32 i;

    p->unk0 = NULL;
    for (i = 0; i < 16; i++) {
        SetPolyGT3(&p->unk4[i]);
    }
    for (i = 0; i < 8; i++) {
        SetPolyGT4(&p->unk284[i]);
    }
}

void func_80063808(UnkStruct_80063808 *p) {
    s32 i;

    p->unk0 = NULL;
    for (i = 0; i < 32; i++) {
        SetPolyGT3(&p->unk4[i]);
    }
    for (i = 0; i < 48; i++) {
        SetPolyGT4(&p->unk504[i]);
    }
}

void func_80063880(UnkStruct_80063880 *p) {
    POLY_GT4 *q = p->unk8;
    POLY_GT4 *end = &p->unk8[32];

    p->unk0 = NULL;
    p->unk4 = 1;
    for (; q < end; q++) {
        SetPolyGT4(q);
    }
}

void func_800638DC(UnkStruct_800638DC *p) {
    POLY_GT4 *q = p->unk8;
    POLY_GT4 *end = &p->unk8[128];

    p->unk0 = NULL;
    p->unk4 = 2;
    for (; q < end; q++) {
        SetPolyGT4(q);
    }
}

void func_80063938(UnkStruct_80063938 *p) {
    POLY_GT4 *q = p->unk14;
    POLY_GT4 *end = &p->unk14[10];
    s32 i;
    s32 j;

    p->unk0 = NULL;
    p->unk4 = 0;
    p->unk5 = 0;
    p->unk6 = 0;
    p->unk10 = 0;
    for (; q < end; q++) {
        SetPolyGT4(q);
    }
    i = 0;
    while (1) {
        if (i >= 2) {
            break;
        }
        for (j = 4; j >= 0; j--) {
            p->unk21C[i][j] = NULL;
        }
        i++;
    }
}

void func_800639DC(UnkStruct_800639DC *p) {
    p->unk0 = NULL;
    p->unk24 = 0;
    SetPolyG4(&p->unk28[0]);
    SetPolyG4(&p->unk28[1]);
}

void func_80063A18(UnkStruct_80063A18 *p) {
    p->unk0[0] = 0;
    p->unk0[1] = 0;
    p->unk0[2] = 0;
    p->unk0[3] = 0;
    p->unk0[4] = 0;
    p->unk0[5] = 0;
    p->unk0[6] = 0;
    p->unk0[7] = 0;
    p->unk0[8] = 0;
    p->unk0[14] = 0;
    p->unk0[15] = 0;
    p->unk0[16] = 0;
    p->unk0[9] = 0;
    p->unk0[10] = 0;
    p->unk0[11] = 0;
    p->unk0[12] = 0;
    p->unk0[13] = 0;
}

UnkStruct_80063738 *func_80063A60(UnkStruct_80063C64 *pools) {
    UnkStruct_80063738 *p;

    if (pools->unk0 != NULL) {
        p = pools->unk0;
        pools->unk0 = p->unk0;
        p->unk0 = NULL;
    } else {
        p = func_80063A60_alloc(&D_8010304C, sizeof(UnkStruct_80063738) / 4);
        if (p != NULL) {
            func_80063738(p);
        }
    }
    return p;
}

UnkStruct_80063790 *func_80063B0C(UnkStruct_80063C64 *pools) {
    UnkStruct_80063790 *p;

    if (pools->unk4 != NULL) {
        p = pools->unk4;
        pools->unk4 = p->unk0;
        p->unk0 = NULL;
    } else {
        p = func_80063A60_alloc(&D_8010304C, sizeof(UnkStruct_80063790) / 4);
        if (p != NULL) {
            func_80063790(p);
        }
    }
    return p;
}

UnkStruct_80063808 *func_80063BB8(UnkStruct_80063C64 *pools) {
    UnkStruct_80063808 *p;

    if (pools->unk8 != NULL) {
        p = pools->unk8;
        pools->unk8 = p->unk0;
        p->unk0 = NULL;
    } else {
        p = func_80063A60_alloc(&D_8010304C, sizeof(UnkStruct_80063808) / 4);
        if (p != NULL) {
            func_80063808(p);
        }
    }
    return p;
}

void func_80063C64(UnkStruct_80063C64 *pools, UnkStruct_80063738 *p) {
    if (p != NULL) {
        p->unk0 = pools->unk0;
        pools->unk0 = p;
    }
}

void func_80063C84(UnkStruct_80063C64 *pools, UnkStruct_80063790 *p) {
    if (p != NULL) {
        p->unk0 = pools->unk4;
        pools->unk4 = p;
    }
}

void func_80063CA4(UnkStruct_80063C64 *pools, UnkStruct_80063808 *p) {
    if (p != NULL) {
        p->unk0 = pools->unk8;
        pools->unk8 = p;
    }
}

void func_80063CC4(UnkStruct_80063C64 *pools, UnkStruct_80063738 *p) {
    if (p != NULL) {
        p->unk0 = pools->unk2C;
        pools->unk2C = p;
    }
}

void func_80063CE4(UnkStruct_80063C64 *pools, UnkStruct_80063790 *p) {
    if (p != NULL) {
        p->unk0 = pools->unk30;
        pools->unk30 = p;
    }
}

void func_80063D04(UnkStruct_80063C64 *pools, UnkStruct_80063808 *p) {
    if (p != NULL) {
        p->unk0 = pools->unk34;
        pools->unk34 = p;
    }
}

UnkStruct_80063D24 *func_80063D24(UnkStruct_80063C64 *pools) {
    UnkStruct_80063D24 *p;

    if (pools->unk14 != NULL) {
        p = pools->unk14;
        pools->unk14 = p->unk0;
    } else {
        p = func_80063A60_alloc(&D_8010304C, sizeof(UnkStruct_80063D24) / 4);
        if (p == NULL) {
            goto end;
        }
    }
    p->unk0 = NULL;
    if (p != NULL) {
            p->unk30 = 0;
            p->unk34 = func_80063A60(pools);
            p->unk38 = func_80063A60(pools);
            if (p->unk34 == NULL || p->unk38 == NULL) {
                if (p->unk34 != NULL) {
                    p->unk34->unk0 = pools->unk0;
                    pools->unk0 = p->unk34;
                    p->unk34 = NULL;
                }
                if (p->unk38 != NULL) {
                    p->unk38->unk0 = pools->unk0;
                    pools->unk0 = p->unk38;
                    p->unk38 = NULL;
                }
                p->unk0 = pools->unk14;
                pools->unk14 = p;
                p = NULL;
            }
    }
end:
    return p;
}

UnkStruct_80063E60 *func_80063E60(UnkStruct_80063C64 *pools) {
    UnkStruct_80063E60 *p;

    if (pools->unk10 != NULL) {
        p = pools->unk10;
        pools->unk10 = p->unk0;
    } else {
        p = func_80063A60_alloc(&D_8010304C, sizeof(UnkStruct_80063E60) / 4);
        if (p == NULL) {
            goto end;
        }
    }
    p->unk0 = NULL;
    if (p != NULL) {
            p->unkD0 = 0;
            p->unkD4 = func_80063B0C(pools);
            p->unkD8 = func_80063B0C(pools);
            if (p->unkD4 == NULL || p->unkD8 == NULL) {
                if (p->unkD4 != NULL) {
                    p->unkD4->unk0 = pools->unk4;
                    pools->unk4 = p->unkD4;
                    p->unkD4 = NULL;
                }
                if (p->unkD8 != NULL) {
                    p->unkD8->unk0 = pools->unk4;
                    pools->unk4 = p->unkD8;
                    p->unkD8 = NULL;
                }
                p->unk0 = pools->unk10;
                pools->unk10 = p;
                p = NULL;
            }
    }
end:
    return p;
}

UnkStruct_80063F9C *func_80063F9C(UnkStruct_80063C64 *pools) {
    UnkStruct_80063F9C *p;

    if (pools->unkC != NULL) {
        p = pools->unkC;
        pools->unkC = p->unk0;
    } else {
        p = func_80063A60_alloc(&D_8010304C, sizeof(UnkStruct_80063F9C) / 4);
        if (p == NULL) {
            goto end;
        }
    }
    p->unk0 = NULL;
    if (p != NULL) {
            p->unk290 = 0;
            p->unk294 = func_80063BB8(pools);
            p->unk298 = func_80063BB8(pools);
            if (p->unk294 == NULL || p->unk298 == NULL) {
                if (p->unk294 != NULL) {
                    p->unk294->unk0 = pools->unk8;
                    pools->unk8 = p->unk294;
                    p->unk294 = NULL;
                }
                if (p->unk298 != NULL) {
                    p->unk298->unk0 = pools->unk8;
                    pools->unk8 = p->unk298;
                    p->unk298 = NULL;
                }
                p->unk0 = pools->unkC;
                pools->unkC = p;
                p = NULL;
            }
    }
end:
    return p;
}

void func_800640D8(UnkStruct_80063C64 *pools, UnkStruct_80063D24 *p) {
    if (p != NULL) {
        if (D_801F8654 == 0) {
            func_80063C64(pools, p->unk34);
            func_80063CC4(pools, p->unk38);
        } else {
            func_80063C64(pools, p->unk38);
            func_80063CC4(pools, p->unk34);
        }
        p->unk0 = pools->unk14;
        pools->unk14 = p;
    }
}

void func_80064160(UnkStruct_80063C64 *pools, UnkStruct_80063E60 *p) {
    if (p != NULL) {
        if (D_801F8654 == 0) {
            func_80063C84(pools, p->unkD4);
            func_80063CE4(pools, p->unkD8);
        } else {
            func_80063C84(pools, p->unkD8);
            func_80063CE4(pools, p->unkD4);
        }
        p->unk0 = pools->unk10;
        pools->unk10 = p;
    }
}

void func_800641E8(UnkStruct_80063C64 *pools, UnkStruct_80063F9C *p) {
    if (p != NULL) {
        if (D_801F8654 == 0) {
            func_80063CA4(pools, p->unk294);
            func_80063D04(pools, p->unk298);
        } else {
            func_80063CA4(pools, p->unk298);
            func_80063D04(pools, p->unk294);
        }
        p->unk0 = pools->unkC;
        pools->unkC = p;
    }
}

UnkStruct_800639DC *func_80064270(UnkStruct_80063C64 *pools) {
    UnkStruct_800639DC *p;

    if (pools->unk24 != NULL) {
        p = pools->unk24;
        pools->unk24 = p->unk0;
        p->unk0 = NULL;
    } else {
        p = func_80063A60_alloc(&D_8010304C, sizeof(UnkStruct_800639DC) / 4);
        if (p != NULL) {
            func_800639DC(p);
        }
    }
    return p;
}

void func_8006431C(UnkStruct_80063C64 *pools, UnkStruct_800639DC *p) {
    if (p != NULL) {
        p->unk0 = pools->unk28;
        pools->unk28 = p;
    }
}

#define SPLICE(type, from, to)              \
    if (pools->from != NULL) {              \
        type *head = pools->from;           \
        type *p = head;                     \
        while (p->unk0 != NULL) {           \
            p = p->unk0;                    \
        }                                   \
        p->unk0 = pools->to;                \
        pools->to = head;                   \
        pools->from = NULL;                 \
    }

void func_8006433C(UnkStruct_80063C64 *pools) {
    SPLICE(UnkStruct_80063738, unk2C, unk0);
    SPLICE(UnkStruct_80063790, unk30, unk4);
    SPLICE(UnkStruct_80063808, unk34, unk8);
    SPLICE(UnkStruct_80063880, unk38, unk18);
    SPLICE(UnkStruct_800638DC, unk3C, unk1C);
    SPLICE(UnkStruct_80063938, unk40, unk20);
    SPLICE(UnkStruct_800639DC, unk28, unk24);
}

INCLUDE_ASM("asm/nonmatchings/53F38", func_80064558);

INCLUDE_ASM("asm/nonmatchings/53F38", func_800645F0);

INCLUDE_ASM("asm/nonmatchings/53F38", func_800648EC);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80064924);

INCLUDE_ASM("asm/nonmatchings/53F38", func_800649EC);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80064BF4);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80064D30);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80064E7C);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80065328);

INCLUDE_ASM("asm/nonmatchings/53F38", func_800653D4);

INCLUDE_ASM("asm/nonmatchings/53F38", func_800656BC);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80065740);

void func_800657E4(UnkStruct_80063C64 *pools, UnkStruct_80063880 *p) {
    if (p != NULL) {
        p->unk0 = pools->unk38;
        pools->unk38 = p;
    }
}

#ifdef NON_MATCHING
/* 54 differing words (us 54, eu 54): the loops aren't laid out the original's way (its inner loop compares the pointers signed, an index GCC turned into a pointer) */
void func_80065804(UnkStruct_80063C64 *pools, UnkStruct_80063938 *p) {
    UnkStruct_80065804 **q;
    s32 i;

    if (p != NULL) {
        i = 0;
        while (1) {
            if (i >= 2) {
                break;
            }
            for (q = p->unk21C[i]; q < &p->unk21C[i][5]; q++) {
                if (*q != NULL) {
                    if ((*q)->unk4 == 1) {
                        func_800657E4(pools, (UnkStruct_80063880 *) *q);
                        *q = NULL;
                    } else {
                        func_80065980(pools, (UnkStruct_800638DC *) *q);
                        *q = NULL;
                    }
                }
            }
            i++;
        }
        p->unk0 = pools->unk40;
        pools->unk40 = p;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/53F38", func_80065804);
#endif

INCLUDE_ASM("asm/nonmatchings/53F38", func_800658DC);

void func_80065980(UnkStruct_80063C64 *pools, UnkStruct_800638DC *p) {
    if (p != NULL) {
        p->unk0 = pools->unk3C;
        pools->unk3C = p;
    }
}

INCLUDE_ASM("asm/nonmatchings/53F38", func_800659A0);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80065A10);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80065C38);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80065CE4);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80065D54);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80065EF4);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80065FA0);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80066134);

INCLUDE_ASM("asm/nonmatchings/53F38", func_800662BC);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80066444);

INCLUDE_ASM("asm/nonmatchings/53F38", func_800665E8);

INCLUDE_ASM("asm/nonmatchings/53F38", func_8006678C);

INCLUDE_ASM("asm/nonmatchings/53F38", func_8006691C);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80066D30);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80067708);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80067C84);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80067F48);

INCLUDE_ASM("asm/nonmatchings/53F38", func_800688C8);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80069248);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80069730);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80069A34);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80069C70);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80069ECC);

INCLUDE_ASM("asm/nonmatchings/53F38", func_8006A128);

INCLUDE_ASM("asm/nonmatchings/53F38", func_8006A688);

INCLUDE_ASM("asm/nonmatchings/53F38", func_8006B0C0);

INCLUDE_ASM("asm/nonmatchings/53F38", func_8006BF58);

INCLUDE_ASM("asm/nonmatchings/53F38", func_8006C7B0);

INCLUDE_ASM("asm/nonmatchings/53F38", func_8006CFF8);
