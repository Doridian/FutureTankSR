/* 34B68 (include/34B68.h). */
#include "common.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "psyq/inline_c.h"
#include "34B68.h"

static inline s32 sin_8008EED0(s32 a) {
    a &= 0xFFF;
    return a >= 0x800 ? -D_8008EED0[a - 0x800] : D_8008EED0[a];
}

static inline s32 cos_8008EED0(s32 a) {
    a = (a + 0x400) & 0xFFF;
    return a >= 0x800 ? -D_8008EED0[a - 0x800] : D_8008EED0[a];
}

/* The HUD's pen: where the next gauge is drawn, and its sizes. */
static s32 D_801F8A70; /* x */
static s32 D_801F8A74; /* y: the bottom of the next gauge */
static s32 D_801F8A78;
static s32 D_801F8A7C;
static s32 D_801F8A80;
static s32 D_801F8A84;
static s32 D_801F8A88; /* the gauge's height */
static u32 D_801F8A8C; /* blinks: bit 4 of D_801F8538 */

INCLUDE_ASM("asm/nonmatchings/34B68", func_80044368);

INCLUDE_ASM("asm/nonmatchings/34B68", func_80044630);

INCLUDE_ASM("asm/nonmatchings/34B68", func_80044F7C);

INCLUDE_ASM("asm/nonmatchings/34B68", func_80045D74);

INCLUDE_ASM("asm/nonmatchings/34B68", func_800467B8);

INCLUDE_ASM("asm/nonmatchings/34B68", func_80046B68);

INCLUDE_ASM("asm/nonmatchings/34B68", func_800470DC);

INCLUDE_ASM("asm/nonmatchings/34B68", func_80047FA0);

INCLUDE_ASM("asm/nonmatchings/34B68", func_80049128);

INCLUDE_ASM("asm/nonmatchings/34B68", func_8004B018);

INCLUDE_ASM("asm/nonmatchings/34B68", func_8004B3CC);

INCLUDE_ASM("asm/nonmatchings/34B68", func_8004CD4C);

INCLUDE_ASM("asm/nonmatchings/34B68", func_8004D5AC);

INCLUDE_ASM("asm/nonmatchings/34B68", func_8004E47C);

INCLUDE_ASM("asm/nonmatchings/34B68", func_8004EAAC);

INCLUDE_ASM("asm/nonmatchings/34B68", func_8004F540);

void func_8004FB54(UnkStruct_800D8DE8 *arg0, UnkStruct_80050B00 *w, UnkStruct_80037164 *cam) {
    UnkStruct_800BCA4C *n;
    POLY_FT4 *p;
    UnkStruct_801F85A4 *img;
    u32 *ot;
    s32 i;
    s16 a;
    s16 c;
    s16 sn;

    n = D_800C3D54;
    i = 0;
    while (1) {
        if (n == NULL) {
            return;
        }
        i++;
        w->unk4 = n->unk50;
        w->unkC = n->unkA0 >> 13;
        w->unkE = n->unkD8 >> 13;
        gte_ldv0(&w->unk4);
        gte_rtps();
        gte_stsxy(&w->unk10);
        gte_stsz(&w->unk14);
        w->unk0 = w->unk14 >> 2;
        if (w->unk0 > 0x14 && w->unk0 < 0x800) {
            w->unkC = w->unkC * cam->unk3C / w->unk14;
            w->unkE = w->unkE * cam->unk40 / w->unk14;
            if ((w->unkC < 0x65 && w->unkE < 0x65) || (i & 1)) {
                a = n->unk1BC >> 12;
                c = cos_8008EED0(a);
                sn = sin_8008EED0(a);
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
                p = D_8008E5C0.unkB0;
                if (p >= D_8008E5C0.unkD4) {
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
                img = &D_801F85A4[n->unk68->unkC[n->unk6C]];
                p->clut = img->unk0;
                p->tpage = img->unk20;
                p->u0 = img->unk24[0];
                p->u1 = img->unk24[2];
                p->u2 = img->unk24[4];
                p->u3 = img->unk24[6];
                p->v0 = img->unk24[1];
                p->v1 = img->unk24[3];
                p->v2 = img->unk24[5];
                p->v3 = img->unk24[7];
                p->r0 = n->unk110 >> 12;
                p->g0 = n->unk148 >> 12;
                p->b0 = n->unk180 >> 12;
                ot = D_8008E5C0.unk0 + w->unk0;
                addPrim(ot, p);
                D_8008E5C0.unkB0++;
            }
        }
        n = n->unk0;
    }
}

void func_800500D4(UnkStruct_800D8DE8 *arg0, UnkStruct_80050B00 *w, UnkStruct_80037164 *cam) {
    UnkStruct_800BCA4C *n;
    POLY_FT4 *p;
    UnkStruct_801F85A4 *img;
    u32 *ot;

    for (n = D_800BCA4C; n != NULL; n = n->unk0) {
        w->unk4 = n->unk50;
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
            p = D_8008E5C0.unkB0;
            if (p >= D_8008E5C0.unkD4) {
                return;
            }
            p->x0 = p->x2 = w->unk10.vx - w->unkC;
            p->x1 = p->x3 = w->unk10.vx + w->unkC;
            p->y0 = p->y1 = w->unk10.vy - w->unkE;
            p->y2 = p->y3 = w->unk10.vy + w->unkE;
            SetSemiTrans(p, 1);
            img = &D_801F85A4[n->unk68->unkC[n->unk6C]];
            p->clut = img->unk0;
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
            D_8008E5C0.unkB0++;
        }
    }
}

