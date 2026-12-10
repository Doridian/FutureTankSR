/* 34B68 (include/34B68.h). */
#include "common.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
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

INCLUDE_ASM("asm/nonmatchings/34B68", func_8004FB54);

INCLUDE_ASM("asm/nonmatchings/34B68", func_800500D4);

INCLUDE_ASM("asm/nonmatchings/34B68", func_80050424);

INCLUDE_ASM("asm/nonmatchings/34B68", func_800507AC);

INCLUDE_ASM("asm/nonmatchings/34B68", func_80050B00);

INCLUDE_ASM("asm/nonmatchings/34B68", func_80050BA8);

INCLUDE_ASM("asm/nonmatchings/34B68", func_8005120C);

INCLUDE_ASM("asm/nonmatchings/34B68", func_800516DC);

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
        setRGB0(p, D_8008EEB4.r, D_8008EEB4.g, D_8008EEB4.b);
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
        setRGB0(p, D_8008EEB8.r, D_8008EEB8.g, D_8008EEB8.b);
        {
            u32 *ot = D_8008E5C0.unk0;
            addPrim(ot + 1, p);
        }
        D_8008E5C0.unkC0++;
    }
}

#ifdef NON_MATCHING
/* 2 differing words (us 2, eu ?): the second gauge's width and height load in the other order */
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
                setRGB0(p, D_8008EE68.r, D_8008EE68.g, D_8008EE68.b);
            } else if (arg1->unk0 != 0 && (arg1->unkA == 0 || arg1->unkC > 0)) {
                setRGB0(p, D_8008EE6C.r, D_8008EE6C.g, D_8008EE6C.b);
            } else {
                setRGB0(p, D_8008EE70.r, D_8008EE70.g, D_8008EE70.b);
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
            setRGB0(p, D_8008EE70.r, D_8008EE70.g, D_8008EE70.b);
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
                setRGB0(p, D_8008EE74.r, D_8008EE74.g, D_8008EE74.b);
            } else {
                setRGB0(p, D_8008EE78.r, D_8008EE78.g, D_8008EE78.b);
            }
            ot = D_8008E5C0.unk0;
            addPrim(ot + 1, p);
            D_8008E5C0.unkB0++;
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/34B68", func_800522A8);

INCLUDE_ASM("asm/nonmatchings/34B68", func_800524CC);

INCLUDE_ASM("asm/nonmatchings/34B68", func_8005292C);

INCLUDE_ASM("asm/nonmatchings/34B68", func_80053B2C);

INCLUDE_ASM("asm/nonmatchings/34B68", func_80053DE0);

INCLUDE_ASM("asm/nonmatchings/34B68", func_80053FF4);

INCLUDE_ASM("asm/nonmatchings/34B68", func_800541AC);

void func_800547B8(UnkStruct_800D8DE8 *arg0, UnkStruct_80101484 *arg1) {
    if (arg1->unk580 == 0) {
        func_80053DE0();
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
                D_801F8A74 = D_801F85D8 - 0x10;
            } else {
                D_801F8A74 = D_801F85D8 - 3;
            }
            top = D_801F8A74 - D_8008EE4C;
            bottom = D_801F8A74;
            if (arg1->unk7A8[arg1->unk7A4].unkA > 0) {
                D_801F8A88 = D_8008EE5C;
                D_801F8A74 = bottom - D_8008EE58;
            } else {
                D_801F8A88 = D_8008EE64;
                D_801F8A74 = bottom - D_8008EE60;
            }
            func_80051CD8(0, &arg1->unk7A8[arg1->unk7A4]);
            if (arg1->unk7A8[arg1->unk7A4].unkA > 0) {
                D_801F8A88 = D_8008EE54;
                D_801F8A74 = bottom - D_8008EE50;
                func_80051A10(0, &arg1->unk7A8[arg1->unk7A4]);
                D_801F8A74 -= D_801F8A88;
            }
            D_801F8A74 = top;
            func_80052024(0, arg0->unkDA[arg1->unk7A4][0], arg1->unk7A8[arg1->unk7A4].unk0);
            D_801F8A74 -= 2;
            func_8005292C(arg0, arg1);
            D_801F8A70 = D_801F85DC - 0x18;
            if (arg2 != 0) {
                D_801F8A74 = D_801F85D8 - 0x10;
            } else {
                D_801F8A74 = D_801F85D8 - 3;
            }
            if (arg1->unk7A8[arg1->unk7A0].unkA > 0) {
                D_801F8A88 = D_8008EE5C;
                D_801F8A74 = bottom - D_8008EE58;
            } else {
                D_801F8A88 = D_8008EE64;
                D_801F8A74 = bottom - D_8008EE60;
            }
            func_80051CD8(1, &arg1->unk7A8[arg1->unk7A0]);
            if (arg1->unk7A8[arg1->unk7A0].unkA > 0) {
                D_801F8A88 = D_8008EE54;
                D_801F8A74 = bottom - D_8008EE50;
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
