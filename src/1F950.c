/* 1F950: the units' scripts (include/1F950.h). */
#include "common.h"
#include "psyq/libgte.h"
#include "1F950.h"

void func_8002F150(UnkStruct_8002F184 *ctx) {
    ctx->unk78 = NULL;
    func_80055930(&ctx->unk0);
    func_8002F184(ctx);
}

void func_8002F184(UnkStruct_8002F184 *ctx) {
    s32 i;

    ctx->unk8 = NULL;
    ctx->unk78 = NULL;
    ctx->unkC = NULL;
    ctx->unk14 = 12;
    for (i = 9; i >= 0; i--) {
        ctx->unk1C[i] = 0;
    }
}

void func_8002F1B8(UnkStruct_8002F184 *ctx, UnkStruct_8002F248 *unit) {
    func_8002F184(ctx);
    ctx->unk8 = unit;
    if (unit->unk564 != NULL) {
        ctx->unk44 = unit->unk564->unk0;
    } else {
        ctx->unk44 = unit->unk568;
    }
}

void func_8002F218(UnkStruct_8002F184 *ctx, UnkStruct_8002F248 *target, s32 arg2) {
    s32 i;

    for (i = 9; i >= 0; i--) {
        ctx->unk1C[i] = 0;
    }
    ctx->unk10 = target;
    ctx->unkC = target;
    ctx->unk14 = arg2;
    ctx->unk18 = 1;
}

INCLUDE_ASM("asm/nonmatchings/1F950", func_8002F248);

s32 func_8002F3BC(UnkStruct_8002F184 *ctx) {
    return ctx->unk8->unk298;
}

s32 func_8002F3D0(UnkStruct_8002F184 *ctx) {
    if (ctx->unk78 != NULL && (u32) (ctx->unk78->unk4 - 2) < 2) {
        return ctx->unk78->unk6;
    }
    if (ctx->unk8 != NULL) {
        return ctx->unk8->unk8;
    }
    return 0;
}

s32 func_8002F420(UnkStruct_8002F184 *ctx) {
    if (ctx->unk78 != NULL) {
        return ctx->unk78->unk4;
    }
    return 0;
}

s32 func_8002F444(UnkStruct_8002F184 *ctx) {
    if (ctx->unk78 != NULL) {
        return ctx->unk78->unk5;
    }
    return 0;
}

s32 func_8002F468(UnkStruct_8002F184 *ctx) {
    if (ctx->unk78 != NULL) {
        return ctx->unk78->unk6;
    }
    return 0;
}

s32 func_8002F48C(UnkStruct_8002F184 *ctx) {
    if (ctx->unk78 != NULL) {
        return ctx->unk78->unk8;
    }
    return 0;
}

s32 func_8002F4B0(UnkStruct_8002F184 *ctx) {
    if (ctx->unk78 != NULL) {
        return ctx->unk78->unkC;
    }
    return 0;
}

void func_8002F4D4(UnkStruct_8002F184 *ctx, s32 angle, s32 speed) {
    UnkStruct_8002F248 *unit;

    func_80057C70(&ctx->unk8->unkCC, ((ctx->unk62 + angle) << 16) >> 4);
    unit = ctx->unk8;
    if (unit->unk74.unk2A == 0) {
        if (speed == 0) {
            unit->unk74.unk24 = 0;
            unit->unk74.unk20 = 0;
        } else if (speed >= 0) {
            unit->unk74.unk20 = (unit->unk74.unkC * speed) >> 12;
        } else {
            unit->unk74.unk20 = (unit->unk74.unk10 * -speed) >> 12;
        }
    }
}

void func_8002F578(UnkStruct_8002F184 *ctx, s32 angle) {
    UnkStruct_8002F248 *unit = ctx->unk8;

    if (unit->unk540 & 2) {
        func_8002F600(ctx, angle);
    } else {
        func_80057C70(&unit->unk20C, (((ctx->unk62 - (unit->unkCC.unk2C >> 12)) + angle) << 16) >> 4);
    }
    func_80057C70(&ctx->unk8->unk248, ctx->unk60 << 12);
}

void func_8002F600(UnkStruct_8002F184 *ctx, s32 angle) {
    func_80057C70(&ctx->unk8->unkCC, ((ctx->unk62 + angle) << 16) >> 4);
}