void func_80050424(UnkStruct_800D8DE8 *arg0, UnkStruct_80050B00 *w, UnkStruct_80037164 *cam) {
    UnkStruct_800BCA4C *n;
    POLY_FT4 *p;
    UnkStruct_801F85A4 *img;
    u32 *ot;

    n = D_800D0B64;
    while (1) {
        if (n == NULL) {
            return;
        }
        w->unk4 = n->unk50;
        w->unkC = n->unkA0 >> 13;
        w->unkE = n->unkD8 >> 13;
        w->unk50 = n->unk110 >> 12;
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
            p = D_8008E5C0.unkB0;
            if (p >= D_8008E5C0.unkD4) {
                return;
            }
            p->x0 = p->x2 = w->unk10.vx - w->unkC;
            p->x1 = p->x3 = w->unk10.vx + w->unkC;
            p->y0 = p->y1 = w->unk10.vy - w->unkE;
            p->y2 = p->y3 = w->unk10.vy + w->unkE;
            SetSemiTrans(p, 1);
            img = &D_801F85A4[n->unk68->unkC[n->unk6C]];
            p->clut = img->unk0;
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
            D_8008E5C0.unkB0++;
        }
        n = n->unk0;
    }
}

void func_800507AC(UnkStruct_800D8DE8 *arg0, UnkStruct_80050B00 *w, UnkStruct_80037164 *cam) {
    UnkStruct_800D106C *n;
    POLY_FT4 *p;
    UnkStruct_801F85A4 *img;
    u32 *ot;

    for (n = D_800D106C; n != NULL; n = n->unk0) {
        w->unk4 = n->unk8->unk128;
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
            p = D_8008E5C0.unkB0;
            if (p >= D_8008E5C0.unkD4) {
                return;
            }
            p->x0 = p->x2 = w->unk10.vx - w->unkC;
            p->x1 = p->x3 = w->unk10.vx + w->unkC;
            p->y0 = p->y1 = w->unk10.vy - w->unkE;
            p->y2 = p->y3 = w->unk10.vy + w->unkE;
            SetSemiTrans(p, 1);
            img = &D_801F85A4[n->unk14->unkC[n->unk18]];
            p->clut = img->unk0;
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
            D_8008E5C0.unkB0++;
        }
    }
}

void func_80050B00(UnkStruct_800D8DE8 *arg0, UnkStruct_80037164 *cam) {
    s32 top;
    UnkStruct_80050B00 *w;

    top = D_8008EBC8;
    D_8008EBC8 = top - 0x15;
    w = (UnkStruct_80050B00 *) &D_8008EBC4[D_8008EBC8];
    func_800500D4(arg0, w, cam);
    func_80050424(arg0, w, cam);
    func_800507AC(arg0, w, cam);
    func_8004FB54(arg0, w, cam);
    D_8008EBC8 = top;
}

INCLUDE_ASM("asm/nonmatchings/34B68", func_80050BA8);

INCLUDE_ASM("asm/nonmatchings/34B68", func_8005120C);

void func_800516DC(s16 angle, POLY_FT4 *p, UnkStruct_801F85A4 *img, s32 x, s32 y) {
    s16 r;

    (void) &angle; /* angle lives on the stack: its address was taken */
    r = (u32) (img->unk2C * 181) >> 8;
    angle = (angle + 0x600) & 0xFFF;
    p->x0 = x + ((cos_8008EED0(angle) * r) >> 11);
    p->y0 = y + ((-sin_8008EED0(angle) * r) >> 12);
    angle = (angle - 0x400) & 0xFFF;
    p->x1 = x + ((cos_8008EED0(angle) * r) >> 11);
    p->y1 = y + ((-sin_8008EED0(angle) * r) >> 12);
    angle = (angle - 0x400) & 0xFFF;
    p->x3 = x + ((cos_8008EED0(angle) * r) >> 11);
    p->y3 = y + ((-sin_8008EED0(angle) * r) >> 12);
    angle = (angle - 0x400) & 0xFFF;
    p->x2 = x + ((cos_8008EED0(angle) * r) >> 11);
    p->y2 = y + ((-sin_8008EED0(angle) * r) >> 12);
}

