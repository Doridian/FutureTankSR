/* 53F38: the ground's patches and their primitives' pools (include/53F38.h). */
#include "common.h"
#include "psyq/libgpu.h"
#include "game/heap.h"
#include "game/level.h"
#include "game/globals.h"
#include "game/stack.h"
#include "game/display.h"
#include "psyq/gte.h"
#include "259C4.h"
#include "2E710.h"
#include "53F38.h"

/* an image's texture page and corners into two quads, through t */
#define TEX_GT4_2(q, r, im, t)          \
    do {                                \
        t = UV((im)->unk24[0]);         \
        UV((q)->u0) = t;                \
        UV((r)->u0) = t;                \
        t = (im)->unk20;                \
        (q)->tpage = t;                 \
        (r)->tpage = t;                 \
        t = UV((im)->unk24[2]);         \
        UV((q)->u1) = t;                \
        UV((r)->u1) = t;                \
        t = UV((im)->unk24[4]);         \
        UV((q)->u2) = t;                \
        UV((r)->u2) = t;                \
        t = UV((im)->unk24[6]);         \
        UV((q)->u3) = t;                \
        UV((r)->u3) = t;                \
    } while (0)

/* whether a and b are on different sides of c */
static inline s32 sides_differ(s32 a, s32 b, s32 c) {
    return (((a - c) >> 31) ^ ((b - c) >> 31)) != 0;
}

/* the next of func_80064D30's commands; the list is full at 40 */
static inline UnkStruct_80064D30_4 *cmd_new(UnkStruct_80064D30 *cmds) {
    UnkStruct_80064D30_4 *c = &cmds->unk4[cmds->unk0++];

    if (cmds->unk0 >= 40) {
        cmds->unk2 = 1;
    }
    return c;
}

/* a command to free a cell's layers */
static inline void cmd_free(UnkStruct_80064D30 *cmds, UnkStruct_80063938 *p) {
    UnkStruct_80064D30_4 *c = cmd_new(cmds);

    c->unk0 = 0x20;
    c->unk8.unk20 = p;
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
    POLY_GT4 *q = p->unk8[0];
    POLY_GT4 *end = p->unk8[2];

    p->unk0 = NULL;
    p->unk4 = 1;
    for (; q < end; q++) {
        SetPolyGT4(q);
    }
}

void func_800638DC(UnkStruct_800638DC *p) {
    POLY_GT4 *q = p->unk8[0];
    POLY_GT4 *end = p->unk8[2];

    p->unk0 = NULL;
    p->unk4 = 2;
    for (; q < end; q++) {
        SetPolyGT4(q);
    }
}

