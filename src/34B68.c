/* 34B68 (include/34B68.h). */
#include "common.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "psyq/gte.h"
#include "game/text.h"
#include "3370.h"
#include "34B68.h"

/* The HUD's pen: where the next gauge is drawn, and its sizes. */
static s32 D_801F8A70; /* x */
static s32 D_801F8A74; /* y: the bottom of the next gauge */
static s32 D_801F8A78;
static s32 D_801F8A7C;
static s32 D_801F8A80;
static s32 D_801F8A84;
static s32 D_801F8A88; /* the gauge's height */
static u32 D_801F8A8C; /* blinks: bit 4 of D_801F8538 */

/* 53F38's light_fade and cell_light (the same code there): a light faded
   with a distance f (0-127), towards 0 when the level's unk40 says so,
   else towards 128 */
static inline void light_fade(UnkStruct_800D8DE8 *map, u16 *v, s16 f) {
    if (map->unk40 != 0) {
        *v -= (*v * f) >> 7;
    } else {
        *v += (f * (0x80 - *v)) >> 7;
    }
}

/* the light of the level's cell at (x, z): its unkA, scrolled along z with
   the frame count when the level's unk50 says so, then faded with its
   distance (unkF) */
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

/* the GTE's rotation and translation turned by m */
static inline void func_8004CD4C_apply(MATRIX *m) {
    gte_ldclmv(&m->m[0][0]);
    gte_rtir();
    gte_stclmv(&m->m[0][0]);
    gte_ldclmv(&m->m[0][1]);
    gte_rtir();
    gte_stclmv(&m->m[0][1]);
    gte_ldclmv(&m->m[0][2]);
    gte_rtir();
    gte_stclmv(&m->m[0][2]);
    gte_SetRotMatrix(m);
    gte_ldlv0(&m->t);
    gte_rtv0tr();
    gte_stlvl(&m->t);
    gte_SetTransMatrix(m);
}

/* func_8004CD4C's turns: m's rotation made one about y, x or z by a, its
   translation cleared */
static inline void func_8004CD4C_y(MATRIX *m, s16 a) {
    m->m[0][0] = m->m[2][2] = trig_cos(a);
    m->m[2][0] = trig_sin(a);
    m->m[0][2] = -m->m[2][0];
    m->m[1][0] = m->m[1][2] = m->m[0][1] = m->m[2][1] = 0;
    m->m[1][1] = 0x1000;
    m->t[0] = m->t[1] = m->t[2] = 0;
    func_8004CD4C_apply(m);
}

static inline void func_8004CD4C_x(MATRIX *m, s16 a) {
    m->m[1][1] = m->m[2][2] = trig_cos(a);
    m->m[2][1] = trig_sin(a);
    m->m[1][2] = -m->m[2][1];
    m->m[0][1] = m->m[0][2] = m->m[1][0] = m->m[2][0] = 0;
    m->m[0][0] = 0x1000;
    m->t[0] = m->t[1] = m->t[2] = 0;
    func_8004CD4C_apply(m);
}

static inline void func_8004CD4C_z(MATRIX *m, s16 a) {
    m->m[0][0] = m->m[1][1] = trig_cos(a);
    m->m[1][0] = trig_sin(a);
    m->m[0][1] = -m->m[1][0];
    m->m[0][2] = m->m[1][2] = m->m[2][0] = m->m[2][1] = 0;
    m->m[2][2] = 0x1000;
    m->t[0] = m->t[1] = m->t[2] = 0;
    func_8004CD4C_apply(m);
}

/* the GTE's translation and m's moved by v in m's frame */
static inline void func_80049128_move(MATRIX *m, VECTOR *v) {
    gte_ldlv0(v);
    gte_rtv0tr();
    gte_stlvl(&m->t);
    gte_SetTransMatrix(m);
}

void func_80044368(UnkStruct_800D8DE8 *map, s32 y) {
    SVECTOR v[4];
    s32 opz;
    s32 otz;
    UnkStruct_800D8DE8_5F8 *cell;
    POLY_G4 *p;
    u32 *ot;
    s32 i;
    s32 x;
    s32 z;
    s32 j;
    s16 h;
    u8 depth;

    for (i = 0; i < map->unk28698->unk0; i++) {
        for (z = map->unk28698->unk4[i][0]; z <= map->unk28698->unk4[i][1]; z++) {
            x = map->unk28698->unk1 + i;
            cell = &map->unk5F8[x][z];
            if ((cell->unk0 & 0x7000) == 0x2000) {
                if (D_8008E5C0.unkA4.unk14 >= D_8008E5C0.unkC8.unk14) {
                    return;
                }
                depth = cell->unk10.unk2000->unk0;
                if (y < cell->unk6 - (depth << 8)) {
                    h = cell->unk8 - (depth << 8) + 1;
                    for (j = 0; j < 4; j++) {
                        v[j].vx = D_801029F0[j].vx + (x << 8);
                        v[j].vy = h;
                        v[j].vz = D_801029F0[j].vz + (z << 8);
                    }
                    gte_ldv3(&v[0], &v[1], &v[2]);
                    gte_rtpt();
                    gte_nclip();
                    gte_stopz(&opz);
                    if (opz > 0) {
                        gte_avsz3();
                        gte_stotz(&otz);
                        if (otz > 0 && otz < 0x800) {
                            p = D_8008E5C0.unkA4.unk14;
                            gte_stsxy3_g4(p);
                            gte_ldv0(&v[3]);
                            gte_rtps();
                            gte_stsxy(&p->x3);
                            setRGB0(p, 0, 0, 0);
                            setRGB1(p, 0, 0, 0);
                            setRGB2(p, 0x20, 0x20, 0x20);
                            setRGB3(p, 0x20, 0x20, 0x20);
                            ot = D_8008E5C0.unk0 + otz;
                            addPrim(ot, p);
                            D_8008E5C0.unkA4.unk14++;
                        }
                    }
                }
            }
        }
    }
}

/* Unused (nothing calls it): the layers on the cells of kind 0x2000 in the
   rows in view (the level's unk28698), each side of a cell facing the
   camera (at x, z, in cells, and height y) drawn as rows of D_80102978's
   faces, the farther and the higher the coarser; func_80044F7C does the
   same for kinds 0x1000 and 0x3000. */
void func_80044630(UnkStruct_800D8DE8 *map, s32 x, s32 z, s32 y) {
    UnkStruct_80044630 *w;
    s32 top;
    s32 j;

    top = D_8008EBC8.unk0;
    w = (UnkStruct_80044630 *) &D_8008EBC4[D_8008EBC8.unk0 = top - 0x25];
    w->unk74 = (SVECTOR *) &D_8008EBC4[D_8008EBC8.unk0 = top - 0x49];
    w->unk7C = map->unk28698->unk0;
    w->unk18 = y;
    w->unk20 = x;
    w->unk1C = z;
    w->unk38 = D_8008E5C0.unk0;
    w->unk3C = D_8008E5C0.unkA4.unk4;
    SetSemiTrans(w->unk3C, 0);
    w->unk0 = 0;
    while (1) {
        if (w->unk0 >= w->unk7C) {
            break;
        }
        w->unk7E = map->unk28698->unk4[w->unk0][1];
        w->unk4 = map->unk28698->unk1 + w->unk0;
        w->unk8 = map->unk28698->unk4[w->unk0][0];
        while (1) {
            if (w->unk8 > w->unk7E) {
                break;
            }
            w->unk44 = &map->unk5F8[w->unk4][w->unk8];
            if ((w->unk44->unk0 & 0x7000) != 0x2000) {
                goto next_cell;
            }
            if (w->unk3C + 166 >= D_8008E5C0.unkC8.unk4) {
                goto end;
            }
            w->unk14 = w->unk44->unkE;
            w->unk50 = w->unk44->unk10.unk53F38->unk4;
            w->unk8C = w->unk4 << 8;
            w->unk8E = w->unk44->unk8;
            w->unk90 = w->unk8 << 8;
            for (j = 0; j < 5; j++) {
                w->unk80 = w->unk8E - (j + 1) * 0x100 - (w->unk18 - 0x80);
                if ((s16) w->unk80 < 0) {
                    w->unk80 = -w->unk80;
                }
                w->unk86 = (w->unk44->unkB >> 2) + ((s16) w->unk80 >> 8);
                w->unk54 = D_80102978;
                w->unkC = 0;
                while (1) {
                    if (w->unk86 <= w->unk54->unk0) {
                        w->unk58[j] = w->unk54;
                        break;
                    }
                    w->unk54++;
                    w->unkC++;
                    if (w->unkC >= 3) {
                        break;
                    }
                }
            }
            w->unk7A = w->unk44->unk10.unk53F38->unk0;
            w->unk82 = w->unk44->unk0;
            if (w->unk8 >= w->unk1C) {
                w->unk82 &= ~2;
            }
            if (w->unk8 <= w->unk1C) {
                w->unk82 &= ~1;
            }
            if (w->unk4 >= w->unk20) {
                w->unk82 &= ~8;
            }
            if (w->unk4 <= w->unk20) {
                w->unk82 &= ~4;
            }
            w->unk10 = 0;
            while (1) {
                if (w->unk10 >= 4) {
                    break;
                }
                if (!(w->unk82 & D_801F889C[w->unk10])) {
                    goto next_side;
                }
                w->unk78 = map->unk58[w->unk10];
                light_fade(map, &w->unk78, w->unk44->unkF);
                for (w->unk8A = 0; w->unk8A < w->unk7A; w->unk8A++) {
                    w->unk24 = w->unk50[w->unk8A].unk0[w->unk10];
                    if (w->unk24 < 0) {
                        continue;
                    }
                    w->unk70 = &D_801F85D4[w->unk24];
                    w->unk54 = w->unk58[w->unk8A];
                    w->unk48 = w->unk54->unk10[w->unk10];
                    w->unk4C = w->unk54->unk8;
                    if (w->unk54->unk2 == 8) {
                        w->unk40 = w->unk70->unk0;
                    } else {
                        w->unk40 = w->unk54->unk2 == 4 ? w->unk70->unk80 : &w->unk70->unkA0;
                    }
                    w->unk84 = -(w->unk8A << 8) + 1;
                    for (w->unk88 = 0; w->unk88 < w->unk54->unk4;) {
                        for (j = 0; j < w->unk54->unkC; j++) {
                            w->unk74[j].vx = w->unk48[j].vx + w->unk8C;
                            w->unk74[j].vy = w->unk84 + (w->unk48[j].vy + w->unk8E);
                            w->unk74[j].vz = w->unk48[j].vz + w->unk90;
                        }
                        for (j = 0; j < w->unk54->unk2; j++) {
                            gte_ldv3(&w->unk74[w->unk4C[j].unk2[0]], &w->unk74[w->unk4C[j].unk2[1]],
                                     &w->unk74[w->unk4C[j].unk2[3]]);
                            gte_rtpt();
                            w->unk6C = &D_801F85A4[w->unk40[j]];
                            w->unk3C->u0 = w->unk6C->unk24[0];
                            gte_nclip();
                            gte_stopz(&w->unk28);
                            if (w->unk28 <= 0) {
                                continue;
                            }
                            gte_avsz3();
                            gte_stotz(&w->unk34);
                            if (w->unk34 <= 0 || w->unk34 >= 0x800) {
                                continue;
                            }
                            gte_stsxy3_gt4(w->unk3C);
                            gte_ldv0(&w->unk74[w->unk4C[j].unk2[2]]);
                            gte_rtps();
                            w->unk3C->clut = w->unk6C->unk0[w->unk14];
                            w->unk3C->tpage = w->unk6C->unk20;
                            w->unk3C->u1 = w->unk6C->unk24[2];
                            w->unk3C->v1 = w->unk6C->unk24[3];
                            w->unk3C->v0 = w->unk6C->unk24[1];
                            w->unk3C->u2 = w->unk6C->unk24[4];
                            w->unk3C->v2 = w->unk6C->unk24[5];
                            w->unk3C->u3 = w->unk6C->unk24[6];
                            w->unk3C->v3 = w->unk6C->unk24[7];
                            gte_stsxy(&w->unk3C->x3);
                            w->unk3C->r0 = w->unk3C->g0 = w->unk3C->b0 = w->unk78;
                            w->unk3C->r1 = w->unk3C->g1 = w->unk3C->b1 = w->unk78;
                            w->unk3C->r2 = w->unk3C->g2 = w->unk3C->b2 = w->unk78;
                            w->unk3C->r3 = w->unk3C->g3 = w->unk3C->b3 = w->unk78;
                            addPrim(w->unk38 + w->unk34, w->unk3C);
                            w->unk3C++;
                        }
                        w->unk88++;
                        w->unk40 += w->unk54->unk2;
                        w->unk84 += w->unk54->unk6;
                    }
                }
            next_side:
                w->unk10++;
            }
        next_cell:
            w->unk8++;
        }
        w->unk0++;
    }
end:
    D_8008E5C0.unkA4.unk4 = w->unk3C;
    D_8008EBC8.unk0 = top;
}

/* The things on the cells of kinds 0x1000 and 0x3000 in the rows in view
   (the level's unk28698): each drawn as rows of D_80102978's faces over
   one of their sides (unk24), the farther the coarser, the ends of the
   side raised by the thing's top (0x1000) or the heights of the two cells
   beside it (0x3000, D_80102A10).  Its rows are halved (unk2C) or
   quartered; when that leaves none, one row is drawn with its points'
   heights halved or quartered.  The camera is at x, z (cells), y. */
void func_80044F7C(UnkStruct_800D8DE8 *map, s32 x, s32 z, s32 y) {
    UnkStruct_80044F7C *w;
    s32 top;
    s32 kind;
    s32 j;

    top = D_8008EBC8.unk0;
    w = (UnkStruct_80044F7C *) &D_8008EBC4[D_8008EBC8.unk0 = top - 0x27];
    w->unk78 = (SVECTOR *) &D_8008EBC4[D_8008EBC8.unk0 = top - 0x4B];
    w->unk82 = map->unk28698->unk0;
    w->unk18 = y;
    w->unk20 = x;
    w->unk1C = z;
    w->unk40 = D_8008E5C0.unk0;
    w->unk44 = D_8008E5C0.unkA4.unk4;
    SetSemiTrans(w->unk44, 0);
    w->unk0 = 0;
    while (1) {
        if (w->unk0 >= w->unk82) {
            break;
        }
        w->unk84 = map->unk28698->unk4[w->unk0][1];
        w->unk4 = map->unk28698->unk1 + w->unk0;
        w->unk8 = map->unk28698->unk4[w->unk0][0];
        while (1) {
            if (w->unk8 > w->unk84) {
                break;
            }
            w->unk4C = &map->unk5F8[w->unk4][w->unk8];
            kind = w->unk4C->unk0 & 0x7000;
            if (kind == 0x1000) {
                w->unk7C = w->unk4C->unk10.unk1000;
                if (w->unk7C->unk4 < 0) {
                    goto next_cell;
                }
                w->unk24 = w->unk7C->unk8;
                w->unk28 = w->unk7C->unk4;
                w->unk2C = 0;
                w->unk98 = w->unk9A = w->unk7C->unk0;
            } else if (kind == 0x3000) {
                w->unk24 = w->unk4C->unk10.unk3000->unk2;
                w->unk28 = w->unk4C->unk10.unk3000->unk0;
                w->unk2C = w->unk4C->unk10.unk3000->unk3 & 1;
                if (w->unk24 >= 6) {
                    goto next_cell;
                }
                w->unk98 = map->unk5F8[w->unk4 + D_80102A10[w->unk24].unk0][w->unk8 + D_80102A10[w->unk24].unk4].unk6;
                w->unk9A = map->unk5F8[w->unk4 + D_80102A10[w->unk24].unk8][w->unk8 + D_80102A10[w->unk24].unkC].unk6;
            } else {
                goto next_cell;
            }
            if (w->unk44 + 166 >= D_8008E5C0.unkC8.unk4) {
                goto end;
            }
            w->unk14 = w->unk4C->unkE;
            w->unk92 = w->unk4 << 8;
            w->unk94 = w->unk4C->unk8;
            w->unk96 = w->unk8 << 8;
            w->unk8A = w->unk4C->unkB >> 2;
            w->unk58 = D_80102978;
            w->unkC = 0;
            while (1) {
                if (w->unk8A <= w->unk58->unk0) {
                    break;
                }
                w->unk58++;
                w->unkC++;
                if (w->unkC >= 3) {
                    break;
                }
            }
            w->unk80 = map->unk64[w->unk24];
            light_fade(map, &w->unk80, w->unk4C->unkF);
            w->unk74 = &D_801F85D4[w->unk28];
            w->unk50 = w->unk58->unk10[w->unk24];
            w->unk54 = w->unk58->unk8;
            if (w->unk58->unk2 == 8) {
                w->unk48 = w->unk74->unk0;
            } else {
                w->unk48 = w->unk58->unk2 == 4 ? w->unk74->unk80 : &w->unk74->unkA0;
            }
            w->unk88 = 1;
            if (w->unk2C == 1) {
                w->unk8E = w->unk58->unk4 >> 1;
                if (w->unk8E == 0) {
                    for (j = 0; j < w->unk58->unkC; j++) {
                        w->unk78[j].vx = w->unk50[j].vx + w->unk92;
                        w->unk78[j].vy = w->unk88 + (w->unk50[j].vy >> 1);
                        w->unk78[j].vz = w->unk50[j].vz + w->unk96;
                    }
                    w->unk8C = 0;
                    goto first;
                }
            } else {
                w->unk8E = w->unk58->unk4 >> 2;
                if (w->unk8E == 0) {
                    for (j = 0; j < w->unk58->unkC; j++) {
                        w->unk78[j].vx = w->unk50[j].vx + w->unk92;
                        w->unk78[j].vy = w->unk88 + (w->unk50[j].vy >> 2);
                        w->unk78[j].vz = w->unk50[j].vz + w->unk96;
                    }
                    w->unk8C = 0;
                    goto first;
                }
            }
            for (w->unk8C = 0; w->unk8C < w->unk8E;) {
                for (j = 0; j < w->unk58->unkC; j++) {
                    w->unk78[j].vx = w->unk50[j].vx + w->unk92;
                    w->unk78[j].vy = w->unk50[j].vy + w->unk88;
                    w->unk78[j].vz = w->unk50[j].vz + w->unk96;
                }
            first:
                if (w->unk58->unkC == 4) {
                    w->unk78[0].vy += w->unk98;
                    w->unk78[1].vy += w->unk9A;
                    w->unk78[2].vy += w->unk98;
                    w->unk78[3].vy += w->unk9A;
                } else if (w->unk58->unkC == 10) {
                    w->unk78[0].vy += w->unk98;
                    w->unk78[4].vy += w->unk9A;
                    w->unk78[5].vy += w->unk98;
                    w->unk78[9].vy += w->unk9A;
                    w->unk78[2].vy = (w->unk78[0].vy + w->unk78[4].vy) >> 1;
                    w->unk78[7].vy = (w->unk78[5].vy + w->unk78[9].vy) >> 1;
                    w->unk78[1].vy = (w->unk78[0].vy + w->unk78[2].vy) >> 1;
                    w->unk78[3].vy = (w->unk78[2].vy + w->unk78[4].vy) >> 1;
                    w->unk78[6].vy = (w->unk78[5].vy + w->unk78[7].vy) >> 1;
                    w->unk78[8].vy = (w->unk78[7].vy + w->unk78[9].vy) >> 1;
                } else {
                    w->unk78[0].vy += w->unk98;
                    w->unk78[8].vy += w->unk9A;
                    w->unk78[9].vy += w->unk98;
                    w->unk78[17].vy += w->unk9A;
                    w->unk78[4].vy = (w->unk78[0].vy + w->unk78[8].vy) >> 1;
                    w->unk78[13].vy = (w->unk78[9].vy + w->unk78[17].vy) >> 1;
                    w->unk78[2].vy = (w->unk78[0].vy + w->unk78[4].vy) >> 1;
                    w->unk78[6].vy = (w->unk78[4].vy + w->unk78[8].vy) >> 1;
                    w->unk78[11].vy = (w->unk78[9].vy + w->unk78[13].vy) >> 1;
                    w->unk78[15].vy = (w->unk78[13].vy + w->unk78[17].vy) >> 1;
                    w->unk78[1].vy = (w->unk78[0].vy + w->unk78[2].vy) >> 1;
                    w->unk78[3].vy = (w->unk78[2].vy + w->unk78[4].vy) >> 1;
                    w->unk78[5].vy = (w->unk78[4].vy + w->unk78[6].vy) >> 1;
                    w->unk78[7].vy = (w->unk78[6].vy + w->unk78[8].vy) >> 1;
                    w->unk78[10].vy = (w->unk78[9].vy + w->unk78[11].vy) >> 1;
                    w->unk78[12].vy = (w->unk78[11].vy + w->unk78[13].vy) >> 1;
                    w->unk78[14].vy = (w->unk78[13].vy + w->unk78[15].vy) >> 1;
                    w->unk78[16].vy = (w->unk78[15].vy + w->unk78[17].vy) >> 1;
                }
                for (j = 0; j < w->unk58->unk2; j++) {
                    gte_ldv3(&w->unk78[w->unk54[j].unk2[0]], &w->unk78[w->unk54[j].unk2[1]],
                             &w->unk78[w->unk54[j].unk2[3]]);
                    gte_rtpt();
                    w->unk70 = &D_801F85A4[w->unk48[j]];
                    w->unk44->u0 = w->unk70->unk24[0];
                    gte_avsz3();
                    gte_stotz(&w->unk3C);
                    if (w->unk3C <= 0 || w->unk3C >= 0x800) {
                        continue;
                    }
                    gte_stsxy3_gt4(w->unk44);
                    gte_ldv0(&w->unk78[w->unk54[j].unk2[2]]);
                    gte_rtps();
                    w->unk44->clut = w->unk70->unk0[w->unk14];
                    w->unk44->tpage = w->unk70->unk20;
                    w->unk44->u1 = w->unk70->unk24[2];
                    w->unk44->v1 = w->unk70->unk24[3];
                    w->unk44->v0 = w->unk70->unk24[1];
                    w->unk44->u2 = w->unk70->unk24[4];
                    w->unk44->v2 = w->unk70->unk24[5];
                    w->unk44->u3 = w->unk70->unk24[6];
                    w->unk44->v3 = w->unk70->unk24[7];
                    gte_stsxy(&w->unk44->x3);
                    w->unk44->r0 = w->unk44->g0 = w->unk44->b0 = w->unk80;
                    w->unk44->r1 = w->unk44->g1 = w->unk44->b1 = w->unk80;
                    w->unk44->r2 = w->unk44->g2 = w->unk44->b2 = w->unk80;
                    w->unk44->r3 = w->unk44->g3 = w->unk44->b3 = w->unk80;
                    addPrim(w->unk40 + w->unk3C, w->unk44);
                    w->unk44++;
                }
                w->unk8C++;
                w->unk48 += w->unk58->unk2;
                w->unk88 += w->unk58->unk6;
            }
        next_cell:
            w->unk8++;
        }
        w->unk0++;
    }
end:
    D_8008E5C0.unkA4.unk4 = w->unk44;
    D_8008EBC8.unk0 = top;
}