void func_8002F634(UnkStruct_8002F184 *ctx, s32 angle) {
    func_80057C70(&ctx->unk8->unkCC, (angle << 16) >> 4);
}

void func_8002F660(UnkStruct_8002F184 *ctx) {
    UnkStruct_8002F248 *unit = ctx->unk8;

    if (unit->unkCC.unk0.unk2A == 0) {
        unit->unkCC.unk0.unk20 = unit->unkCC.unk0.unk10;
    }
    if (unit->unkCC.unk0.unk24 > 0) {
        unit->unkCC.unk0.unk24 = 0;
    }
}

void func_8002F6A0(UnkStruct_8002F184 *ctx) {
    UnkStruct_8002F248 *unit = ctx->unk8;

    if (unit->unkCC.unk0.unk2A == 0) {
        unit->unkCC.unk0.unk20 = unit->unkCC.unk0.unkC;
    }
    if (unit->unkCC.unk0.unk24 < 0) {
        unit->unkCC.unk0.unk24 = 0;
    }
}

void func_8002F6E0(UnkStruct_8002F184 *ctx, s32 angle) {
    UnkStruct_8002F248 *unit = ctx->unk8;

    if (!(unit->unk540 & 2)) {
        func_80057C70(&unit->unk20C, (angle << 16) >> 4);
    }
}

void func_8002F720(UnkStruct_8002F184 *ctx) {
    UnkStruct_8002F248 *unit = ctx->unk8;

    if (!(unit->unk540 & 2)) {
        if (unit->unk20C.unk0.unk2A == 0) {
            unit->unk20C.unk0.unk20 = unit->unk20C.unk0.unk10;
        }
        if (unit->unk20C.unk0.unk24 > 0) {
            unit->unk20C.unk0.unk24 = 0;
        }
    }
}

void func_8002F774(UnkStruct_8002F184 *ctx) {
    UnkStruct_8002F248 *unit = ctx->unk8;

    if (!(unit->unk540 & 2)) {
        if (unit->unk20C.unk0.unk2A == 0) {
            unit->unk20C.unk0.unk20 = unit->unk20C.unk0.unkC;
        }
        if (unit->unk20C.unk0.unk24 < 0) {
            unit->unk20C.unk0.unk24 = 0;
        }
    }
}

void func_8002F7C8(UnkStruct_8002F184 *ctx) {
    UnkStruct_8002F248 *unit = ctx->unk8;

    if (unit->unk20C.unk0.unk2A == 0) {
        unit->unk20C.unk0.unk24 = 0;
        unit->unk20C.unk0.unk20 = 0;
    }
}

void func_8002F7F0(UnkStruct_8002F184 *ctx) {
    UnkStruct_8002F248 *unit = ctx->unk8;

    if (unit->unk248.unk0.unk2A == 0) {
        unit->unk248.unk0.unk24 = 0;
        unit->unk248.unk0.unk20 = 0;
    }
}

void func_8002F818(UnkStruct_8002F184 *ctx, s32 angle) {
    func_80057C70(&ctx->unk8->unk248, (angle << 16) >> 4);
}

void func_8002F844(UnkStruct_8002F184 *ctx) {
    UnkStruct_8002F248 *unit = ctx->unk8;

    if (unit->unk248.unk0.unk2A == 0) {
        unit->unk248.unk0.unk20 = unit->unk248.unk0.unkC;
    }
    if (unit->unk248.unk0.unk24 < 0) {
        unit->unk248.unk0.unk24 = 0;
    }
}

void func_8002F884(UnkStruct_8002F184 *ctx) {
    UnkStruct_8002F248 *unit = ctx->unk8;

    if (unit->unk248.unk0.unk2A == 0) {
        unit->unk248.unk0.unk20 = unit->unk248.unk0.unk10;
    }
    if (unit->unk248.unk0.unk24 > 0) {
        unit->unk248.unk0.unk24 = 0;
    }
}

void func_8002F8C4(UnkStruct_8002F184 *ctx, s16 arg1) {
    ctx->unk8->unk2B2 = arg1;
}

void func_8002F8D0(UnkStruct_8002F184 *ctx) {
    UnkStruct_8002F248 *unit = ctx->unk8;
    UnkStruct_8002F248 *unit2;

    if (unit->unk74.unk2A == 0) {
        unit->unk74.unk24 = 0;
        unit->unk74.unk20 = 0;
    }
    unit2 = ctx->unk8;
    if (unit2->unkCC.unk0.unk2A == 0) {
        unit2->unkCC.unk0.unk24 = 0;
        unit2->unkCC.unk0.unk20 = 0;
    }
}