void func_80063938(UnkStruct_80063938 *p) {
    POLY_GT4 *q = p->unk14[0];
    POLY_GT4 *end = p->unk14[2];
    s32 i;
    s32 j;

    p->unk0 = NULL;
    p->unk4 = 0;
    p->unk5 = 0;
    p->unk6 = 0;
    p->unk10 = NULL;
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
    p->unk24 = NULL;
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
        p = heap_alloc_bottom_words(&D_8010304C, sizeof(UnkStruct_80063738) / 4);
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
        p = heap_alloc_bottom_words(&D_8010304C, sizeof(UnkStruct_80063790) / 4);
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
        p = heap_alloc_bottom_words(&D_8010304C, sizeof(UnkStruct_80063808) / 4);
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
        p = heap_alloc_bottom_words(&D_8010304C, sizeof(UnkStruct_80063D24) / 4);
        if (p == NULL) {
            goto end;
        }
    }
    p->unk0 = NULL;
    if (p != NULL) {
            p->unk30 = NULL;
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
        p = heap_alloc_bottom_words(&D_8010304C, sizeof(UnkStruct_80063E60) / 4);
        if (p == NULL) {
            goto end;
        }
    }
    p->unk0 = NULL;
    if (p != NULL) {
            p->unkD0 = NULL;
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
        p = heap_alloc_bottom_words(&D_8010304C, sizeof(UnkStruct_80063F9C) / 4);
        if (p == NULL) {
            goto end;
        }
    }
    p->unk0 = NULL;
    if (p != NULL) {
            p->unk290 = NULL;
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
        p = heap_alloc_bottom_words(&D_8010304C, sizeof(UnkStruct_800639DC) / 4);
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

void func_80064558(UnkStruct_800D8DE8 *map, UnkStruct_80036344 *rows) {
    s32 i;
    s32 z;
    UnkStruct_800D8DE8_5F8 *cell;

    for (i = 0; i < rows->unk0; i++) {
        for (z = rows->unk4[i][0]; z <= rows->unk4[i][1]; z++) {
            cell = &map->unk5F8[rows->unk1 + i][z];
            cell->unkC = 0;
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/53F38", func_800645F0);

void func_800648EC(UnkStruct_800D8DE8 *map) {
    func_80064924(map);
    func_800649EC(map);
    func_80064BF4(map);
}

void func_80064924(UnkStruct_800D8DE8 *map) {
    UnkStruct_800639DC **link = &map->unk28674[D_801F857C];
    UnkStruct_800639DC *p = *link;
    s32 f;

    while (1) {
        if (p == NULL) {
            break;
        }
        if (!((f = p->unk24->unkC) & 0x1000)) {
            UnkStruct_800639DC *q = p;

            p = p->unk0;
            *link = p;
            func_8006431C(&map->unk285F8, q);
        } else {
            p->unk24->unkC = f &= ~0x1000;
            link = &p->unk0;
            p = p->unk0;
        }
    }
}


void func_800649EC(UnkStruct_800D8DE8 *map) {
    s32 i;
    s32 z;
    s32 x;
    s32 j;
    s32 y;
    UnkStruct_800D8DE8_5F8 *cell;
    UnkStruct_800639DC *p;
    s32 f;
    POLY_G4 *g;

    i = 0;
    while (1) {
        if (i >= map->unk28698->unk0) {
            return;
        }
        z = map->unk28698->unk4[i][0];
        while (1) {
            if (map->unk28698->unk4[i][1] < z) {
                break;
            }
            x = map->unk28698->unk1 + i;
            cell = &map->unk5F8[x][z];
            if ((f = cell->unkC) & 0x1000) {
                cell->unkC = f &= ~0x1000;
                p = func_80064270(&map->unk285F8);
                if (p == NULL) {
                    return;
                }
                p->unk24 = cell;
                y = cell->unk8 - (cell->unk10.unk2000->unk0 << 8);
                p->unk4[0].vx = (x << 8) + 0x100;
                p->unk4[0].vz = z << 8;
                p->unk4[1].vx = x << 8;
                p->unk4[1].vz = z << 8;
                p->unk4[2].vx = (x << 8) + 0x100;
                p->unk4[2].vz = (z << 8) + 0x100;
                p->unk4[3].vx = x << 8;
                p->unk4[3].vz = (z << 8) + 0x100;
                p->unk4[0].vy = y;
                p->unk4[1].vy = y;
                p->unk4[2].vy = y;
                p->unk4[3].vy = y;
                g = p->unk28;
                for (j = 0; j < 2; j++) {
                    g->r0 = 0;
                    g->g0 = 0;
                    g->b0 = 0;
                    g->r1 = 0;
                    g->g1 = 0;
                    g->b1 = 0;
                    g->r2 = 0;
                    g->g2 = 0;
                    g->b2 = 0;
                    g->r3 = 0;
                    g->g3 = 0;
                    g->b3 = 0;
                    g++;
                }
                p->unk0 = map->unk28674[D_801F857C];
                map->unk28674[D_801F857C] = p;
            }
            z++;
        }
        i++;
    }
}

void func_80064BF4(UnkStruct_800D8DE8 *map) {
    s32 otz;
    UnkStruct_800639DC *p;
    s32 k;

    p = map->unk28674[D_801F857C];
    while (1) {
        if (p == NULL) {
            break;
        }
        gte_ldv3(&p->unk4[0], &p->unk4[1], &p->unk4[2]);
        gte_rtpt();
        k = D_801F8654;
        gte_avsz3();
        gte_stotz(&otz);
        if (otz > 0 && otz < 0x800) {
            gte_stsxy3_g4(&p->unk28[k]);
            gte_ldv0(&p->unk4[3]);
            gte_rtps();
            gte_stsxy(&p->unk28[k].x3);
            addPrim(D_8008E5C0.unk0 + otz, &p->unk28[k]);
        }
        p = p->unk0;
    }
}

void func_80064D30(UnkStruct_800D8DE8 *map) {
    s32 top = D_8008EBC8.unk0;
    UnkStruct_80063938 **link = &map->unk2866C[D_801F857C];
    UnkStruct_80064D30 *cmds;
    s32 row;

    cmds = (UnkStruct_80064D30 *) &D_8008EBC4[D_8008EBC8.unk0 = top - sizeof(UnkStruct_80064D30) / 4];
    cmds->unk0 = 0;
    while (1) {
        cmds->unk2 = 0;
        if (*link == NULL) {
            break;
        }
        link = func_800653D4(map, cmds, link);
        func_800656BC(map, cmds);
        func_80065740(map, cmds);
        func_800658DC(map, cmds);
        func_800659A0(map, cmds);
        func_80065CE4(map, cmds);
        cmds->unk0 = 0;
    }
    row = 0;
    while (1) {
        if (row >= map->unk28698->unk0) {
            break;
        }
        row = func_80064E7C(map, row, cmds);
        func_800659A0(map, cmds);
        func_80065CE4(map, cmds);
        cmds->unk0 = 0;
        cmds->unk2 = 0;
    }
    D_8008EBC8.unk0 = top;
}

s32 func_80064E7C(UnkStruct_800D8DE8 *map, s32 row, UnkStruct_80064D30 *cmds) {
    s32 z;
    s32 x;
    s32 q;
    s32 quarters;
    s32 b;
    s32 n;
    s32 i;
    s32 kind;
    u16 bits;
    UnkStruct_800D8DE8_5F8 *cell;
    UnkStruct_80064E7C *layers;
    UnkStruct_80063938 *p;
    POLY_GT4 *pq;
    POLY_GT4 *pr;
    s16 *img;
    UnkStruct_801F85A4 *im;
    UnkStruct_801F85D4 *r;
    u16 t;
    UnkStruct_80064D30_4 *c;

    while (1) {
        if (row >= map->unk28698->unk0) {
            break;
        }
        z = map->unk28698->unk4[row][0];
        while (1) {
            if (map->unk28698->unk4[row][1] < z) {
                break;
            }
            x = map->unk28698->unk1 + row;
            cell = &map->unk5F8[x][z];
            quarters = cell->unkC & 0xF;
            if (quarters != 0) {
                layers = cell->unk10.unk53F38;
                q = 0;
                while (1) {
                    if (q >= 4) {
                        break;
                    }
                    b = map->unk58[q];
                    if ((quarters >> q) & 1) {
                        p = func_80065328(&map->unk285F8);
                        if (p == NULL) {
                            return map->unk28698->unk0;
                        }
                        p->unk0 = map->unk2866C[D_801F857C];
                        map->unk2866C[D_801F857C] = p;
                        p->unk4 = 1 << q;
                        p->unk5 = layers->unk0;
                        p->unk10 = cell;
                        p->unk8.vy = cell->unk8;
                        p->unk8.vx = (D_801F8A38[q] + x) << 8;
                        p->unk8.vz = (D_801F8A3C[q] + z) << 8;
                        p->unk8.pad = D_801F8A40[q];
                        img = layers->unk4[0];
                        pq = p->unk14[0];
                        pr = p->unk14[1];
                        n = layers->unk0;
                        while (1) {
                            if (n == 0) {
                                break;
                            }
                            r = &D_801F85D4[img[q]];
                            im = &D_801F85A4[r->unkA0];
                            t = UV(im->unk24[0]);
                            UV(pq->u0) = t;
                            UV(pr->u0) = t;
                            t = im->unk20;
                            pq->tpage = t;
                            pr->tpage = t;
                            t = UV(im->unk24[2]);
                            UV(pq->u1) = t;
                            UV(pr->u1) = t;
                            t = UV(im->unk24[4]);
                            img += 4;
                            UV(pq->u2) = t;
                            UV(pr->u2) = t;
                            t = UV(im->unk24[6]);
                            UV(pq->u3) = t;
                            UV(pr->u3) = t;
                            pq->r0 = pq->g0 = pq->b0 = b;
                            pq->r1 = pq->g1 = pq->b1 = b;
                            pq->r2 = pq->g2 = pq->b2 = b;
                            pq->r3 = pq->g3 = pq->b3 = b;
                            pq++;
                            pr->r0 = pr->g0 = pr->b0 = b;
                            pr->r1 = pr->g1 = pr->b1 = b;
                            pr->r2 = pr->g2 = pr->b2 = b;
                            pr->r3 = pr->g3 = pr->b3 = b;
                            pr++;
                            n--;
                        }
                        bits = layers->unk2;
                        if ((bits & 0x1249) != (s16) bits) {
                            p->unk6 = 1;
                            i = 0;
                            while (1) {
                                if (i >= layers->unk0) {
                                    break;
                                }
                                switch (bits & 7) {
                                case 2:
                                    kind = 4;
                                    break;
                                case 4:
                                    kind = 8;
                                    break;
                                case 1:
                                default:
                                    goto next;
                                }
                                c = cmd_new(cmds);
                                c->unk0 = kind;
                                c->unk8.unk1 = &p->unk21C[0][i];
                                c->unk4 = cell;
                                c->unk2 = 1 << q;
                                c->unk3 = i;
                                c = cmd_new(cmds);
                                bits = (s16) bits >> 3;
                                c->unk0 = kind;
                                c->unk8.unk1 = &p->unk21C[1][i];
                                c->unk4 = cell;
                                c->unk2 = 1 << q;
                                c->unk3 = i;
                            next:
                                i++;
                            }
                        } else {
                            p->unk6 = 0;
                        }
                    }
                    q++;
                }
                cell->unkC &= 0xFFF0;
                if (cmds->unk0 + 20 > 40) {
                    break;
                }
            }
            z++;
        }
        row++;
    }
    return row;
}

UnkStruct_80063938 *func_80065328(UnkStruct_80063C64 *pools) {
    UnkStruct_80063938 *p;

    if (pools->unk20 != NULL) {
        p = pools->unk20;
        pools->unk20 = p->unk0;
        p->unk0 = NULL;
    } else {
        p = heap_alloc_bottom_words(&D_8010304C, sizeof(UnkStruct_80063938) / 4);
        if (p != NULL) {
            func_80063938(p);
        }
    }
    return p;
}

#ifdef NON_MATCHING
/* 2 differing words (us 2, eu 2): $s0 saved before the first constant */
UnkStruct_80063938 **func_800653D4(UnkStruct_800D8DE8 *map, UnkStruct_80064D30 *cmds, UnkStruct_80063938 **link) {
    UnkStruct_80063938 *p;
    UnkStruct_80063938 *q;
    UnkStruct_800D8DE8_5F8 *cell;
    UnkStruct_80064E7C *layers;
    UnkStruct_80065804 **slot;
    UnkStruct_80065804 *g;
    UnkStruct_80064D30_4 *c;
    s32 bits;
    s32 n;
    s32 i;
    s32 kind;
    s32 made;
    s32 quarter;

    while (1) {
        p = *link;
    again:
        if (p == NULL || cmds->unk2 != 0) {
            break;
        }
        cell = p->unk10;
        quarter = p->unk4;
        layers = cell->unk10.unk53F38;
        made = 0;
        if (!(cell->unkC & quarter)) {
            q = p;
            p = p->unk0;
            *link = p;
            cmd_free(cmds, q);
            if (cmds->unk2 != 0) {
                return link;
            }
            goto again;
        }
        bits = layers->unk2;
        n = layers->unk0;
        slot = p->unk21C[D_801F8654];
        i = 0;
        while (1) {
            if (i >= n) {
                break;
            }
            g = *slot;
            if (g != NULL) {
                kind = g->unk4;
            }
            if (bits & 1) {
                if (g != NULL) {
                    c = cmd_new(cmds);
                    c->unk0 = kind == 1 ? 1 : 2;
                    c->unk8.unk1 = slot;
                    if (cmds->unk2 != 0) {
                        return link;
                    }
                }
            } else if (bits & 2) {
                made = 1;
                if (g == NULL || kind != 1) {
                    c = cmd_new(cmds);
                    c->unk0 = g == NULL ? 4 : kind == 1 ? 5 : 6;
                    c->unk8.unk1 = slot;
                    c->unk4 = cell;
                    c->unk2 = p->unk4;
                    c->unk3 = i;
                    if (cmds->unk2 != 0) {
                        return link;
                    }
                }
            } else if (bits & 4) {
                made = 1;
                if (g == NULL || kind != 2) {
                    c = cmd_new(cmds);
                    c->unk0 = g == NULL ? 8 : kind == 1 ? 9 : 10;
                    c->unk8.unk1 = slot;
                    c->unk4 = cell;
                    c->unk2 = p->unk4;
                    c->unk3 = i;
                    if (cmds->unk2 != 0) {
                        return link;
                    }
                }
            }
            bits >>= 3;
            i++;
            slot++;
        }
        link = &p->unk0;
        p->unk6 = made;
        cell->unkC &= ~quarter;
    }
    return link;
}
#else
INCLUDE_ASM("asm/nonmatchings/53F38", func_800653D4);
#endif

void func_800656BC(UnkStruct_800D8DE8 *map, UnkStruct_80064D30 *cmds) {
    UnkStruct_80064D30_4 *c = cmds->unk4;
    s32 n = cmds->unk0;

    while (1) {
        if (n == 0) {
            break;
        }
        if (c->unk0 & 0x20) {
            c->unk0 = 0;
            func_80065804(&map->unk285F8, c->unk8.unk20);
        }
        n--;
        c++;
    }
}

void func_80065740(UnkStruct_800D8DE8 *map, UnkStruct_80064D30 *cmds) {
    UnkStruct_80064D30_4 *c = cmds->unk4;
    s32 n = cmds->unk0;
    s32 f;

    while (1) {
        if (n == 0) {
            break;
        }
        if ((f = c->unk0) & 1) {
            UnkStruct_80065804 **slot = c->unk8.unk1;

            c->unk0 = f & ~1;
            func_800657E4(&map->unk285F8, (UnkStruct_80063880 *) *slot);
            *slot = NULL;
        }
        n--;
        c++;
    }
}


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

void func_800658DC(UnkStruct_800D8DE8 *map, UnkStruct_80064D30 *cmds) {
    UnkStruct_80064D30_4 *c = cmds->unk4;
    s32 n = cmds->unk0;
    s32 f;

    while (1) {
        if (n == 0) {
            break;
        }
        if ((f = c->unk0) & 2) {
            UnkStruct_80065804 **slot = c->unk8.unk1;

            c->unk0 = f & ~2;
            func_80065980(&map->unk285F8, (UnkStruct_800638DC *) *slot);
            *slot = NULL;
        }
        n--;
        c++;
    }
}

void func_80065980(UnkStruct_80063C64 *pools, UnkStruct_800638DC *p) {
    if (p != NULL) {
        p->unk0 = pools->unk3C;
        pools->unk3C = p;
    }
}

void func_800659A0(UnkStruct_800D8DE8 *map, UnkStruct_80064D30 *cmds) {
    s32 n = cmds->unk0;
    UnkStruct_80064D30_4 *c = cmds->unk4;

    for (; n != 0; n--, c++) {
        if (c->unk0 & 4) {
            c->unk0 = 0;
            func_80065A10(map, c);
        }
    }
}

#ifdef NON_MATCHING
/* 11 differing words (us 11, eu 11): the map and the image pointer in each other's registers */
void func_80065A10(UnkStruct_800D8DE8 *map, UnkStruct_80064D30_4 *c) {
    UnkStruct_80063880 *p;
    POLY_GT4 *q;
    POLY_GT4 *r;
    s16 *img;
    u16 *src;
    s32 b;
    s32 i;
    UnkStruct_801F85A4 *im;
    u16 t;

    c->unk0 = 0;
    p = func_80065C38(&map->unk285F8);
    if (p != NULL) {
        q = p->unk8[0];
        img = c->unk4->unk10.unk53F38->unk4[c->unk3];
        r = p->unk8[1];
        switch (c->unk2) {
        case 1:
            src = D_801F85D4[img[0]].unk80;
            b = map->unk58[0];
            break;
        case 2:
            src = D_801F85D4[img[1]].unk80;
            b = map->unk58[1];
            break;
        case 4:
            src = D_801F85D4[img[2]].unk80;
            b = map->unk58[2];
            break;
        case 8:
            src = D_801F85D4[img[3]].unk80;
            b = map->unk58[3];
            break;
        }
        i = 0;
        while (1) {
            if (i >= 16) {
                break;
            }
            i++;
            im = &D_801F85A4[*src];
            t = UV(im->unk24[0]);
            UV(q->u0) = t;
            UV(r->u0) = t;
            t = im->unk20;
            q->tpage = t;
            r->tpage = t;
            do {
                t = UV(im->unk24[2]);
                UV(q->u1) = t;
                UV(r->u1) = t;
                t = UV(im->unk24[4]);
                src++;
                UV(q->u2) = t;
                UV(r->u2) = t;
            } while (0);
            t = UV(im->unk24[6]);
            UV(q->u3) = t;
            UV(r->u3) = t;
            q->r0 = q->g0 = q->b0 = b;
            q->r1 = q->g1 = q->b1 = b;
            q->r2 = q->g2 = q->b2 = b;
            q->r3 = q->g3 = q->b3 = b;
            q++;
            r->r0 = r->g0 = r->b0 = b;
            r->r1 = r->g1 = r->b1 = b;
            r->r2 = r->g2 = r->b2 = b;
            r->r3 = r->g3 = r->b3 = b;
            r++;
        }
        *c->unk8.unk1 = (UnkStruct_80065804 *) p;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/53F38", func_80065A10);
#endif

UnkStruct_80063880 *func_80065C38(UnkStruct_80063C64 *pools) {
    UnkStruct_80063880 *p;

    if (pools->unk18 != NULL) {
        p = pools->unk18;
        pools->unk18 = p->unk0;
        p->unk0 = NULL;
    } else {
        p = heap_alloc_bottom_words(&D_8010304C, sizeof(UnkStruct_80063880) / 4);
        if (p != NULL) {
            func_80063880(p);
        }
    }
    return p;
}

void func_80065CE4(UnkStruct_800D8DE8 *map, UnkStruct_80064D30 *cmds) {
    s32 n = cmds->unk0;
    UnkStruct_80064D30_4 *c = cmds->unk4;

    for (; n != 0; n--, c++) {
        if (c->unk0 & 8) {
            c->unk0 = 0;
            func_80065D54(map, c);
        }
    }
}


void func_80065D54(UnkStruct_800D8DE8 *map, UnkStruct_80064D30_4 *c) {
    UnkStruct_800638DC *p;
    POLY_GT4 *q;
    POLY_GT4 *r;
    s16 *img;
    u16 *src;
    s32 i;
    UnkStruct_801F85A4 *im;
    u16 t;

    c->unk0 = 0;
    p = func_80065EF4(&map->unk285F8);
    if (p != NULL) {
        q = p->unk8[0];
        img = c->unk4->unk10.unk53F38->unk4[c->unk3];
        r = p->unk8[1];
        switch (c->unk2) {
        case 1:
            src = D_801F85D4[img[0]].unk0;
            break;
        case 2:
            src = D_801F85D4[img[1]].unk0;
            break;
        case 4:
            src = D_801F85D4[img[2]].unk0;
            break;
        case 8:
            src = D_801F85D4[img[3]].unk0;
            break;
        }
        i = 0;
        while (1) {
            if (i >= 64) {
                break;
            }
            i++;
            im = &D_801F85A4[*src];
            t = UV(im->unk24[0]);
            UV(q->u0) = t;
            UV(r->u0) = t;
            t = im->unk20;
            q->tpage = t;
            r->tpage = t;
            do {
                t = UV(im->unk24[2]);
                UV(q->u1) = t;
                UV(r->u1) = t;
                t = UV(im->unk24[4]);
                src++;
                UV(q->u2) = t;
                UV(r->u2) = t;
            } while (0);
            t = UV(im->unk24[6]);
            UV(q->u3) = t;
            q++;
            UV(r->u3) = t;
            r++;
        }
        *c->unk8.unk1 = (UnkStruct_80065804 *) p;
    }
}

UnkStruct_800638DC *func_80065EF4(UnkStruct_80063C64 *pools) {
    UnkStruct_800638DC *p;

    if (pools->unk1C != NULL) {
        p = pools->unk1C;
        pools->unk1C = p->unk0;
        p->unk0 = NULL;
    } else {
        p = heap_alloc_bottom_words(&D_8010304C, sizeof(UnkStruct_800638DC) / 4);
        if (p != NULL) {
            func_800638DC(p);
        }
    }
    return p;
}

#ifdef NON_MATCHING
/* 35 differing words (us 35, eu 35): registers; the second loop doesn't keep the pools' offset in a register */
void func_80065FA0(UnkStruct_800D8DE8 *map, s16 y) {
    UnkStruct_80063D24 **link;
    UnkStruct_80063D24 *p;
    UnkStruct_80063D24 *q;
    UnkStruct_800D8DE8_5F8 *cell;
    s32 f;

    link = &map->unk2863C[D_801F857C];
    p = *link;
    while (1) {
        if (p == NULL) {
            break;
        }
        cell = p->unk30;
        if (!((f = cell->unkC) & 0x810)) {
            q = p;
            p = p->unk0;
            *link = p;
            func_800640D8(&map->unk285F8, q);
        } else {
            link = &p->unk0;
            p->unk6 = (f & 0x800) != 0;
            cell->unkC = f &= ~0x810;
            p = p->unk0;
        }
    }
    link = &map->unk28654[D_801F857C];
    p = *link;
    while (1) {
        if (p == NULL) {
            break;
        }
        cell = p->unk30;
        if (!(cell->unkC & 0x80) || sides_differ(y, p->unk4, cell->unk10.unk1000->unk0)) {
            q = p;
            p = p->unk0;
            *link = p;
            func_800640D8(&map->unk285F8, q);
        } else {
            link = &p->unk0;
            cell->unkC &= ~0x80;
            p = p->unk0;
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/53F38", func_80065FA0);
#endif

#ifdef NON_MATCHING
/* 44 differing words (us 44, eu 44): registers; the sides' comparison is a branch, the original's a value */
void func_80066134(UnkStruct_800D8DE8 *map, s16 y) {
    UnkStruct_80063E60 **link;
    UnkStruct_80063E60 *p;
    UnkStruct_80063E60 *q;
    UnkStruct_800D8DE8_5F8 *cell;
    s32 f;

    link = &map->unk28644[D_801F857C];
    p = *link;
    while (1) {
        if (p == NULL) {
            break;
        }
        cell = p->unkD0;
        if (!((f = (u16) cell->unkC) & 0x20)) {
            q = p;
            p = p->unk0;
            *link = p;
            func_80064160(&map->unk285F8, q);
        } else {
            link = &p->unk0;
            cell->unkC = f & ~0x20;
            p = p->unk0;
        }
    }
    link = &map->unk2865C[D_801F857C];
    p = *link;
    while (1) {
        if (p == NULL) {
            break;
        }
        cell = p->unkD0;
        if (cell->unkC & 0x100) {
            if (!sides_differ(y, p->unk4, cell->unk10.unk1000->unk0)) {
                link = &p->unk0;
                cell->unkC &= ~0x100;
                p = p->unk0;
            } else {
                q = p;
                p = p->unk0;
                *link = p;
                func_80064160(&map->unk285F8, q);
            }
        } else {
            q = p;
            p = p->unk0;
            *link = p;
            func_80064160(&map->unk285F8, q);
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/53F38", func_80066134);
#endif

#ifdef NON_MATCHING
/* 33 differing words (us 33, eu 33): registers; the second loop doesn't keep the pools' offset in a register */
void func_800662BC(UnkStruct_800D8DE8 *map, s16 y) {
    UnkStruct_80063F9C **link;
    UnkStruct_80063F9C *p;
    UnkStruct_80063F9C *q;
    UnkStruct_800D8DE8_5F8 *cell;
    s32 f;

    link = &map->unk2864C[D_801F857C];
    p = *link;
    while (1) {
        if (p == NULL) {
            break;
        }
        cell = p->unk290;
        if (!((f = (u16) cell->unkC) & 0x40)) {
            q = p;
            p = p->unk0;
            *link = p;
            func_800641E8(&map->unk285F8, q);
        } else {
            link = &p->unk0;
            cell->unkC = f & ~0x40;
            p = p->unk0;
        }
    }
    link = &map->unk28664[D_801F857C];
    p = *link;
    while (1) {
        if (p == NULL) {
            break;
        }
        cell = p->unk290;
        if (!(cell->unkC & 0x200) || sides_differ(y, p->unk4, cell->unk10.unk1000->unk0)) {
            q = p;
            p = p->unk0;
            *link = p;
            func_800641E8(&map->unk285F8, q);
        } else {
            link = &p->unk0;
            cell->unkC &= ~0x200;
            p = p->unk0;
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/53F38", func_800662BC);
#endif

void func_80066444(UnkStruct_800D8DE8 *map, s16 y) {
    s32 i;
    s32 z;
    s32 x;
    UnkStruct_800D8DE8_5F8 *cell;

    for (i = 0; i < map->unk28698->unk0; i++) {
        for (z = map->unk28698->unk4[i][0]; z <= map->unk28698->unk4[i][1]; z++) {
            x = map->unk28698->unk1 + i;
            cell = &map->unk5F8[x][z];
            if (cell->unkC & 0x40) {
                func_8006B0C0(map, cell, x, z);
                cell->unkC &= ~0x40;
            }
            if (cell->unkC & 0x200) {
                func_8006BF58(map, cell, x, z, y);
                cell->unkC &= ~0x200;
            }
        }
    }
}

void func_800665E8(UnkStruct_800D8DE8 *map, s16 y) {
    s32 i;
    s32 z;
    s32 x;
    UnkStruct_800D8DE8_5F8 *cell;

    for (i = 0; i < map->unk28698->unk0; i++) {
        for (z = map->unk28698->unk4[i][0]; z <= map->unk28698->unk4[i][1]; z++) {
            x = map->unk28698->unk1 + i;
            cell = &map->unk5F8[x][z];
            if (cell->unkC & 0x20) {
                func_8006A688(map, cell, x, z);
                cell->unkC &= ~0x20;
            }
            if (cell->unkC & 0x100) {
                func_8006C7B0(map, cell, x, z, y);
                cell->unkC &= ~0x100;
            }
        }
    }
}

void func_8006678C(UnkStruct_800D8DE8 *map, s16 y) {
    UnkStruct_800D8DE8_5F8 *cell;
    s32 x;
    s32 i;
    s32 z;
    s32 f;

    i = 0;
    while (1) {
        if (i >= map->unk28698->unk0) {
            break;
        }
        z = map->unk28698->unk4[i][0];
        while (1) {
            if (map->unk28698->unk4[i][1] < z) {
                break;
            }
            x = map->unk28698->unk1 + i;
            cell = &map->unk5F8[x][z];
            f = cell->unkC;
            if (f & 0x810) {
                func_8006A128(map, cell, x, z, (f & 0x800) != 0);
                f &= ~0x810;
            }
            if (f & 0x80) {
                func_8006CFF8(map, cell, x, z, y);
                f &= ~0x80;
            }
            cell->unkC = f;
            z++;
        }
        i++;
    }
}

INCLUDE_ASM("asm/nonmatchings/53F38", func_8006691C);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80066D30);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80067708);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80067C84);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80067F48);

INCLUDE_ASM("asm/nonmatchings/53F38", func_800688C8);

INCLUDE_ASM("asm/nonmatchings/53F38", func_80069248);

/* draws the cells' layers: a wall 256 high per layer, along the quarter's edge,
   lit by the level's brightness for the quarter and the cell's distance */
void func_80069730(UnkStruct_800D8DE8 *map) {
    UnkStruct_80069730 ctx;
    UnkStruct_80069730 *c = &ctx;
    UnkStruct_80063938 *p;
    UnkStruct_80065804 *g;
    UnkStruct_800D8DE8_5F8 *cell;
    s32 i;
    u8 f;

    c->unk54 = D_8008E5C0.unk0;
    p = map->unk2866C[D_801F857C];
    while (1) {
        if (p == NULL) {
            break;
        }
        c->unk58 = cell = p->unk10;
        c->unk60 = cell->unk10.unk53F38;
        switch (p->unk4) {
        case 1:
            c->unk6C = map->unk58[0];
            c->unk64 = 0;
            break;
        case 2:
            c->unk6C = map->unk58[1];
            c->unk64 = 1;
            break;
        case 4:
            c->unk6C = map->unk58[2];
            c->unk64 = 2;
            break;
        case 8:
            c->unk6C = map->unk58[3];
            c->unk64 = 3;
            break;
        }
        c->unk40 = cell->unkE;
        f = cell->unkF;
        if (map->unk40 != 0) {
            c->unk6C -= (c->unk6C * f) >> 7;
        } else {
            c->unk6C += (f * (0x80 - c->unk6C)) >> 7;
        }
        c->unk48 = 0x3C000000 | (c->unk6C << 16) | (c->unk6C << 8) | c->unk6C;
        c->unk0 = p->unk8;
        c->unk44 = c->unk0.pad & 0xFF00;
        c->unk46 = (c->unk0.pad & 0xFF) << 8;
        i = p->unk5 - 1;
        c->unk0.vy -= i << 8;
        while (1) {
            if (i < 0) {
                break;
            }
            c->unk5C = c->unk60->unk4[i];
            c->unk68 = &D_801F85D4[c->unk5C[c->unk64]];
            g = p->unk21C[D_801F8654][i];
            if (g != NULL) {
                if (g->unk4 == 1) {
                    func_80069C70(map, (UnkStruct_80063880 *) g, c);
                } else {
                    func_80069ECC(map, (UnkStruct_800638DC *) g, c);
                }
            } else {
                func_80069A34(map, c, &p->unk14[D_801F8654][i]);
            }
            i--;
            c->unk0.vy += 0x100;
        }
        p = p->unk0;
    }
}

/* a layer as one quad */
void func_80069A34(UnkStruct_800D8DE8 *map, UnkStruct_80069730 *ctx, POLY_GT4 *q) {
    UnkStruct_801F85A4 *im;

    ctx->unk18[1] = ctx->unk0;
    ctx->unk18[1].vy -= 0x100;
    ctx->unk18[3] = ctx->unk0;
    ctx->unk18[3].vx += ctx->unk44;
    ctx->unk18[3].vz += ctx->unk46;
    ctx->unk18[2] = ctx->unk0;
    ctx->unk18[2].vx += ctx->unk44;
    ctx->unk18[2].vz += ctx->unk46;
    ctx->unk18[2].vy -= 0x100;
    gte_ldv3(&ctx->unk18[1], &ctx->unk18[2], &ctx->unk0);
    gte_rtpt();
    RGBC(q->r0) = ctx->unk48;
    RGBC(q->r1) = ctx->unk48;
    RGBC(q->r2) = ctx->unk48;
    RGBC(q->r3) = ctx->unk48;
    gte_nclip();
    gte_stopz(&ctx->unk4C);
    if (ctx->unk4C > 0) {
        gte_avsz3();
        gte_stotz(&ctx->unk50);
        if (ctx->unk50 > 0 && ctx->unk50 < 0x800) {
            gte_stsxy3_gt4(q);
            gte_ldv0(&ctx->unk18[3]);
            gte_rtps();
            im = &D_801F85A4[ctx->unk68->unkA0];
            q->clut = im->unk0[ctx->unk40];
            gte_stsxy(&q->x3);
            addPrim(ctx->unk54 + ctx->unk50, q);
        }
    }
}

/* a layer's 4 by 4 grid */
void func_80069C70(UnkStruct_800D8DE8 *map, UnkStruct_80063880 *g, UnkStruct_80069730 *ctx) {
    UnkStruct_801F85A4 *im;
    u16 *src;
    POLY_GT4 *q;
    s32 i;
    s16 dx;
    s16 dz;
    s16 top;
    s16 bottom;
    s16 x0;
    s16 x1;
    s16 z0;
    s16 z1;

    q = g->unk8[D_801F8654];
    dx = ctx->unk44 >> 2;
    dz = ctx->unk46 >> 2;
    top = ctx->unk0.vy + 0x40;
    bottom = ctx->unk0.vy;
    i = 0;
    while (1) {
        if (i >= 16) {
            break;
        }
        if (!(i & 3)) {
            top = bottom;
            bottom -= 0x40;
            x0 = ctx->unk0.vx;
            z0 = ctx->unk0.vz;
            x1 = x0 + dx;
            z1 = z0 + dz;
        } else {
            x0 = x1;
            x1 += dx;
            z0 = z1;
            z1 += dz;
        }
        ctx->unk18[0].vx = x0;
        ctx->unk18[0].vy = top;
        ctx->unk18[0].vz = z0;
        ctx->unk18[1].vx = x1;
        ctx->unk18[1].vy = top;
        ctx->unk18[1].vz = z1;
        ctx->unk18[2].vx = x0;
        ctx->unk18[2].vy = bottom;
        ctx->unk18[2].vz = z0;
        ctx->unk18[3].vx = x1;
        ctx->unk18[3].vy = bottom;
        ctx->unk18[3].vz = z1;
        gte_ldv3(&ctx->unk18[2], &ctx->unk18[3], &ctx->unk18[0]);
        gte_rtpt();
        RGBC(q->r0) = ctx->unk48;
        RGBC(q->r1) = ctx->unk48;
        RGBC(q->r2) = ctx->unk48;
        gte_nclip();
        RGBC(q->r3) = ctx->unk48;
        gte_stopz(&ctx->unk4C);
        if (ctx->unk4C > 0) {
            gte_avsz3();
            gte_stotz(&ctx->unk50);
            if (ctx->unk50 > 0 && ctx->unk50 < 0x800) {
                gte_stsxy3_gt4(q);
                gte_ldv0(&ctx->unk18[1]);
                gte_rtps();
                src = ctx->unk68->unk80;
                im = &D_801F85A4[src[i]];
                q->clut = im->unk0[ctx->unk40];
                gte_stsxy(&q->x3);
                addPrim(ctx->unk54 + ctx->unk50, q);
            }
        }
        q++;
        i++;
    }
}

/* a layer's 8 by 8 grid */
void func_80069ECC(UnkStruct_800D8DE8 *map, UnkStruct_800638DC *g, UnkStruct_80069730 *ctx) {
    UnkStruct_801F85A4 *im;
    POLY_GT4 *q;
    s32 i;
    s16 dx;
    s16 dz;
    s16 top;
    s16 bottom;
    s16 x0;
    s16 x1;
    s16 z0;
    s16 z1;

    q = g->unk8[D_801F8654];
    dx = ctx->unk44 >> 3;
    dz = ctx->unk46 >> 3;
    top = ctx->unk0.vy + 0x20;
    bottom = ctx->unk0.vy;
    i = 0;
    while (1) {
        if (i >= 64) {
            break;
        }
        if (!(i & 7)) {
            top = bottom;
            bottom -= 0x20;
            x0 = ctx->unk0.vx;
            z0 = ctx->unk0.vz;
            x1 = x0 + dx;
            z1 = z0 + dz;
        } else {
            x0 = x1;
            x1 += dx;
            z0 = z1;
            z1 += dz;
        }
        ctx->unk18[0].vx = x0;
        ctx->unk18[0].vy = top;
        ctx->unk18[0].vz = z0;
        ctx->unk18[1].vx = x1;
        ctx->unk18[1].vy = top;
        ctx->unk18[1].vz = z1;
        ctx->unk18[2].vx = x0;
        ctx->unk18[2].vy = bottom;
        ctx->unk18[2].vz = z0;
        ctx->unk18[3].vx = x1;
        ctx->unk18[3].vy = bottom;
        ctx->unk18[3].vz = z1;
        gte_ldv3(&ctx->unk18[2], &ctx->unk18[3], &ctx->unk18[0]);
        gte_rtpt();
        RGBC(q->r0) = ctx->unk48;
        RGBC(q->r1) = ctx->unk48;
        RGBC(q->r2) = ctx->unk48;
        gte_nclip();
        RGBC(q->r3) = ctx->unk48;
        gte_stopz(&ctx->unk4C);
        if (ctx->unk4C > 0) {
            gte_avsz3();
            gte_stotz(&ctx->unk50);
            if (ctx->unk50 > 0 && ctx->unk50 < 0x800) {
                gte_stsxy3_gt4(q);
                gte_ldv0(&ctx->unk18[1]);
                gte_rtps();
                im = &D_801F85A4[ctx->unk68->unk0[i]];
                q->clut = im->unk0[ctx->unk40];
                gte_stsxy(&q->x3);
                addPrim(ctx->unk54 + ctx->unk50, q);
            }
        }
        q++;
        i++;
    }
}

INCLUDE_ASM("asm/nonmatchings/53F38", func_8006A128);

INCLUDE_ASM("asm/nonmatchings/53F38", func_8006A688);

INCLUDE_ASM("asm/nonmatchings/53F38", func_8006B0C0);

INCLUDE_ASM("asm/nonmatchings/53F38", func_8006BF58);

INCLUDE_ASM("asm/nonmatchings/53F38", func_8006C7B0);

INCLUDE_ASM("asm/nonmatchings/53F38", func_8006CFF8);