void func_80051A10(s32 right, UnkStruct_80101484_7A8 *arg1) {
    POLY_F4 *p;
    UnkStruct_801F85A4 *img;
    s32 w;
    s32 h;

    if (D_800D8DE8.unkDA[0][0] >= 0 && D_8008E5C0.unkC0 + 16 < D_8008E5C0.unkE4) {
        img = &D_801F85A4[D_800D8DE8.unkDA[0][0]];
        p = D_8008E5C0.unkC0;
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
        p = ++D_8008E5C0.unkC0;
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
        D_8008E5C0.unkC0++;
    }
}

#ifdef NON_MATCHING
/* 2 differing words (us 2, eu 2): the second gauge's width and height load in the other order */
void func_80051CD8(s32 right, UnkStruct_80101484_7A8 *arg1) {
    POLY_F4 *p;
    UnkStruct_801F85A4 *img;
    s16 w;
    s32 h;

    if (D_800D8DE8.unkDA[0][0] >= 0) {
        if (D_8008E5C0.unkC0 + 1 < D_8008E5C0.unkE4) {
            p = D_8008E5C0.unkC0;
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
            p = ++D_8008E5C0.unkC0;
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
            D_8008E5C0.unkC0++;
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/34B68", func_80051CD8);
#endif

void func_80052024(s32 right, s16 image, s32 arg2) {
    POLY_FT4 *p;
    UnkStruct_801F85A4 *img;
    u32 *ot;

    if (image >= 0) {
        if (D_8008E5C0.unkB0 < D_8008E5C0.unkD4) {
            p = D_8008E5C0.unkB0;
            SetSemiTrans(p, 1);
            img = &D_801F85A4[image];
            p->clut = img->unk0;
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
            D_8008E5C0.unkB0++;
        }
    }
}

void func_800522A8(UnkStruct_80101484 *arg0, SVECTOR pos, CVECTOR color) {
    POLY_F4 *p;
    s16 dx;
    s16 dz;
    s16 angle;
    s16 dist;
    s32 x;
    s32 y;

    p = D_8008E5C0.unkC0;
    if (p < D_8008E5C0.unkE4) {
        dx = pos.vx - arg0->unk128.vx;
        dz = pos.vz - arg0->unk128.vz;
        angle = ratan2(-dx, dz) - arg0->unk120.vy;
        dist = SquareRoot0((dz >> 7) * (dz >> 7) + (dx >> 7) * (dx >> 7));
        if (dist < 20) {
            setRGB0(p, color.r, color.g, color.b);
            x = D_801F8A80 - ((dist * sin_8008EED0(angle)) >> 11);
            y = D_801F8A84 - ((dist * cos_8008EED0(angle)) >> 12);
            setXY4(p, x - 1, y - 1, x + 1, y - 1, x - 1, y + 1, x + 1, y + 1);
            {
                u32 *ot = D_8008E5C0.unk0;
                addPrim(ot + 1, p);
            }
            D_8008E5C0.unkC0++;
        }
    }
}

#ifdef NON_MATCHING
/* 117 differing words (us 117, eu 117): the arrow's clamping to the radar allocates registers differently */
void func_800524CC(UnkStruct_80101484 *arg0, SVECTOR pos, CVECTOR color) {
    POLY_FT4 *p;
    UnkStruct_801F85A4 *img;
    s16 dx;
    s16 dz;
    s16 angle;
    s16 dist;
    s32 sn;
    s32 a;
    s16 x;
    s16 y;
    s32 h;
    u16 w;
    s16 image;
    s32 left;
    s32 right;
    s32 top;
    s32 bottom;
    s16 adx;
    s16 ady;
    s16 dir;

    (void) &dir;
    p = D_8008E5C0.unkB0;
    if (p < D_8008E5C0.unkD4) {
        dz = pos.vz - arg0->unk128.vz;
        dx = pos.vx - arg0->unk128.vx;
        dist = SquareRoot0((dz >> 7) * (dz >> 7) + (dx >> 7) * (dx >> 7));
        angle = ratan2(-dx, dz) - arg0->unk120.vy;
        x = D_801F8A80 - ((dist * sin_8008EED0(angle)) >> 11);
        y = D_801F8A84 - ((dist * cos_8008EED0(angle)) >> 12);
        dir = ((u16) angle + 0x100 & 0xFFF) >> 9;
        if (D_800D8DE8.unk146[0] >= 0) {
            img = &D_801F85A4[D_800D8DE8.unk146[0]];
            h = img->unk32 >> 1;
            image = D_800D8DE8.unk146[dir];
            w = img->unk2C;
            if (image >= 0) {
                img = &D_801F85A4[image];
                p->clut = img->unk0;
                p->tpage = img->unk20;
                SetSemiTrans(p, 1);
                setRGB0(p, color.r, color.g, color.b);
                left = D_801F8A80 - D_801F8A78;
                right = D_801F8A80 + D_801F8A78;
                if (left < x && x < right) {
                    top = D_801F8A84 - (D_801F8A78 >> 1);
                    bottom = D_801F8A84 + (D_801F8A78 >> 1);
                    if (top < y && y < bottom) {
                        ady = D_801F8A84 - y;
                        if (ady < 0) {
                            ady = -ady;
                        }
                        adx = D_801F8A80 - x;
                        if (adx < 0) {
                            adx = -adx;
                        }
                        if ((u16) adx < (u16) ady) {
                            if (D_801F8A84 < y) {
                                y = bottom;
                            } else {
                                y = top;
                            }
                        } else {
                            if (x < D_801F8A80) {
                                x = left;
                            } else {
                                x = right;
                            }
                        }
                        goto draw;
                    }
                }
                if (x < D_801F8A80 - D_801F8A78) {
                    x = D_801F8A80 - D_801F8A78;
                }
                if (D_801F8A80 + D_801F8A78 < x) {
                    x = D_801F8A80 + D_801F8A78;
                }
                if (y < D_801F8A84 - (D_801F8A78 >> 1)) {
                    y = D_801F8A84 - (D_801F8A78 >> 1);
                }
                if (D_801F8A84 + (D_801F8A78 >> 1) < y) {
                    y = D_801F8A84 + (D_801F8A78 >> 1);
                }
            draw:
                setXY4(p, x - w, y - h, x + w, y - h, x - w, y + h, x + w, y + h);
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
                D_8008E5C0.unkB0++;
            }
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/34B68", func_800524CC);
#endif

#if VERSION_EU
INCLUDE_ASM("asm/nonmatchings/34B68", func_80052A88_eu);
#endif

INCLUDE_ASM("asm/nonmatchings/34B68", func_8005292C);

void func_80053B2C(UnkStruct_800D8DE8 *arg0, UnkStruct_80101484 *arg1) {
    POLY_FT4 *p;
    UnkStruct_801F85A4 *img;
    s32 x;
    s32 y;

    if (arg0->unkC8 >= 0 && arg1->unk558 != NULL && (arg1->unk558->unk540 & 0x80)) {
        p = D_8008E5C0.unkB0;
        if (p < D_8008E5C0.unkD4) {
            SetSemiTrans(p, 1);
            img = &D_801F85A4[arg0->unkC8];
            p->clut = img->unk0;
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
            D_8008E5C0.unkB0++;
            if (arg1->unk558->unk564 != NULL && (u32) (*arg1->unk558->unk564 - 500) < 6) {
                if (func_8005A6C8(&D_8008EBD0, 0) != 25) {
                    func_8005A644(&D_8008EBD0, 24, D_801F857C + 1, 0);
                }
            } else {
                func_8005A688(&D_8008EBD0, 24, D_801F857C + 1, 0);
            }
        }
    }
}

void func_80053DE0(UnkStruct_800D8DE8 *arg0, UnkStruct_80101484 *arg1) {
    POLY_FT4 *p;
    UnkStruct_801F85A4 *img;
    s32 x;
    s32 y;

    if (arg0->unkC6 >= 0 && arg1->unkC == 0 && func_80021330(arg1) != 0) {
        p = D_8008E5C0.unkB0;
        if (p < D_8008E5C0.unkD4) {
            SetSemiTrans(p, 1);
            img = &D_801F85A4[arg0->unkC6];
            p->clut = img->unk0;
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
            D_8008E5C0.unkB0++;
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/34B68", func_80053FF4);

INCLUDE_ASM("asm/nonmatchings/34B68", func_800541AC);

void func_800547B8(UnkStruct_800D8DE8 *arg0, UnkStruct_80101484 *arg1) {
    if (arg1->unk580 == 0) {
        func_80053DE0(arg0, arg1);
        func_80053B2C(arg0, arg1);
        func_800541AC(arg0, arg1);
        func_80053FF4(arg0, arg1);
    }
}

INCLUDE_ASM("asm/nonmatchings/34B68", func_80054820);

void func_80055514(UnkStruct_800D8DE8 *arg0, UnkStruct_80101484 *arg1, s32 arg2) {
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