#ifdef NON_MATCHING
/* 12 differing words (us 12, eu 12): the triangles' primitive pointer loaded after their face, not before */
/* The sky's dome (the level's unk2868C..unk28694), around the camera: its
   faces textured with the level's image (unk24, loaded into VRAM first)
   or, without one, Gouraud-shaded. */
void func_80045D74(UnkStruct_800D8DE8 *map, s16 arg1, UnkStruct_80043310 *cam) {
    s32 sxy;
    s32 p;
    s32 flag;
    RECT rect;
    MATRIX m;
    SVECTOR v;
    UnkStruct_80045D74 *f;
    UnkStruct_801F85A4 *img;
    s32 i;

    if (map->unk24 >= 0) {
        LoadClut(D_80102A70, (u16) map->unk26, (u16) map->unk28);
        rect = map->unk2C;
        rect.w /= 4;
        LoadImage(&rect, map->unk34);
        img = &D_801F85A4[map->unk24];
    }
    v.vx = 0;
    v.vy = -cam->unk8.vy;
    v.vz = 0;
    gte_ldv0(&v);
    gte_rtv0();
    gte_stlvnl(&m.t);
    gte_SetTransMatrix(&m);
    i = 0;
    if (map->unk24 >= 0) {
        if (D_8008E5C0.unkA4.unk4 + map->unk28686 < D_8008E5C0.unkC8.unk4) {
            while (1) {
                if (i >= map->unk28686) {
                    break;
                }
                f = &map->unk28690[i];
                if (RotAverageNclip4(&map->unk2868C[f->unk0[0]], &map->unk2868C[f->unk0[1]],
                                     &map->unk2868C[f->unk0[2]], &map->unk2868C[f->unk0[3]],
                                     (s32 *) &D_8008E5C0.unkA4.unk4->x0, (s32 *) &D_8008E5C0.unkA4.unk4->x1,
                                     (s32 *) &D_8008E5C0.unkA4.unk4->x2, (s32 *) &D_8008E5C0.unkA4.unk4->x3, &sxy, &p,
                                     &flag) > 0) {
                    D_8008E5C0.unkA4.unk4->clut = img->unk0[0];
                    D_8008E5C0.unkA4.unk4->tpage = img->unk20;
                    SetSemiTrans(D_8008E5C0.unkA4.unk4, 0);
                    D_8008E5C0.unkA4.unk4->u0 = img->unk24[4];
                    D_8008E5C0.unkA4.unk4->v0 = img->unk24[5];
                    D_8008E5C0.unkA4.unk4->u1 = img->unk24[6];
                    D_8008E5C0.unkA4.unk4->v1 = img->unk24[7];
                    D_8008E5C0.unkA4.unk4->u2 = img->unk24[0];
                    D_8008E5C0.unkA4.unk4->v2 = img->unk24[1];
                    D_8008E5C0.unkA4.unk4->u3 = img->unk24[2];
                    D_8008E5C0.unkA4.unk4->v3 = img->unk24[3];
                    D_8008E5C0.unkA4.unk4->r0 = f->unk8[0][0];
                    D_8008E5C0.unkA4.unk4->g0 = f->unk8[0][1];
                    D_8008E5C0.unkA4.unk4->b0 = f->unk8[0][2];
                    D_8008E5C0.unkA4.unk4->r1 = f->unk8[1][0];
                    D_8008E5C0.unkA4.unk4->g1 = f->unk8[1][1];
                    D_8008E5C0.unkA4.unk4->b1 = f->unk8[1][2];
                    D_8008E5C0.unkA4.unk4->r2 = f->unk8[2][0];
                    D_8008E5C0.unkA4.unk4->g2 = f->unk8[2][1];
                    D_8008E5C0.unkA4.unk4->b2 = f->unk8[2][2];
                    D_8008E5C0.unkA4.unk4->r3 = f->unk8[3][0];
                    D_8008E5C0.unkA4.unk4->g3 = f->unk8[3][1];
                    D_8008E5C0.unkA4.unk4->b3 = f->unk8[3][2];
                    if (D_8008E5C0.unkA4.unk4 < D_8008E5C0.unkC8.unk4) {
                        AddPrim(D_8008E5C0.unk4, D_8008E5C0.unkA4.unk4++);
                    }
                }
                i++;
            }
            i = 0;
            if (D_8008E5C0.unkA4.unk0 + map->unk28688 < D_8008E5C0.unkC8.unk0) {
                while (1) {
                    if (i >= map->unk28688) {
                        break;
                    }
                    f = &map->unk28694[i];
                    if (RotAverageNclip3(&map->unk2868C[f->unk0[0]], &map->unk2868C[f->unk0[1]],
                                         &map->unk2868C[f->unk0[2]], (s32 *) &D_8008E5C0.unkA4.unk0->x0,
                                         (s32 *) &D_8008E5C0.unkA4.unk0->x1, (s32 *) &D_8008E5C0.unkA4.unk0->x2, &sxy,
                                         &p, &flag) > 0) {
                        D_8008E5C0.unkA4.unk0->clut = img->unk0[0];
                        D_8008E5C0.unkA4.unk0->tpage = img->unk20;
                        SetSemiTrans(D_8008E5C0.unkA4.unk0, 0);
                        D_8008E5C0.unkA4.unk0->u0 = img->unk24[6];
                        D_8008E5C0.unkA4.unk0->v0 = img->unk24[7];
                        D_8008E5C0.unkA4.unk0->u1 = img->unk24[0];
                        D_8008E5C0.unkA4.unk0->v1 = img->unk24[1];
                        D_8008E5C0.unkA4.unk0->u2 = img->unk24[2];
                        D_8008E5C0.unkA4.unk0->v2 = img->unk24[3];
                        D_8008E5C0.unkA4.unk0->r0 = f->unk8[0][0];
                        D_8008E5C0.unkA4.unk0->g0 = f->unk8[0][1];
                        D_8008E5C0.unkA4.unk0->b0 = f->unk8[0][2];
                        D_8008E5C0.unkA4.unk0->r1 = f->unk8[1][0];
                        D_8008E5C0.unkA4.unk0->g1 = f->unk8[1][1];
                        D_8008E5C0.unkA4.unk0->b1 = f->unk8[1][2];
                        D_8008E5C0.unkA4.unk0->r2 = f->unk8[2][0];
                        D_8008E5C0.unkA4.unk0->g2 = f->unk8[2][1];
                        D_8008E5C0.unkA4.unk0->b2 = f->unk8[2][2];
                        if (D_8008E5C0.unkA4.unk0 < D_8008E5C0.unkC8.unk0) {
                            AddPrim(D_8008E5C0.unk4, D_8008E5C0.unkA4.unk0++);
                        }
                    }
                    i++;
                }
            }
        }
    } else {
        i = 0;
        while (1) {
            if (i >= map->unk28686) {
                break;
            }
            f = &map->unk28690[i];
            if (RotAverageNclip4(&map->unk2868C[f->unk0[0]], &map->unk2868C[f->unk0[1]], &map->unk2868C[f->unk0[2]],
                                 &map->unk2868C[f->unk0[3]], (s32 *) &D_8008E5C0.unkA4.unk14->x0,
                                 (s32 *) &D_8008E5C0.unkA4.unk14->x1, (s32 *) &D_8008E5C0.unkA4.unk14->x2,
                                 (s32 *) &D_8008E5C0.unkA4.unk14->x3, &sxy, &p, &flag) > 0) {
                SetSemiTrans(D_8008E5C0.unkA4.unk14, 0);
                D_8008E5C0.unkA4.unk14->r0 = f->unk8[0][0];
                D_8008E5C0.unkA4.unk14->g0 = f->unk8[0][1];
                D_8008E5C0.unkA4.unk14->b0 = f->unk8[0][2];
                D_8008E5C0.unkA4.unk14->r1 = f->unk8[1][0];
                D_8008E5C0.unkA4.unk14->g1 = f->unk8[1][1];
                D_8008E5C0.unkA4.unk14->b1 = f->unk8[1][2];
                D_8008E5C0.unkA4.unk14->r2 = f->unk8[2][0];
                D_8008E5C0.unkA4.unk14->g2 = f->unk8[2][1];
                D_8008E5C0.unkA4.unk14->b2 = f->unk8[2][2];
                D_8008E5C0.unkA4.unk14->r3 = f->unk8[3][0];
                D_8008E5C0.unkA4.unk14->g3 = f->unk8[3][1];
                D_8008E5C0.unkA4.unk14->b3 = f->unk8[3][2];
                if (D_8008E5C0.unkA4.unk14 < D_8008E5C0.unkC8.unk14) {
                    AddPrim(D_8008E5C0.unk4, D_8008E5C0.unkA4.unk14++);
                }
            }
            i++;
        }
        i = 0;
        while (1) {
            if (i >= map->unk28688) {
                break;
            }
            f = &map->unk28694[i];
            if (RotAverageNclip3(&map->unk2868C[f->unk0[0]], &map->unk2868C[f->unk0[1]], &map->unk2868C[f->unk0[2]],
                                 (s32 *) &D_8008E5C0.unkA4.unk10->x0, (s32 *) &D_8008E5C0.unkA4.unk10->x1,
                                 (s32 *) &D_8008E5C0.unkA4.unk10->x2, &sxy, &p, &flag) > 0) {
                SetSemiTrans(D_8008E5C0.unkA4.unk10, 0);
                D_8008E5C0.unkA4.unk10->r0 = f->unk8[0][0];
                D_8008E5C0.unkA4.unk10->g0 = f->unk8[0][1];
                D_8008E5C0.unkA4.unk10->b0 = f->unk8[0][2];
                D_8008E5C0.unkA4.unk10->r1 = f->unk8[1][0];
                D_8008E5C0.unkA4.unk10->g1 = f->unk8[1][1];
                D_8008E5C0.unkA4.unk10->b1 = f->unk8[1][2];
                D_8008E5C0.unkA4.unk10->r2 = f->unk8[2][0];
                D_8008E5C0.unkA4.unk10->g2 = f->unk8[2][1];
                D_8008E5C0.unkA4.unk10->b2 = f->unk8[2][2];
                if (D_8008E5C0.unkA4.unk10 < D_8008E5C0.unkC8.unk10) {
                    AddPrim(D_8008E5C0.unk4, D_8008E5C0.unkA4.unk10++);
                }
            }
            i++;
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/34B68", func_80045D74);
#endif

/* The sky: a quarter of its ring of columns, around the way the camera
   looks, each a band of plain colour over an image. */
void func_800467B8(UnkStruct_800D8DE8 *map, s16 arg1, UnkStruct_80043310 *cam) {
    MATRIX m;
    SVECTOR v;
    s32 sxy;
    s32 p;
    s32 flag;
    UnkStruct_800467B8 *a;
    UnkStruct_800467B8 *b;
    UnkStruct_801F85A4 *img;
    s32 i;
    s32 k;
    s32 n;
    s32 mask;
    s32 count;

    v.vx = 0;
    v.vy = -cam->unk8.vy;
    v.vz = 0;
    gte_ldv0(&v);
    gte_rtv0();
    gte_stlvnl(&m.t);
    gte_SetTransMatrix(&m);
    n = map->unk2867C;
    mask = n - 1;
    count = n >> 2;
    k = ((cam->unk0.vy * n) >> 12) - (n >> 3);
    i = 0;
    while (1) {
        if (i >= count) {
            break;
        }
        a = &map->unk28680[(k + 1) & mask];
        b = &map->unk28680[k & mask];
        if (RotAverageNclip4(&a->unk8, &b->unk8, &a->unk0, &b->unk0, (s32 *) &D_8008E5C0.unkA4.unk1C->x0,
                             (s32 *) &D_8008E5C0.unkA4.unk1C->x1, (s32 *) &D_8008E5C0.unkA4.unk1C->x2,
                             (s32 *) &D_8008E5C0.unkA4.unk1C->x3, &sxy, &p, &flag) > 0) {
            SetSemiTrans(D_8008E5C0.unkA4.unk1C, 0);
            D_8008E5C0.unkA4.unk1C->r0 = map->unk3C.r & 0xF8;
            D_8008E5C0.unkA4.unk1C->g0 = map->unk3C.g & 0xF8;
            D_8008E5C0.unkA4.unk1C->b0 = map->unk3C.b & 0xF8;
            if (D_8008E5C0.unkA4.unk1C < D_8008E5C0.unkC8.unk1C) {
                AddPrim(D_8008E5C0.unk4, D_8008E5C0.unkA4.unk1C++);
            }
        }
        if (RotAverageNclip4(&a->unk10, &b->unk10, &a->unk8, &b->unk8, (s32 *) &D_8008E5C0.unkA4.unkC->x0,
                             (s32 *) &D_8008E5C0.unkA4.unkC->x1, (s32 *) &D_8008E5C0.unkA4.unkC->x2,
                             (s32 *) &D_8008E5C0.unkA4.unkC->x3, &sxy, &p, &flag) > 0) {
            img = &D_801F85A4[b->unk1A];
            D_8008E5C0.unkA4.unkC->clut = img->unk0[0];
            D_8008E5C0.unkA4.unkC->tpage = img->unk20;
            SetSemiTrans(D_8008E5C0.unkA4.unkC, 0);
            D_8008E5C0.unkA4.unkC->u0 = img->unk24[2];
            D_8008E5C0.unkA4.unkC->v0 = img->unk24[3];
            D_8008E5C0.unkA4.unkC->u1 = img->unk24[0];
            D_8008E5C0.unkA4.unkC->v1 = img->unk24[1];
            D_8008E5C0.unkA4.unkC->u2 = img->unk24[6];
            D_8008E5C0.unkA4.unkC->v2 = img->unk24[7];
            D_8008E5C0.unkA4.unkC->u3 = img->unk24[4];
            D_8008E5C0.unkA4.unkC->v3 = img->unk24[5];
            D_8008E5C0.unkA4.unkC->r0 = D_8008E5C0.unkA4.unkC->g0 = D_8008E5C0.unkA4.unkC->b0 = 0x80;
            if (D_8008E5C0.unkA4.unkC < D_8008E5C0.unkC8.unkC) {
                AddPrim(D_8008E5C0.unk4, D_8008E5C0.unkA4.unkC++);
            }
        }
        i++;
        k++;
    }
}

/* A part of a model (UnkStruct_8003D178) in Gouraud-shaded primitives, all
   its corners as bright as bright, with images from imgs and their CLUT
   clut. */
void func_80046B68(UnkStruct_8003D178 *model, s32 clut, u16 bright, UnkStruct_801F85A4 *imgs) {
    s32 flip;
    s32 otz;
    UnkStruct_8003D178_1C *q;
    UnkStruct_8003D178_20 *t;
    UnkStruct_801F85A4 *img;
    POLY_GT4 *p;
    POLY_GT3 *p3;
    u32 *ot;
    s32 i;
    s32 j;

    if (D_8008E5C0.unkA4.unk4 + model->unk12 >= D_8008E5C0.unkC8.unk4) {
        return;
    }
    j = 0;
    while (1) {
        if (j >= model->unk12) {
            break;
        }
        q = &model->unk1C[j];
        gte_ldv3(&model->unk18[q->unk2[0]], &model->unk18[q->unk2[1]], &model->unk18[q->unk2[3]]);
        gte_rtpt();
        img = &imgs[q->unk0];
        gte_nclip();
        gte_stopz(&flip);
        if (flip <= 0) {
            goto next0;
        }
        gte_avsz3();
        gte_stotz(&otz);
        if (otz <= 0 || otz >= 0x800) {
            goto next0;
        }
        p = D_8008E5C0.unkA4.unk4;
        SetSemiTrans(p, 0);
        gte_stsxy3_gt4(p);
        gte_ldv0(&model->unk18[q->unk2[2]]);
        gte_rtps();
        gte_stsxy(&p->x3);
        p->clut = img->unk0[clut];
        p->tpage = img->unk20;
        p->u0 = img->unk24[0] + q->unkA[0];
        p->u1 = img->unk24[0] + q->unkA[1];
        p->u2 = img->unk24[0] + q->unkA[3];
        p->u3 = img->unk24[0] + q->unkA[2];
        p->v0 = img->unk24[1] + q->unkE[0];
        p->v1 = img->unk24[1] + q->unkE[1];
        p->v2 = img->unk24[1] + q->unkE[3];
        p->v3 = img->unk24[1] + q->unkE[2];
        p->r0 = p->g0 = p->b0 = bright;
        p->r1 = p->g1 = p->b1 = bright;
        p->r2 = p->g2 = p->b2 = bright;
        p->r3 = p->g3 = p->b3 = bright;
        ot = D_8008E5C0.unk0 + otz;
        addPrim(ot, p);
        D_8008E5C0.unkA4.unk4++;
    next0:
        j++;
    }
    i = 0;
    if (D_8008E5C0.unkA4.unk0 + model->unk14 >= D_8008E5C0.unkC8.unk0) {
        return;
    }
    while (1) {
        if (i >= model->unk14) {
            break;
        }
        t = &model->unk20[i];
        gte_ldv3(&model->unk18[t->unk2[0]], &model->unk18[t->unk2[1]], &model->unk18[t->unk2[2]]);
        gte_rtpt();
        img = &imgs[t->unk0];
        gte_nclip();
        gte_stopz(&flip);
        if (flip <= 0) {
            goto next1;
        }
        gte_avsz3();
        gte_stotz(&otz);
        if (otz <= 0 || otz >= 0x800) {
            goto next1;
        }
        p3 = D_8008E5C0.unkA4.unk0;
        gte_stsxy3_gt3(p3);
        p3->clut = img->unk0[clut];
        p3->tpage = img->unk20;
        p3->u0 = img->unk24[0] + t->unk8[0];
        p3->u1 = img->unk24[0] + t->unk8[1];
        p3->u2 = img->unk24[0] + t->unk8[2];
        p3->v0 = img->unk24[1] + t->unkB[0];
        p3->v1 = img->unk24[1] + t->unkB[1];
        p3->v2 = img->unk24[1] + t->unkB[2];
        p3->r0 = p3->g0 = p3->b0 = bright;
        p3->r1 = p3->g1 = p3->b1 = bright;
        p3->r2 = p3->g2 = p3->b2 = bright;
        ot = D_8008E5C0.unk0 + otz;
        addPrim(ot, p3);
        D_8008E5C0.unkA4.unk0++;
    next1:
        i++;
    }
}

#ifdef NON_MATCHING
/* 12 differing words (us 12, eu 12): the two angles' copy for the turn is made before their sign extension, not after */
/* D_800C3D5C's objects in use, each within 0xC00 of the camera: its
   kind's model tree (unk60's unk8) at its place, turned about y and x
   (unkAC's and unk70's unk2C, in degrees), darker and with a later CLUT
   the farther it is; when unk68 isn't -1, only the part whose unk16 is
   unk68.  The walk's nodes and frames are kept on the word stack
   (game/stack.h). */
void func_800470DC(UnkStruct_800D8DE8 *map, MATRIX *view, UnkStruct_80043310 *cam) {
    VECTOR pos;
    u16 bright;
    UnkStruct_800470DC *w;
    UnkStruct_8001EFC4 *obj;
    UnkStruct_8003D178 *node;
    s32 saved;
    s32 first;
    s32 all;
    s32 kind;
    s32 depth;
    s16 d;
    s16 dx;
    s16 dz;
    s16 near;
    s16 clut;
    s16 fade;
    s32 far;
    s16 ang;
    s32 part;

    saved = D_8008EBC8.unk0;
    first = 1;
    w = (UnkStruct_800470DC *) &D_8008EBC4[D_8008EBC8.unk0 = saved - 0xAA];
    if (w == NULL) {
        first = 0;
        saved = D_80085C48;
        w = (UnkStruct_800470DC *) &D_80085C50[D_80085C48 = saved - 0xAA];
    }
    w->unk240 = *view;
    obj = D_800C3D5C.unk3E00;
    while (1) {
        if (obj == NULL) {
            break;
        }
        node = obj->unk60->unk8;
        kind = obj->unk64;
        if (node == NULL) {
            goto next;
        }
        w->unk260 = w->unk240;
        gte_SetRotMatrix(&w->unk260);
        gte_SetTransMatrix(&w->unk260);
        pos.vx = obj->unk8.unk48.vx;
        pos.vy = obj->unk8.unk48.vy;
        pos.vz = obj->unk8.unk48.vz;
        func_80049128_move(&w->unk260, &pos);
        ang = (obj->unkAC.unk0.unk2C >> 12) * 0xB60B >> 12;
        func_8004CD4C_y(&w->unk260, ang);
        ang = (obj->unk70.unk0.unk2C >> 12) * 0xB60B >> 12;
        func_8004CD4C_x(&w->unk260, ang);
        all = 1;
        if (obj->unk68 != -1) {
            all = 0;
            w->unk0[0] = node;
            part = obj->unk68;
            depth = 0;
            while (node != NULL) {
                if (node->unk16 == part) {
                    break;
                }
                if (node->unk4 != NULL) {
                    depth++;
                    node = w->unk0[depth] = node->unk4;
                } else if (node->unk0 != NULL) {
                    node = w->unk0[depth] = w->unk0[depth]->unk0;
                } else {
                    depth--;
                    if (depth < 0) {
                        node = NULL;
                        break;
                    }
                    node = w->unk0[depth];
                    while (node != NULL) {
                        if (node->unk0 != NULL) {
                            node = w->unk0[depth] = node->unk0;
                            break;
                        }
                        depth--;
                        if (depth < 0) {
                            node = NULL;
                            break;
                        }
                        node = w->unk0[depth];
                    }
                }
            }
        }
        dx = obj->unk8.unk48.vx - cam->unk8.vx;
        dz = obj->unk8.unk48.vz - cam->unk8.vz;
        d = SquareRoot0(dx * dx + dz * dz);
        if (d > 0xC00) {
            goto next;
        }
        far = 0xC00;
        if (map->unk44 >= 100 || d < (near = map->unk44 * far / 100)) {
            clut = 0;
            fade = 0;
        } else {
            clut = ((d - near) << 4) / (far - near);
            if (clut >= 16) {
                clut = 15;
            }
            fade = ((d - near) << 7) / (far - near);
            if (fade >= 0x80) {
                fade = 0x7F;
            }
        }
        if (map->unk50 != 0) {
            cell_light(map, &bright, cam->unk8.vx >> 8, cam->unk8.vz >> 8);
        } else {
            bright = 0x80;
        }
        w->unk0[0] = node;
        depth = 0;
        if (map->unk40 != 0) {
            bright -= (bright * fade) >> 7;
        } else {
            bright += ((0x80 - bright) * fade) >> 7;
        }
        while (1) {
            if (node == NULL) {
                break;
            }
            if (depth == 0 && obj->unk68 >= 0 && node->unk16 != obj->unk68) {
                break;
            }
            if (all) {
                if (node->unk16 == 1) {
                    w->unk2A0.vx = node->unk8;
                    w->unk2A0.vy = node->unkA;
                    w->unk2A0.vz = node->unkC;
                    pos.vx = w->unk2A0.vx;
                    pos.vy = w->unk2A0.vy;
                    pos.vz = w->unk2A0.vz;
                    func_80049128_move(&w->unk260, &pos);
                }
                if (node->unk16 == 2) {
                    w->unk2A0.vx = node->unk8;
                    w->unk2A0.vy = node->unkA;
                    w->unk2A0.vz = node->unkC;
                    pos.vx = w->unk2A0.vx;
                    pos.vy = w->unk2A0.vy;
                    pos.vz = w->unk2A0.vz;
                    func_80049128_move(&w->unk260, &pos);
                }
            } else {
                all = 1;
            }
            func_80046B68(node, clut, bright, D_80091304[kind].unk4);
            if (node->unk4 != NULL) {
                w->unk40[depth] = w->unk260;
                depth++;
                node = w->unk0[depth] = node->unk4;
            } else if (node->unk0 != NULL) {
                if (depth != 0) {
                    w->unk260 = w->unk40[depth - 1];
                } else {
                    w->unk260 = w->unk240;
                }
                node = w->unk0[depth] = w->unk0[depth]->unk0;
            } else {
                depth--;
                if (depth < 0) {
                    break;
                }
                node = w->unk0[depth];
                while (node != NULL) {
                    if (node->unk0 != NULL) {
                        node = w->unk0[depth] = node->unk0;
                        break;
                    }
                    depth--;
                    if (depth < 0) {
                        node = NULL;
                        break;
                    }
                    node = w->unk0[depth];
                }
                if (depth > 0) {
                    w->unk260 = w->unk40[depth - 1];
                } else {
                    w->unk260 = w->unk240;
                }
            }
        }
    next:
        obj = obj->next;
    }
    if (first) {
        D_8008EBC8.unk0 = saved;
    } else {
        D_80085C48 = saved;
    }
    gte_SetRotMatrix(view);
    gte_SetTransMatrix(view);
}
#else
INCLUDE_ASM("asm/nonmatchings/34B68", func_800470DC);
#endif

/* the GTE's translation moved up the unit's unk3C4.unk24 (>> 12) in m's
   frame, into m */
static inline void func_80047FA0_move(MATRIX *m, VECTOR *up, UnkStruct_800219C4 *unit) {
    up->vx = 0;
    up->vy = (s16) (unit->unk3C4.unk24 >> 12);
    up->vz = 0;
    gte_ldlv0(up);
    gte_rtv0tr();
    gte_stlvl(&m->t);
    gte_SetTransMatrix(m);
}

/* A unit's frame: its place turned by its angles (unk6C.unkB4); unless it
   is a kind 0x13 or unk540's bit 10 is set, then moved up and turned by
   unk3F0's and unk20C's and unk248's angles, unk474 and unk476 become the
   angles a point 0x200 along its z makes there.  The view is set back. */
void func_80047FA0(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *unit, MATRIX *view) {
    MATRIX m;
    VECTOR v;
    VECTOR a;
    VECTOR b;
    VECTOR up;
    u32 ang;

    m.m[0][0] = m.m[1][1] = m.m[2][2] = 0x1000;
    m.m[0][1] = m.m[0][2] = m.m[1][0] = m.m[1][2] = m.m[2][0] = m.m[2][1] = 0;
    m.t[0] = unit->unk6C.unkBC.vx;
    m.t[1] = unit->unk6C.unkBC.vy;
    m.t[2] = unit->unk6C.unkBC.vz;
    gte_SetRotMatrix(&m);
    gte_SetTransMatrix(&m);
    func_8004CD4C_y(&m, unit->unk6C.unkB4.vy);
    func_8004CD4C_x(&m, unit->unk6C.unkB4.vx);
    func_8004CD4C_z(&m, unit->unk6C.unkB4.vz);
    if ((unit->unk540 & 0x400) || unit->unk8 == 0x13) {
        unit->unk474 = unit->unk476 = 0;
    } else {
        func_80047FA0_move(&m, &up, unit);
        ang = (u32) unit->unk3F0[1].unk24 >> 12;
        func_8004CD4C_y(&m, ang);
        ang = (u32) unit->unk3F0[0].unk24 >> 12;
        func_8004CD4C_x(&m, ang);
        ang = (u32) unit->unk3F0[2].unk24 >> 12;
        func_8004CD4C_z(&m, ang);
        func_8004CD4C_y(&m, unit->unk20C.unk0.unk2C >> 12);
        func_8004CD4C_x(&m, unit->unk248.unk0.unk2C >> 12);
        v.vx = v.vy = v.vz = 0;
        gte_ldlv0(&v);
        gte_rtv0tr();
        gte_stlvl(&a);
        v.vx = v.vy = 0;
        v.vz = 0x200;
        gte_ldlv0(&v);
        gte_rtv0tr();
        gte_stlvl(&b);
        unit->unk474 = ratan2(a.vy - b.vy, 0x200);
        unit->unk476 = ratan2(a.vx - b.vx, b.vz - a.vz);
    }
    gte_SetRotMatrix(view);
    gte_SetTransMatrix(view);
}

/* A unit, when it is within 0xC00 of the camera: its frame (func_80047FA0),
   its shadow (a quad under its wheels, when unk540's bit 2 is set), the
   point unk530 on the screen (unk538, unk53A, when bit 3 is), then either
   its animation's image (bit 10) or its kind's model tree: the parts of
   unk16 1 turned about y with the turret, those of unk16 2 about x with
   the gun, those of 3 and 4 in the body's frame; a part whose bit is set
   in unk5B0 is left out with what hangs from it.  func_8004B3CC then.
   Farther away, only func_8004B3CC (when unk568 is set) or func_8004B018. */
void func_80049128(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *unit, UnkStruct_80043310 *cam, MATRIX *view) {
    MATRIX m;
    MATRIX body;
    MATRIX turret;
    MATRIX gun;
    SVECTOR unused;
    VECTOR off;
    UnkStruct_8003D178 *stack[16];
    u16 bright;
    s32 otz;
    s32 sz;
    s16 angle;
    UnkStruct_8003D178 *node;
    UnkStruct_801F85A4 *img;
    POLY_F4 *f4;
    POLY_FT4 *ft4;
    s32 depth;
    s32 kind;
    s32 bit;
    s32 z;
    s16 a;
    s16 dx;
    s16 dz;
    s16 d;
    s16 near;
    s16 clut;
    s16 fade;
    s32 far;
    u32 ang;
    s32 cx;
    s32 cz;

    unit->unk53C = 0;
    unit->unk538 = -1;
    unit->unk53A = -1;
    dx = unit->unk6C.unkBC.vx - cam->unk8.vx;
    dz = unit->unk6C.unkBC.vz - cam->unk8.vz;
    d = SquareRoot0(dx * dx + dz * dz);
    if (d > 0xC00) {
        goto far_away;
    }
    func_80047FA0(map, unit, view);
    far = 0xC00;
    if (map->unk44 >= 100 || d < (near = map->unk44 * far / 100)) {
        clut = 0;
        fade = 0;
    } else {
        clut = ((d - near) << 4) / (far - near);
        if (clut >= 16) {
            clut = 15;
        }
        fade = ((d - near) << 7) / (far - near);
        if (fade >= 0x80) {
            fade = 0x7F;
        }
    }
    cx = unit->unk6C.unkBC.vx >> 8;
    cz = unit->unk6C.unkBC.vz >> 8;
    if (map->unk50 != 0) {
        cell_light(map, &bright, cx, cz);
    } else {
        bright = 0x80;
    }
    if (map->unk40 != 0) {
        bright -= (bright * fade) >> 7;
    } else {
        bright += ((0x80 - bright) * fade) >> 7;
    }
    kind = unit->unk8;
    m = *view;
    if (unit->unk2B6 == 0 && (unit->unk540 & 4)) {
        gte_ldv3(&unit->unk5C0[2].unk10, &unit->unk5C0[3].unk10, &unit->unk5C0[0].unk10);
        gte_rtpt();
        gte_avsz3();
        gte_stotz(&otz);
        if (otz > 0 && otz < 0x800) {
            u32 *ot1;

            f4 = D_8008E5C0.unkA4.unk1C;
            if (f4 >= D_8008E5C0.unkC8.unk1C) {
                goto end;
            }
            gte_stsxy3_f4(f4);
            gte_ldv0(&unit->unk5C0[1].unk10);
            gte_rtps();
            gte_stsxy(&f4->x3);
            SetSemiTrans(f4, 1);
            f4->r0 = 0;
            f4->g0 = 0;
            f4->b0 = 0;
            ot1 = D_8008E5C0.unk0 + otz;
            addPrim(ot1, f4);
            D_8008E5C0.unkA4.unk1C++;
        }
    }
    {
    union {
        VECTOR v;
        DVECTOR d; /* the image's half sizes on the screen */
    } pos;

    pos.v.vx = unit->unk6C.unkBC.vx;
    pos.v.vy = unit->unk6C.unkBC.vy;
    pos.v.vz = unit->unk6C.unkBC.vz;
    func_80049128_move(&m, &pos.v);
    func_8004CD4C_y(&m, unit->unk6C.unkB4.vy);
    func_8004CD4C_x(&m, unit->unk6C.unkB4.vx);
    func_8004CD4C_z(&m, unit->unk6C.unkB4.vz);
    body = m;
    if (unit->unk540 & 8) {
        unit->unk53C = 1;
        gte_ldv0(&unit->unk530);
        gte_rtps();
        gte_stsxy(&unit->unk538);
        gte_stsz(&sz);
#if VERSION_EU
        if ((u16) unit->unk538 > 0x200 || (u16) unit->unk53A > 0x100) {
#else
        if ((u16) unit->unk538 > 0x200 || (u16) unit->unk53A > 0xF0) {
#endif
            unit->unk53C = 0;
        }
    }
    if (unit->unk540 & 0x400) {
        func_800578D4(&unit->unk48, cam->unk0.vy, unit->unk6C.unk60.unk0.unk2C >> 12);
        func_800578FC(&unit->unk48);
        z = sz >> 2;
        img = &D_801F85A4[unit->unk48.unk8->unkC[unit->unk48.unk14]];
        if (z > 8 && z < 0x800) {
            pos.d.vx = D_80091304[unit->unk8].unk1C.vx * cam->unk3C / sz;
            pos.d.vy = D_80091304[unit->unk8].unk1C.vy * cam->unk40 / sz;
            ft4 = D_8008E5C0.unkA4.unkC;
            if (ft4 < D_8008E5C0.unkC8.unkC) {
                u32 *ot2;

                ft4->clut = img->unk0[0];
                ft4->tpage = img->unk20;
                SetSemiTrans(D_8008E5C0.unkA4.unkC, 1);
                if (unit->unk48.unk18 != 0) {
                    ft4->u0 = img->unk24[2];
                    ft4->v0 = img->unk24[3];
                    ft4->u1 = img->unk24[0];
                    ft4->v1 = img->unk24[1];
                    ft4->u2 = img->unk24[6];
                    ft4->v2 = img->unk24[7];
                    ft4->u3 = img->unk24[4];
                    ft4->v3 = img->unk24[5];
                } else {
                    ft4->u0 = img->unk24[0];
                    ft4->v0 = img->unk24[1];
                    ft4->u1 = img->unk24[2];
                    ft4->v1 = img->unk24[3];
                    ft4->u2 = img->unk24[4];
                    ft4->v2 = img->unk24[5];
                    ft4->u3 = img->unk24[6];
                    ft4->v3 = img->unk24[7];
                }
                ft4->x0 = unit->unk538 - pos.d.vx;
                ft4->y0 = unit->unk53A - pos.d.vy;
                ft4->x1 = unit->unk538 + pos.d.vx;
                ft4->y1 = unit->unk53A - pos.d.vy;
                ft4->x2 = unit->unk538 - pos.d.vx;
                ft4->y2 = unit->unk53A + pos.d.vy;
                ft4->x3 = unit->unk538 + pos.d.vx;
                ft4->y3 = unit->unk53A + pos.d.vy;
                ft4->r0 = ft4->g0 = ft4->b0 = bright;
                ot2 = D_8008E5C0.unk0 + z;
                addPrim(ot2, ft4);
                D_8008E5C0.unkA4.unkC++;
            }
        }
    } else {
        pos.v.vx = 0;
        pos.v.vy = (s16) (unit->unk3C4.unk24 >> 12);
        pos.v.vz = 0;
        func_80049128_move(&m, &pos.v);
        ang = (u32) unit->unk3F0[1].unk24 >> 12;
        func_8004CD4C_y(&m, ang);
        ang = (u32) unit->unk3F0[0].unk24 >> 12;
        func_8004CD4C_x(&m, ang);
        ang = (u32) unit->unk3F0[2].unk24 >> 12;
        func_8004CD4C_z(&m, ang);
        turret = m;
        depth = 0;
        stack[0] = node = D_80091304[kind].unk8;
        while (1) {
            if (node == NULL) {
                break;
            }
            if (node->unk16 == 3 || node->unk16 == 4) {
                gte_SetRotMatrix(&body);
                gte_SetTransMatrix(&body);
            } else if (node->unk16 == 1) {
                off.vx = node->unk8;
                off.vy = node->unkA;
                off.vz = node->unkC;
                func_80049128_move(&turret, &off);
                if (unit->unk8 == 0x13) {
                    a = unit->unk2AC;
                } else if (unit->unk248.unk0.unk30 != unit->unk248.unk0.unk34) {
                    a = unit->unk6C.unkB4.vy + (unit->unk20C.unk0.unk2C >> 12) * 2 - unit->unk476;
                } else {
                    a = (u32) unit->unk20C.unk0.unk2C >> 12;
                }
                func_8004CD4C_y(&turret, a);
                gun = turret;
            } else if (node->unk16 == 2) {
                off.vx = node->unk8;
                off.vy = node->unkA;
                off.vz = node->unkC;
                func_80049128_move(&gun, &off);
                if (unit->unk248.unk0.unk30 != unit->unk248.unk0.unk34) {
                    angle = (unit->unk248.unk0.unk2C >> 12) * 2 - unit->unk474;
                } else {
                    angle = (u32) unit->unk248.unk0.unk2C >> 12;
                }
                func_80057D74(&unit->unk248.unk0, &angle);
                func_8004CD4C_x(&gun, angle);
            }
            bit = 0;
            if (node->unk16 < 32) {
                bit = 1 << node->unk16;
            }
            if (!(unit->unk5B0 & bit)) {
                func_80046B68(node, clut, bright, D_80091304[kind].unk4);
            }
            if (node->unk4 != NULL && !(unit->unk5B0 & bit)) {
                depth++;
                node = stack[depth] = node->unk4;
            } else if (node->unk0 != NULL) {
                node = stack[depth] = stack[depth]->unk0;
            } else {
                depth--;
                if (depth < 0) {
                    break;
                }
                node = stack[depth];
                while (node != NULL) {
                    if (node->unk0 != NULL) {
                        node = stack[depth] = node->unk0;
                        break;
                    }
                    depth--;
                    if (depth < 0) {
                        node = NULL;
                        break;
                    }
                    node = stack[depth];
                    if (node == NULL) {
                        break;
                    }
                    if (node->unk16 == 3 || node->unk16 == 4) {
                        gte_SetRotMatrix(&m);
                        gte_SetTransMatrix(&m);
                    } else if (node->unk16 == 1) {
                        gte_SetRotMatrix(&m);
                        gte_SetTransMatrix(&m);
                    } else if (node->unk16 == 2) {
                        gte_SetRotMatrix(&turret);
                        gte_SetTransMatrix(&turret);
                    }
                }
            }
        }
    }
    }
    func_8004B3CC(map, unit, &cam->unk18);
    goto end;
far_away:
    if (unit->unk568 != 0) {
        func_80047FA0(map, unit, &cam->unk18);
        func_8004B3CC(map, unit, &cam->unk18);
    } else {
        func_8004B018(map, unit);
    }
end:
    gte_SetRotMatrix(view);
    gte_SetTransMatrix(view);
}

/* p: dist from pos, at angle */
static inline void func_8004B018_around(SVECTOR *p, SVECTOR *pos, s16 angle, s16 dist) {
    p->vx = pos->vx - ((dist * trig_sin(angle)) >> 12);
    p->vz = pos->vz + ((dist * trig_cos(angle)) >> 12);
}

/* Puts a unit's 16 points at its position, and its wheels around it. */
void func_8004B018(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *unit) {
    s32 i;

    unit->unk48C = 0;
    for (i = 0; i < 16; i++) {
        unit->unk490[i] = unit->unk6C.unkBC;
        unit->unk490[i].vy += D_80091304[unit->unk8].unk14.vy;
        unit->unk510[i] = 0;
    }
    func_8004B018_around(&unit->unk5C0[0].unk10, &unit->unk6C.unkBC, unit->unk5C0[0].unk28 + unit->unk6C.unkB4.vy,
                         unit->unk5C0[0].unk2A);
    func_8004B018_around(&unit->unk5C0[1].unk10, &unit->unk6C.unkBC, unit->unk5C0[1].unk28 + unit->unk6C.unkB4.vy,
                         unit->unk5C0[1].unk2A);
    func_8004B018_around(&unit->unk5C0[2].unk10, &unit->unk6C.unkBC, unit->unk5C0[2].unk28 + unit->unk6C.unkB4.vy,
                         unit->unk5C0[2].unk2A);
    func_8004B018_around(&unit->unk5C0[3].unk10, &unit->unk6C.unkBC, unit->unk5C0[3].unk28 + unit->unk6C.unkB4.vy,
                         unit->unk5C0[3].unk2A);
}


/* A unit's points in the world: its wheels' (unk5C0's unk0 turned with
   it, into unk10) and its 16 points (unk490, all at its position raised
   by its kind's first box offset; unless unk540's bit 10 is set, those of
   its model's parts of unk16 0x2A to 0x39 at their first point, with
   their bits in unk48C and the point's x in unk510), its model tree's
   frames found as func_80049128 finds them.  The view is set back. */
void func_8004B3CC(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *unit, MATRIX *view) {
    UnkStruct_8003D178 *stack[16];
    MATRIX m;
    MATRIX body;
    MATRIX turret;
    MATRIX gun;
    SVECTOR unused;
    VECTOR tmp;
    VECTOR res;
    VECTOR pos;
    UnkStruct_8003D178 *node;
    s32 depth;
    s32 i;
    s32 k;
    u32 ang;
    s16 a;

    m.m[0][0] = m.m[1][1] = m.m[2][2] = 0x1000;
    m.m[0][1] = m.m[0][2] = m.m[1][0] = m.m[1][2] = m.m[2][0] = m.m[2][1] = 0;
    m.t[0] = unit->unk6C.unkBC.vx;
    m.t[1] = unit->unk6C.unkBC.vy;
    m.t[2] = unit->unk6C.unkBC.vz;
    gte_SetRotMatrix(&m);
    gte_SetTransMatrix(&m);
    func_8004CD4C_y(&m, unit->unk6C.unkB4.vy);
    func_8004CD4C_x(&m, unit->unk6C.unkB4.vx);
    func_8004CD4C_z(&m, unit->unk6C.unkB4.vz);
    gte_ldlv0(&unit->unk5C0[0].unk0);
    gte_rtv0tr();
    gte_stlvl(&tmp);
    unit->unk5C0[0].unk10.vx = tmp.vx;
    unit->unk5C0[0].unk10.vz = tmp.vz;
    unit->unk5C0[0].unk10.vy = tmp.vy;
    gte_ldlv0(&unit->unk5C0[1].unk0);
    gte_rtv0tr();
    gte_stlvl(&tmp);
    unit->unk5C0[1].unk10.vx = tmp.vx;
    unit->unk5C0[1].unk10.vz = tmp.vz;
    unit->unk5C0[1].unk10.vy = tmp.vy;
    gte_ldlv0(&unit->unk5C0[2].unk0);
    gte_rtv0tr();
    gte_stlvl(&tmp);
    unit->unk5C0[2].unk10.vx = tmp.vx;
    unit->unk5C0[2].unk10.vz = tmp.vz;
    unit->unk5C0[2].unk10.vy = tmp.vy;
    gte_ldlv0(&unit->unk5C0[3].unk0);
    gte_rtv0tr();
    gte_stlvl(&tmp);
    unit->unk5C0[3].unk10.vx = tmp.vx;
    unit->unk5C0[3].unk10.vz = tmp.vz;
    unit->unk5C0[3].unk10.vy = tmp.vy;
    unit->unk48C = 0;
    for (i = 0; i < 16; i++) {
        unit->unk490[i] = unit->unk6C.unkBC;
        unit->unk490[i].vy += D_80091304[unit->unk8].unk14.vy;
        unit->unk510[i] = 0;
    }
    if (!(unit->unk540 & 0x400)) {
        body = m;
        pos.vx = 0;
        pos.vy = (s16) (unit->unk3C4.unk24 >> 12);
        pos.vz = 0;
        func_80049128_move(&m, &pos);
        ang = (u32) unit->unk3F0[1].unk24 >> 12;
        func_8004CD4C_y(&m, ang);
        ang = (u32) unit->unk3F0[0].unk24 >> 12;
        func_8004CD4C_x(&m, ang);
        ang = (u32) unit->unk3F0[2].unk24 >> 12;
        func_8004CD4C_z(&m, ang);
        turret = m;
        depth = 0;
        stack[0] = node = D_80091304[unit->unk8].unk8;
        while (1) {
            if (node == NULL) {
                break;
            }
            if (node->unk16 == 3 || node->unk16 == 4) {
                gte_SetRotMatrix(&body);
                gte_SetTransMatrix(&body);
            } else if (node->unk16 == 1) {
                tmp.vx = node->unk8;
                tmp.vy = node->unkA;
                tmp.vz = node->unkC;
                func_80049128_move(&turret, &tmp);
                if (unit->unk8 == 0x13) {
                    func_8004CD4C_y(&turret, unit->unk2AC);
                } else {
                    func_8004CD4C_y(&turret, unit->unk6C.unkB4.vy + (unit->unk20C.unk0.unk2C >> 12) * 2 - unit->unk476);
                }
                gun = turret;
            } else if (node->unk16 == 2) {
                tmp.vx = node->unk8;
                tmp.vy = node->unkA;
                tmp.vz = node->unkC;
                func_80049128_move(&gun, &tmp);
                a = (unit->unk248.unk0.unk2C >> 12) * 2 - unit->unk474;
                func_8004CD4C_x(&gun, a);
            }
            k = node->unk16 - 0x2A;
            if ((u32) k < 16 && node->unk10 != 0) {
                tmp.vx = node->unk18[0].vx;
                tmp.vy = node->unk18[0].vy;
                tmp.vz = node->unk18[0].vz;
                gte_ldlv0(&tmp);
                gte_rtv0tr();
                unit->unk510[k] = tmp.vx;
                unit->unk48C |= 1 << k;
                gte_stlvl(&res);
                unit->unk490[k].vx = res.vx;
                unit->unk490[k].vy = res.vy;
                unit->unk490[k].vz = res.vz;
            }
            if (node->unk4 != NULL) {
                depth++;
                node = stack[depth] = node->unk4;
            } else if (node->unk0 != NULL) {
                node = stack[depth] = stack[depth]->unk0;
            } else {
                depth--;
                if (depth < 0) {
                    break;
                }
                node = stack[depth];
                while (node != NULL) {
                    if (node->unk0 != NULL) {
                        node = stack[depth] = node->unk0;
                        break;
                    }
                    depth--;
                    if (depth < 0) {
                        node = NULL;
                        break;
                    }
                    node = stack[depth];
                    if (node == NULL) {
                        break;
                    }
                    if (node->unk16 == 3 || node->unk16 == 4) {
                        gte_SetRotMatrix(&m);
                        gte_SetTransMatrix(&m);
                    } else if (node->unk16 == 1) {
                        gte_SetRotMatrix(&m);
                        gte_SetTransMatrix(&m);
                    } else if (node->unk16 == 2) {
                        gte_SetRotMatrix(&turret);
                        gte_SetTransMatrix(&turret);
                    }
                }
            }
        }
    }
    gte_SetRotMatrix(view);
    gte_SetTransMatrix(view);
}

/* One of D_800B8C3C's things, when it is within 0xC00 of the camera: its
   kind's model tree, turned about y, x and z, at its place. */
void func_8004CD4C(UnkStruct_800D8DE8 *map, UnkStruct_800B8C3C *p, UnkStruct_80043310 *cam, MATRIX *view) {
    MATRIX m;
    VECTOR unused;
    UnkStruct_8003D178 *stack[16];
    VECTOR pos;
    UnkStruct_8003D178 *node;
    s32 depth;
    s16 dx;
    s16 dz;
    s32 kind;
    s16 d;
    u16 bright;
    s16 clut;

    dx = p->unk58.vx - cam->unk8.vx;
    dz = p->unk58.vz - cam->unk8.vz;
    d = SquareRoot0(dx * dx + dz * dz);
    kind = p->unk8;
    if (d > 0xC00 || kind == 0x7A) {
        return;
    }
    clut = 0;
    bright = 0x80;
    m = *view;
    pos.vx = p->unk58.vx;
    pos.vy = p->unk58.vy;
    pos.vz = p->unk58.vz;
    gte_ldlv0(&pos);
    gte_rtv0tr();
    gte_stlvl(&m.t);
    gte_SetTransMatrix(&m);

    func_8004CD4C_y(&m, p->unk54);

    func_8004CD4C_x(&m, p->unk56);

    func_8004CD4C_z(&m, p->unkA4);

    depth = 0;
    stack[0] = node = D_80091304[kind].unk8;
    while (node != NULL) {
        func_80046B68(node, clut, bright, D_801F85A4);
        if (node->unk4 != NULL) {
            stack[depth] = stack[depth]->unk0;
            depth++;
            node = stack[depth] = node->unk4;
        } else if (node->unk0 != NULL) {
            node = stack[depth] = stack[depth]->unk0;
        } else {
            depth--;
            if (depth < 0) {
                break;
            }
            while (depth > 0 && stack[depth] == NULL) {
                depth--;
            }
            node = stack[depth];
        }
    }
    gte_SetRotMatrix(view);
    gte_SetTransMatrix(view);
}

/* D_800B8034's things (what is left of units), each within 0xC00 of the
   camera: when unk38 is set, its animation's image (unkC) at unk28 on the
   screen; else its kind's model tree turned about y, x and z (unk32, unk30,
   unk34) at unk28.  As func_80049128 draws a unit, faded with the
   distance. */
void func_8004D5AC(UnkStruct_800D8DE8 *map, UnkStruct_80043310 *cam, MATRIX *view) {
    MATRIX m;
    VECTOR unused;
    UnkStruct_8002A88C *p;
    UnkStruct_8003D178 *node;
    UnkStruct_801F85A4 *img;
    POLY_FT4 *ft4;
    u16 bright;
    s32 sz;
    s32 z;
    s32 depth;
    s16 dx;
    s16 dz;
    s16 d;
    s16 near;
    s16 clut;
    s16 fade;
    s32 far;
    s32 cx;
    s32 cz;

    p = D_800B8034;
    while (1) {
        if (p == NULL) {
            break;
        }
        dx = p->unk28.vx - cam->unk8.vx;
        dz = p->unk28.vz - cam->unk8.vz;
        d = SquareRoot0(dx * dx + dz * dz);
        if (d > 0xC00) {
            goto next;
        }
        far = 0xC00;
        if (map->unk44 >= 100 || d < (near = map->unk44 * far / 100)) {
            clut = 0;
            fade = 0;
        } else {
            clut = ((d - near) << 4) / (far - near);
            if (clut >= 16) {
                clut = 15;
            }
            fade = ((d - near) << 7) / (far - near);
            if (fade >= 0x80) {
                fade = 0x7F;
            }
        }
        cx = p->unk28.vx >> 8;
        cz = p->unk28.vz >> 8;
        if (map->unk50 != 0) {
            cell_light(map, &bright, cx, cz);
        } else {
            bright = 0x80;
        }
        if (map->unk40 != 0) {
            bright -= (bright * fade) >> 7;
        } else {
            bright += ((0x80 - bright) * fade) >> 7;
        }
        m = *view;
        if (p->unk38 != 0) {
            DVECTOR wh; /* the image's half sizes on the screen */

            func_800578D4(&p->unkC, cam->unk0.vy, p->unk32);
            func_800578FC(&p->unkC);
            img = &D_801F85A4[p->unkC.unk8->unkC[p->unkC.unk14]];
            gte_ldv0(&p->unk28);
            gte_rtps();
            gte_stsxy(&p->unk40);
            gte_stsz(&sz);
            z = sz >> 2;
            if (z > 8 && z < 0x800) {
                wh.vx = D_80091304[p->unk8].unk1C.vx * cam->unk3C / sz;
                wh.vy = D_80091304[p->unk8].unk1C.vy * cam->unk40 / sz;
                ft4 = D_8008E5C0.unkA4.unkC;
                if (ft4 < D_8008E5C0.unkC8.unkC) {
                    u32 *ot;

                    ft4->clut = img->unk0[0];
                    ft4->tpage = img->unk20;
                    SetSemiTrans(D_8008E5C0.unkA4.unkC, 1);
                    if (p->unkC.unk18 != 0) {
                        ft4->u0 = img->unk24[2];
                        ft4->v0 = img->unk24[3];
                        ft4->u1 = img->unk24[0];
                        ft4->v1 = img->unk24[1];
                        ft4->u2 = img->unk24[6];
                        ft4->v2 = img->unk24[7];
                        ft4->u3 = img->unk24[4];
                        ft4->v3 = img->unk24[5];
                    } else {
                        ft4->u0 = img->unk24[0];
                        ft4->v0 = img->unk24[1];
                        ft4->u1 = img->unk24[2];
                        ft4->v1 = img->unk24[3];
                        ft4->u2 = img->unk24[4];
                        ft4->v2 = img->unk24[5];
                        ft4->u3 = img->unk24[6];
                        ft4->v3 = img->unk24[7];
                    }
                    ft4->x0 = p->unk40.vx - wh.vx;
                    ft4->y0 = p->unk40.vy - wh.vy;
                    ft4->x1 = p->unk40.vx + wh.vx;
                    ft4->y1 = p->unk40.vy - wh.vy;
                    ft4->x2 = p->unk40.vx - wh.vx;
                    ft4->y2 = p->unk40.vy + wh.vy;
                    ft4->x3 = p->unk40.vx + wh.vx;
                    ft4->y3 = p->unk40.vy + wh.vy;
                    ft4->r0 = ft4->g0 = ft4->b0 = bright;
                    ot = D_8008E5C0.unk0 + z;
                    addPrim(ot, ft4);
                    D_8008E5C0.unkA4.unkC++;
                }
            }
        } else {
            VECTOR pos;
            UnkStruct_8003D178 *stack[16];

            pos.vx = p->unk28.vx;
            pos.vy = p->unk28.vy;
            pos.vz = p->unk28.vz;
            func_80049128_move(&m, &pos);
            func_8004CD4C_y(&m, p->unk32);
            func_8004CD4C_x(&m, p->unk30);
            func_8004CD4C_z(&m, p->unk34);
            depth = 0;
            stack[0] = node = D_80091304[p->unk8].unk8;
            while (node != NULL) {
                func_80046B68(node, clut, bright, D_801F85A4);
                if (node->unk4 != NULL) {
                    stack[depth] = stack[depth]->unk0;
                    depth++;
                    node = stack[depth] = node->unk4;
                } else if (node->unk0 != NULL) {
                    node = stack[depth] = stack[depth]->unk0;
                } else {
                    depth--;
                    if (depth < 0) {
                        break;
                    }
                    while (depth > 0 && stack[depth] == NULL) {
                        depth--;
                    }
                    node = stack[depth];
                }
            }
        }
        gte_SetRotMatrix(view);
        gte_SetTransMatrix(view);
    next:
        p = p->next;
    }
}

/* The beams of D_800B8C44's objects in use (from unk60.unk48 to
   unk8.unk48): kinds 7 and 15 as two textured quads crossed along it,
   the others as a line. */
void func_8004E47C(UnkStruct_800D8DE8 *map) {
    s32 top;
    UnkStruct_8001E154 *n;
    UnkStruct_8004E47C *w;
    POLY_FT4 *p;
    POLY_FT4 *p1;
    LINE_G2 *l;
    UnkStruct_801F85A4 *img;
    u32 *ot;
    s32 len;
    s32 i;

    top = D_8008EBC8.unk0;
    n = D_800B8C44.unk1C00;
    D_8008EBC8.unk0 = top - 0x39;
    w = (UnkStruct_8004E47C *) &D_8008EBC4[D_8008EBC8.unk0];
    while (1) {
        if (n == NULL) {
            break;
        }
        if (n->unkBC == 15 || n->unkBC == 7) {
            gte_sttr(w->unkC4.t);
            w->unk34.vx = n->unk8.unk48.vx - n->unk60.unk48.vx;
            w->unk34.vy = n->unk8.unk48.vy - n->unk60.unk48.vy;
            w->unk34.vz = n->unk8.unk48.vz - n->unk60.unk48.vz;
            len = func_800634E4(w->unk34.vx * w->unk34.vx + w->unk34.vy * w->unk34.vy + w->unk34.vz * w->unk34.vz);
            w->unk2C.vx = 0;
            w->unk2C.vy = -len;
            w->unk24.vx = w->unk34.vz;
            w->unk2C.vz = 0;
            w->unk24.vy = w->unk34.vy;
            w->unk24.vz = -w->unk34.vx;
            w->unkA4.m[0][0] = w->unk24.vx;
            w->unkA4.m[0][1] = w->unk2C.vx;
            w->unkA4.m[1][0] = w->unk24.vy;
            w->unkA4.m[2][0] = w->unk24.vz;
            w->unkA4.m[1][1] = w->unk2C.vy;
            w->unkA4.m[2][1] = w->unk2C.vz;
            w->unkA4.m[0][2] = w->unk34.vx;
            w->unkA4.m[1][2] = w->unk34.vy;
            w->unkA4.m[2][2] = w->unk34.vz;
            w->unkA4.t[0] = n->unk60.unk48.vx;
            w->unkA4.t[1] = n->unk60.unk48.vy;
            w->unkA4.t[2] = n->unk60.unk48.vz;
            gte_SetLightMatrix(&w->unkA4);
            gte_SetTransMatrix(&w->unkA4);
            for (i = 0; i < 8; i++) {
                gte_ldv0(&D_80102BF0[i]);
                gte_llv0tr();
                gte_stsv(&w->unk5C[i]);
            }
            gte_SetTransMatrix(&w->unkC4);
            for (i = 0; i < 8; i++) {
                gte_ldv0(&w->unk5C[i]);
                gte_rtps();
                gte_stsxy(&w->unk3C[i]);
            }
            gte_avsz4();
            gte_stotz(&w->unk0);
            if (w->unk0 > 0 && w->unk0 < 0x800) {
                p = D_8008E5C0.unkA4.unkC;
                p1 = p + 1;
                if (p1 < D_8008E5C0.unkC8.unkC) {
                    SetSemiTrans(p, 1);
                    SetSemiTrans(p1, 1);
                    *(s32 *) &p->x0 = w->unk3C[0];
                    *(s32 *) &p->x1 = w->unk3C[4];
                    *(s32 *) &p->x2 = w->unk3C[1];
                    *(s32 *) &p->x3 = w->unk3C[5];
                    *(s32 *) &p1->x0 = w->unk3C[2];
                    *(s32 *) &p1->x1 = w->unk3C[6];
                    *(s32 *) &p1->x2 = w->unk3C[3];
                    *(s32 *) &p1->x3 = w->unk3C[7];
                    img = &D_801F85A4[n->unkCC.unk8->unkC[n->unkCC.unkC]];
                    p->clut = img->unk0[0];
                    p1->clut = img->unk0[0];
                    p->tpage = img->unk20;
                    p1->tpage = img->unk20;
                    p->u0 = p1->u0 = img->unk24[0];
                    p->u1 = p1->u1 = img->unk24[2];
                    p->u2 = p1->u2 = img->unk24[4];
                    p->u3 = p1->u3 = img->unk24[6];
                    p->v0 = p1->v0 = img->unk24[1];
                    p->v1 = p1->v1 = img->unk24[3];
                    p->v2 = p1->v2 = img->unk24[5];
                    p->v3 = p1->v3 = img->unk24[7];
                    setRGB0(p, 0x80, 0x80, 0x80);
                    setRGB0(p1, 0x80, 0x80, 0x80);
                    {
                        u32 *ot2 = D_8008E5C0.unk0 + w->unk0;

                        addPrim(ot2, p);
                        addPrim(ot2, p1);
                    }
                    D_8008E5C0.unkA4.unkC += 2;
                }
            }
        } else {
            l = D_8008E5C0.unkA4.unk20;
            if (l < D_8008E5C0.unkC8.unk20) {
                gte_ldv0(&n->unk8.unk48);
                gte_rtps();
                gte_stsxy(&l->x0);
                gte_stsz(&w->unk0);
                w->unk0 >>= 2;
                gte_ldv0(&n->unk60.unk48);
                gte_rtps();
                gte_stsxy(&l->x1);
                l->r0 = n->unkC0.r;
                l->g0 = n->unkC0.g;
                l->b0 = n->unkC0.b;
                l->r1 = n->unkC4.r;
                l->g1 = n->unkC4.g;
                l->b1 = n->unkC4.b;
                if (w->unk0 > 0 && w->unk0 < 0x800) {
                    ot = D_8008E5C0.unk0 + w->unk0;
                    addPrim(ot, l);
                    D_8008E5C0.unkA4.unk20++;
                }
            }
        }
        n = n->next;
    }
    D_8008EBC8.unk0 = top;
}

/* The things standing on the cells in view (kind 0x5000): each its kind's
   model tree, turned about y, x and z by its angles, as bright as its cell
   and with its cell's CLUT. */
void func_8004EAAC(UnkStruct_800D8DE8 *map, UnkStruct_80043310 *cam, MATRIX *view) {
    UnkStruct_8003D178 *stack[16];
    MATRIX m;
    MATRIX unused1; /* not used: the frame has room for it */
    MATRIX m2;
    VECTOR unused2; /* nor this */
    u16 light;
    UnkStruct_800D8DE8_5F8 *cell;
    UnkStruct_8003D178 *node;
    UnkStruct_80030C94 *t;
    s32 i;
    s32 x;
    s32 z;
    s32 depth;
    s32 kind;
    s32 clut;

    i = 0;
    while (1) {
        if (i >= map->unk28698->unk0) {
            break;
        }
        z = map->unk28698->unk4[i][0];
        while (1) {
            if (z > map->unk28698->unk4[i][1]) {
                break;
            }
            x = map->unk28698->unk1 + i;
            cell = &map->unk5F8[x][z];
            if ((cell->unk0 & 0x7000) == 0x5000) {
                cell_light(map, &light, x, z);
                clut = cell->unkE;
                kind = cell->unk10.unk5000->unk10;
                m = *view;
                {
                    VECTOR pos; /* its own block: its slot comes after light's */

                    t = cell->unk10.unk5000;
                    pos.vx = t->unk0.pos.vx;
                    pos.vy = t->unk0.pos.vy;
                    pos.vz = t->unk0.pos.vz;
                    gte_ldlv0(&pos);
                    gte_rtv0tr();
                    gte_stlvl(&m.t);
                    gte_SetTransMatrix(&m);
                }
                m2 = m;
                if (cell->unk10.unk5000->unk8.vy != 0) {
                    func_8004CD4C_y(&m, cell->unk10.unk5000->unk8.vy);
                }
                if (cell->unk10.unk5000->unk8.vx != 0) {
                    func_8004CD4C_x(&m, cell->unk10.unk5000->unk8.vx);
                }
                if (cell->unk10.unk5000->unk8.vz != 0) {
                    func_8004CD4C_z(&m, cell->unk10.unk5000->unk8.vz);
                }
                depth = 0;
                stack[0] = node = D_80091304[kind].unk8;
                while (stack[depth] != NULL) {
                    node = stack[depth];
                    func_80046B68(node, clut, light, D_801F85A4);
                    if (node->unk4 != NULL) {
                        stack[depth] = stack[depth]->unk0;
                        depth++;
                        stack[depth] = node->unk4;
                    } else if (node->unk0 != NULL) {
                        stack[depth] = stack[depth]->unk0;
                    } else {
                        depth--;
                        if (depth < 0) {
                            break;
                        }
                        while (depth > 0 && stack[depth] == NULL) {
                            depth--;
                        }
                    }
                }
                gte_SetRotMatrix(view);
                gte_SetTransMatrix(view);
            }
            z++;
        }
        i++;
    }
}

/* The things on the cells in view (kinds 0x4000 and 0x5000): their
   sprites, as bright as their cell. */
void func_8004F540(UnkStruct_800D8DE8 *map, UnkStruct_80043310 *cam, MATRIX *view) {
    SVECTOR v;
    DVECTOR size;
    DVECTOR sxy;
    u16 bright;
    s32 sz;
    UnkStruct_800D8DE8_5F8 *cell;
    UnkStruct_8003F498 *th;
    UnkStruct_800927FC *kind;
    UnkStruct_800927FC_28 *spr;
    UnkStruct_801F85A4 *img;
    POLY_FT4 *p;
    u32 *ot;
    u8 clut;
    s32 i;
    s32 x;
    s32 z;
    s32 k;
    s32 otz;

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
            if ((cell->unk0 & 0x7000) != 0x4000) {
                goto next;
            }
            cell_light(map, &bright, x, z);
            th = cell->unk10.unk4000;
            kind = &D_800927FC[th->unk8];
            clut = cell->unkE;
            for (k = 0; k < kind->unk2; k++) {
                spr = &kind->unk28[k];
                v.vx = th->unk0.vx + spr->unk0.vx;
                v.vy = th->unk0.vy + spr->unk0.vy;
                v.vz = th->unk0.vz + spr->unk0.vz;
                gte_ldv0(&v);
                gte_rtps();
                gte_stsxy(&sxy);
                gte_stsz(&sz);
                otz = sz >> 2;
                if (otz > 8 && otz < 0x800) {
                    size.vx = spr->unk8 * cam->unk3C / sz;
                    size.vy = spr->unkA * cam->unk40 / sz;
                    p = D_8008E5C0.unkA4.unkC;
                    if (p >= D_8008E5C0.unkC8.unkC) {
                        break;
                    }
                    SetSemiTrans(p, 1);
                    img = &D_801F85A4[spr->unkC];
                    p->clut = img->unk0[clut];
                    p->tpage = img->unk20;
                    p->x0 = p->x2 = sxy.vx - size.vx;
                    p->x1 = p->x3 = sxy.vx + size.vx;
                    p->y0 = p->y1 = sxy.vy + size.vy;
                    p->y2 = p->y3 = sxy.vy - size.vy;
                    if ((u16) (p->x0 + 0x400) > 0x800 || (u16) (p->x1 + 0x400) > 0x800 ||
                        (u16) (p->y0 + 0x400) > 0x800 || (u16) (p->y2 + 0x400) > 0x800) {
                        break;
                    }
                    p->u0 = img->unk24[0];
                    p->u1 = img->unk24[2];
                    p->u2 = img->unk24[4];
                    p->u3 = img->unk24[6];
                    p->v0 = img->unk24[1];
                    p->v1 = img->unk24[3];
                    p->v2 = img->unk24[5];
                    p->v3 = img->unk24[7];
                    p->r0 = bright;
                    p->g0 = bright;
                    p->b0 = bright;
                    ot = D_8008E5C0.unk0 + otz;
                    addPrim(ot, p);
                    D_8008E5C0.unkA4.unkC++;
                }
            }
        next:
            z++;
        }
        i++;
    }
}

void func_8004FB54(UnkStruct_800D8DE8 *arg0, UnkStruct_80050B00 *w, UnkStruct_80043310 *cam) {
    UnkStruct_8001EC14 *n;
    POLY_FT4 *p;
    UnkStruct_801F85A4 *img;
    u32 *ot;
    s32 i;
    s16 a;
    s16 c;
    s16 sn;

    n = D_800BCA54.unk7300;
    i = 0;
    while (1) {
        if (n == NULL) {
            return;
        }
        i++;
        w->unk4 = n->unk8.unk48;
        w->unkC = n->unk74[0].unk2C >> 13;
        w->unkE = n->unk74[1].unk2C >> 13;
        gte_ldv0(&w->unk4);
        gte_rtps();
        gte_stsxy(&w->unk10);
        gte_stsz(&w->unk14);
        w->unk0 = w->unk14 >> 2;
        if (w->unk0 > 0x14 && w->unk0 < 0x800) {
            w->unkC = w->unkC * cam->unk3C / w->unk14;
            w->unkE = w->unkE * cam->unk40 / w->unk14;
            if ((w->unkC < 0x65 && w->unkE < 0x65) || (i & 1)) {
                a = n->unk190.unk0.unk2C >> 12;
                c = trig_cos(a);
                sn = trig_sin(a);
                w->unk18.m[0][0] = c;
                w->unk18.m[0][1] = sn;
                w->unk18.m[0][2] = 0;
                w->unk18.m[1][0] = -sn;
                w->unk18.m[1][1] = c;
                w->unk18.m[1][2] = 0;
                w->unk18.m[2][0] = 0;
                w->unk18.m[2][1] = 0;
                w->unk18.m[2][2] = 0;
                gte_SetLightMatrix(&w->unk18);
                w->unk38.vz = 0;
                w->unk38.vx = -w->unkC;
                w->unk38.vy = -w->unkE;
                gte_ldv0(&w->unk38);
                gte_llv0();
                p = D_8008E5C0.unkA4.unkC;
                if (p >= D_8008E5C0.unkC8.unkC) {
                    return;
                }
                gte_stlvl(&w->unk40);
                w->unk38.vz = 0;
                w->unk38.vx = w->unkC;
                w->unk38.vy = -w->unkE;
                gte_ldv0(&w->unk38);
                gte_llv0();
                p->x0 = w->unk10.vx + w->unk40.vx;
                p->y0 = w->unk10.vy + w->unk40.vy;
                gte_stlvl(&w->unk40);
                w->unk38.vz = 0;
                w->unk38.vx = -w->unkC;
                w->unk38.vy = w->unkE;
                gte_ldv0(&w->unk38);
                gte_llv0();
                p->x1 = w->unk10.vx + w->unk40.vx;
                p->y1 = w->unk10.vy + w->unk40.vy;
                gte_stlvl(&w->unk40);
                w->unk38.vz = 0;
                w->unk38.vx = w->unkC;
                w->unk38.vy = w->unkE;
                gte_ldv0(&w->unk38);
                gte_llv0();
                p->x2 = w->unk10.vx + w->unk40.vx;
                p->y2 = w->unk10.vy + w->unk40.vy;
                gte_stlvl(&w->unk40);
                p->x3 = w->unk10.vx + w->unk40.vx;
                p->y3 = w->unk10.vy + w->unk40.vy;
                SetSemiTrans(p, 1);
                img = &D_801F85A4[n->unk60.unk8->unkC[n->unk60.unkC]];
                p->clut = img->unk0[0];
                p->tpage = img->unk20;
                p->u0 = img->unk24[0];
                p->u1 = img->unk24[2];
                p->u2 = img->unk24[4];
                p->u3 = img->unk24[6];
                p->v0 = img->unk24[1];
                p->v1 = img->unk24[3];
                p->v2 = img->unk24[5];
                p->v3 = img->unk24[7];
                p->r0 = n->unk74[2].unk2C >> 12;
                p->g0 = n->unk74[3].unk2C >> 12;
                p->b0 = n->unk74[4].unk2C >> 12;
                ot = D_8008E5C0.unk0 + w->unk0;
                addPrim(ot, p);
                D_8008E5C0.unkA4.unkC++;
            }
        }
        n = n->next;
    }
}

void func_800500D4(UnkStruct_800D8DE8 *arg0, UnkStruct_80050B00 *w, UnkStruct_80043310 *cam) {
    UnkStruct_8001E62C *n;
    POLY_FT4 *p;
    UnkStruct_801F85A4 *img;
    u32 *ot;

    for (n = D_800BA84C.unk2200; n != NULL; n = n->next) {
        w->unk4 = n->unk8.unk48;
        w->unkC = n->unk78 >> 1;
        w->unkE = n->unk7A >> 1;
        gte_ldv0(&w->unk4);
        gte_rtps();
        gte_stsxy(&w->unk10);
        gte_stsz(&w->unk14);
        w->unk0 = w->unk14 >> 2;
        if (w->unk0 > 8 && w->unk0 < 0x800) {
            w->unkC = w->unkC * cam->unk3C / w->unk14;
            w->unkE = w->unkE * cam->unk40 / w->unk14;
            p = D_8008E5C0.unkA4.unkC;
            if (p >= D_8008E5C0.unkC8.unkC) {
                return;
            }
            p->x0 = p->x2 = w->unk10.vx - w->unkC;
            p->x1 = p->x3 = w->unk10.vx + w->unkC;
            p->y0 = p->y1 = w->unk10.vy - w->unkE;
            p->y2 = p->y3 = w->unk10.vy + w->unkE;
            SetSemiTrans(p, 1);
            img = &D_801F85A4[n->unk60.unk8->unkC[n->unk60.unkC]];
            p->clut = img->unk0[0];
            p->tpage = img->unk20;
            p->u0 = img->unk24[0];
            p->u1 = img->unk24[2];
            p->u2 = img->unk24[4];
            p->u3 = img->unk24[6];
            p->v0 = img->unk24[1];
            p->v1 = img->unk24[3];
            p->v2 = img->unk24[5];
            p->v3 = img->unk24[7];
            setRGB0(p, n->unk7C.r, n->unk7C.g, n->unk7C.b);
            ot = D_8008E5C0.unk0 + w->unk0;
            addPrim(ot, p);
            D_8008E5C0.unkA4.unkC++;
        }
    }
}

void func_80050424(UnkStruct_800D8DE8 *arg0, UnkStruct_80050B00 *w, UnkStruct_80043310 *cam) {
    UnkStruct_8001F240 *n;
    POLY_FT4 *p;
    UnkStruct_801F85A4 *img;
    u32 *ot;

    n = D_800C7B64.unk9000;
    while (1) {
        if (n == NULL) {
            return;
        }
        w->unk4 = n->unk8.unk48;
        w->unkC = n->unk74[0].unk2C >> 13;
        w->unkE = n->unk74[1].unk2C >> 13;
        w->unk50 = n->unk74[2].unk2C >> 12;
        gte_ldv0(&w->unk4);
        gte_rtps();
        gte_stsxy(&w->unk10);
        gte_stsz(&w->unk14);
        w->unk0 = w->unk14 >> 2;
#if VERSION_EU
        if (w->unk0 > 8 && w->unk0 < 0x800 && w->unk10.vx >= -0x7F && w->unk10.vx < 0x280 &&
            w->unk10.vy >= -0x3F && w->unk10.vy < 0x140) {
#else
        if (w->unk0 > 8 && w->unk0 < 0x800 && w->unk10.vx >= -0x7F && w->unk10.vx < 0x280 &&
            w->unk10.vy >= -0x3B && w->unk10.vy < 0x12C) {
#endif
            w->unkC = w->unkC * cam->unk3C / w->unk14;
            w->unkE = w->unkE * cam->unk40 / w->unk14;
            p = D_8008E5C0.unkA4.unkC;
            if (p >= D_8008E5C0.unkC8.unkC) {
                return;
            }
            p->x0 = p->x2 = w->unk10.vx - w->unkC;
            p->x1 = p->x3 = w->unk10.vx + w->unkC;
            p->y0 = p->y1 = w->unk10.vy - w->unkE;
            p->y2 = p->y3 = w->unk10.vy + w->unkE;
            SetSemiTrans(p, 1);
            img = &D_801F85A4[n->unk60.unk8->unkC[n->unk60.unkC]];
            p->clut = img->unk0[0];
            p->tpage = img->unk20;
            p->u0 = img->unk24[0];
            p->u1 = img->unk24[2];
            p->u2 = img->unk24[4];
            p->u3 = img->unk24[6];
            p->v0 = img->unk24[1];
            p->v1 = img->unk24[3];
            p->v2 = img->unk24[5];
            p->v3 = img->unk24[7];
            setRGB0(p, w->unk50, w->unk50, w->unk50);
            ot = D_8008E5C0.unk0 + w->unk0;
            addPrim(ot, p);
            D_8008E5C0.unkA4.unkC++;
        }
        n = n->next;
    }
}

void func_800507AC(UnkStruct_800D8DE8 *arg0, UnkStruct_80050B00 *w, UnkStruct_80043310 *cam) {
    UnkStruct_8001F550 *n;
    POLY_FT4 *p;
    UnkStruct_801F85A4 *img;
    u32 *ot;

    for (n = D_800D0B6C.unk500; n != NULL; n = n->next) {
        w->unk4 = n->unk8->unk6C.unkBC;
        w->unkC = n->unk20 >> 1;
        w->unkE = n->unk22 >> 1;
        w->unk50 = 0x80;
        gte_ldv0(&w->unk4);
        gte_rtps();
        gte_stsxy(&w->unk10);
        gte_stsz(&w->unk14);
        w->unk0 = w->unk14 >> 2;
        if (w->unk0 > 8 && w->unk0 < 0x800) {
            w->unkC = w->unkC * cam->unk3C / w->unk14;
            w->unkE = w->unkE * cam->unk40 / w->unk14;
            p = D_8008E5C0.unkA4.unkC;
            if (p >= D_8008E5C0.unkC8.unkC) {
                return;
            }
            p->x0 = p->x2 = w->unk10.vx - w->unkC;
            p->x1 = p->x3 = w->unk10.vx + w->unkC;
            p->y0 = p->y1 = w->unk10.vy - w->unkE;
            p->y2 = p->y3 = w->unk10.vy + w->unkE;
            SetSemiTrans(p, 1);
            img = &D_801F85A4[n->unkC.unk8->unkC[n->unkC.unkC]];
            p->clut = img->unk0[0];
            p->tpage = img->unk20;
            p->u0 = img->unk24[0];
            p->u1 = img->unk24[2];
            p->u2 = img->unk24[4];
            p->u3 = img->unk24[6];
            p->v0 = img->unk24[1];
            p->v1 = img->unk24[3];
            p->v2 = img->unk24[5];
            p->v3 = img->unk24[7];
            setRGB0(p, w->unk50, w->unk50, w->unk50);
            ot = D_8008E5C0.unk0 + w->unk0;
            addPrim(ot, p);
            D_8008E5C0.unkA4.unkC++;
        }
    }
}

void func_80050B00(UnkStruct_800D8DE8 *arg0, UnkStruct_80043310 *cam) {
    s32 top;
    UnkStruct_80050B00 *w;

    top = D_8008EBC8.unk0;
    D_8008EBC8.unk0 = top - 0x15;
    w = (UnkStruct_80050B00 *) &D_8008EBC4[D_8008EBC8.unk0];
    func_800500D4(arg0, w, cam);
    func_80050424(arg0, w, cam);
    func_800507AC(arg0, w, cam);
    func_8004FB54(arg0, w, cam);
    D_8008EBC8.unk0 = top;
}

/* A model's part: its quads and triangles, coloured by D_800D1F5C's
   colour'th; with one, every quad with the one image of that row of
   D_800D8DE8.unkDA. */
void func_80050BA8(UnkStruct_8003D178 *model, s32 colour, s32 one) {
    s32 flip;
    s32 otz;
    UnkStruct_800D1F5C_0 *col;
    UnkStruct_8003D178_1C *q;
    UnkStruct_8003D178_20 *t;
    UnkStruct_801F85A4 *img;
    POLY_FT4 *p;
    POLY_FT3 *p3;
    u32 *ot;
    s32 i;
    s32 j;

    col = &D_800D1F5C.unk0[colour];
    if (D_8008E5C0.unkA4.unkC + model->unk12 >= D_8008E5C0.unkC8.unkC) {
        return;
    }
    j = 0;
    while (1) {
        if (j >= model->unk12) {
            break;
        }
        q = &model->unk1C[j];
        gte_ldv3(&model->unk18[q->unk2[0]], &model->unk18[q->unk2[1]], &model->unk18[q->unk2[3]]);
        gte_rtpt();
        p = D_8008E5C0.unkA4.unkC;
        gte_nclip();
        gte_stopz(&flip);
        if (flip <= 0 && one == 0) {
            goto next0;
        }
        gte_avsz3();
        gte_stotz(&otz);
        if (otz <= 0 || otz >= 0x800) {
            goto next0;
        }
        if (one != 0) {
            img = &D_801F85A4[D_800D8DE8.unkDA[colour][1]];
        } else {
            img = &D_801F85A4[q->unk0];
        }
        SetSemiTrans(p, 0);
        gte_stsxy3_ft4(p);
        gte_ldv0(&model->unk18[q->unk2[2]]);
        gte_rtps();
        gte_stsxy(&p->x3);
        p->tpage = img->unk20;
        if (one != 0) {
            p->u0 = img->unk24[0];
            p->u1 = img->unk24[4];
            p->u2 = img->unk24[2];
            p->u3 = img->unk24[6];
            p->v0 = img->unk24[1];
            p->v1 = img->unk24[5];
            p->v2 = img->unk24[3];
            p->v3 = img->unk24[7];
            p->clut = img->unk0[1];
            p->r0 = col->unk8[0];
            p->g0 = col->unk8[1];
            p->b0 = col->unk8[2];
        } else {
            p->u0 = img->unk24[0] + q->unkA[0];
            p->u1 = img->unk24[0] + q->unkA[1];
            p->u2 = img->unk24[0] + q->unkA[3];
            p->u3 = img->unk24[0] + q->unkA[2];
            p->v0 = img->unk24[1] + q->unkE[0];
            p->v1 = img->unk24[1] + q->unkE[1];
            p->v2 = img->unk24[1] + q->unkE[3];
            p->v3 = img->unk24[1] + q->unkE[2];
            p->clut = img->unk0[0];
            p->r0 = col->unk0[0];
            p->g0 = col->unk0[1];
            p->b0 = col->unk0[2];
        }
        ot = D_8008E5C0.unk0 + otz;
        addPrim(ot, p);
        D_8008E5C0.unkA4.unkC++;
    next0:
        j++;
    }
    if (model->unk14 != 0 && D_8008E5C0.unkA4.unk8 + model->unk14 >= D_8008E5C0.unkC8.unk8) {
        return;
    }
    i = 0;
    while (1) {
        if (i >= model->unk14) {
            break;
        }
        t = &model->unk20[i];
        gte_ldv3(&model->unk18[t->unk2[0]], &model->unk18[t->unk2[1]], &model->unk18[t->unk2[2]]);
        gte_rtpt();
        p3 = D_8008E5C0.unkA4.unk8;
        gte_nclip();
        gte_stopz(&flip);
        if (flip <= 0) {
            goto next1;
        }
        gte_avsz3();
        gte_stotz(&otz);
        if (otz <= 0 || otz >= 0x800) {
            goto next1;
        }
        img = &D_801F85A4[t->unk0];
        SetSemiTrans(p3, 0);
        gte_stsxy3_ft3(p3);
        p3->tpage = img->unk20;
        p3->u0 = img->unk24[0] + t->unk8[0];
        p3->u1 = img->unk24[0] + t->unk8[1];
        p3->u2 = img->unk24[0] + t->unk8[2];
        p3->v0 = img->unk24[1] + t->unkB[0];
        p3->v1 = img->unk24[1] + t->unkB[1];
        p3->v2 = img->unk24[1] + t->unkB[2];
        p3->clut = img->unk0[0];
        p3->r0 = col->unk0[0];
        p3->g0 = col->unk0[1];
        p3->b0 = col->unk0[2];
        ot = D_8008E5C0.unk0 + otz;
        addPrim(ot, p3);
        D_8008E5C0.unkA4.unk8++;
    next1:
        i++;
    }
}

#ifdef NON_MATCHING
/* 246 differing words (us 246, eu 246): the level's map, the index and the addresses of the locals land in other registers */
/* The tree of D_800926FC[0]'s parts at each of the level's unk2869C.unk18
   that is on (unk44), and near (unk48) when one plays, turned by its unk40;
   from the first part of kind 9 on, with the one image. */
void func_8005120C(UnkStruct_800D8DE8 *map, UnkStruct_80043310 *cam, MATRIX *view) {
    UnkStruct_8003D178 *stack[16];
    MATRIX m;
    VECTOR pos;
    UnkStruct_8001DB40 *e;
    UnkStruct_8003D178 *node;
    s32 i;
    s32 depth;
    s32 one;

    i = 0;
    while (1) {
        if (i >= map->unk2869C.unkC) {
            break;
        }
        e = &map->unk2869C.unk18[i];
        if (D_801F8578 < 2 && e->unk48 >= 0xC00) {
            goto next;
        }
        if (e->unk44 == 0) {
            goto next;
        }
        m = *view;
        pos.vx = e->unk0.unk4.vx;
        pos.vy = e->unk0.unk4.vy;
        pos.vz = e->unk0.unk4.vz;
        gte_ldlv0(&pos);
        gte_rtv0tr();
        gte_stlvl(&m.t);
        gte_SetTransMatrix(&m);
        m.m[0][0] = m.m[2][2] = trig_cos(e->unk40);
        m.m[2][0] = trig_sin(e->unk40);
        m.m[0][2] = -m.m[2][0];
        m.m[1][0] = m.m[1][2] = m.m[0][1] = m.m[2][1] = 0;
        m.m[1][1] = 0x1000;
        m.t[0] = m.t[1] = m.t[2] = 0;
        gte_ldclmv(&m.m[0][0]);
        gte_rtir();
        gte_stclmv(&m.m[0][0]);
        gte_ldclmv(&m.m[0][1]);
        gte_rtir();
        gte_stclmv(&m.m[0][1]);
        gte_ldclmv(&m.m[0][2]);
        gte_rtir();
        gte_stclmv(&m.m[0][2]);
        gte_SetRotMatrix(&m);
        gte_ldlv0(&m.t);
        gte_rtv0tr();
        gte_stlvl(&m.t);
        gte_SetTransMatrix(&m);
        depth = 0;
        one = 0;
        stack[0] = D_800926FC[0];
        while (stack[depth] != NULL) {
            node = stack[depth];
            if (node->unk16 == 9) {
                one = 1;
            }
            func_80050BA8(node, e->unk3C, one);
            if (node->unk4 != NULL) {
                stack[depth] = stack[depth]->unk0;
                depth++;
                stack[depth] = node->unk4;
            } else if (node->unk0 != NULL) {
                stack[depth] = stack[depth]->unk0;
            } else {
                depth--;
                if (depth < 0) {
                    break;
                }
                while (depth > 0 && stack[depth] == NULL) {
                    depth--;
                }
            }
        }
        gte_SetRotMatrix(view);
        gte_SetTransMatrix(view);
    next:
        i++;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/34B68", func_8005120C);
#endif

void func_800516DC(s16 angle, POLY_FT4 *p, UnkStruct_801F85A4 *img, s32 x, s32 y) {
    s16 r;

    (void) &angle; /* angle lives on the stack: its address was taken */
    r = (u32) (img->unk2C * 181) >> 8;
    angle = (angle + 0x600) & 0xFFF;
    p->x0 = x + ((trig_cos(angle) * r) >> 11);
    p->y0 = y + ((-trig_sin(angle) * r) >> 12);
    angle = (angle - 0x400) & 0xFFF;
    p->x1 = x + ((trig_cos(angle) * r) >> 11);
    p->y1 = y + ((-trig_sin(angle) * r) >> 12);
    angle = (angle - 0x400) & 0xFFF;
    p->x3 = x + ((trig_cos(angle) * r) >> 11);
    p->y3 = y + ((-trig_sin(angle) * r) >> 12);
    angle = (angle - 0x400) & 0xFFF;
    p->x2 = x + ((trig_cos(angle) * r) >> 11);
    p->y2 = y + ((-trig_sin(angle) * r) >> 12);
}

void func_80051A10(s32 right, UnkStruct_8001D124 *arg1) {
    POLY_F4 *p;
    UnkStruct_801F85A4 *img;
    s32 w;
    s32 h;

    if (D_800D8DE8.unkDA[0][0] >= 0 && D_8008E5C0.unkA4.unk1C + 16 < D_8008E5C0.unkC8.unk1C) {
        img = &D_801F85A4[D_800D8DE8.unkDA[0][0]];
        p = D_8008E5C0.unkA4.unk1C;
        w = (arg1->unkC * img->unk2C) / arg1->unkA;
        SetSemiTrans(p, 0);
        h = D_801F8A88;
        if (right) {
            setXY4(p, D_801F8A70 - w, D_801F8A74 - h, D_801F8A70, D_801F8A74 - h,
                   D_801F8A70 - w, D_801F8A74, D_801F8A70, D_801F8A74);
        } else {
            setXY4(p, D_801F8A70, D_801F8A74 - h, D_801F8A70 + w, D_801F8A74 - h,
                   D_801F8A70, D_801F8A74, D_801F8A70 + w, D_801F8A74);
        }
        setRGB0(p, D_8008EE4C.unk68.r, D_8008EE4C.unk68.g, D_8008EE4C.unk68.b);
        {
            u32 *ot = D_8008E5C0.unk0;
            addPrim(ot + 1, p);
        }
        p = ++D_8008E5C0.unkA4.unk1C;
        SetSemiTrans(p, 0);
        w = img->unk2C;
        h = D_801F8A88;
        if (right) {
            setXY4(p, D_801F8A70 - w, D_801F8A74 - h, D_801F8A70, D_801F8A74 - h,
                   D_801F8A70 - w, D_801F8A74, D_801F8A70, D_801F8A74);
        } else {
            setXY4(p, D_801F8A70, D_801F8A74 - h, D_801F8A70 + w, D_801F8A74 - h,
                   D_801F8A70, D_801F8A74, D_801F8A70 + w, D_801F8A74);
        }
        setRGB0(p, D_8008EE4C.unk6C.r, D_8008EE4C.unk6C.g, D_8008EE4C.unk6C.b);
        {
            u32 *ot = D_8008E5C0.unk0;
            addPrim(ot + 1, p);
        }
        D_8008E5C0.unkA4.unk1C++;
    }
}

void func_80051CD8(s32 right, UnkStruct_8001D124 *arg1) {
    POLY_F4 *p;
    UnkStruct_801F85A4 *img;
    s16 w;
    s16 h;

    if (D_800D8DE8.unkDA[0][0] >= 0) {
        if (D_8008E5C0.unkA4.unk1C + 1 < D_8008E5C0.unkC8.unk1C) {
            p = D_8008E5C0.unkA4.unk1C;
            SetSemiTrans(p, 0);
            img = &D_801F85A4[D_800D8DE8.unkDA[0][0]];
            w = (img->unk2C * arg1->unk2) >> 12;
            h = D_801F8A88;
            if (right) {
                setXY4(p, D_801F8A70 - w, D_801F8A74 - h, D_801F8A70, D_801F8A74 - h,
                       D_801F8A70 - w, D_801F8A74, D_801F8A70, D_801F8A74);
            } else {
                setXY4(p, D_801F8A70, D_801F8A74 - h, w + D_801F8A70, D_801F8A74 - h,
                       D_801F8A70, D_801F8A74, w + D_801F8A70, D_801F8A74);
            }
            if (arg1->unk1 != 0) {
                setRGB0(p, D_8008EE4C.unk1C.r, D_8008EE4C.unk1C.g, D_8008EE4C.unk1C.b);
            } else if (arg1->unk0 != 0 && (arg1->unkA == 0 || arg1->unkC > 0)) {
                setRGB0(p, D_8008EE4C.unk20.r, D_8008EE4C.unk20.g, D_8008EE4C.unk20.b);
            } else {
                setRGB0(p, D_8008EE4C.unk24.r, D_8008EE4C.unk24.g, D_8008EE4C.unk24.b);
            }
            {
                u32 *ot = D_8008E5C0.unk0;
                addPrim(ot + 1, p);
            }
            p = ++D_8008E5C0.unkA4.unk1C;
            SetSemiTrans(p, 0);
            w = img->unk2C;
            h = D_801F8A88;
            if (right) {
                setXY4(p, D_801F8A70 - w, D_801F8A74 - h, D_801F8A70, D_801F8A74 - h,
                       D_801F8A70 - w, D_801F8A74, D_801F8A70, D_801F8A74);
            } else {
                setXY4(p, D_801F8A70, D_801F8A74 - h, w + D_801F8A70, D_801F8A74 - h,
                       D_801F8A70, D_801F8A74, w + D_801F8A70, D_801F8A74);
            }
            setRGB0(p, D_8008EE4C.unk24.r, D_8008EE4C.unk24.g, D_8008EE4C.unk24.b);
            {
                u32 *ot = D_8008E5C0.unk0;
                addPrim(ot + 1, p);
            }
            D_8008E5C0.unkA4.unk1C++;
        }
    }
}

void func_80052024(s32 right, s16 image, s32 arg2) {
    POLY_FT4 *p;
    UnkStruct_801F85A4 *img;
    u32 *ot;

    if (image >= 0) {
        if (D_8008E5C0.unkA4.unkC < D_8008E5C0.unkC8.unkC) {
            p = D_8008E5C0.unkA4.unkC;
            SetSemiTrans(p, 1);
            img = &D_801F85A4[image];
            p->clut = img->unk0[0];
            p->tpage = img->unk20;
            if (right) {
                setXY4(p, D_801F8A70, D_801F8A74 - img->unk32, D_801F8A70 - img->unk2C, D_801F8A74 - img->unk32,
                       D_801F8A70, D_801F8A74, D_801F8A70 - img->unk2C, D_801F8A74);
            } else {
                setXY4(p, D_801F8A70, D_801F8A74 - img->unk32, D_801F8A70 + img->unk2C, D_801F8A74 - img->unk32,
                       D_801F8A70, D_801F8A74, D_801F8A70 + img->unk2C, D_801F8A74);
            }
            D_801F8A74 -= img->unk32;
            p->u0 = img->unk24[0];
            p->u1 = img->unk24[2];
            p->u2 = img->unk24[4];
            p->u3 = img->unk24[6];
            p->v0 = img->unk24[1];
            p->v1 = img->unk24[3];
            p->v2 = img->unk24[5];
            p->v3 = img->unk24[7];
            if (arg2 != 0) {
                setRGB0(p, D_8008EE4C.unk28.r, D_8008EE4C.unk28.g, D_8008EE4C.unk28.b);
            } else {
                setRGB0(p, D_8008EE4C.unk2C.r, D_8008EE4C.unk2C.g, D_8008EE4C.unk2C.b);
            }
            ot = D_8008E5C0.unk0;
            addPrim(ot + 1, p);
            D_8008E5C0.unkA4.unkC++;
        }
    }
}

void func_800522A8(UnkStruct_800219C4 *arg0, SVECTOR pos, CVECTOR color) {
    POLY_F4 *p;
    s16 dx;
    s16 dz;
    s16 angle;
    s16 dist;
    s32 x;
    s32 y;

    p = D_8008E5C0.unkA4.unk1C;
    if (p < D_8008E5C0.unkC8.unk1C) {
        dx = pos.vx - arg0->unk6C.unkBC.vx;
        dz = pos.vz - arg0->unk6C.unkBC.vz;
        angle = ratan2(-dx, dz) - arg0->unk6C.unkB4.vy;
        dist = SquareRoot0((dz >> 7) * (dz >> 7) + (dx >> 7) * (dx >> 7));
        if (dist < 20) {
            setRGB0(p, color.r, color.g, color.b);
            x = D_801F8A80 - ((dist * trig_sin(angle)) >> 11);
            y = D_801F8A84 - ((dist * trig_cos(angle)) >> 12);
            setXY4(p, x - 1, y - 1, x + 1, y - 1, x - 1, y + 1, x + 1, y + 1);
            {
                u32 *ot = D_8008E5C0.unk0;
                addPrim(ot + 1, p);
            }
            D_8008E5C0.unkA4.unk1C++;
        }
    }
}

/* An arrow on the radar towards pos (seen from arg0), one of eight
   images by its direction: kept on the radar's box. */
void func_800524CC(UnkStruct_800219C4 *arg0, SVECTOR pos, CVECTOR color) {
    POLY_FT4 *p;
    UnkStruct_801F85A4 *img;
    s16 dx;
    s16 dz;
    s16 angle;
    s16 dist;
    s16 x;
    s16 y;
    s32 h;
    u16 w;
    s16 image;
    s16 adx;
    s16 ady;
    s16 dir;

    (void) &dir; /* dir lives on the stack: its address was taken */
    p = D_8008E5C0.unkA4.unkC;
    if (p < D_8008E5C0.unkC8.unkC) {
        dz = pos.vz - arg0->unk6C.unkBC.vz;
        dx = pos.vx - arg0->unk6C.unkBC.vx;
        dist = SquareRoot0((dz >> 7) * (dz >> 7) + (dx >> 7) * (dx >> 7));
        angle = ratan2(-dx, dz) - arg0->unk6C.unkB4.vy;
        x = D_801F8A80 - ((dist * trig_sin(angle)) >> 11);
        y = D_801F8A84 - ((dist * trig_cos(angle)) >> 12);
        dir = ((u16) (angle + 0x100) & 0xFFF) >> 9;
        if (D_800D8DE8.unk146[0] >= 0) {
            img = &D_801F85A4[D_800D8DE8.unk146[0]];
            h = img->unk32 >> 1;
            image = D_800D8DE8.unk146[dir];
            w = img->unk2C;
            if (image >= 0) {
                img = &D_801F85A4[image];
                p->clut = img->unk0[0];
                p->tpage = img->unk20;
                SetSemiTrans(p, 1);
                setRGB0(p, color.r, color.g, color.b);
                /* inside the radar's box: onto its nearest side */
                if (x > D_801F8A80 - D_801F8A78 && x < D_801F8A80 + D_801F8A78 &&
                    y > D_801F8A84 - (D_801F8A78 >> 1) && y < D_801F8A84 + (D_801F8A78 >> 1)) {
                    ady = D_801F8A84 - y;
                    ady = ady < 0 ? -ady : ady;
                    adx = D_801F8A80 - x;
                    adx = adx < 0 ? -adx : adx;
                    if ((u16) ady > (u16) adx) {
                        if (y <= D_801F8A84) {
                            y = D_801F8A84 - (D_801F8A78 >> 1);
                        } else {
                            y = D_801F8A84 + (D_801F8A78 >> 1);
                        }
                    } else {
                        if (x < D_801F8A80) {
                            x = D_801F8A80 - D_801F8A78;
                        } else {
                            x = D_801F8A80 + D_801F8A78;
                        }
                    }
                } else {
                    if (x < D_801F8A80 - D_801F8A78) {
                        x = D_801F8A80 - D_801F8A78;
                    }
                    if (x > D_801F8A80 + D_801F8A78) {
                        x = D_801F8A80 + D_801F8A78;
                    }
                    if (y < D_801F8A84 - (D_801F8A78 >> 1)) {
                        y = D_801F8A84 - (D_801F8A78 >> 1);
                    }
                    if (y > D_801F8A84 + (D_801F8A78 >> 1)) {
                        y = D_801F8A84 + (D_801F8A78 >> 1);
                    }
                }
                p->x0 = p->x2 = x - w;
                p->y0 = p->y1 = y - h;
                p->x1 = p->x3 = x + w;
                p->y2 = p->y3 = y + h;
                p->u0 = img->unk24[0];
                p->u1 = img->unk24[2];
                p->u2 = img->unk24[4];
                p->u3 = img->unk24[6];
                p->v0 = img->unk24[1];
                p->v1 = img->unk24[3];
                p->v2 = img->unk24[5];
                p->v3 = img->unk24[7];
                {
                    u32 *ot = D_8008E5C0.unk0;
                    addPrim(ot + 1, p);
                }
                D_8008E5C0.unkA4.unkC++;
            }
        }
    }
}

#if VERSION_EU
/* A grid over the screen, lines from black to white every 0x20 pixels. */
void func_80052A88_eu(void) {
    LINE_G2 *p;
    s32 i;

    if (D_8008E5C0.unkA4.unk20 + 32 >= D_8008E5C0.unkC8.unk20) {
        return;
    }
    for (i = 0; i < 0x100; i += 0x20) {
        p = D_8008E5C0.unkA4.unk20;
        p->x0 = 0;
        p->x1 = 0x200;
        p->y0 = p->y1 = i;
        p->r0 = 0;
        p->r1 = 0xFF;
        p->g0 = 0;
        p->g1 = 0xFF;
        p->b0 = 0;
        p->b1 = 0xFF;
        {
            u32 *ot = D_8008E5C0.unk0;
            addPrim(ot + 1, p);
        }
        D_8008E5C0.unkA4.unk20++;
    }
    for (i = 0; i < 0x200; i += 0x20) {
        p = D_8008E5C0.unkA4.unk20;
        p->y0 = 0;
        p->y1 = 0x100;
        p->x0 = p->x1 = i;
        p->r0 = 0;
        p->r1 = 0xFF;
        p->g0 = 0;
        p->g1 = 0xFF;
        p->b0 = 0;
        p->b1 = 0xFF;
        {
            u32 *ot = D_8008E5C0.unk0;
            addPrim(ot + 1, p);
        }
        D_8008E5C0.unkA4.unk20++;
    }
}
#endif

/* The radar, centred on unit, when the level has a map image (unkBC): a dot
   for each of D_80101484.unk18's that went off (but those 500 to 550), an
   arrow to the first unit found from one of spawn points 500 to 505 that
   D_800D1EFC has, the places (with arrows to them, one player), an arrow
   to the other player (two), the mark at its centre, its box, the units
   on it (those ahead within an eighth of a turn noted in D_8009344C, the
   nearest in unk558 and unk55C, its distance in unk554) and its ring,
   turned by the heading. */
void func_8005292C(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *unit) {
    s32 unused[4];
    CVECTOR col;
    CVECTOR col2;
    s16 ang;
    s16 rel;
    UnkStruct_801F85A4 *img;
    s32 i;
    s32 j;
    s32 k;
    UnkStruct_800219C4 *u;
    s32 x;
    s32 y;
    s16 dist;
    s32 r;
    POLY_F4 *f4;

    (void) &ang; /* ang and rel live on the stack: their addresses were taken */
    (void) &rel;
    for (k = 0; k < 4; k++) {
        D_8009344C[D_801F857C + 1][k] = NULL;
        unused[k] = 0x7D00;
    }
    unit->unk55C = NULL;
    unit->unk558 = NULL;
    unit->unk554 = 0x7D00;
    if (map->unkBC < 0) {
        return;
    }
    D_801F8A80 = D_801F8A78 + 0x18;
    D_801F8A84 = D_801F8A74 - D_801F8A7C;
    img = &D_801F85A4[map->unkBC];
    col.r = D_8008EE4C.unk50[D_801F8A8C].r;
    col.g = D_8008EE4C.unk50[D_801F8A8C].g;
    col.b = D_8008EE4C.unk50[D_801F8A8C].b;
    for (i = 0; i < map->unk2869C.unkC; i++) {
        if (map->unk2869C.unk18[i].unk44 != 0 && (u32) (map->unk2869C.unk18[i].unk0.unk0 - 500) > 50) {
            func_800522A8(unit, map->unk2869C.unk18[i].unk0.unk4, col);
        }
    }
    col.r = D_8008EE4C.unk48[D_801F8A8C].r;
    col.g = D_8008EE4C.unk48[D_801F8A8C].g;
    col.b = D_8008EE4C.unk48[D_801F8A8C].b;
    j = 0;
    while (1) {
        if (j >= 6) {
            break;
        }
        if (D_800D1EFC[j].unk0 != 0) {
            i = 0;
            while (1) {
                if (i >= map->unk2869C.unk8) {
                    break;
                }
                if (map->unk2869C.unk14[i].unk0.unk0 == j + 500) {
                    UnkStruct_800219C4 *v;

                    for (v = D_800B77AC; v != NULL; v = v->next) {
                        if (v->unk564 == &map->unk2869C.unk14[i]) {
                            func_800524CC(unit, v->unk6C.unkBC, col);
                            goto found;
                        }
                    }
                }
                i++;
            }
        }
        j++;
    }
found:
    col2.r = D_8008EE4C.unk58[D_801F8A8C].r;
    col2.g = D_8008EE4C.unk58[D_801F8A8C].g;
    col2.b = D_8008EE4C.unk58[D_801F8A8C].b;
    col.r = D_8008EE4C.unk60[D_801F8A8C].r;
    col.g = D_8008EE4C.unk60[D_801F8A8C].g;
    col.b = D_8008EE4C.unk60[D_801F8A8C].b;
    if (D_801F8578 == 1) {
        for (i = 0; i < map->unk2869C.unk10; i++) {
            if (map->unk2869C.unk1C[i].unkA != 0) {
                /* a place's first 8 bytes are an SVECTOR (game/level.h's
                   UnkStruct_801014A0 has them as four s16s) */
                func_800522A8(unit, *(SVECTOR *) &map->unk2869C.unk1C[i], col);
                func_800524CC(unit, *(SVECTOR *) &map->unk2869C.unk1C[i], col2);
            }
        }
    }
    if (D_801F8578 == 2 && unit->unk568 != 0) {
        s32 n = unit->unk568 == 1; /* the other player */
        UnkStruct_800219C4 *other = D_80101484.unk0[n];

        if (other != NULL) {
            col.r = col.g = col.b = 0x80;
            func_800524CC(unit, other->unk6C.unkBC, col);
        }
    }
    {
        POLY_G3 *p;

        x = D_801F8A80;
        y = D_801F8A84;
        p = D_8008E5C0.unkA4.unk10;
        if (p < D_8008E5C0.unkC8.unk10) {
            p->r0 = D_8008EE4C.unk30[D_801F8A8C].r;
            p->g0 = D_8008EE4C.unk30[D_801F8A8C].g;
            p->b0 = D_8008EE4C.unk30[D_801F8A8C].b;
            p->r1 = D_8008EE4C.unk30[D_801F8A8C].r;
            p->g1 = D_8008EE4C.unk30[D_801F8A8C].g;
            p->b1 = D_8008EE4C.unk30[D_801F8A8C].b;
            p->r2 = D_8008EE4C.unk30[D_801F8A8C].r;
            p->g2 = D_8008EE4C.unk30[D_801F8A8C].g;
            p->b2 = D_8008EE4C.unk30[D_801F8A8C].b;
            p->x0 = x;
            p->y0 = y - 3;
            p->x1 = x + 3;
            p->y1 = y + 4;
            p->x2 = x - 3;
            p->y2 = y + 4;
            {
                u32 *ot = D_8008E5C0.unk0;
                addPrim(ot + 1, p);
            }
            D_8008E5C0.unkA4.unk10++;
        }
    }
    if (D_8008E5C0.unkA4.unk20 + 4 < D_8008E5C0.unkC8.unk20) {
        LINE_G2 *p;

        p = D_8008E5C0.unkA4.unk20;
        p->x0 = p->x1 = D_801F8A80 - D_801F8A78;
        p->y0 = D_801F8A84 - (D_801F8A78 >> 1);
        p->y1 = D_801F8A84 + (D_801F8A78 >> 1);
        p->r0 = p->r1 = D_8008EE84[0].r;
        p->g0 = p->g1 = D_8008EE84[0].g;
        p->b0 = p->b1 = D_8008EE84[0].b;
        {
            u32 *ot = D_8008E5C0.unk0;
            addPrim(ot + 1, p);
        }
        p = ++D_8008E5C0.unkA4.unk20;
        p->x0 = p->x1 = D_801F8A80 + D_801F8A78;
        p->y0 = D_801F8A84 - (D_801F8A78 >> 1);
        p->y1 = D_801F8A84 + (D_801F8A78 >> 1);
        p->r0 = p->r1 = D_8008EE84[0].r;
        p->g0 = p->g1 = D_8008EE84[0].g;
        p->b0 = p->b1 = D_8008EE84[0].b;
        {
            u32 *ot = D_8008E5C0.unk0;
            addPrim(ot + 1, p);
        }
        p = ++D_8008E5C0.unkA4.unk20;
        p->x0 = D_801F8A80 - D_801F8A78;
        p->x1 = D_801F8A80 + D_801F8A78;
        p->y0 = p->y1 = D_801F8A84 - (D_801F8A78 >> 1);
        p->r0 = p->r1 = D_8008EE84[1].r;
        p->g0 = p->g1 = D_8008EE84[1].g;
        p->b0 = p->b1 = D_8008EE84[1].b;
        {
            u32 *ot = D_8008E5C0.unk0;
            addPrim(ot + 1, p);
        }
        p = ++D_8008E5C0.unkA4.unk20;
        p->x0 = D_801F8A80 - D_801F8A78;
        p->x1 = D_801F8A80 + D_801F8A78;
        p->y0 = p->y1 = D_801F8A84 + (D_801F8A78 >> 1);
        p->r0 = p->r1 = D_8008EE84[1].r;
        p->g0 = p->g1 = D_8008EE84[1].g;
        p->b0 = p->b1 = D_8008EE84[1].b;
        {
            u32 *ot = D_8008E5C0.unk0;
            addPrim(ot + 1, p);
        }
        D_8008E5C0.unkA4.unk20++;
    }
    u = D_800B77AC;
    while (1) {
        if (u == NULL) {
            break;
        }
        if (u->unk2B6 == 0 && u != unit) {
            f4 = D_8008E5C0.unkA4.unk1C;
            if (f4 >= D_8008E5C0.unkC8.unk1C) {
                return;
            }
            ang = u->unk294[D_801F857C] & 0xFFF;
            ang -= unit->unk6C.unkB4.vy;
            dist = u->unk29C[D_801F857C] >> 7;
            rel = (ang - (unit->unk20C.unk0.unk2C >> 12)) & 0xFFF;
            if (rel > 0x800) {
                rel -= 0x1000;
            }
            if (u->unk298[D_801F857C] != 0 && u->unk53C != 0 && rel > -0x200 && rel < 0x200) {
                if (dist < unit->unk554) {
                    unit->unk55C = u;
                    unit->unk558 = u;
                    unit->unk554 = dist;
                }
                for (k = 0; k < 4; k++) {
                    if (D_8009344C[D_801F857C + 1][k] == NULL) {
                        D_8009344C[D_801F857C + 1][k] = u;
                        break;
                    }
                }
            }
            if (u->unk540 & 0x80) {
                x = D_801F8A80 - ((dist * trig_sin(ang)) >> 11);
                y = D_801F8A84 - ((dist * trig_cos(ang)) >> 12);
                if (x > D_801F8A80 - D_801F8A78 && x < D_801F8A80 + D_801F8A78 &&
                    y > D_801F8A84 - (D_801F8A78 >> 1) && y < D_801F8A84 + (D_801F8A78 >> 1)) {
                    f4->r0 = D_8008EE4C.unk40[D_801F8A8C].r;
                    f4->g0 = D_8008EE4C.unk40[D_801F8A8C].g;
                    f4->b0 = D_8008EE4C.unk40[D_801F8A8C].b;
                    f4->x0 = x - 2;
                    f4->y0 = y - 1;
                    f4->x1 = x + 2;
                    f4->y1 = y - 1;
                    f4->x2 = x - 2;
                    f4->y2 = y + 1;
                    f4->x3 = x + 2;
                    f4->y3 = y + 1;
                    {
                        u32 *ot = D_8008E5C0.unk0;
                        addPrim(ot + 1, f4);
                    }
                    D_8008E5C0.unkA4.unk1C++;
                }
            }
        }
        u = u->next;
    }
    {
        POLY_FT4 *p;

        if (D_8008E5C0.unkA4.unkC >= D_8008E5C0.unkC8.unkC) {
            return;
        }
        p = D_8008E5C0.unkA4.unkC;
        SetSemiTrans(p, 1);
        p->clut = img->unk0[0];
        p->tpage = img->unk20;
        r = 0x10;
        x = img->unk24[4] + ((s8) (unit->unk6C.unkBC.vx >> 8) + r);
        y = img->unk24[5] - ((s8) (unit->unk6C.unkBC.vz >> 8) + r);
        ang = ((unit->unk6C.unk60.unk0.unk2C >> 12) + 0x600) & 0xFFF;
        p->u0 = x + ((trig_cos(ang) * r) >> 12);
        p->v0 = y + ((-trig_sin(ang) * r) >> 12);
        ang = (ang - 0x400) & 0xFFF;
        p->u1 = x + ((trig_cos(ang) * r) >> 12);
        p->v1 = y + ((-trig_sin(ang) * r) >> 12);
        ang = (ang - 0x400) & 0xFFF;
        p->u3 = x + ((trig_cos(ang) * r) >> 12);
        p->v3 = y + ((-trig_sin(ang) * r) >> 12);
        ang = (ang - 0x400) & 0xFFF;
        p->u2 = x + ((trig_cos(ang) * r) >> 12);
        p->v2 = y + ((-trig_sin(ang) * r) >> 12);
        p->x0 = D_801F8A80 - D_801F8A78;
        p->x2 = D_801F8A80 - D_801F8A78;
        p->x1 = D_801F8A80 + D_801F8A78;
        p->x3 = D_801F8A80 + D_801F8A78;
        p->y0 = D_801F8A84 - (D_801F8A78 >> 1);
        p->y1 = D_801F8A84 - (D_801F8A78 >> 1);
        p->y2 = D_801F8A84 + (D_801F8A78 >> 1);
        p->y3 = D_801F8A84 + (D_801F8A78 >> 1);
        p->r0 = D_8008EE4C.unk70.r;
        p->g0 = D_8008EE4C.unk70.g;
        p->b0 = D_8008EE4C.unk70.b;
        {
            u32 *ot = D_8008E5C0.unk0;
            addPrim(ot + 1, p);
        }
        D_8008E5C0.unkA4.unkC++;
    }
}

void func_80053B2C(UnkStruct_800D8DE8 *arg0, UnkStruct_800219C4 *arg1) {
    POLY_FT4 *p;
    UnkStruct_801F85A4 *img;
    s32 x;
    s32 y;

    if (arg0->unkC8 >= 0 && arg1->unk558 != NULL && (arg1->unk558->unk540 & 0x80)) {
        p = D_8008E5C0.unkA4.unkC;
        if (p < D_8008E5C0.unkC8.unkC) {
            SetSemiTrans(p, 1);
            img = &D_801F85A4[arg0->unkC8];
            p->clut = img->unk0[0];
            p->tpage = img->unk20;
            x = arg1->unk558->unk538 - (img->unk2C >> 1);
            y = arg1->unk558->unk53A - (img->unk32 >> 1);
            setXY4(p, x, y, img->unk2C + x, y, x, img->unk32 + y, img->unk2C + x, img->unk32 + y);
            p->u0 = img->unk24[0];
            p->u1 = img->unk24[2];
            p->u2 = img->unk24[4];
            p->u3 = img->unk24[6];
            p->v0 = img->unk24[1];
            p->v1 = img->unk24[3];
            p->v2 = img->unk24[5];
            p->v3 = img->unk24[7];
            setRGB0(p, D_8008EE4C.unk74.r, D_8008EE4C.unk74.g, D_8008EE4C.unk74.b);
            {
                u32 *ot = D_8008E5C0.unk0;
                addPrim(ot + 1, p);
            }
            D_8008E5C0.unkA4.unkC++;
            if (arg1->unk558->unk564 != NULL && (u32) (arg1->unk558->unk564->unk0.unk0 - 500) < 6) {
                if (func_8005A6C8(&D_8008EBD0, 0) != 25) {
                    func_8005A644(&D_8008EBD0, 24, D_801F857C + 1, 0);
                }
            } else {
                func_8005A688(&D_8008EBD0, 24, D_801F857C + 1, 0);
            }
        }
    }
}

void func_80053DE0(UnkStruct_800D8DE8 *arg0, UnkStruct_800219C4 *arg1) {
    POLY_FT4 *p;
    UnkStruct_801F85A4 *img;
    s32 x;
    s32 y;

    if (arg0->unkC6 >= 0 && arg1->unkC == 0 && func_80021330(arg1) != 0) {
        p = D_8008E5C0.unkA4.unkC;
        if (p < D_8008E5C0.unkC8.unkC) {
            SetSemiTrans(p, 1);
            img = &D_801F85A4[arg0->unkC6];
            p->clut = img->unk0[0];
            p->tpage = img->unk20;
            x = (D_801F85DC - img->unk2C) >> 1;
            y = (D_801F85D8 - img->unk32) >> 1;
            setXY4(p, x, y, img->unk2C + x, y, x, img->unk32 + y, img->unk2C + x, img->unk32 + y);
            p->u0 = img->unk24[0];
            p->u1 = img->unk24[2];
            p->u2 = img->unk24[4];
            p->u3 = img->unk24[6];
            p->v0 = img->unk24[1];
            p->v1 = img->unk24[3];
            p->v2 = img->unk24[5];
            p->v3 = img->unk24[7];
            setRGB0(p, D_8008EE4C.unk74.r, D_8008EE4C.unk74.g, D_8008EE4C.unk74.b);
            {
                u32 *ot = D_8008E5C0.unk0;
                addPrim(ot + 1, p);
            }
            D_8008E5C0.unkA4.unkC++;
        }
    }
}

/* a message at the top of the screen, on the left or on the right */
static inline void func_80053FF4_draw(UnkStruct_80062DA0 *t, char *s, s32 right) {
    s16 x;
    s16 y;

    t->unk28 = &D_80085CC4;
    t->unk4 = 1;
    t->unk6 = 1;
    t->unk8 = 0;
    t->unk10 = 0xC0;
    t->unk12 = 0xC0;
    t->unk14 = 0xC0;
    if (right) {
        x = D_801F85DC - func_80062660(t, s) - 0x20;
    } else {
        x = 0x20;
    }
    y = func_800625D0(t) * 2;
    if (x >= 0) {
        t->unk0 = x;
        t->unkC = x;
    }
    if (y >= 0) {
        t->unk2 = y;
        t->unkE = y;
    }
    func_800628CC(t, s, -1, -1);
}

void func_80053FF4(UnkStruct_800D8DE8 *arg0, UnkStruct_800219C4 *arg1) {
    UnkStruct_80062DA0 t1;
    UnkStruct_80062DA0 t2;
    char *s;

    s = func_8005A8AC(&D_8008EBD0, 2);
    if (s != NULL) {
        func_80062DA0(&t1, 1);
        func_80053FF4_draw(&t1, s, 0);
        if (D_801F8578 == 2 && D_80085CA0[D_801F8580] != 0) {
            return;
        }
    }
    s = func_8005A8AC(&D_8008EBD0, 1);
    if (s != NULL) {
        func_80062DA0(&t2, 1);
        func_80053FF4_draw(&t2, s, 1);
    }
}

#ifdef NON_MATCHING
/* 132 differing words (us 132, eu 132): the debug line keeps " " and "  " in s0 and s1 and its text in s2; here the text is in s0 and the strings are loaded each time */
/* a message in the middle of the screen */
static inline void func_800541AC_centre(UnkStruct_80062DA0 *t, char *s) {
    s16 x;
    s16 y;

    t->unk28 = &D_80085CC4;
    t->unk4 = 1;
    t->unk6 = 1;
    t->unk8 = 0;
    t->unk10 = 0xC0;
    t->unk12 = 0xC0;
    t->unk14 = 0xC0;
    x = (D_801F85DC - (s16) func_80062660(t, s)) >> 1;
    y = (D_801F85D8 - (s16) func_800625D0(t)) >> 1;
    if (x >= 0) {
        t->unk0 = x;
        t->unkC = x;
    }
    if (y >= 0) {
        t->unk2 = y;
        t->unkE = y;
    }
    func_800628CC(t, s, -1, -1);
}

/* a message at the top of the screen, in the middle */
static inline void func_800541AC_top(UnkStruct_80062DA0 *t, char *s) {
    s16 x;

    t->unk28 = &D_80085CC4;
    t->unk4 = 1;
    t->unk6 = 1;
    t->unk8 = 0;
    t->unk10 = 0xC0;
    t->unk12 = 0xC0;
    t->unk14 = 0xC0;
    x = (D_801F85DC - (s16) func_80062660(t, s)) >> 1;
    if (x >= 0) {
        t->unk0 = x;
        t->unkC = x;
    }
    t->unk2 = 0x20;
    t->unkE = 0x20;
    func_80062DDC(t);
    func_800628CC(t, s, -1, -1);
    func_80062DFC(t);
}

/* a number, then a string */
static inline void func_800541AC_numstr(UnkStruct_80062DA0 *t, s32 n, char *s) {
    func_80062868(t, n, -1, -1);
    func_800628CC(t, s, -1, -1);
}

/* the debug line: positions, the frame's primitives and times, the heap */
static inline void func_800541AC_debug(UnkStruct_80062DA0 *t, UnkStruct_800219C4 *unit) {
    s16 x;
    s16 y;
    s32 n;

    t->unk28 = &D_80085CD0;
    t->unk4 = 1;
    t->unk6 = 1;
    t->unk8 = 0;
    t->unk10 = 0x80;
    t->unk12 = 0x80;
    t->unk14 = 0x80;
    x = 0x18;
#if VERSION_EU
    y = 0x14;
#else
    y = 0x10;
#endif
    if (x >= 0) {
        t->unk0 = x;
        t->unkC = x;
    }
    if (y >= 0) {
        t->unk2 = y;
        t->unkE = y;
    }
    func_80062DDC(t);
    func_800541AC_numstr(t, D_801F864C.vx >> 8, " ");
    func_800541AC_numstr(t, D_801F864C.vz >> 8, "  ");
    func_800541AC_numstr(t, unit->unk6C.unkBC.vx >> 8, " ");
    func_80062868(t, unit->unk6C.unkBC.vz >> 8, -1, -1);
    func_800625FC(t);
    func_800541AC_numstr(t, D_801F8542, ", ");
    func_8001CE44(&D_80085CE8);
    func_80062868(t,
                  D_8008E5C0.unk80.unk0 + D_8008E5C0.unk80.unk4 + D_8008E5C0.unk80.unk8 + D_8008E5C0.unk80.unkC +
                      D_8008E5C0.unk80.unk10 + D_8008E5C0.unk80.unk14 + D_8008E5C0.unk80.unk18 +
                      D_8008E5C0.unk80.unk1C,
                  -1, -1);
    func_800628CC(t, "  ", -1, -1);
    func_80062868(t, D_801F8638, -1, -1);
    func_800625FC(t);
    func_800541AC_numstr(t, func_80062F38(2), "  ");
    n = heap_free(&D_8010304C);
    if (n > 0) {
        func_80062868(t, n, -1, -1);
    } else {
        func_800628CC(t, "MEMORY OVERFLOW", -1, -1);
    }
    func_80062DFC(t);
}

/* The messages in the middle of the screen, and the debug line of numbers
   (D_801F863C 2). */
void func_800541AC(UnkStruct_800D8DE8 *arg0, UnkStruct_800219C4 *arg1) {
    UnkStruct_80062DA0 t1;
    UnkStruct_80062DA0 t2;
    UnkStruct_80062DA0 t3;
    char *s;

    s = NULL;
    if (D_801F8544 == 14) {
        switch (D_801F8548) {
        case 5:
        case 6:
            func_8005A644(&D_8008EBD0, 0x22, arg1->unk568, 0);
            s = func_8005A8AC(&D_8008EBD0, 0);
            goto draw;
        case 4:
            func_8005A644(&D_8008EBD0, 0x1E, arg1->unk568, 0);
            s = func_8005A8AC(&D_8008EBD0, 0);
            goto draw;
        case 2:
            func_8005A644(&D_8008EBD0, 0x1F, arg1->unk568, 0);
            s = func_8005A8AC(&D_8008EBD0, 0);
            goto draw;
        case 3:
            func_8005A644(&D_8008EBD0, 8, arg1->unk568, 0);
            s = func_8005A8AC(&D_8008EBD0, 0);
            goto draw;
        case 0:
            if (arg1->unk568 == 1) {
                func_8005A644(&D_8008EBD0, 0x1D, 1, 0);
            } else {
                func_8005A644(&D_8008EBD0, 0x21, arg1->unk568, 0);
            }
            s = func_8005A740(&D_8008EBD0, 0, D_801F8598[arg1->unk568]);
            goto draw;
        case 1:
            if (arg1->unk568 == 2) {
                func_8005A644(&D_8008EBD0, 0x1D, 2, 0);
            } else {
                func_8005A644(&D_8008EBD0, 0x21, arg1->unk568, 0);
            }
            s = func_8005A740(&D_8008EBD0, 0, D_801F8598[arg1->unk568]);
            goto draw;
        default:
            goto draw;
        }
    }
    s = func_8005A8AC(&D_8008EBD0, 0);
draw:
    if (s != NULL) {
        func_80062DA0(&t1, 2);
        func_800541AC_centre(&t1, s);
    }
    if (D_801F8570 != 0) {
        func_8005A644(&D_8008EBD0, 0x2B, arg1->unk568, 3);
    }
    s = func_8005A8AC(&D_8008EBD0, 3);
    if (s != NULL) {
        func_80062DA0(&t2, 2);
        func_800541AC_top(&t2, s);
    }
    if (D_801F863C == 2) {
        func_80062DA0(&t3, 0);
        func_800541AC_debug(&t3, arg1);
    }
}
#else
/* a message in the middle of the screen */
static inline void func_800541AC_centre(UnkStruct_80062DA0 *t, char *s) {
    s16 x;
    s16 y;

    t->unk28 = &D_80085CC4;
    t->unk4 = 1;
    t->unk6 = 1;
    t->unk8 = 0;
    t->unk10 = 0xC0;
    t->unk12 = 0xC0;
    t->unk14 = 0xC0;
    x = (D_801F85DC - (s16) func_80062660(t, s)) >> 1;
    y = (D_801F85D8 - (s16) func_800625D0(t)) >> 1;
    if (x >= 0) {
        t->unk0 = x;
        t->unkC = x;
    }
    if (y >= 0) {
        t->unk2 = y;
        t->unkE = y;
    }
    func_800628CC(t, s, -1, -1);
}

/* a message at the top of the screen, in the middle */
static inline void func_800541AC_top(UnkStruct_80062DA0 *t, char *s) {
    s16 x;

    t->unk28 = &D_80085CC4;
    t->unk4 = 1;
    t->unk6 = 1;
    t->unk8 = 0;
    t->unk10 = 0xC0;
    t->unk12 = 0xC0;
    t->unk14 = 0xC0;
    x = (D_801F85DC - (s16) func_80062660(t, s)) >> 1;
    if (x >= 0) {
        t->unk0 = x;
        t->unkC = x;
    }
    t->unk2 = 0x20;
    t->unkE = 0x20;
    func_80062DDC(t);
    func_800628CC(t, s, -1, -1);
    func_80062DFC(t);
}

/* The messages in the middle of the screen, and the debug line of numbers
   (D_801F863C 2). */
void func_800541AC(UnkStruct_800D8DE8 *arg0, UnkStruct_800219C4 *arg1) {
    UnkStruct_80062DA0 t1;
    UnkStruct_80062DA0 t2;
    UnkStruct_80062DA0 t3;
    char *s;

    s = NULL;
    if (D_801F8544 == 14) {
        switch (D_801F8548) {
        case 5:
        case 6:
            func_8005A644(&D_8008EBD0, 0x22, arg1->unk568, 0);
            s = func_8005A8AC(&D_8008EBD0, 0);
            goto draw;
        case 4:
            func_8005A644(&D_8008EBD0, 0x1E, arg1->unk568, 0);
            s = func_8005A8AC(&D_8008EBD0, 0);
            goto draw;
        case 2:
            func_8005A644(&D_8008EBD0, 0x1F, arg1->unk568, 0);
            s = func_8005A8AC(&D_8008EBD0, 0);
            goto draw;
        case 3:
            func_8005A644(&D_8008EBD0, 8, arg1->unk568, 0);
            s = func_8005A8AC(&D_8008EBD0, 0);
            goto draw;
        case 0:
            if (arg1->unk568 == 1) {
                func_8005A644(&D_8008EBD0, 0x1D, 1, 0);
            } else {
                func_8005A644(&D_8008EBD0, 0x21, arg1->unk568, 0);
            }
            s = func_8005A740(&D_8008EBD0, 0, D_801F8598[arg1->unk568]);
            goto draw;
        case 1:
            if (arg1->unk568 == 2) {
                func_8005A644(&D_8008EBD0, 0x1D, 2, 0);
            } else {
                func_8005A644(&D_8008EBD0, 0x21, arg1->unk568, 0);
            }
            s = func_8005A740(&D_8008EBD0, 0, D_801F8598[arg1->unk568]);
            goto draw;
        default:
            goto draw;
        }
    }
    s = func_8005A8AC(&D_8008EBD0, 0);
draw:
    if (s != NULL) {
        func_80062DA0(&t1, 2);
        func_800541AC_centre(&t1, s);
    }
    if (D_801F8570 != 0) {
        func_8005A644(&D_8008EBD0, 0x2B, arg1->unk568, 3);
    }
    s = func_8005A8AC(&D_8008EBD0, 3);
    if (s != NULL) {
        func_80062DA0(&t2, 2);
        func_800541AC_top(&t2, s);
    }
    if (D_801F863C == 2) {
        func_80062DA0(&t3, 0);
        /* the debug line: positions, the frame's primitives and times, the heap */
        {
            s16 x;
            s16 y;
            s32 n;

            t3.unk28 = &D_80085CD0;
            t3.unk4 = 1;
            t3.unk6 = 1;
            t3.unk8 = 0;
            t3.unk10 = 0x80;
            t3.unk12 = 0x80;
            t3.unk14 = 0x80;
            x = 0x18;
#if VERSION_EU
            y = 0x14;
#else
            y = 0x10;
#endif
            if (x >= 0) {
                t3.unk0 = x;
                t3.unkC = x;
            }
            if (y >= 0) {
                t3.unk2 = y;
                t3.unkE = y;
            }
            func_80062DDC(&t3);
            func_80062868(&t3, D_801F864C.vx >> 8, -1, -1);
            func_800628CC(&t3, " ", -1, -1);
            func_80062868(&t3, D_801F864C.vz >> 8, -1, -1);
            func_800628CC(&t3, "  ", -1, -1);
            func_80062868(&t3, arg1->unk6C.unkBC.vx >> 8, -1, -1);
            func_800628CC(&t3, " ", -1, -1);
            func_80062868(&t3, arg1->unk6C.unkBC.vz >> 8, -1, -1);
            func_800625FC(&t3);
            func_80062868(&t3, D_801F8542, -1, -1);
            func_800628CC(&t3, ", ", -1, -1);
            func_8001CE44(&D_80085CE8);
            func_80062868(&t3,
                          D_8008E5C0.unk80.unk0 + D_8008E5C0.unk80.unk4 + D_8008E5C0.unk80.unk8 + D_8008E5C0.unk80.unkC +
                              D_8008E5C0.unk80.unk10 + D_8008E5C0.unk80.unk14 + D_8008E5C0.unk80.unk18 +
                              D_8008E5C0.unk80.unk1C,
                          -1, -1);
            func_800628CC(&t3, "  ", -1, -1);
            func_80062868(&t3, D_801F8638, -1, -1);
            func_800625FC(&t3);
            func_80062868(&t3, func_80062F38(2), -1, -1);
            func_800628CC(&t3, "  ", -1, -1);
            n = heap_free(&D_8010304C);
            if (n > 0) {
                func_80062868(&t3, n, -1, -1);
            } else {
                func_800628CC(&t3, "MEMORY OVERFLOW", -1, -1);
            }
            func_80062DFC(&t3);
        }
    }
}
#endif

void func_800547B8(UnkStruct_800D8DE8 *arg0, UnkStruct_800219C4 *arg1) {
    if (arg1->unk580 == 0) {
        func_80053DE0(arg0, arg1);
        func_80053B2C(arg0, arg1);
        func_800541AC(arg0, arg1);
        func_80053FF4(arg0, arg1);
    }
}

/* func_80054820's: c set to D_801F8870's k-th colour (its words are CVECTORs;
   1C4B8 declares it s32 *) */
static inline void func_80054820_colour(CVECTOR *c, s32 k) {
    c->r = ((CVECTOR *) D_801F8870)[k].r;
    c->g = ((CVECTOR *) D_801F8870)[k].g;
    c->b = ((CVECTOR *) D_801F8870)[k].b;
}

/* func_80054820's: x from the screen's right, y up from the HUD's pen */
static inline s32 func_80054820_x(s32 w) {
    return D_801F85DC - w;
}

static inline s32 func_80054820_y(s32 h) {
    return D_801F8A74 - h;
}

/* func_80054820's: an angle turned by d */
static inline void func_80054820_turn(s16 *a, s32 d) {
    *a = (*a + d) & 0xFFF;
}

/* The radar: the player's CLUT of the four sides' colours (D_800D2180's
   entries from D_801F887C's tables, by how much of each side is left)
   loaded, then the radar's images, around its centre (D_801F8A80,
   D_801F8A84): the ring turned by the heading, the quad of the four
   sides' shields, the arrow and the frame. */
void func_80054820(UnkStruct_800D8DE8 *arg0, UnkStruct_800219C4 *arg1) {
    CVECTOR col[4];
    RECT rect;
    s16 ring;
    s16 side;
    UnkStruct_801F85A4 *img;
    POLY_FT4 *p;
    POLY_GT4 *q;
    u32 *ot;
    s32 i;
    s32 j;
    s32 k;
    s32 n;
    u16 heading;
    s16 r;

    if (arg0->unk2869C.unk0[0] == arg1) {
        for (i = 0; i < 4; i++) {
            k = arg1->unk6B4.unk0[i] * D_801F8874 / (arg1->unk6BC.unk0[i] + 1);
            for (j = 0; j < D_801F8878; j++) {
                arg0->unk158[0].unk0[D_800D2180[i][j]] = D_801F887C[k][j];
            }
        }
        rect.x = arg0->unk158[0].unk200;
        rect.y = arg0->unk158[0].unk202;
        rect.w = arg0->unk158[0].unk204;
        rect.h = 1;
        LoadImage(&rect, (u32 *) arg0->unk158[0].unk0);
        n = 1;
    } else {
        for (i = 0; i < 4; i++) {
            k = arg1->unk6B4.unk0[i] * D_801F8874 / (arg1->unk6BC.unk0[i] + 1);
            for (j = 0; j < D_801F8878; j++) {
                arg0->unk158[1].unk0[D_800D2180[i][j]] = D_801F887C[k][j];
            }
        }
        rect.x = arg0->unk158[1].unk200;
        rect.y = arg0->unk158[1].unk202;
        rect.w = arg0->unk158[1].unk204;
        rect.h = 1;
        LoadImage(&rect, (u32 *) arg0->unk158[1].unk0);
        n = 2;
    }
    heading = side = arg1->unk6C.unkB4.vy;
    ring = heading;
    func_80054820_turn(&ring, arg1->unk20C.unk0.unk2C >> 12);
    func_80054820_turn(&side, -0x200);
    for (i = 0; i < 4; i++) {
        if (D_801F8538 <= arg1->unk6D4[i]) {
            col[i].b = col[i].g = col[i].r = 0xFF;
        } else {
            func_80054820_colour(&col[i], arg1->unk6C4.unk0[i] * D_801F886C / (arg1->unk6CC.unk0[i] + 1));
        }
    }
    {
        u8 unused[8]; /* not used: the frame has room for it */
    }
    if (arg0->unkC4 < 0 || arg0->unkC2 < 0 || arg0->unkC0 < 0) {
        return;
    }
    if (D_8008E5C0.unkA4.unkC >= D_8008E5C0.unkC8.unkC) {
        return;
    }
    p = D_8008E5C0.unkA4.unkC;
    SetSemiTrans(p, 1);
    img = &D_801F85A4[arg0->unkC4];
    p->clut = img->unk0[0];
    p->tpage = img->unk20;
    func_800516DC(ring, p, img, func_80054820_x(D_801F8A78 + 0x18), func_80054820_y(D_801F8A7C));
    p->u0 = img->unk24[0];
    p->u1 = img->unk24[2];
    p->u2 = img->unk24[4];
    p->u3 = img->unk24[6];
    p->v0 = img->unk24[1];
    p->v1 = img->unk24[3];
    p->v2 = img->unk24[5];
    p->v3 = img->unk24[7];
    p->r0 = D_8008EE4C.unk78.r;
    p->g0 = D_8008EE4C.unk78.g;
    p->b0 = D_8008EE4C.unk78.b;
    ot = &D_8008E5C0.unk0[1];
    addPrim(ot, p);
    D_8008E5C0.unkA4.unkC++;
    if (D_8008E5C0.unkA4.unk4 >= D_8008E5C0.unkC8.unk4) {
        return;
    }
    q = D_8008E5C0.unkA4.unk4;
    SetSemiTrans(q, 1);
    img = &D_801F85A4[arg0->unkBE];
    D_801F8A80 = func_80054820_x(D_801F8A78 + 0x18);
    q->clut = img->unk0[0];
    D_801F8A84 = func_80054820_y(D_801F8A7C);
    func_80054820_turn(&side, 0x600);
    q->tpage = img->unk20;
    r = arg1->unk6E4[0] + ((u32) arg1->unk6EC[0].unk24 >> 12);
    q->x0 = D_801F8A80 + ((trig_cos(side) * r) >> 11);
    q->y0 = D_801F8A84 + ((-trig_sin(side) * r) >> 12);
    func_80054820_turn(&side, -0x400);
    r = arg1->unk6E4[1] + ((u32) arg1->unk6EC[1].unk24 >> 12);
    q->x1 = D_801F8A80 + ((trig_cos(side) * r) >> 11);
    q->y1 = D_801F8A84 + ((-trig_sin(side) * r) >> 12);
    func_80054820_turn(&side, -0x400);
    r = arg1->unk6E4[2] + ((u32) arg1->unk6EC[2].unk24 >> 12);
    q->x3 = D_801F8A80 + ((trig_cos(side) * r) >> 11);
    q->y3 = D_801F8A84 + ((-trig_sin(side) * r) >> 12);
    func_80054820_turn(&side, -0x400);
    r = arg1->unk6E4[3] + ((u32) arg1->unk6EC[3].unk24 >> 12);
    q->x2 = D_801F8A80 + ((trig_cos(side) * r) >> 11);
    q->y2 = D_801F8A84 + ((-trig_sin(side) * r) >> 12);
    q->u0 = img->unk24[0];
    q->u1 = img->unk24[2];
    q->u2 = img->unk24[4];
    q->u3 = img->unk24[6];
    q->v0 = img->unk24[1];
    q->v1 = img->unk24[3];
    q->v2 = img->unk24[5];
    q->v3 = img->unk24[7];
    q->r0 = col[0].r;
    q->g0 = col[0].g;
    q->b0 = col[0].b;
    q->r1 = col[1].r;
    q->g1 = col[1].g;
    q->b1 = col[1].b;
    q->r2 = col[3].r;
    q->g2 = col[3].g;
    q->b2 = col[3].b;
    q->r3 = col[2].r;
    q->g3 = col[2].g;
    q->b3 = col[2].b;
    ot = &D_8008E5C0.unk0[1];
    addPrim(ot, q);
    D_8008E5C0.unkA4.unk4++;
    if (D_8008E5C0.unkA4.unkC >= D_8008E5C0.unkC8.unkC) {
        return;
    }
    p = D_8008E5C0.unkA4.unkC;
    SetSemiTrans(p, 1);
    img = &D_801F85A4[arg0->unkC2];
    p->clut = img->unk0[n];
    p->tpage = img->unk20;
    func_800516DC(heading, p, img, func_80054820_x(D_801F8A78 + 0x18), func_80054820_y(D_801F8A7C));
    p->u0 = img->unk24[0];
    p->u1 = img->unk24[2];
    p->u2 = img->unk24[4];
    p->u3 = img->unk24[6];
    p->v0 = img->unk24[1];
    p->v1 = img->unk24[3];
    p->v2 = img->unk24[5];
    p->v3 = img->unk24[7];
    p->r0 = D_8008EE4C.unk7C.r;
    p->g0 = D_8008EE4C.unk7C.g;
    p->b0 = D_8008EE4C.unk7C.b;
    ot = &D_8008E5C0.unk0[1];
    addPrim(ot, p);
    D_8008E5C0.unkA4.unkC++;
    if (D_8008E5C0.unkA4.unkC >= D_8008E5C0.unkC8.unkC) {
        return;
    }
    p = D_8008E5C0.unkA4.unkC;
    SetSemiTrans(p, 1);
    img = &D_801F85A4[arg0->unkC0];
    p->clut = img->unk0[0];
    p->tpage = img->unk20;
    func_800516DC(0, p, img, func_80054820_x(D_801F8A78 + 0x18), func_80054820_y(D_801F8A7C));
    p->u0 = img->unk24[0];
    p->u1 = img->unk24[2];
    p->u2 = img->unk24[4];
    p->u3 = img->unk24[6];
    p->v0 = img->unk24[1];
    p->v1 = img->unk24[3];
    p->v2 = img->unk24[5];
    p->v3 = img->unk24[7];
    p->r0 = D_8008EE4C.unk80.r;
    p->g0 = D_8008EE4C.unk80.g;
    p->b0 = D_8008EE4C.unk80.b;
    ot = &D_8008E5C0.unk0[1];
    addPrim(ot, p);
    D_8008E5C0.unkA4.unkC++;
}

void func_80055514(UnkStruct_800D8DE8 *arg0, UnkStruct_800219C4 *arg1, s32 arg2) {
    UnkStruct_801F85A4 *img;
    s32 top;
    s32 bottom;

    if (arg1->unk580 == 0) {
        D_801F8A8C = (D_801F8538 & 0x10) >> 4;
        if (arg0->unkDA[0][0] >= 0) {
            img = &D_801F85A4[arg0->unkDA[0][0]];
            D_801F8A78 = img->unk2C >> 1;
        } else {
            D_801F8A78 = 0x30;
        }
        if (arg0->unkC0 >= 0) {
            img = &D_801F85A4[arg0->unkC0];
            D_801F8A7C = img->unk32 >> 1;
        } else {
            D_801F8A7C = D_801F8A78 >> 1;
        }
        if (arg1->unkC != 4) {
            D_801F8A70 = 0x18;
            if (arg2 != 0) {
#if VERSION_EU
                D_801F8A74 = D_801F85D8 - 0x14;
#else
                D_801F8A74 = D_801F85D8 - 0x10;
#endif
            } else {
                D_801F8A74 = D_801F85D8 - 3;
            }
            top = D_801F8A74 - D_8008EE4C.unk0;
            bottom = D_801F8A74;
            if (arg1->unk7A8[arg1->unk7A4].unkA > 0) {
                D_801F8A88 = D_8008EE4C.unk10;
                D_801F8A74 = bottom - D_8008EE4C.unkC;
            } else {
                D_801F8A88 = D_8008EE4C.unk18;
                D_801F8A74 = bottom - D_8008EE4C.unk14;
            }
            func_80051CD8(0, &arg1->unk7A8[arg1->unk7A4]);
            if (arg1->unk7A8[arg1->unk7A4].unkA > 0) {
                D_801F8A88 = D_8008EE4C.unk8;
                D_801F8A74 = bottom - D_8008EE4C.unk4;
                func_80051A10(0, &arg1->unk7A8[arg1->unk7A4]);
                D_801F8A74 -= D_801F8A88;
            }
            D_801F8A74 = top;
            func_80052024(0, arg0->unkDA[arg1->unk7A4][0], arg1->unk7A8[arg1->unk7A4].unk0);
            D_801F8A74 -= 2;
            func_8005292C(arg0, arg1);
            D_801F8A70 = D_801F85DC - 0x18;
            if (arg2 != 0) {
#if VERSION_EU
                D_801F8A74 = D_801F85D8 - 0x14;
#else
                D_801F8A74 = D_801F85D8 - 0x10;
#endif
            } else {
                D_801F8A74 = D_801F85D8 - 3;
            }
            if (arg1->unk7A8[arg1->unk7A0].unkA > 0) {
                D_801F8A88 = D_8008EE4C.unk10;
                D_801F8A74 = bottom - D_8008EE4C.unkC;
            } else {
                D_801F8A88 = D_8008EE4C.unk18;
                D_801F8A74 = bottom - D_8008EE4C.unk14;
            }
            func_80051CD8(1, &arg1->unk7A8[arg1->unk7A0]);
            if (arg1->unk7A8[arg1->unk7A0].unkA > 0) {
                D_801F8A88 = D_8008EE4C.unk8;
                D_801F8A74 = bottom - D_8008EE4C.unk4;
                func_80051A10(1, &arg1->unk7A8[arg1->unk7A0]);
                D_801F8A74 -= D_801F8A88;
            }
            D_801F8A74 = top;
            func_80052024(1, arg0->unkDA[arg1->unk7A0][0], arg1->unk7A8[arg1->unk7A0].unk0);
            D_801F8A74 -= 2;
            func_80054820(arg0, arg1);
        }
    }
}

void func_80055928(void) {
}
