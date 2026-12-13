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
#include "33060.h"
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

void func_80063A18(UnkStruct_80063C64 *pools) {
    pools->unk0 = NULL;
    pools->unk4 = NULL;
    pools->unk8 = NULL;
    pools->unkC = NULL;
    pools->unk10 = NULL;
    pools->unk14 = NULL;
    pools->unk18 = NULL;
    pools->unk1C = NULL;
    pools->unk20 = NULL;
    pools->unk38 = NULL;
    pools->unk3C = NULL;
    pools->unk40 = NULL;
    pools->unk24 = NULL;
    pools->unk28 = NULL;
    pools->unk2C = NULL;
    pools->unk30 = NULL;
    pools->unk34 = NULL;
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
            p->unk34[0] = func_80063A60(pools);
            p->unk34[1] = func_80063A60(pools);
            if (p->unk34[0] == NULL || p->unk34[1] == NULL) {
                if (p->unk34[0] != NULL) {
                    p->unk34[0]->unk0 = pools->unk0;
                    pools->unk0 = p->unk34[0];
                    p->unk34[0] = NULL;
                }
                if (p->unk34[1] != NULL) {
                    p->unk34[1]->unk0 = pools->unk0;
                    pools->unk0 = p->unk34[1];
                    p->unk34[1] = NULL;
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
            p->unkD4[0] = func_80063B0C(pools);
            p->unkD4[1] = func_80063B0C(pools);
            if (p->unkD4[0] == NULL || p->unkD4[1] == NULL) {
                if (p->unkD4[0] != NULL) {
                    p->unkD4[0]->unk0 = pools->unk4;
                    pools->unk4 = p->unkD4[0];
                    p->unkD4[0] = NULL;
                }
                if (p->unkD4[1] != NULL) {
                    p->unkD4[1]->unk0 = pools->unk4;
                    pools->unk4 = p->unkD4[1];
                    p->unkD4[1] = NULL;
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
            p->unk294[0] = func_80063BB8(pools);
            p->unk294[1] = func_80063BB8(pools);
            if (p->unk294[0] == NULL || p->unk294[1] == NULL) {
                if (p->unk294[0] != NULL) {
                    p->unk294[0]->unk0 = pools->unk8;
                    pools->unk8 = p->unk294[0];
                    p->unk294[0] = NULL;
                }
                if (p->unk294[1] != NULL) {
                    p->unk294[1]->unk0 = pools->unk8;
                    pools->unk8 = p->unk294[1];
                    p->unk294[1] = NULL;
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
            func_80063C64(pools, p->unk34[0]);
            func_80063CC4(pools, p->unk34[1]);
        } else {
            func_80063C64(pools, p->unk34[1]);
            func_80063CC4(pools, p->unk34[0]);
        }
        p->unk0 = pools->unk14;
        pools->unk14 = p;
    }
}

void func_80064160(UnkStruct_80063C64 *pools, UnkStruct_80063E60 *p) {
    if (p != NULL) {
        if (D_801F8654 == 0) {
            func_80063C84(pools, p->unkD4[0]);
            func_80063CE4(pools, p->unkD4[1]);
        } else {
            func_80063C84(pools, p->unkD4[1]);
            func_80063CE4(pools, p->unkD4[0]);
        }
        p->unk0 = pools->unk10;
        pools->unk10 = p;
    }
}

void func_800641E8(UnkStruct_80063C64 *pools, UnkStruct_80063F9C *p) {
    if (p != NULL) {
        if (D_801F8654 == 0) {
            func_80063CA4(pools, p->unk294[0]);
            func_80063D04(pools, p->unk294[1]);
        } else {
            func_80063CA4(pools, p->unk294[1]);
            func_80063D04(pools, p->unk294[0]);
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

#define ABS_IN_PLACE(v)          \
    do {                         \
        if ((v) < 0) {           \
            (v) = -(v);          \
        }                        \
    } while (0)

/* how far y is from a cell's ground (d) and from its top (e) */
#define CELL_DIFFS(d, e, cell, y)                \
    do {                                         \
        (d) = (y) - (cell)->unk8;                \
        ABS_IN_PLACE(d);                         \
        (e) = (y) - (cell)->unk10.unk1000->unk0; \
        ABS_IN_PLACE(e);                         \
    } while (0)

/* the camera's height less half a layer.  An inline: written out in the
   sum, GCC folds the 0x80 into it */
static inline s32 cam_lo(s16 y) {
    return y - 0x80;
}

/* sets the flags (unkC) of the cells in view, from where the camera is (x, z
   in cells, y): the sides of a cell's layers it sees and each layer's
   detail by its distance (kind 0x2000), the patches to make (0x8000).
   GCC 2.7.2's loop.c takes y's sign extension out of the outer loop, and
   leaves cam_lo(y) in it, only when the cell loop is as long as the
   macros' and blocks' notes make it: a move pays when its register's
   lifetime, counted in insns and notes, outweighs the loop's insns */
void func_800645F0(UnkStruct_800D8DE8 *map, s16 x, s16 z, s16 y) {
    s32 i;
    s32 zz;

    i = 0;
    while (1) {
        if (i >= map->unk28698->unk0) {
            break;
        }
        zz = map->unk28698->unk4[i][0];
        while (1) {
            s32 row;
            UnkStruct_800D8DE8_5F8 *cell;
            s32 kind;
            u16 f;

            if (map->unk28698->unk4[i][1] < zz) {
                break;
            }
            row = map->unk28698->unk1 + i;
            cell = &map->unk5F8[row][zz];
            kind = cell->unk0;
            f = 0;
            if ((kind & 0x7000) == 0x2000) {
                UnkStruct_80064E7C *layers;
                s32 h;
                s32 n;

                f = (z < zz) << 1;
                if (zz < z) {
                    f |= 1;
                }
                if (row < x) {
                    f |= 4;
                }
                if (x < row) {
                    f |= 8;
                }
                f &= D_801DFA24[kind & 0xF];
                layers = cell->unk10.unk53F38;
                h = cell->unk8;
                n = layers->unk0;
                if (f != 0) {
                    s32 bits;
                    s32 far;
                    s32 j;

                    bits = 0;
                    far = cell->unkB;
                    j = n - 1;
                    while (1) {
                        s32 d;

                        if (j < 0) {
                            break;
                        }
                        d = (h - ((j + 1) << 8)) - cam_lo(y);
                        ABS_IN_PLACE(d);
                        d = (d >> 6) + far;
                        if (d < 6) {
                            bits |= 4;
                        } else if (d < 16) {
                            bits |= 2;
                        } else {
                            bits |= 1;
                        }
                        bits <<= 3;
                        j--;
                    }
                    layers->unk2 = bits >> 3;
                }
                if (y < h - (n << 8)) {
                    f |= 0x1000;
                }
            }
            if (kind & 0x8000) {
                s32 dist;

                dist = cell->unkB;
                if (dist < 6) {
                    if ((kind & 0x7000) == 0x1000) {
                        s32 d;
                        s32 e;

                        CELL_DIFFS(d, e, cell, y);
                        if (e < d) {
                            f |= 0xA20;
                        } else {
                            f |= 0x940;
                        }
                    } else {
                        f |= 0x840;
                    }
                } else if (dist < 16) {
                    if ((kind & 0x7000) == 0x1000) {
                        s32 d;
                        s32 e;

                        CELL_DIFFS(d, e, cell, y);
                        if (e < d) {
                            f |= 0x110;
                        } else {
                            f |= 0x8A0;
                        }
                    } else {
                        f |= 0x820;
                    }
                } else {
                    f |= 0x10;
                    if ((kind & 0x7000) == 0x1000) {
                        f |= 0x80;
                    }
                }
            }
            cell->unkC = f;
            zz++;
        }
        i++;
    }
}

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
                        img = layers->unk4[0].unk0;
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

    p = *link;
    while (1) {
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
        p = *link;
    }
    return link;
}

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

void func_80065804(UnkStruct_80063C64 *pools, UnkStruct_80063938 *p) {
    s32 i, j;

    if (p != NULL) {
        i = 0;
        while (1) {
            if (i >= 2) {
                break;
            }
            j = 0;
            while (1) {
                if (j >= 5) {
                    break;
                }
                if (p->unk21C[i][j] != NULL) {
                    if (p->unk21C[i][j]->unk4 == 1) {
                        func_800657E4(pools, (UnkStruct_80063880 *) p->unk21C[i][j]);
                    } else {
                        func_80065980(pools, (UnkStruct_800638DC *) p->unk21C[i][j]);
                    }
                    p->unk21C[i][j] = NULL;
                }
                j++;
            }
            i++;
        }
        p->unk0 = pools->unk40;
        pools->unk40 = p;
    }
}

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
        img = c->unk4->unk10.unk53F38->unk4[c->unk3].unk0;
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
            im = &D_801F85A4[*src++];
            i++;
            t = UV(im->unk24[0]);
            UV(q->u0) = t;
            UV(r->u0) = t;
            t = im->unk20;
            q->tpage = t;
            r->tpage = t;
            t = UV(im->unk24[2]);
            UV(q->u1) = t;
            UV(r->u1) = t;
            t = UV(im->unk24[4]);
            UV(q->u2) = t;
            UV(r->u2) = t;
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
        img = c->unk4->unk10.unk53F38->unk4[c->unk3].unk0;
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

void func_80065FA0(UnkStruct_800D8DE8 *map, s16 y) {
    UnkStruct_80063D24 **link;
    UnkStruct_80063D24 *p;
    UnkStruct_80063D24 *q;
    s32 f;

    link = &map->unk2863C[D_801F857C];
    p = *link;
    while (1) {
        if (p == NULL) {
            break;
        }
        {
            UnkStruct_800D8DE8_5F8 *cell = p->unk30;

            if (!((f = cell->unkC) & 0x810)) {
                q = p;
                p = p->unk0;
                *link = p;
                func_800640D8(&map->unk285F8, q);
            } else {
                p->unk6 = (f & 0x800) != 0;
                cell->unkC = f &= ~0x810;
                link = &p->unk0;
                p = p->unk0;
            }
        }
    }
    link = &map->unk28654[D_801F857C];
    p = *link;
    while (1) {
        if (p == NULL) {
            break;
        }
        {
            UnkStruct_800D8DE8_5F8 *cell = p->unk30;

            if (!(cell->unkC & 0x80)) {
                q = p;
                p = p->unk0;
                *link = p;
                func_800640D8(&map->unk285F8, q);
            } else if (sides_differ(y, p->unk4, cell->unk10.unk1000->unk0)) {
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
}

void func_80066134(UnkStruct_800D8DE8 *map, s16 y) {
    UnkStruct_80063E60 **link;
    UnkStruct_80063E60 *p;
    UnkStruct_80063E60 *q;
    s32 f;

    link = &map->unk28644[D_801F857C];
    p = *link;
    while (1) {
        if (p == NULL) {
            break;
        }
        {
            UnkStruct_800D8DE8_5F8 *cell = p->unkD0;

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
    }
    link = &map->unk2865C[D_801F857C];
    p = *link;
    while (1) {
        if (p == NULL) {
            break;
        }
        {
            UnkStruct_800D8DE8_5F8 *cell = p->unkD0;

            if (!(cell->unkC & 0x100)) {
                q = p;
                p = p->unk0;
                *link = p;
                func_80064160(&map->unk285F8, q);
            } else if (sides_differ(y, p->unk4, cell->unk10.unk1000->unk0)) {
                q = p;
                p = p->unk0;
                *link = p;
                func_80064160(&map->unk285F8, q);
            } else {
                link = &p->unk0;
                cell->unkC &= ~0x100;
                p = p->unk0;
            }
        }
    }
}

void func_800662BC(UnkStruct_800D8DE8 *map, s16 y) {
    UnkStruct_80063F9C **link;
    UnkStruct_80063F9C *p;
    UnkStruct_80063F9C *q;
    s32 f;

    link = &map->unk2864C[D_801F857C];
    p = *link;
    while (1) {
        if (p == NULL) {
            break;
        }
        {
            UnkStruct_800D8DE8_5F8 *cell = p->unk290;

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
    }
    link = &map->unk28664[D_801F857C];
    p = *link;
    while (1) {
        if (p == NULL) {
            break;
        }
        {
            UnkStruct_800D8DE8_5F8 *cell = p->unk290;

            if (!(cell->unkC & 0x200)) {
                q = p;
                p = p->unk0;
                *link = p;
                func_800641E8(&map->unk285F8, q);
            } else if (sides_differ(y, p->unk4, cell->unk10.unk1000->unk0)) {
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
}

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

/* a light faded with a distance f (0-127): towards 0 when the level's unk40
   says so, else towards 128 */
static inline void light_fade(UnkStruct_800D8DE8 *map, u16 *v, s16 f) {
    if (map->unk40 != 0) {
        *v -= (*v * f) >> 7;
    } else {
        *v += (f * (0x80 - *v)) >> 7;
    }
}

/* a cell's light (unkC, for its corner) from the cell of the level's at
   (x, z): its unkA, scrolled along z with the frame count when the level's
   unk50 says so, then faded with its distance (unkF) */
static inline void cell_light(UnkStruct_800D8DE8 *map, u16 *v, s32 x, s32 z) {
    UnkStruct_800D8DE8_5F8 *src;
    u32 t;
    s32 xm;
    s32 zm;

    if (map->unk50 != 0) {
        t = D_801F8538;
        xm = x & map->unk5F2;
        zm = (z + (t >> 4)) & map->unk5F6;
        src = &map->unk5F8[xm][zm];
        *v = (((map->unk5F8[xm][(zm + 1) & map->unk5F6].unkA - src->unkA) * (t & 0xF)) >> 4) + src->unkA;
        src = &map->unk5F8[xm & map->unk5F2][z & map->unk5F6];
    } else {
        src = &map->unk5F8[x & map->unk5F2][z & map->unk5F6];
        *v = src->unkA;
    }
    light_fade(map, v, src->unkF);
}

/* the light at the corners of the cells in view: each row's and the next
   one's, over the z the row and the one before it cover */
void func_8006691C(UnkStruct_800D8DE8 *map) {
    s32 i;
    s32 lo;
    s32 hi;
    s32 z;
    s32 x;
    UnkStruct_800D8DE8_5F8 *cell;

    i = 0;
    while (1) {
        if (i >= map->unk28698->unk0) {
            break;
        }
        hi = map->unk28698->unk4[i][1] + 1;
        lo = map->unk28698->unk4[i][0];
        if (i != 0) {
            if (map->unk28698->unk4[i - 1][0] < lo) {
                lo = map->unk28698->unk4[i - 1][0];
            }
            if (hi < map->unk28698->unk4[i - 1][1] + 1) {
                hi = map->unk28698->unk4[i - 1][1] + 1;
            }
        }
        z = lo;
        while (1) {
            if (hi < z) {
                break;
            }
            x = map->unk28698->unk1 + i;
            cell = &map->unk5F8[x][z];
            cell_light(map, (u16 *) &cell->unkC, x, z);
            z++;
        }
        i++;
    }
    if (i != 0) {
        z = lo;
        x = map->unk28698->unk2 + 1;
        while (1) {
            if (hi < z) {
                break;
            }
            cell = &map->unk5F8[x][z];
            cell_light(map, (u16 *) &cell->unkC, x, z);
            z++;
        }
    }
}

/* lights the 8 by 8 patches (both lists): a 9 by 9 grid of light from the
   four cells' unkC around it, halved between them, then each triangle's
   and quad's corners from it, their images and CLUT */
void func_80066D30(UnkStruct_800D8DE8 *map, s16 y) {
    s32 top;
    s16 *light;
    s32 k;
    UnkStruct_80063F9C *p;
    s32 clut;
    u16 *cl;
    s16 c;
    UnkStruct_80063808 *set;
    POLY_GT3 *tri;
    POLY_GT4 *quad;
    UnkStruct_801F85D4 *r;
    UnkStruct_801F85A4 *im;
    UnkStruct_8003E0FC *on;
    s32 i;

    k = 0;
    top = D_8008EBC8.unk0;
    light = (s16 *) &D_8008EBC4[D_8008EBC8.unk0 = top - 41];
    while (1) {
        if (k >= 2) {
            break;
        }
        if (k == 0) {
            p = map->unk2864C[D_801F857C];
        } else {
            p = map->unk28664[D_801F857C];
        }
        while (1) {
            if (p == NULL) {
                break;
            }
            clut = p->unk290->unkE;
            light[0] = p->unk290[0].unkC;
            light[8] = p->unk290[128].unkC;
            light[72] = p->unk290[1].unkC;
            c = p->unk290[129].unkC;
            light[4] = (light[0] + light[8]) >> 1;
            light[40] = (light[0] + light[8] + light[72] + c) >> 2;
            light[80] = c;
            light[36] = (light[0] + light[72]) >> 1;
            light[20] = (light[0] + light[40]) >> 1;
            light[24] = (light[40] + light[8]) >> 1;
            light[44] = (light[8] + light[80]) >> 1;
            light[56] = (light[72] + light[40]) >> 1;
            light[60] = (light[40] + light[80]) >> 1;
            light[76] = (light[72] + light[80]) >> 1;
            light[2] = (light[0] + light[4]) >> 1;
            light[6] = (light[4] + light[8]) >> 1;
            light[10] = (light[0] + light[20]) >> 1;
            light[12] = (light[20] + light[4]) >> 1;
            light[14] = (light[4] + light[24]) >> 1;
            light[16] = (light[24] + light[8]) >> 1;
            light[18] = (light[0] + light[36]) >> 1;
            light[22] = (light[20] + light[24]) >> 1;
            light[26] = (light[8] + light[44]) >> 1;
            light[28] = (light[36] + light[20]) >> 1;
            light[30] = (light[20] + light[40]) >> 1;
            light[32] = (light[40] + light[24]) >> 1;
            light[34] = (light[24] + light[44]) >> 1;
            light[38] = (light[36] + light[40]) >> 1;
            light[42] = (light[40] + light[44]) >> 1;
            light[46] = (light[36] + light[56]) >> 1;
            light[48] = (light[56] + light[40]) >> 1;
            light[50] = (light[40] + light[60]) >> 1;
            light[52] = (light[60] + light[44]) >> 1;
            light[54] = (light[36] + light[72]) >> 1;
            light[58] = (light[56] + light[60]) >> 1;
            light[62] = (light[44] + light[80]) >> 1;
            light[64] = (light[72] + light[56]) >> 1;
            light[66] = (light[56] + light[76]) >> 1;
            light[68] = (light[76] + light[60]) >> 1;
            light[70] = (light[60] + light[80]) >> 1;
            light[74] = (light[72] + light[76]) >> 1;
            light[78] = (light[76] + light[80]) >> 1;
            light[1] = (light[0] + light[2]) >> 1;
            light[3] = (light[2] + light[4]) >> 1;
            light[5] = (light[4] + light[6]) >> 1;
            light[7] = (light[6] + light[8]) >> 1;
            light[9] = (light[0] + light[18]) >> 1;
            light[11] = (light[10] + light[12]) >> 1;
            light[13] = (light[12] + light[14]) >> 1;
            light[15] = (light[14] + light[16]) >> 1;
            light[17] = (light[8] + light[26]) >> 1;
            light[19] = (light[18] + light[20]) >> 1;
            light[21] = (light[20] + light[22]) >> 1;
            light[23] = (light[22] + light[24]) >> 1;
            light[25] = (light[24] + light[26]) >> 1;
            light[27] = (light[18] + light[36]) >> 1;
            light[29] = (light[28] + light[30]) >> 1;
            light[31] = (light[30] + light[32]) >> 1;
            light[33] = (light[32] + light[34]) >> 1;
            light[35] = (light[26] + light[44]) >> 1;
            light[37] = (light[36] + light[38]) >> 1;
            light[39] = (light[38] + light[40]) >> 1;
            light[41] = (light[40] + light[42]) >> 1;
            light[43] = (light[42] + light[44]) >> 1;
            light[45] = (light[36] + light[54]) >> 1;
            light[47] = (light[46] + light[48]) >> 1;
            light[49] = (light[48] + light[50]) >> 1;
            light[51] = (light[50] + light[52]) >> 1;
            light[53] = (light[44] + light[62]) >> 1;
            light[55] = (light[54] + light[56]) >> 1;
            light[57] = (light[56] + light[58]) >> 1;
            light[59] = (light[58] + light[60]) >> 1;
            light[61] = (light[60] + light[62]) >> 1;
            light[63] = (light[54] + light[72]) >> 1;
            light[65] = (light[64] + light[66]) >> 1;
            light[67] = (light[66] + light[68]) >> 1;
            light[69] = (light[68] + light[70]) >> 1;
            light[71] = (light[62] + light[80]) >> 1;
            light[73] = (light[72] + light[74]) >> 1;
            light[75] = (light[74] + light[76]) >> 1;
            light[77] = (light[76] + light[78]) >> 1;
            light[79] = (light[78] + light[80]) >> 1;
            set = p->unk294[D_801F8654];
            tri = set->unk4;
            if (k == 0) {
                r = &D_801F85D4[p->unk290->unk4];
            } else {
                on = p->unk290->unk10.unk1000;
                if (y < on->unk0) {
                    r = &D_801F85D4[on->unk2];
                } else {
                    r = &D_801F85D4[on->unk6];
                }
            }
            i = 0;
            while (1) {
                if (i >= 32) {
                    break;
                }
                cl = D_801F85A4[r->unk0[D_80101D20[i].unk0]].unk0; /* the image's CLUTs */
                tri->clut = cl[clut];
                tri->r0 = tri->g0 = tri->b0 = light[D_80101D20[i].unk4[0].unk4];
                tri->r1 = tri->g1 = tri->b1 = light[D_80101D20[i].unk4[1].unk4];
                tri->r2 = tri->g2 = tri->b2 = light[D_80101D20[i].unk4[2].unk4];
                tri++;
                i++;
            }
            i = 0;
            quad = set->unk504;
            while (1) {
                if (i >= 48) {
                    break;
                }
                im = &D_801F85A4[r->unk0[D_80101B34[i].unk0]];
                quad->clut = im->unk0[clut];
                quad->r0 = quad->g0 = quad->b0 = light[D_80101B34[i].unk2];
                quad->r1 = quad->g1 = quad->b1 = light[D_80101B34[i].unk4];
                quad->r2 = quad->g2 = quad->b2 = light[D_80101B34[i].unk8];
                quad->r3 = quad->g3 = quad->b3 = light[D_80101B34[i].unk6];
                quad++;
                i++;
            }
            p = p->unk0;
        }
        k++;
    }
    D_8008EBC8.unk0 = top;
}

/* lights the 4 by 4 patches (both lists): a 5 by 5 grid of light from the
   four cells' unkC around it, halved between them, then each triangle's
   and quad's corners from it, their images and CLUT */
void func_80067708(UnkStruct_800D8DE8 *map, s16 y) {
    s32 top;
    s16 *light;
    s32 k;
    UnkStruct_80063E60 *p;
    s32 clut;
    u16 *cl;
    s16 c;
    UnkStruct_80063790 *set;
    POLY_GT3 *tri;
    POLY_GT4 *quad;
    UnkStruct_801F85D4 *r;
    UnkStruct_801F85A4 *im;
    UnkStruct_8003E0FC *on;
    s32 i;

    k = 0;
    top = D_8008EBC8.unk0;
    light = (s16 *) &D_8008EBC4[D_8008EBC8.unk0 = top - 13];
    while (1) {
        if (k >= 2) {
            break;
        }
        if (k == 0) {
            p = map->unk28644[D_801F857C];
        } else {
            p = map->unk2865C[D_801F857C];
        }
        while (1) {
            if (p == NULL) {
                break;
            }
            clut = p->unkD0->unkE;
            light[0] = p->unkD0[0].unkC;
            light[4] = p->unkD0[128].unkC;
            light[20] = p->unkD0[1].unkC;
            c = p->unkD0[129].unkC;
            light[2] = (light[0] + light[4]) >> 1;
            light[12] = (light[0] + light[4] + light[20] + c) >> 2;
            light[24] = c;
            light[10] = (light[0] + light[20]) >> 1;
            light[6] = (light[0] + light[12]) >> 1;
            light[8] = (light[4] + light[12]) >> 1;
            light[14] = (light[4] + light[24]) >> 1;
            light[16] = (light[12] + light[20]) >> 1;
            light[18] = (light[12] + light[24]) >> 1;
            light[22] = (light[20] + light[24]) >> 1;
            light[1] = (light[0] + light[2]) >> 1;
            light[3] = (light[2] + light[4]) >> 1;
            light[5] = (light[0] + light[10]) >> 1;
            light[7] = (light[6] + light[8]) >> 1;
            light[9] = (light[4] + light[14]) >> 1;
            light[11] = (light[10] + light[12]) >> 1;
            light[13] = (light[12] + light[14]) >> 1;
            light[15] = (light[10] + light[20]) >> 1;
            light[17] = (light[16] + light[18]) >> 1;
            light[19] = (light[14] + light[24]) >> 1;
            light[21] = (light[20] + light[22]) >> 1;
            light[23] = (light[22] + light[24]) >> 1;
            set = p->unkD4[D_801F8654];
            tri = set->unk4;
            if (k == 0) {
                r = &D_801F85D4[p->unkD0->unk4];
            } else {
                on = p->unkD0->unk10.unk1000;
                if (y < on->unk0) {
                    r = &D_801F85D4[on->unk2];
                } else {
                    r = &D_801F85D4[on->unk6];
                }
            }
            i = 0;
            while (1) {
                if (i >= 16) {
                    break;
                }
                cl = D_801F85A4[r->unk80[D_80102118[i].unk0]].unk0; /* the image's CLUTs */
                tri->clut = cl[clut];
                tri->r0 = tri->g0 = tri->b0 = light[D_80102118[i].unk4[0].unk4];
                tri->r1 = tri->g1 = tri->b1 = light[D_80102118[i].unk4[1].unk4];
                tri->r2 = tri->g2 = tri->b2 = light[D_80102118[i].unk4[2].unk4];
                tri++;
                i++;
            }
            i = 0;
            quad = set->unk284;
            while (1) {
                if (i >= 8) {
                    break;
                }
                im = &D_801F85A4[r->unk80[D_801020BC[i].unk0]];
                quad->clut = im->unk0[clut];
                quad->r0 = quad->g0 = quad->b0 = light[D_801020BC[i].unk2];
                quad->r1 = quad->g1 = quad->b1 = light[D_801020BC[i].unk4];
                quad->r2 = quad->g2 = quad->b2 = light[D_801020BC[i].unk8];
                quad->r3 = quad->g3 = quad->b3 = light[D_801020BC[i].unk6];
                quad++;
                i++;
            }
            p = p->unk0;
        }
        k++;
    }
    D_8008EBC8.unk0 = top;
}

/* lights the 2 by 2 patches (both lists): each triangle's corners from
   the four cells' unkC around it and their average, its image and CLUT */
void func_80067C84(UnkStruct_800D8DE8 *map, s16 y) {
    s32 top;
    s16 *light;
    s32 k;
    UnkStruct_80063D24 *p;
    POLY_GT3 *tri;
    UnkStruct_801F85D4 *r;
    UnkStruct_801F85A4 *im;
    UnkStruct_8003E0FC *on;
    s32 i;

    k = 0;
    top = D_8008EBC8.unk0;
    light = (s16 *) &D_8008EBC4[D_8008EBC8.unk0 = top - 3];
    while (1) {
        if (k >= 2) {
            break;
        }
        if (k == 0) {
            p = map->unk2863C[D_801F857C];
        } else {
            p = map->unk28654[D_801F857C];
        }
        while (1) {
            if (p == NULL) {
                break;
            }
            light[0] = p->unk30[0].unkC;
            light[1] = p->unk30[128].unkC;
            light[2] = p->unk30[1].unkC;
            light[3] = p->unk30[129].unkC;
            light[4] = (light[0] + light[1] + light[2] + light[3]) >> 2;
            tri = p->unk34[D_801F8654]->unk4;
            if (k == 0) {
                r = &D_801F85D4[p->unk30->unk4];
            } else {
                on = p->unk30->unk10.unk1000;
                if (y < on->unk0) {
                    r = &D_801F85D4[on->unk2];
                } else {
                    r = &D_801F85D4[on->unk6];
                }
            }
            i = 0;
            while (1) {
                if (i >= 4) {
                    break;
                }
                im = &D_801F85A4[(&r->unkA0)[D_80101AA8[i].unk0]];
                tri->clut = im->unk0[p->unk30->unkE];
                tri->r0 = tri->g0 = tri->b0 = light[D_80101AA8[i].unk4[0].unk4];
                tri->r1 = tri->g1 = tri->b1 = light[D_80101AA8[i].unk4[1].unk4];
                tri->r2 = tri->g2 = tri->b2 = light[D_80101AA8[i].unk4[2].unk4];
                tri++;
                i++;
            }
            p = p->unk0;
        }
        k++;
    }
    D_8008EBC8.unk0 = top;
}

/* an SVECTOR of a patch's grid copied as its two words */
static inline void svec_copy(UnkStruct_80063D24_8 *d, SVECTOR *s) {
    d->unk0_w[0] = ((s32 *) s)[0];
    d->unk0_w[1] = ((s32 *) s)[1];
}

/* draws the 8 by 8 patches: the water's both sides, the ground's only
   facing the camera */
void func_80067F48(UnkStruct_800D8DE8 *map) {
    s32 top;
    UnkStruct_80067F48 *s;
    UnkStruct_80063F9C *p;
    POLY_GT3 *tri;
    POLY_GT4 *quad;
    s32 n;
    s32 m;
    UnkStruct_80101D20 *t;
    UnkStruct_80101B34 *q;

    top = D_8008EBC8.unk0;
    s = (UnkStruct_80067F48 *) &D_8008EBC4[D_8008EBC8.unk0 = top - sizeof(UnkStruct_80067F48) / 4];
    p = map->unk28664[D_801F857C];
    while (1) {
        if (p == NULL) {
            break;
        }
        n = 32;
        tri = p->unk294[D_801F8654]->unk4;
        svec_copy(&s->unk0[0], &p->unk8.unk0[D_80101D20[0].unk4[0].unk4]);
        svec_copy(&s->unk0[1], &p->unk8.unk0[D_80101D20[0].unk4[1].unk4]);
        svec_copy(&s->unk0[2], &p->unk8.unk0[D_80101D20[0].unk4[2].unk4]);
        t = D_80101D20;
        while (1) {
            if (n == 0) {
                break;
            }
            gte_ldv3(&s->unk0[0], &s->unk0[1], &s->unk0[2]);
            gte_rtpt();
            t++;
            svec_copy(&s->unk0[0], &p->unk8.unk0[t->unk4[0].unk4]);
            svec_copy(&s->unk0[1], &p->unk8.unk0[t->unk4[1].unk4]);
            svec_copy(&s->unk0[2], &p->unk8.unk0[t->unk4[2].unk4]);
            gte_avsz3();
            gte_stsxy3_gt3(tri);
            gte_stotz(&s->unk20);
            if (s->unk20 > 0 && s->unk20 < 0x800) {
                addPrim(D_8008E5C0.unk0 + s->unk20, tri);
            }
            tri++;
            n--;
        }
        n = 48;
        quad = p->unk294[D_801F8654]->unk504;
        q = D_80101B34;
        svec_copy(&s->unk0[0], &p->unk8.unk0[q->unk2]);
        svec_copy(&s->unk0[1], &p->unk8.unk0[q->unk4]);
        svec_copy(&s->unk0[2], &p->unk8.unk0[q->unk8]);
        svec_copy(&s->unk0[3], &p->unk8.unk0[q->unk6]);
        while (1) {
            if (n == 0) {
                break;
            }
            gte_ldv3(&s->unk0[0], &s->unk0[1], &s->unk0[2]);
            gte_rtpt();
            q++;
            svec_copy(&s->unk0[0], &p->unk8.unk0[q->unk2]);
            svec_copy(&s->unk0[1], &p->unk8.unk0[q->unk4]);
            svec_copy(&s->unk0[2], &p->unk8.unk0[q->unk8]);
            gte_avsz3();
            gte_stsxy3_gt4(quad);
            gte_stotz(&s->unk20);
            if (s->unk20 > 0 && s->unk20 < 0x800) {
                gte_ldv0(&s->unk0[3]);
                gte_rtps();
                gte_stsxy(&quad->x3);
                addPrim(D_8008E5C0.unk0 + s->unk20, quad);
            }
            svec_copy(&s->unk0[3], &p->unk8.unk0[q->unk6]);
            quad++;
            n--;
        }
        p = p->unk0;
    }
    p = map->unk2864C[D_801F857C];
    while (1) {
        if (p == NULL) {
            break;
        }
        m = 32;
        tri = p->unk294[D_801F8654]->unk4;
        svec_copy(&s->unk0[0], &p->unk8.unk0[D_80101D20[0].unk4[0].unk4]);
        svec_copy(&s->unk0[1], &p->unk8.unk0[D_80101D20[0].unk4[1].unk4]);
        svec_copy(&s->unk0[2], &p->unk8.unk0[D_80101D20[0].unk4[2].unk4]);
        t = D_80101D20;
        while (1) {
            if (m == 0) {
                break;
            }
            gte_ldv3(&s->unk0[0], &s->unk0[1], &s->unk0[2]);
            gte_rtpt();
            t++;
            svec_copy(&s->unk0[0], &p->unk8.unk0[t->unk4[0].unk4]);
            svec_copy(&s->unk0[1], &p->unk8.unk0[t->unk4[1].unk4]);
            gte_nclip();
            svec_copy(&s->unk0[2], &p->unk8.unk0[t->unk4[2].unk4]);
            gte_stopz(&s->unk24);
            if (s->unk24 > 0) {
                gte_avsz3();
                gte_stsxy3_gt3(tri);
                gte_stotz(&s->unk20);
                if (s->unk20 > 0 && s->unk20 < 0x800) {
                    addPrim(D_8008E5C0.unk0 + s->unk20, tri);
                }
            }
            tri++;
            m--;
        }
        m = 48;
        quad = p->unk294[D_801F8654]->unk504;
        q = D_80101B34;
        svec_copy(&s->unk0[0], &p->unk8.unk0[q->unk2]);
        svec_copy(&s->unk0[1], &p->unk8.unk0[q->unk4]);
        svec_copy(&s->unk0[2], &p->unk8.unk0[q->unk8]);
        svec_copy(&s->unk0[3], &p->unk8.unk0[q->unk6]);
        while (1) {
            if (m == 0) {
                break;
            }
            gte_ldv3(&s->unk0[0], &s->unk0[1], &s->unk0[2]);
            gte_rtpt();
            q++;
            svec_copy(&s->unk0[0], &p->unk8.unk0[q->unk2]);
            svec_copy(&s->unk0[1], &p->unk8.unk0[q->unk4]);
            svec_copy(&s->unk0[2], &p->unk8.unk0[q->unk8]);
            gte_nclip();
            gte_stopz(&s->unk24);
            if (s->unk24 > 0) {
                gte_avsz3();
                gte_stsxy3_gt4(quad);
                gte_stotz(&s->unk20);
                if (s->unk20 > 0 && s->unk20 < 0x800) {
                    gte_ldv0(&s->unk0[3]);
                    gte_rtps();
                    gte_stsxy(&quad->x3);
                    addPrim(D_8008E5C0.unk0 + s->unk20, quad);
                }
            }
            svec_copy(&s->unk0[3], &p->unk8.unk0[q->unk6]);
            quad++;
            m--;
        }
        p = p->unk0;
    }
    D_8008EBC8.unk0 = top;
}

/* draws the 4 by 4 patches: the water's both sides, the ground's only
   facing the camera */
void func_800688C8(UnkStruct_800D8DE8 *map) {
    s32 top;
    UnkStruct_80067F48 *s;
    UnkStruct_80063E60 *p;
    POLY_GT3 *tri;
    POLY_GT4 *quad;
    s32 n;
    s32 m;
    UnkStruct_80101D20 *t;
    UnkStruct_80101B34 *q;

    top = D_8008EBC8.unk0;
    s = (UnkStruct_80067F48 *) &D_8008EBC4[D_8008EBC8.unk0 = top - sizeof(UnkStruct_80067F48) / 4];
    p = map->unk2865C[D_801F857C];
    while (1) {
        if (p == NULL) {
            break;
        }
        n = 16;
        tri = p->unkD4[D_801F8654]->unk4;
        svec_copy(&s->unk0[0], &p->unk8.unk0[D_80102118[0].unk4[0].unk4]);
        svec_copy(&s->unk0[1], &p->unk8.unk0[D_80102118[0].unk4[1].unk4]);
        svec_copy(&s->unk0[2], &p->unk8.unk0[D_80102118[0].unk4[2].unk4]);
        t = D_80102118;
        while (1) {
            if (n == 0) {
                break;
            }
            gte_ldv3(&s->unk0[0], &s->unk0[1], &s->unk0[2]);
            gte_rtpt();
            t++;
            svec_copy(&s->unk0[0], &p->unk8.unk0[t->unk4[0].unk4]);
            svec_copy(&s->unk0[1], &p->unk8.unk0[t->unk4[1].unk4]);
            svec_copy(&s->unk0[2], &p->unk8.unk0[t->unk4[2].unk4]);
            gte_avsz3();
            gte_stsxy3_gt3(tri);
            gte_stotz(&s->unk20);
            if (s->unk20 > 0 && s->unk20 < 0x800) {
                addPrim(D_8008E5C0.unk0 + s->unk20, tri);
            }
            tri++;
            n--;
        }
        n = 8;
        quad = p->unkD4[D_801F8654]->unk284;
        q = D_801020BC;
        svec_copy(&s->unk0[0], &p->unk8.unk0[q->unk2]);
        svec_copy(&s->unk0[1], &p->unk8.unk0[q->unk4]);
        svec_copy(&s->unk0[2], &p->unk8.unk0[q->unk8]);
        svec_copy(&s->unk0[3], &p->unk8.unk0[q->unk6]);
        while (1) {
            if (n == 0) {
                break;
            }
            gte_ldv3(&s->unk0[0], &s->unk0[1], &s->unk0[2]);
            gte_rtpt();
            q++;
            svec_copy(&s->unk0[0], &p->unk8.unk0[q->unk2]);
            svec_copy(&s->unk0[1], &p->unk8.unk0[q->unk4]);
            svec_copy(&s->unk0[2], &p->unk8.unk0[q->unk8]);
            gte_avsz3();
            gte_stsxy3_gt4(quad);
            gte_stotz(&s->unk20);
            if (s->unk20 > 0 && s->unk20 < 0x800) {
                gte_ldv0(&s->unk0[3]);
                gte_rtps();
                gte_stsxy(&quad->x3);
                addPrim(D_8008E5C0.unk0 + s->unk20, quad);
            }
            svec_copy(&s->unk0[3], &p->unk8.unk0[q->unk6]);
            quad++;
            n--;
        }
        p = p->unk0;
    }
    p = map->unk28644[D_801F857C];
    while (1) {
        if (p == NULL) {
            break;
        }
        m = 16;
        tri = p->unkD4[D_801F8654]->unk4;
        svec_copy(&s->unk0[0], &p->unk8.unk0[D_80102118[0].unk4[0].unk4]);
        svec_copy(&s->unk0[1], &p->unk8.unk0[D_80102118[0].unk4[1].unk4]);
        svec_copy(&s->unk0[2], &p->unk8.unk0[D_80102118[0].unk4[2].unk4]);
        t = D_80102118;
        while (1) {
            if (m == 0) {
                break;
            }
            gte_ldv3(&s->unk0[0], &s->unk0[1], &s->unk0[2]);
            gte_rtpt();
            t++;
            svec_copy(&s->unk0[0], &p->unk8.unk0[t->unk4[0].unk4]);
            svec_copy(&s->unk0[1], &p->unk8.unk0[t->unk4[1].unk4]);
            gte_nclip();
            svec_copy(&s->unk0[2], &p->unk8.unk0[t->unk4[2].unk4]);
            gte_stopz(&s->unk24);
            if (s->unk24 > 0) {
                gte_avsz3();
                gte_stsxy3_gt3(tri);
                gte_stotz(&s->unk20);
                if (s->unk20 > 0 && s->unk20 < 0x800) {
                    addPrim(D_8008E5C0.unk0 + s->unk20, tri);
                }
            }
            tri++;
            m--;
        }
        m = 8;
        quad = p->unkD4[D_801F8654]->unk284;
        q = D_801020BC;
        svec_copy(&s->unk0[0], &p->unk8.unk0[q->unk2]);
        svec_copy(&s->unk0[1], &p->unk8.unk0[q->unk4]);
        svec_copy(&s->unk0[2], &p->unk8.unk0[q->unk8]);
        svec_copy(&s->unk0[3], &p->unk8.unk0[q->unk6]);
        while (1) {
            if (m == 0) {
                break;
            }
            gte_ldv3(&s->unk0[0], &s->unk0[1], &s->unk0[2]);
            gte_rtpt();
            q++;
            svec_copy(&s->unk0[0], &p->unk8.unk0[q->unk2]);
            svec_copy(&s->unk0[1], &p->unk8.unk0[q->unk4]);
            svec_copy(&s->unk0[2], &p->unk8.unk0[q->unk8]);
            gte_nclip();
            gte_stopz(&s->unk24);
            if (s->unk24 > 0) {
                gte_avsz3();
                gte_stsxy3_gt4(quad);
                gte_stotz(&s->unk20);
                if (s->unk20 > 0 && s->unk20 < 0x800) {
                    gte_ldv0(&s->unk0[3]);
                    gte_rtps();
                    gte_stsxy(&quad->x3);
                    addPrim(D_8008E5C0.unk0 + s->unk20, quad);
                }
            }
            svec_copy(&s->unk0[3], &p->unk8.unk0[q->unk6]);
            quad++;
            m--;
        }
        p = p->unk0;
    }
    D_8008EBC8.unk0 = top;
}

/* a patch's vertex copied as its two words */
static inline void vtx_copy(UnkStruct_80063D24_8 *d, UnkStruct_80063D24_8 *s) {
    d->unk0_w[0] = s->unk0_w[0];
    d->unk0_w[1] = s->unk0_w[1];
}

/* draws the 2 by 2 patches: those of the second list (on what stands on a
   cell) both sides, those of the first only facing the camera */
void func_80069248(UnkStruct_800D8DE8 *map) {
    s32 top;
    UnkStruct_80069248 *s;
    UnkStruct_80063D24 *p;
    POLY_GT3 *tri;
    s32 n;
    s32 m;
    UnkStruct_80101D20 *t;
    s32 back;

    top = D_8008EBC8.unk0;
    s = (UnkStruct_80069248 *) &D_8008EBC4[D_8008EBC8.unk0 = top - sizeof(UnkStruct_80069248) / 4];
    p = map->unk28654[D_801F857C];
    while (1) {
        if (p == NULL) {
            break;
        }
        n = 4;
        tri = p->unk34[D_801F8654]->unk4;
        vtx_copy(&s->unk0[0], &p->unk8[D_80101AA8[0].unk4[0].unk4]);
        vtx_copy(&s->unk0[1], &p->unk8[D_80101AA8[0].unk4[1].unk4]);
        vtx_copy(&s->unk0[2], &p->unk8[D_80101AA8[0].unk4[2].unk4]);
        t = D_80101AA8;
        while (1) {
            if (n == 0) {
                break;
            }
            gte_ldv3(&s->unk0[0], &s->unk0[1], &s->unk0[2]);
            gte_rtpt();
            t++;
            vtx_copy(&s->unk0[0], &p->unk8[t->unk4[0].unk4]);
            vtx_copy(&s->unk0[1], &p->unk8[t->unk4[1].unk4]);
            vtx_copy(&s->unk0[2], &p->unk8[t->unk4[2].unk4]);
            gte_avsz3();
            gte_stsxy3_gt3(tri);
            gte_stotz(&s->unk18);
            if (s->unk18 > 0 && s->unk18 < 0x800) {
                addPrim(D_8008E5C0.unk0 + s->unk18, tri);
            }
            tri++;
            n--;
        }
        p = p->unk0;
    }
    p = map->unk2863C[D_801F857C];
    while (1) {
        if (p == NULL) {
            break;
        }
        m = 4;
        tri = p->unk34[D_801F8654]->unk4;
        vtx_copy(&s->unk0[0], &p->unk8[D_80101AA8[0].unk4[0].unk4]);
        vtx_copy(&s->unk0[1], &p->unk8[D_80101AA8[0].unk4[1].unk4]);
        vtx_copy(&s->unk0[2], &p->unk8[D_80101AA8[0].unk4[2].unk4]);
        t = D_80101AA8;
        while (1) {
            if (m == 0) {
                break;
            }
            gte_ldv3(&s->unk0[0], &s->unk0[1], &s->unk0[2]);
            gte_rtpt();
            t++;
            vtx_copy(&s->unk0[0], &p->unk8[t->unk4[0].unk4]);
            vtx_copy(&s->unk0[1], &p->unk8[t->unk4[1].unk4]);
            gte_nclip();
            vtx_copy(&s->unk0[2], &p->unk8[t->unk4[2].unk4]);
            gte_stopz(&s->unk1C);
            if (s->unk1C > 0) {
                gte_avsz3();
                back = p->unk6;
                gte_stsxy3_gt3(tri);
                gte_stotz(&s->unk18);
                if (s->unk18 > 0 && s->unk18 < 0x800) {
                    if (back == 0) {
                        addPrim(D_8008E5C0.unk0 + s->unk18, tri);
                    } else {
                        addPrim(D_8008E5C0.unk4, tri);
                    }
                }
            }
            tri++;
            m--;
        }
        p = p->unk0;
    }
    D_8008EBC8.unk0 = top;
}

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
            c->unk5C = c->unk60->unk4[i].unk0;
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

/* makes a cell's 2 by 2 patch (when it has one, 0x8000) and puts it on the
   first list: its corners and centre, its triangles' images, both sets */
void func_8006A128(UnkStruct_800D8DE8 *map, UnkStruct_800D8DE8_5F8 *cell, s16 x, s16 z, s32 high) {
    UnkStruct_80063D24 *p;
    UnkStruct_80063D24_8 *v;
    s32 i;
    UnkStruct_801F85A4 *im;
    UnkStruct_801F85D4 *r;
    POLY_GT3 *tri;
    POLY_GT3 *src;

    if (cell->unk0 & 0x8000) {
        p = func_80063D24(&map->unk285F8);
        if (p != NULL) {
            p->unk6 = high;
            p->unk30 = cell;
            v = p->unk8;
            {
                s16 ox = x << 8;
                s16 oz = z << 8;

                for (i = 0; i < 5; i++) {
                    v[i].unk0.vx = D_80101A80[i].vx + ox;
                    v[i].unk0.vz = D_80101A80[i].vz + oz;
                }
            }
            v[0].unk0.vy = map->unk5F8[x][z].unk6;
            v[1].unk0.vy = map->unk5F8[x + 1][z].unk6;
            v[2].unk0.vy = map->unk5F8[x][z + 1].unk6;
            v[3].unk0.vy = map->unk5F8[x + 1][z + 1].unk6;
            v[4].unk0.vy = map->unk5F8[x][z].unk8;
            i = 0;
            while (1) {
                if (i >= 4) {
                    break;
                }
                r = &D_801F85D4[cell->unk4];
                im = &D_801F85A4[(&r->unkA0)[D_80101AA8[i].unk0]];
                tri = &p->unk34[0]->unk4[i];
                tri->tpage = im->unk20;
                if (im->unk2C == 0) {
                    tri->u0 = im->unk24[0] + (im->unk30 >> D_80101AA8[i].unk4[0].unk2);
                    tri->u1 = im->unk24[0] + (im->unk30 >> D_80101AA8[i].unk4[1].unk2);
                    tri->u2 = im->unk24[0] + (im->unk30 >> D_80101AA8[i].unk4[2].unk2);
                } else if (im->unk30 == 0) {
                    tri->u0 = im->unk24[0] + (im->unk2C >> D_80101AA8[i].unk4[0].unk0);
                    tri->u1 = im->unk24[0] + (im->unk2C >> D_80101AA8[i].unk4[1].unk0);
                    tri->u2 = im->unk24[0] + (im->unk2C >> D_80101AA8[i].unk4[2].unk0);
                } else {
                    tri->u0 = im->unk24[0] + (im->unk2C >> D_80101AA8[i].unk4[0].unk0) + (im->unk30 >> D_80101AA8[i].unk4[0].unk2);
                    tri->u1 = im->unk24[0] + (im->unk2C >> D_80101AA8[i].unk4[1].unk0) + (im->unk30 >> D_80101AA8[i].unk4[1].unk2);
                    tri->u2 = im->unk24[0] + (im->unk2C >> D_80101AA8[i].unk4[2].unk0) + (im->unk30 >> D_80101AA8[i].unk4[2].unk2);
                }
                if (im->unk2E == 0) {
                    tri->v0 = im->unk24[1] + (im->unk32 >> D_80101AA8[i].unk4[0].unk2);
                    tri->v1 = im->unk24[1] + (im->unk32 >> D_80101AA8[i].unk4[1].unk2);
                    tri->v2 = im->unk24[1] + (im->unk32 >> D_80101AA8[i].unk4[2].unk2);
                } else if (im->unk32 == 0) {
                    tri->v0 = im->unk24[1] + (im->unk2E >> D_80101AA8[i].unk4[0].unk0);
                    tri->v1 = im->unk24[1] + (im->unk2E >> D_80101AA8[i].unk4[1].unk0);
                    tri->v2 = im->unk24[1] + (im->unk2E >> D_80101AA8[i].unk4[2].unk0);
                } else {
                    tri->v0 = im->unk24[1] + (im->unk2E >> D_80101AA8[i].unk4[0].unk0) + (im->unk32 >> D_80101AA8[i].unk4[0].unk2);
                    tri->v1 = im->unk24[1] + (im->unk2E >> D_80101AA8[i].unk4[1].unk0) + (im->unk32 >> D_80101AA8[i].unk4[1].unk2);
                    tri->v2 = im->unk24[1] + (im->unk2E >> D_80101AA8[i].unk4[2].unk0) + (im->unk32 >> D_80101AA8[i].unk4[2].unk2);
                }
                i++;
            }
            i = 0;
            while (1) {
                if (i >= 4) {
                    break;
                }
                src = &p->unk34[0]->unk4[i];
                tri = &p->unk34[1]->unk4[i];
                *tri = *src;
                i++;
            }
            p->unk0 = map->unk2863C[D_801F857C];
            map->unk2863C[D_801F857C] = p;
        }
    }
}

void func_8006A688(UnkStruct_800D8DE8 *map, UnkStruct_800D8DE8_5F8 *cell, s16 x, s16 z) {
    s32 top;
    UnkStruct_80063E60_8 *grid;
    UnkStruct_80063E60 *p;
    s32 i;
    UnkStruct_801F85A4 *im;
    UnkStruct_801F85D4 *r;
    POLY_GT3 *tri;
    POLY_GT3 *src;
    POLY_GT4 *quad;
    POLY_GT4 *qsrc;
    s16 h;

    top = D_8008EBC8.unk0;
    grid = (UnkStruct_80063E60_8 *) &D_8008EBC4[D_8008EBC8.unk0 = top - sizeof(UnkStruct_80063E60_8) / 4];
    if (cell->unk0 & 0x8000) {
        p = func_80063E60(&map->unk285F8);
        if (p != NULL) {
            p->unkD0 = cell;
            {
                s16 ox = x << 8;
                s16 oz = z << 8;

                for (i = 0; i < 25; i++) {
                    grid->unk0[i].vx = D_801019B8[i].vx + ox;
                    grid->unk0[i].vz = D_801019B8[i].vz + oz;
                }
            }
            grid->unk0[0].vy = map->unk5F8[x][z].unk6;
            grid->unk0[4].vy = map->unk5F8[x + 1][z].unk6;
            grid->unk0[12].vy = map->unk5F8[x][z].unk8;
            grid->unk0[20].vy = map->unk5F8[x][z + 1].unk6;
            h = map->unk5F8[x + 1][z + 1].unk6;
            grid->unk0[2].vy = (grid->unk0[0].vy + grid->unk0[4].vy) >> 1;
            grid->unk0[24].vy = h;
            grid->unk0[6].vy = (grid->unk0[0].vy + grid->unk0[12].vy) >> 1;
            grid->unk0[8].vy = (grid->unk0[4].vy + grid->unk0[12].vy) >> 1;
            grid->unk0[10].vy = (grid->unk0[0].vy + grid->unk0[20].vy) >> 1;
            grid->unk0[16].vy = (grid->unk0[12].vy + grid->unk0[20].vy) >> 1;
            grid->unk0[14].vy = (grid->unk0[4].vy + grid->unk0[24].vy) >> 1;
            grid->unk0[18].vy = (grid->unk0[12].vy + grid->unk0[24].vy) >> 1;
            grid->unk0[22].vy = (grid->unk0[20].vy + grid->unk0[24].vy) >> 1;
            grid->unk0[1].vy = (grid->unk0[0].vy + grid->unk0[2].vy) >> 1;
            grid->unk0[3].vy = (grid->unk0[2].vy + grid->unk0[4].vy) >> 1;
            grid->unk0[5].vy = (grid->unk0[0].vy + grid->unk0[10].vy) >> 1;
            grid->unk0[7].vy = (grid->unk0[6].vy + grid->unk0[8].vy) >> 1;
            grid->unk0[9].vy = (grid->unk0[4].vy + grid->unk0[14].vy) >> 1;
            grid->unk0[11].vy = (grid->unk0[10].vy + grid->unk0[12].vy) >> 1;
            grid->unk0[13].vy = (grid->unk0[12].vy + grid->unk0[14].vy) >> 1;
            grid->unk0[15].vy = (grid->unk0[10].vy + grid->unk0[20].vy) >> 1;
            grid->unk0[17].vy = (grid->unk0[16].vy + grid->unk0[18].vy) >> 1;
            grid->unk0[19].vy = (grid->unk0[14].vy + grid->unk0[24].vy) >> 1;
            grid->unk0[21].vy = (grid->unk0[20].vy + grid->unk0[22].vy) >> 1;
            grid->unk0[23].vy = (grid->unk0[22].vy + grid->unk0[24].vy) >> 1;
            i = 0;
            while (1) {
                if (i >= 16) {
                    break;
                }
                r = &D_801F85D4[cell->unk4];
                im = &D_801F85A4[r->unk80[D_80102118[i].unk0]];
                tri = &p->unkD4[0]->unk4[i];
                tri->tpage = im->unk20;
                if (im->unk2C == 0) {
                    tri->u0 = im->unk24[0] + ((im->unk30 * D_80102118[i].unk4[0].unk2) >> 8);
                    tri->u1 = im->unk24[0] + ((im->unk30 * D_80102118[i].unk4[1].unk2) >> 8);
                    tri->u2 = im->unk24[0] + ((im->unk30 * D_80102118[i].unk4[2].unk2) >> 8);
                } else if (im->unk30 == 0) {
                    tri->u0 = im->unk24[0] + ((im->unk2C * D_80102118[i].unk4[0].unk0) >> 8);
                    tri->u1 = im->unk24[0] + ((im->unk2C * D_80102118[i].unk4[1].unk0) >> 8);
                    tri->u2 = im->unk24[0] + ((im->unk2C * D_80102118[i].unk4[2].unk0) >> 8);
                } else {
                    tri->u0 = im->unk24[0] + ((im->unk2C * D_80102118[i].unk4[0].unk0) >> 8) + ((im->unk30 * D_80102118[i].unk4[0].unk2) >> 8);
                    tri->u1 = im->unk24[0] + ((im->unk2C * D_80102118[i].unk4[1].unk0) >> 8) + ((im->unk30 * D_80102118[i].unk4[1].unk2) >> 8);
                    tri->u2 = im->unk24[0] + ((im->unk2C * D_80102118[i].unk4[2].unk0) >> 8) + ((im->unk30 * D_80102118[i].unk4[2].unk2) >> 8);
                }
                if (im->unk2E == 0) {
                    tri->v0 = im->unk24[1] + ((im->unk32 * D_80102118[i].unk4[0].unk2) >> 8);
                    tri->v1 = im->unk24[1] + ((im->unk32 * D_80102118[i].unk4[1].unk2) >> 8);
                    tri->v2 = im->unk24[1] + ((im->unk32 * D_80102118[i].unk4[2].unk2) >> 8);
                } else if (im->unk32 == 0) {
                    tri->v0 = im->unk24[1] + ((im->unk2E * D_80102118[i].unk4[0].unk0) >> 8);
                    tri->v1 = im->unk24[1] + ((im->unk2E * D_80102118[i].unk4[1].unk0) >> 8);
                    tri->v2 = im->unk24[1] + ((im->unk2E * D_80102118[i].unk4[2].unk0) >> 8);
                } else {
                    tri->v0 = im->unk24[1] + ((im->unk2E * D_80102118[i].unk4[0].unk0) >> 8) + ((im->unk32 * D_80102118[i].unk4[0].unk2) >> 8);
                    tri->v1 = im->unk24[1] + ((im->unk2E * D_80102118[i].unk4[1].unk0) >> 8) + ((im->unk32 * D_80102118[i].unk4[1].unk2) >> 8);
                    tri->v2 = im->unk24[1] + ((im->unk2E * D_80102118[i].unk4[2].unk0) >> 8) + ((im->unk32 * D_80102118[i].unk4[2].unk2) >> 8);
                }
                i++;
            }
            i = 0;
            while (1) {
                if (i >= 8) {
                    break;
                }
                quad = &p->unkD4[0]->unk284[i];
                r = &D_801F85D4[cell->unk4];
                im = D_801F85A4;
                im += r->unk80[D_801020BC[i].unk0];
                quad->tpage = im->unk20;
                quad->u0 = im->unk24[0];
                quad->v0 = im->unk24[1];
                quad->u1 = im->unk24[2];
                quad->v1 = im->unk24[3];
                quad->u2 = im->unk24[4];
                quad->v2 = im->unk24[5];
                quad->u3 = im->unk24[6];
                quad->v3 = im->unk24[7];
                i++;
            }
            /* 25, not 16: the copy runs on over the quads, copied next
               (the port copies the 16: the quads are all copied below, and
               the host's primitives are of other sizes) */
            i = 0;
            while (1) {
#ifdef TARGET_PC
                if (i >= 16) {
#else
                if (i >= 25) {
#endif
                    break;
                }
                src = &p->unkD4[0]->unk4[i];
                tri = &p->unkD4[1]->unk4[i];
                *tri = *src;
                i++;
            }
            i = 0;
            while (1) {
                if (i >= 8) {
                    break;
                }
                qsrc = &p->unkD4[0]->unk284[i];
                quad = &p->unkD4[1]->unk284[i];
                *quad = *qsrc;
                i++;
            }
            p->unk8 = *grid;
            p->unk0 = map->unk28644[D_801F857C];
            map->unk28644[D_801F857C] = p;
        }
    }
    D_8008EBC8.unk0 = top;
}

/* makes a cell's 8 by 8 patch (when it has one, 0x8000) and puts it on the
   third list: its heights from the cell's corners and centre, halved
   between them; the images are the cell's record's unk0 */
void func_8006B0C0(UnkStruct_800D8DE8 *map, UnkStruct_800D8DE8_5F8 *cell, s16 x, s16 z) {
    s32 top;
    UnkStruct_80063F9C_8 *grid;
    UnkStruct_80063F9C *p;
    s32 i;
    UnkStruct_801F85A4 *im;
    UnkStruct_801F85D4 *r;
    POLY_GT3 *tri;
    POLY_GT3 *src;
    POLY_GT4 *quad;
    POLY_GT4 *qsrc;
    s16 h;

    top = D_8008EBC8.unk0;
    grid = (UnkStruct_80063F9C_8 *) &D_8008EBC4[D_8008EBC8.unk0 = top - sizeof(UnkStruct_80063F9C_8) / 4];
    if (cell->unk0 & 0x8000) {
        p = func_80063F9C(&map->unk285F8);
        if (p != NULL) {
            p->unk290 = cell;
            {
                s16 ox = x << 8;
                s16 oz = z << 8;

                for (i = 0; i < 81; i++) {
                    grid->unk0[i].vx = D_80101730[i].vx + ox;
                    grid->unk0[i].vz = D_80101730[i].vz + oz;
                }
            }
            grid->unk0[0].vy = map->unk5F8[x][z].unk6;
            grid->unk0[8].vy = map->unk5F8[x + 1][z].unk6;
            grid->unk0[40].vy = map->unk5F8[x][z].unk8;
            grid->unk0[72].vy = map->unk5F8[x][z + 1].unk6;
            h = map->unk5F8[x + 1][z + 1].unk6;
            grid->unk0[4].vy = (grid->unk0[0].vy + grid->unk0[8].vy) >> 1;
            grid->unk0[80].vy = h;
            grid->unk0[20].vy = (grid->unk0[0].vy + grid->unk0[40].vy) >> 1;
            grid->unk0[24].vy = (grid->unk0[40].vy + grid->unk0[8].vy) >> 1;
            grid->unk0[36].vy = (grid->unk0[0].vy + grid->unk0[72].vy) >> 1;
            grid->unk0[56].vy = (grid->unk0[72].vy + grid->unk0[40].vy) >> 1;
            grid->unk0[44].vy = (grid->unk0[8].vy + grid->unk0[80].vy) >> 1;
            grid->unk0[60].vy = (grid->unk0[40].vy + grid->unk0[80].vy) >> 1;
            grid->unk0[76].vy = (grid->unk0[72].vy + grid->unk0[80].vy) >> 1;
            grid->unk0[2].vy = (grid->unk0[0].vy + grid->unk0[4].vy) >> 1;
            grid->unk0[6].vy = (grid->unk0[4].vy + grid->unk0[8].vy) >> 1;
            grid->unk0[10].vy = (grid->unk0[0].vy + grid->unk0[20].vy) >> 1;
            grid->unk0[12].vy = (grid->unk0[20].vy + grid->unk0[4].vy) >> 1;
            grid->unk0[14].vy = (grid->unk0[4].vy + grid->unk0[24].vy) >> 1;
            grid->unk0[16].vy = (grid->unk0[24].vy + grid->unk0[8].vy) >> 1;
            grid->unk0[18].vy = (grid->unk0[0].vy + grid->unk0[36].vy) >> 1;
            grid->unk0[22].vy = (grid->unk0[20].vy + grid->unk0[24].vy) >> 1;
            grid->unk0[26].vy = (grid->unk0[8].vy + grid->unk0[44].vy) >> 1;
            grid->unk0[28].vy = (grid->unk0[36].vy + grid->unk0[20].vy) >> 1;
            grid->unk0[30].vy = (grid->unk0[20].vy + grid->unk0[40].vy) >> 1;
            grid->unk0[32].vy = (grid->unk0[40].vy + grid->unk0[24].vy) >> 1;
            grid->unk0[34].vy = (grid->unk0[24].vy + grid->unk0[44].vy) >> 1;
            grid->unk0[38].vy = (grid->unk0[36].vy + grid->unk0[40].vy) >> 1;
            grid->unk0[42].vy = (grid->unk0[40].vy + grid->unk0[44].vy) >> 1;
            grid->unk0[46].vy = (grid->unk0[36].vy + grid->unk0[56].vy) >> 1;
            grid->unk0[48].vy = (grid->unk0[56].vy + grid->unk0[40].vy) >> 1;
            grid->unk0[50].vy = (grid->unk0[40].vy + grid->unk0[60].vy) >> 1;
            grid->unk0[52].vy = (grid->unk0[60].vy + grid->unk0[44].vy) >> 1;
            grid->unk0[54].vy = (grid->unk0[36].vy + grid->unk0[72].vy) >> 1;
            grid->unk0[58].vy = (grid->unk0[56].vy + grid->unk0[60].vy) >> 1;
            grid->unk0[62].vy = (grid->unk0[44].vy + grid->unk0[80].vy) >> 1;
            grid->unk0[64].vy = (grid->unk0[72].vy + grid->unk0[56].vy) >> 1;
            grid->unk0[66].vy = (grid->unk0[56].vy + grid->unk0[76].vy) >> 1;
            grid->unk0[68].vy = (grid->unk0[76].vy + grid->unk0[60].vy) >> 1;
            grid->unk0[70].vy = (grid->unk0[60].vy + grid->unk0[80].vy) >> 1;
            grid->unk0[74].vy = (grid->unk0[72].vy + grid->unk0[76].vy) >> 1;
            grid->unk0[78].vy = (grid->unk0[76].vy + grid->unk0[80].vy) >> 1;
            grid->unk0[1].vy = (grid->unk0[0].vy + grid->unk0[2].vy) >> 1;
            grid->unk0[3].vy = (grid->unk0[2].vy + grid->unk0[4].vy) >> 1;
            grid->unk0[5].vy = (grid->unk0[4].vy + grid->unk0[6].vy) >> 1;
            grid->unk0[7].vy = (grid->unk0[6].vy + grid->unk0[8].vy) >> 1;
            grid->unk0[9].vy = (grid->unk0[0].vy + grid->unk0[18].vy) >> 1;
            grid->unk0[11].vy = (grid->unk0[10].vy + grid->unk0[12].vy) >> 1;
            grid->unk0[13].vy = (grid->unk0[12].vy + grid->unk0[14].vy) >> 1;
            grid->unk0[15].vy = (grid->unk0[14].vy + grid->unk0[16].vy) >> 1;
            grid->unk0[17].vy = (grid->unk0[8].vy + grid->unk0[26].vy) >> 1;
            grid->unk0[19].vy = (grid->unk0[18].vy + grid->unk0[20].vy) >> 1;
            grid->unk0[21].vy = (grid->unk0[20].vy + grid->unk0[22].vy) >> 1;
            grid->unk0[23].vy = (grid->unk0[22].vy + grid->unk0[24].vy) >> 1;
            grid->unk0[25].vy = (grid->unk0[24].vy + grid->unk0[26].vy) >> 1;
            grid->unk0[27].vy = (grid->unk0[18].vy + grid->unk0[36].vy) >> 1;
            grid->unk0[29].vy = (grid->unk0[28].vy + grid->unk0[30].vy) >> 1;
            grid->unk0[31].vy = (grid->unk0[30].vy + grid->unk0[32].vy) >> 1;
            grid->unk0[33].vy = (grid->unk0[32].vy + grid->unk0[34].vy) >> 1;
            grid->unk0[35].vy = (grid->unk0[26].vy + grid->unk0[44].vy) >> 1;
            grid->unk0[37].vy = (grid->unk0[36].vy + grid->unk0[38].vy) >> 1;
            grid->unk0[39].vy = (grid->unk0[38].vy + grid->unk0[40].vy) >> 1;
            grid->unk0[41].vy = (grid->unk0[40].vy + grid->unk0[42].vy) >> 1;
            grid->unk0[43].vy = (grid->unk0[42].vy + grid->unk0[44].vy) >> 1;
            grid->unk0[45].vy = (grid->unk0[36].vy + grid->unk0[54].vy) >> 1;
            grid->unk0[47].vy = (grid->unk0[46].vy + grid->unk0[48].vy) >> 1;
            grid->unk0[49].vy = (grid->unk0[48].vy + grid->unk0[50].vy) >> 1;
            grid->unk0[51].vy = (grid->unk0[50].vy + grid->unk0[52].vy) >> 1;
            grid->unk0[53].vy = (grid->unk0[44].vy + grid->unk0[62].vy) >> 1;
            grid->unk0[55].vy = (grid->unk0[54].vy + grid->unk0[56].vy) >> 1;
            grid->unk0[57].vy = (grid->unk0[56].vy + grid->unk0[58].vy) >> 1;
            grid->unk0[59].vy = (grid->unk0[58].vy + grid->unk0[60].vy) >> 1;
            grid->unk0[61].vy = (grid->unk0[60].vy + grid->unk0[62].vy) >> 1;
            grid->unk0[63].vy = (grid->unk0[54].vy + grid->unk0[72].vy) >> 1;
            grid->unk0[65].vy = (grid->unk0[64].vy + grid->unk0[66].vy) >> 1;
            grid->unk0[67].vy = (grid->unk0[66].vy + grid->unk0[68].vy) >> 1;
            grid->unk0[69].vy = (grid->unk0[68].vy + grid->unk0[70].vy) >> 1;
            grid->unk0[71].vy = (grid->unk0[62].vy + grid->unk0[80].vy) >> 1;
            grid->unk0[73].vy = (grid->unk0[72].vy + grid->unk0[74].vy) >> 1;
            grid->unk0[75].vy = (grid->unk0[74].vy + grid->unk0[76].vy) >> 1;
            grid->unk0[77].vy = (grid->unk0[76].vy + grid->unk0[78].vy) >> 1;
            grid->unk0[79].vy = (grid->unk0[78].vy + grid->unk0[80].vy) >> 1;
            i = 0;
            while (1) {
                if (i >= 32) {
                    break;
                }
                r = &D_801F85D4[cell->unk4];
                im = &D_801F85A4[r->unk0[D_80101D20[i].unk0]];
                tri = &p->unk294[0]->unk4[i];
                tri->tpage = im->unk20;
                if (im->unk2C == 0) {
                    tri->u0 = im->unk24[0] + ((im->unk30 * D_80101D20[i].unk4[0].unk2) >> 8);
                    tri->u1 = im->unk24[0] + ((im->unk30 * D_80101D20[i].unk4[1].unk2) >> 8);
                    tri->u2 = im->unk24[0] + ((im->unk30 * D_80101D20[i].unk4[2].unk2) >> 8);
                } else if (im->unk30 == 0) {
                    tri->u0 = im->unk24[0] + ((im->unk2C * D_80101D20[i].unk4[0].unk0) >> 8);
                    tri->u1 = im->unk24[0] + ((im->unk2C * D_80101D20[i].unk4[1].unk0) >> 8);
                    tri->u2 = im->unk24[0] + ((im->unk2C * D_80101D20[i].unk4[2].unk0) >> 8);
                } else {
                    tri->u0 = im->unk24[0] + ((im->unk2C * D_80101D20[i].unk4[0].unk0) >> 8) + ((im->unk30 * D_80101D20[i].unk4[0].unk2) >> 8);
                    tri->u1 = im->unk24[0] + ((im->unk2C * D_80101D20[i].unk4[1].unk0) >> 8) + ((im->unk30 * D_80101D20[i].unk4[1].unk2) >> 8);
                    tri->u2 = im->unk24[0] + ((im->unk2C * D_80101D20[i].unk4[2].unk0) >> 8) + ((im->unk30 * D_80101D20[i].unk4[2].unk2) >> 8);
                }
                if (im->unk2E == 0) {
                    tri->v0 = im->unk24[1] + ((im->unk32 * D_80101D20[i].unk4[0].unk2) >> 8);
                    tri->v1 = im->unk24[1] + ((im->unk32 * D_80101D20[i].unk4[1].unk2) >> 8);
                    tri->v2 = im->unk24[1] + ((im->unk32 * D_80101D20[i].unk4[2].unk2) >> 8);
                } else if (im->unk32 == 0) {
                    tri->v0 = im->unk24[1] + ((im->unk2E * D_80101D20[i].unk4[0].unk0) >> 8);
                    tri->v1 = im->unk24[1] + ((im->unk2E * D_80101D20[i].unk4[1].unk0) >> 8);
                    tri->v2 = im->unk24[1] + ((im->unk2E * D_80101D20[i].unk4[2].unk0) >> 8);
                } else {
                    tri->v0 = im->unk24[1] + ((im->unk2E * D_80101D20[i].unk4[0].unk0) >> 8) + ((im->unk32 * D_80101D20[i].unk4[0].unk2) >> 8);
                    tri->v1 = im->unk24[1] + ((im->unk2E * D_80101D20[i].unk4[1].unk0) >> 8) + ((im->unk32 * D_80101D20[i].unk4[1].unk2) >> 8);
                    tri->v2 = im->unk24[1] + ((im->unk2E * D_80101D20[i].unk4[2].unk0) >> 8) + ((im->unk32 * D_80101D20[i].unk4[2].unk2) >> 8);
                }
                i++;
            }
            i = 0;
            while (1) {
                if (i >= 48) {
                    break;
                }
                quad = &p->unk294[0]->unk504[i];
                r = &D_801F85D4[cell->unk4];
                im = D_801F85A4;
                im += r->unk0[D_80101B34[i].unk0];
                quad->tpage = im->unk20;
                quad->u0 = im->unk24[0];
                quad->v0 = im->unk24[1];
                quad->u1 = im->unk24[2];
                quad->v1 = im->unk24[3];
                quad->u2 = im->unk24[4];
                quad->v2 = im->unk24[5];
                quad->u3 = im->unk24[6];
                quad->v3 = im->unk24[7];
                i++;
            }
            i = 0;
            while (1) {
                if (i >= 32) {
                    break;
                }
                src = &p->unk294[0]->unk4[i];
                tri = &p->unk294[1]->unk4[i];
                *tri = *src;
                i++;
            }
            i = 0;
            while (1) {
                if (i >= 48) {
                    break;
                }
                qsrc = &p->unk294[0]->unk504[i];
                quad = &p->unk294[1]->unk504[i];
                *quad = *qsrc;
                i++;
            }
            p->unk8 = *grid;
            p->unk0 = map->unk2864C[D_801F857C];
            map->unk2864C[D_801F857C] = p;
        }
    }
    D_8008EBC8.unk0 = top;
}

void func_8006BF58(UnkStruct_800D8DE8 *map, UnkStruct_800D8DE8_5F8 *cell, s16 x, s16 z, s16 y) {
    s32 top;
    UnkStruct_80063F9C_8 *grid;
    UnkStruct_80063F9C *p;
    s32 i;
    UnkStruct_801F85A4 *im;
    UnkStruct_801F85D4 *r;
    POLY_GT3 *tri;
    POLY_GT3 *src;
    POLY_GT4 *quad;
    POLY_GT4 *qsrc;
    UnkStruct_8003E0FC *on;

    if ((cell->unk0 & 0x7000) == 0x1000) {
        top = D_8008EBC8.unk0;
        grid = (UnkStruct_80063F9C_8 *) &D_8008EBC4[D_8008EBC8.unk0 = top - sizeof(UnkStruct_80063F9C_8) / 4];
        if (cell->unk0 & 0x8000) {
            p = func_80063F9C(&map->unk285F8);
            if (p != NULL) {
                p->unk290 = cell;
                {
                    s16 ox = x << 8;
                    s16 oz = z << 8;

                    for (i = 0; i < 81; i++) {
                        grid->unk0[i].vx = D_80101730[i].vx + ox;
                        grid->unk0[i].vz = D_80101730[i].vz + oz;
                    }
                }
                for (i = 0; i < 81; i++) {
                    grid->unk0[i].vy = cell->unk10.unk1000->unk0;
                }
                on = cell->unk10.unk1000;
                if (y < on->unk0) {
                    r = &D_801F85D4[on->unk2];
                } else {
                    r = &D_801F85D4[on->unk6];
                }
                i = 0;
                while (1) {
                    if (i >= 32) {
                        break;
                    }
                    im = &D_801F85A4[r->unk0[D_80101D20[i].unk0]];
                    tri = &p->unk294[0]->unk4[i];
                    tri->tpage = im->unk20;
                    if (im->unk2C == 0) {
                        tri->u0 = im->unk24[0] + ((im->unk30 * D_80101D20[i].unk4[0].unk2) >> 8);
                        tri->u1 = im->unk24[0] + ((im->unk30 * D_80101D20[i].unk4[1].unk2) >> 8);
                        tri->u2 = im->unk24[0] + ((im->unk30 * D_80101D20[i].unk4[2].unk2) >> 8);
                    } else if (im->unk30 == 0) {
                        tri->u0 = im->unk24[0] + ((im->unk2C * D_80101D20[i].unk4[0].unk0) >> 8);
                        tri->u1 = im->unk24[0] + ((im->unk2C * D_80101D20[i].unk4[1].unk0) >> 8);
                        tri->u2 = im->unk24[0] + ((im->unk2C * D_80101D20[i].unk4[2].unk0) >> 8);
                    } else {
                        tri->u0 = im->unk24[0] + ((im->unk2C * D_80101D20[i].unk4[0].unk0) >> 8) + ((im->unk30 * D_80101D20[i].unk4[0].unk2) >> 8);
                        tri->u1 = im->unk24[0] + ((im->unk2C * D_80101D20[i].unk4[1].unk0) >> 8) + ((im->unk30 * D_80101D20[i].unk4[1].unk2) >> 8);
                        tri->u2 = im->unk24[0] + ((im->unk2C * D_80101D20[i].unk4[2].unk0) >> 8) + ((im->unk30 * D_80101D20[i].unk4[2].unk2) >> 8);
                    }
                    if (im->unk2E == 0) {
                        tri->v0 = im->unk24[1] + ((im->unk32 * D_80101D20[i].unk4[0].unk2) >> 8);
                        tri->v1 = im->unk24[1] + ((im->unk32 * D_80101D20[i].unk4[1].unk2) >> 8);
                        tri->v2 = im->unk24[1] + ((im->unk32 * D_80101D20[i].unk4[2].unk2) >> 8);
                    } else if (im->unk32 == 0) {
                        tri->v0 = im->unk24[1] + ((im->unk2E * D_80101D20[i].unk4[0].unk0) >> 8);
                        tri->v1 = im->unk24[1] + ((im->unk2E * D_80101D20[i].unk4[1].unk0) >> 8);
                        tri->v2 = im->unk24[1] + ((im->unk2E * D_80101D20[i].unk4[2].unk0) >> 8);
                    } else {
                        tri->v0 = im->unk24[1] + ((im->unk2E * D_80101D20[i].unk4[0].unk0) >> 8) + ((im->unk32 * D_80101D20[i].unk4[0].unk2) >> 8);
                        tri->v1 = im->unk24[1] + ((im->unk2E * D_80101D20[i].unk4[1].unk0) >> 8) + ((im->unk32 * D_80101D20[i].unk4[1].unk2) >> 8);
                        tri->v2 = im->unk24[1] + ((im->unk2E * D_80101D20[i].unk4[2].unk0) >> 8) + ((im->unk32 * D_80101D20[i].unk4[2].unk2) >> 8);
                    }
                    i++;
                }
                i = 0;
                while (1) {
                    if (i >= 48) {
                        break;
                    }
                    quad = &p->unk294[0]->unk504[i];
                    im = D_801F85A4;
                    im += r->unk0[D_80101B34[i].unk0];
                    quad->tpage = im->unk20;
                    quad->u0 = im->unk24[0];
                    quad->v0 = im->unk24[1];
                    quad->u1 = im->unk24[2];
                    quad->v1 = im->unk24[3];
                    quad->u2 = im->unk24[4];
                    quad->v2 = im->unk24[5];
                    quad->u3 = im->unk24[6];
                    quad->v3 = im->unk24[7];
                    i++;
                }
                i = 0;
                while (1) {
                    if (i >= 32) {
                        break;
                    }
                    src = &p->unk294[0]->unk4[i];
                    tri = &p->unk294[1]->unk4[i];
                    *tri = *src;
                    i++;
                }
                i = 0;
                while (1) {
                    if (i >= 48) {
                        break;
                    }
                    qsrc = &p->unk294[0]->unk504[i];
                    quad = &p->unk294[1]->unk504[i];
                    *quad = *qsrc;
                    i++;
                }
                p->unk8 = *grid;
                p->unk4 = y;
                p->unk0 = map->unk28664[D_801F857C];
                map->unk28664[D_801F857C] = p;
                D_8008EBC8.unk0 = top;
                return;
            }
        }
        D_8008EBC8.unk0 = top;
    }
}

/* makes a cell's 4 by 4 patch of water (when it has one, 0x8000) at its
   water's height and puts it on the water's list: the images are those of
   the water's record below or above y, the triangles' texture coordinates
   the image's corner plus its edges scaled by D_80102118's (0 or 0xFF) */
void func_8006C7B0(UnkStruct_800D8DE8 *map, UnkStruct_800D8DE8_5F8 *cell, s16 x, s16 z, s16 y) {
    s32 top;
    UnkStruct_80063E60_8 *grid;
    UnkStruct_80063E60 *p;
    s32 i;
    UnkStruct_801F85A4 *im;
    UnkStruct_801F85D4 *r;
    POLY_GT3 *tri;
    POLY_GT3 *src;
    POLY_GT4 *quad;
    POLY_GT4 *qsrc;
    UnkStruct_8003E0FC *on;

    top = D_8008EBC8.unk0;
    grid = (UnkStruct_80063E60_8 *) &D_8008EBC4[D_8008EBC8.unk0 = top - sizeof(UnkStruct_80063E60_8) / 4];
    if (cell->unk0 & 0x8000) {
        p = func_80063E60(&map->unk285F8);
        if (p != NULL) {
            p->unkD0 = cell;
            {
                s16 ox = x << 8;
                s16 oz = z << 8;

                for (i = 0; i < 25; i++) {
                    grid->unk0[i].vx = D_801019B8[i].vx + ox;
                    grid->unk0[i].vz = D_801019B8[i].vz + oz;
                }
            }
            for (i = 0; i < 25; i++) {
                grid->unk0[i].vy = cell->unk10.unk1000->unk0;
            }
            on = cell->unk10.unk1000;
            if (y < on->unk0) {
                r = &D_801F85D4[on->unk2];
            } else {
                r = &D_801F85D4[on->unk6];
            }
            i = 0;
            while (1) {
                if (i >= 16) {
                    break;
                }
                im = &D_801F85A4[r->unk80[D_80102118[i].unk0]];
                tri = &p->unkD4[0]->unk4[i];
                tri->tpage = im->unk20;
                if (im->unk2C == 0) {
                    tri->u0 = im->unk24[0] + ((im->unk30 * D_80102118[i].unk4[0].unk2) >> 8);
                    tri->u1 = im->unk24[0] + ((im->unk30 * D_80102118[i].unk4[1].unk2) >> 8);
                    tri->u2 = im->unk24[0] + ((im->unk30 * D_80102118[i].unk4[2].unk2) >> 8);
                } else if (im->unk30 == 0) {
                    tri->u0 = im->unk24[0] + ((im->unk2C * D_80102118[i].unk4[0].unk0) >> 8);
                    tri->u1 = im->unk24[0] + ((im->unk2C * D_80102118[i].unk4[1].unk0) >> 8);
                    tri->u2 = im->unk24[0] + ((im->unk2C * D_80102118[i].unk4[2].unk0) >> 8);
                } else {
                    tri->u0 = im->unk24[0] + ((im->unk2C * D_80102118[i].unk4[0].unk0) >> 8) + ((im->unk30 * D_80102118[i].unk4[0].unk2) >> 8);
                    tri->u1 = im->unk24[0] + ((im->unk2C * D_80102118[i].unk4[1].unk0) >> 8) + ((im->unk30 * D_80102118[i].unk4[1].unk2) >> 8);
                    tri->u2 = im->unk24[0] + ((im->unk2C * D_80102118[i].unk4[2].unk0) >> 8) + ((im->unk30 * D_80102118[i].unk4[2].unk2) >> 8);
                }
                if (im->unk2E == 0) {
                    tri->v0 = im->unk24[1] + ((im->unk32 * D_80102118[i].unk4[0].unk2) >> 8);
                    tri->v1 = im->unk24[1] + ((im->unk32 * D_80102118[i].unk4[1].unk2) >> 8);
                    tri->v2 = im->unk24[1] + ((im->unk32 * D_80102118[i].unk4[2].unk2) >> 8);
                } else if (im->unk32 == 0) {
                    tri->v0 = im->unk24[1] + ((im->unk2E * D_80102118[i].unk4[0].unk0) >> 8);
                    tri->v1 = im->unk24[1] + ((im->unk2E * D_80102118[i].unk4[1].unk0) >> 8);
                    tri->v2 = im->unk24[1] + ((im->unk2E * D_80102118[i].unk4[2].unk0) >> 8);
                } else {
                    tri->v0 = im->unk24[1] + ((im->unk2E * D_80102118[i].unk4[0].unk0) >> 8) + ((im->unk32 * D_80102118[i].unk4[0].unk2) >> 8);
                    tri->v1 = im->unk24[1] + ((im->unk2E * D_80102118[i].unk4[1].unk0) >> 8) + ((im->unk32 * D_80102118[i].unk4[1].unk2) >> 8);
                    tri->v2 = im->unk24[1] + ((im->unk2E * D_80102118[i].unk4[2].unk0) >> 8) + ((im->unk32 * D_80102118[i].unk4[2].unk2) >> 8);
                }
                i++;
            }
            i = 0;
            while (1) {
                if (i >= 8) {
                    break;
                }
                quad = &p->unkD4[0]->unk284[i];
                im = D_801F85A4;
                im += r->unk80[D_801020BC[i].unk0];
                quad->tpage = im->unk20;
                quad->u0 = im->unk24[0];
                quad->v0 = im->unk24[1];
                quad->u1 = im->unk24[2];
                quad->v1 = im->unk24[3];
                quad->u2 = im->unk24[4];
                quad->v2 = im->unk24[5];
                quad->u3 = im->unk24[6];
                quad->v3 = im->unk24[7];
                i++;
            }
            /* 25, not 16: the copy runs on over the quads, copied next
               (the port copies the 16: the quads are all copied below, and
               the host's primitives are of other sizes) */
            i = 0;
            while (1) {
#ifdef TARGET_PC
                if (i >= 16) {
#else
                if (i >= 25) {
#endif
                    break;
                }
                src = &p->unkD4[0]->unk4[i];
                tri = &p->unkD4[1]->unk4[i];
                *tri = *src;
                i++;
            }
            i = 0;
            while (1) {
                if (i >= 8) {
                    break;
                }
                qsrc = &p->unkD4[0]->unk284[i];
                quad = &p->unkD4[1]->unk284[i];
                *quad = *qsrc;
                i++;
            }
            p->unk8 = *grid;
            p->unk4 = y;
            p->unk0 = map->unk2865C[D_801F857C];
            map->unk2865C[D_801F857C] = p;
            D_8008EBC8.unk0 = top;
            return;
        }
    }
    D_8008EBC8.unk0 = top;
}

/* makes a cell's 2 by 2 patch of water (when it has one, 0x8000) at its
   water's height and puts it on the water's list: the images are those of
   the water's record below or above y */
void func_8006CFF8(UnkStruct_800D8DE8 *map, UnkStruct_800D8DE8_5F8 *cell, s16 x, s16 z, s16 y) {
    UnkStruct_80063D24 *p;
    s32 i;
    UnkStruct_801F85A4 *im;
    UnkStruct_801F85D4 *r;
    POLY_GT3 *tri;
    POLY_GT3 *src;
    UnkStruct_8003E0FC *on;

    if (cell->unk0 & 0x8000) {
        p = func_80063D24(&map->unk285F8);
        if (p != NULL) {
            p->unk30 = cell;
            {
                s16 ox = x << 8;
                s16 oz = z << 8;
                UnkStruct_80063D24_8 *v = p->unk8;

                for (i = 0; i < 5; i++) {
                    v[i].unk0.vx = D_80101A80[i].vx + ox;
                    v[i].unk0.vz = D_80101A80[i].vz + oz;
                }
                for (i = 0; i < 5; i++) {
                    v[i].unk0.vy = cell->unk10.unk1000->unk0;
                }
            }
            on = cell->unk10.unk1000;
            if (y < on->unk0) {
                r = &D_801F85D4[on->unk2];
            } else {
                r = &D_801F85D4[on->unk6];
            }
            i = 0;
            while (1) {
                if (i >= 4) {
                    break;
                }
                im = &D_801F85A4[(&r->unkA0)[D_80101AA8[i].unk0]];
                tri = &p->unk34[0]->unk4[i];
                tri->tpage = im->unk20;
                if (im->unk2C == 0) {
                    tri->u0 = im->unk24[0] + (im->unk30 >> D_80101AA8[i].unk4[0].unk2);
                    tri->u1 = im->unk24[0] + (im->unk30 >> D_80101AA8[i].unk4[1].unk2);
                    tri->u2 = im->unk24[0] + (im->unk30 >> D_80101AA8[i].unk4[2].unk2);
                } else if (im->unk30 == 0) {
                    tri->u0 = im->unk24[0] + (im->unk2C >> D_80101AA8[i].unk4[0].unk0);
                    tri->u1 = im->unk24[0] + (im->unk2C >> D_80101AA8[i].unk4[1].unk0);
                    tri->u2 = im->unk24[0] + (im->unk2C >> D_80101AA8[i].unk4[2].unk0);
                } else {
                    tri->u0 = im->unk24[0] + (im->unk2C >> D_80101AA8[i].unk4[0].unk0) + (im->unk30 >> D_80101AA8[i].unk4[0].unk2);
                    tri->u1 = im->unk24[0] + (im->unk2C >> D_80101AA8[i].unk4[1].unk0) + (im->unk30 >> D_80101AA8[i].unk4[1].unk2);
                    tri->u2 = im->unk24[0] + (im->unk2C >> D_80101AA8[i].unk4[2].unk0) + (im->unk30 >> D_80101AA8[i].unk4[2].unk2);
                }
                if (im->unk2E == 0) {
                    tri->v0 = im->unk24[1] + (im->unk32 >> D_80101AA8[i].unk4[0].unk2);
                    tri->v1 = im->unk24[1] + (im->unk32 >> D_80101AA8[i].unk4[1].unk2);
                    tri->v2 = im->unk24[1] + (im->unk32 >> D_80101AA8[i].unk4[2].unk2);
                } else if (im->unk32 == 0) {
                    tri->v0 = im->unk24[1] + (im->unk2E >> D_80101AA8[i].unk4[0].unk0);
                    tri->v1 = im->unk24[1] + (im->unk2E >> D_80101AA8[i].unk4[1].unk0);
                    tri->v2 = im->unk24[1] + (im->unk2E >> D_80101AA8[i].unk4[2].unk0);
                } else {
                    tri->v0 = im->unk24[1] + (im->unk2E >> D_80101AA8[i].unk4[0].unk0) + (im->unk32 >> D_80101AA8[i].unk4[0].unk2);
                    tri->v1 = im->unk24[1] + (im->unk2E >> D_80101AA8[i].unk4[1].unk0) + (im->unk32 >> D_80101AA8[i].unk4[1].unk2);
                    tri->v2 = im->unk24[1] + (im->unk2E >> D_80101AA8[i].unk4[2].unk0) + (im->unk32 >> D_80101AA8[i].unk4[2].unk2);
                }
                i++;
            }
            i = 0;
            while (1) {
                if (i >= 4) {
                    break;
                }
                src = &p->unk34[0]->unk4[i];
                tri = &p->unk34[1]->unk4[i];
                *tri = *src;
                i++;
            }
            p->unk4 = y;
            p->unk0 = map->unk28654[D_801F857C];
            map->unk28654[D_801F857C] = p;
        }
    }
}