void func_8002F918(UnkStruct_8002F184 *ctx, s32 speed) {
    UnkStruct_8002F248 *unit = ctx->unk8;

    if (unit->unk74.unk2A == 0) {
        if (speed == 0) {
            unit->unk74.unk24 = 0;
            unit->unk74.unk20 = 0;
        } else if (speed >= 0) {
            unit->unk74.unk20 = (unit->unk74.unkC * speed) >> 12;
        } else {
            unit->unk74.unk20 = (unit->unk74.unk10 * -speed) >> 12;
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/1F950", func_8002F978);

INCLUDE_ASM("asm/nonmatchings/1F950", func_8002FAF8);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80030274);

INCLUDE_ASM("asm/nonmatchings/1F950", func_800309F0);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80030AE4);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80030C30);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80030C94);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80030D94);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80030E44);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80030E98);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80030F04);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80030F84);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80030FE4);

INCLUDE_ASM("asm/nonmatchings/1F950", func_8003106C);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031094);

INCLUDE_ASM("asm/nonmatchings/1F950", func_800310B0);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031134);

INCLUDE_ASM("asm/nonmatchings/1F950", func_8003118C);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031204);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031214);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031224);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031234);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031244);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031254);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031264);

INCLUDE_ASM("asm/nonmatchings/1F950", func_8003127C);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031294);

INCLUDE_ASM("asm/nonmatchings/1F950", func_800312AC);

INCLUDE_ASM("asm/nonmatchings/1F950", func_800312C4);

INCLUDE_ASM("asm/nonmatchings/1F950", func_800312DC);

INCLUDE_ASM("asm/nonmatchings/1F950", func_800312EC);

INCLUDE_ASM("asm/nonmatchings/1F950", func_8003130C);

INCLUDE_ASM("asm/nonmatchings/1F950", func_8003131C);

INCLUDE_ASM("asm/nonmatchings/1F950", func_8003132C);

INCLUDE_ASM("asm/nonmatchings/1F950", func_8003133C);

INCLUDE_ASM("asm/nonmatchings/1F950", func_8003134C);

INCLUDE_ASM("asm/nonmatchings/1F950", func_8003135C);

INCLUDE_ASM("asm/nonmatchings/1F950", func_8003136C);

INCLUDE_ASM("asm/nonmatchings/1F950", func_8003137C);

INCLUDE_ASM("asm/nonmatchings/1F950", func_8003138C);

INCLUDE_ASM("asm/nonmatchings/1F950", func_800313F8);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031C18);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031C28);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031C30);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031C5C);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031D00);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031D80);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031D94);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031DDC);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031E80);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031EC8);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031F30);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80031FAC);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80032018);

INCLUDE_ASM("asm/nonmatchings/1F950", func_800320E0);

INCLUDE_ASM("asm/nonmatchings/1F950", func_800320EC);

INCLUDE_ASM("asm/nonmatchings/1F950", func_800321AC);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80032214);

INCLUDE_ASM("asm/nonmatchings/1F950", func_800322F4);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80032360);

INCLUDE_ASM("asm/nonmatchings/1F950", func_800323C8);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80032434);

INCLUDE_ASM("asm/nonmatchings/1F950", func_800324B8);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80032534);

INCLUDE_ASM("asm/nonmatchings/1F950", func_800325CC);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80032694);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80032704);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80032850);

INCLUDE_ASM("asm/nonmatchings/1F950", func_800328DC);

INCLUDE_ASM("asm/nonmatchings/1F950", func_8003295C);

INCLUDE_ASM("asm/nonmatchings/1F950", func_800329A4);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80032A60);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80032AA8);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80032D00);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80032D78);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80032D8C);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80032DB4);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80032DE0);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80032E40);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80032ED0);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80032F44);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80032FB8);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80033028);

INCLUDE_ASM("asm/nonmatchings/1F950", func_8003307C);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80033094);

INCLUDE_ASM("asm/nonmatchings/1F950", func_800331C8);

INCLUDE_ASM("asm/nonmatchings/1F950", func_800331D0);

INCLUDE_ASM("asm/nonmatchings/1F950", func_80033388);
