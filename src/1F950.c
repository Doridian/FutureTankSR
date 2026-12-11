/* 1F950: the units' scripts (include/1F950.h). */
#include "common.h"
#include "psyq/libgte.h"
#include "game/heap.h"
#include "48A24.h"
#include "1F950.h"

/* out = pos moved dist backwards along heading angle (in x and z; as
   33060's) */
static inline void splace_(SVECTOR *out, SVECTOR *pos, s16 angle, s16 dist) {
    out->vx = pos->vx - ((dist * trig_sin(angle)) >> 12);
    out->vz = pos->vz + ((dist * trig_cos(angle)) >> 12);
}

/* |dx| and |dz|'s larger plus a quarter of the smaller: about the distance
   (as D924's) */
static inline s32 dist_(s16 dx, s16 dz) {
    if (dx < 0) {
        dx = -dx;
    }
    if (dz < 0) {
        dz = -dz;
    }
    if (dx > dz) {
        return dx + (dz >> 2);
    }
    return dz + (dx >> 2);
}

/* out = pos moved dist along angles ang (vx up and down, vy around); pos
   is read anew for each */
#define FUNC_8002FAF8_AT(out, pos, ang, dist)                                                 \
    {                                                                                         \
        (out).vx = (pos).vx + ((((dist * trig_cos((ang).vy)) >> 12) * trig_cos((ang).vx)) >> 12); \
        (out).vy = (pos).vy - ((dist * trig_sin((ang).vx)) >> 12);                            \
        (out).vz = (pos).vz + ((((dist * trig_sin((ang).vy)) >> 12) * trig_cos((ang).vx)) >> 12); \
    }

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

void func_8002F1B8(UnkStruct_8002F184 *ctx, UnkStruct_800219C4 *unit) {
    func_8002F184(ctx);
    ctx->unk8 = unit;
    if (unit->unk564 != NULL) {
        ctx->unk44 = unit->unk564->unk0.unk0;
    } else {
        ctx->unk44 = unit->unk568;
    }
}

void func_8002F218(UnkStruct_8002F184 *ctx, UnkStruct_800219C4 *target, s32 arg2) {
    s32 i;

    for (i = 9; i >= 0; i--) {
        ctx->unk1C[i] = 0;
    }
    ctx->unk10 = target;
    ctx->unkC = target;
    ctx->unk14 = arg2;
    ctx->unk18 = 1;
}

void func_8002F248(UnkStruct_8002F184 *ctx) {
    UnkStruct_800219C4 *unit = ctx->unk8;
    UnkStruct_800219C4 *unit2;
    UnkStruct_800219C4 *unit3;

    if (unit == NULL) {
        return;
    }
    if (unit->unk2B6 != 0 || (unit->unk584 & 0x20)) {
        if (unit->unk6C.unk8.unk2A == 0) {
            unit->unk6C.unk8.unk24 = 0;
            unit->unk6C.unk8.unk20 = 0;
        }
        if (unit->unk6C.unk34.unk2A == 0) {
            unit->unk6C.unk34.unk24 = 0;
            unit->unk6C.unk34.unk20 = 0;
        }
        if (unit->unk6C.unk60.unk0.unk0.unk2A == 0) {
            unit->unk6C.unk60.unk0.unk0.unk24 = 0;
            unit->unk6C.unk60.unk0.unk0.unk20 = 0;
        }
        unit2 = ctx->unk8;
        if (unit2->unk248.unk0.unk0.unk2A == 0) {
            unit2->unk248.unk0.unk0.unk24 = 0;
            unit2->unk248.unk0.unk0.unk20 = 0;
        }
        unit3 = ctx->unk8;
        if (unit3->unk20C.unk0.unk0.unk2A == 0) {
            unit3->unk20C.unk0.unk0.unk24 = 0;
            unit3->unk20C.unk0.unk0.unk20 = 0;
        }
    }
    unit = ctx->unk8;
    if (!(unit->unk540 & 2) && unit->unk6C.unk34.unk2A == 0) {
        unit->unk6C.unk34.unk24 = 0;
        unit->unk6C.unk34.unk20 = 0;
    }
    if (ctx->unkC != NULL && ctx->unkC->unk2B6 != 0) {
        if ((ctx->unkC = ctx->unk10) != NULL) {
            ctx->unk10 = NULL;
        }
        ctx->unkC = ctx->unk10;
    }
    if (D_800D8DCC != NULL) {
        D_800D8DD4 = ctx;
        func_800331D0(&D_800D82D8);
    }
}

s32 func_8002F3BC(UnkStruct_8002F184 *ctx) {
    return ctx->unk8->unk298[0];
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
    UnkStruct_800219C4 *unit;

    func_80057C70(&ctx->unk8->unk6C.unk60, ((ctx->unk62 + angle) << 16) >> 4);
    unit = ctx->unk8;
    if (unit->unk6C.unk8.unk2A == 0) {
        if (speed == 0) {
            unit->unk6C.unk8.unk24 = 0;
            unit->unk6C.unk8.unk20 = 0;
        } else if (speed >= 0) {
            unit->unk6C.unk8.unk20 = (unit->unk6C.unk8.unkC * speed) >> 12;
        } else {
            unit->unk6C.unk8.unk20 = (unit->unk6C.unk8.unk10 * -speed) >> 12;
        }
    }
}

void func_8002F578(UnkStruct_8002F184 *ctx, s32 angle) {
    UnkStruct_800219C4 *unit = ctx->unk8;

    if (unit->unk540 & 2) {
        func_8002F600(ctx, angle);
    } else {
        func_80057C70(&unit->unk20C, (((ctx->unk62 - (unit->unk6C.unk60.unk0.unk2C >> 12)) + angle) << 16) >> 4);
    }
    func_80057C70(&ctx->unk8->unk248, ctx->unk60 << 12);
}

void func_8002F600(UnkStruct_8002F184 *ctx, s32 angle) {
    func_80057C70(&ctx->unk8->unk6C.unk60, ((ctx->unk62 + angle) << 16) >> 4);
}

void func_8002F634(UnkStruct_8002F184 *ctx, s32 angle) {
    func_80057C70(&ctx->unk8->unk6C.unk60, (angle << 16) >> 4);
}

void func_8002F660(UnkStruct_8002F184 *ctx) {
    UnkStruct_800219C4 *unit = ctx->unk8;

    if (unit->unk6C.unk60.unk0.unk0.unk2A == 0) {
        unit->unk6C.unk60.unk0.unk0.unk20 = unit->unk6C.unk60.unk0.unk0.unk10;
    }
    if (unit->unk6C.unk60.unk0.unk0.unk24 > 0) {
        unit->unk6C.unk60.unk0.unk0.unk24 = 0;
    }
}

void func_8002F6A0(UnkStruct_8002F184 *ctx) {
    UnkStruct_800219C4 *unit = ctx->unk8;

    if (unit->unk6C.unk60.unk0.unk0.unk2A == 0) {
        unit->unk6C.unk60.unk0.unk0.unk20 = unit->unk6C.unk60.unk0.unk0.unkC;
    }
    if (unit->unk6C.unk60.unk0.unk0.unk24 < 0) {
        unit->unk6C.unk60.unk0.unk0.unk24 = 0;
    }
}

void func_8002F6E0(UnkStruct_8002F184 *ctx, s32 angle) {
    UnkStruct_800219C4 *unit = ctx->unk8;

    if (!(unit->unk540 & 2)) {
        func_80057C70(&unit->unk20C, (angle << 16) >> 4);
    }
}

void func_8002F720(UnkStruct_8002F184 *ctx) {
    UnkStruct_800219C4 *unit = ctx->unk8;

    if (!(unit->unk540 & 2)) {
        if (unit->unk20C.unk0.unk0.unk2A == 0) {
            unit->unk20C.unk0.unk0.unk20 = unit->unk20C.unk0.unk0.unk10;
        }
        if (unit->unk20C.unk0.unk0.unk24 > 0) {
            unit->unk20C.unk0.unk0.unk24 = 0;
        }
    }
}

void func_8002F774(UnkStruct_8002F184 *ctx) {
    UnkStruct_800219C4 *unit = ctx->unk8;

    if (!(unit->unk540 & 2)) {
        if (unit->unk20C.unk0.unk0.unk2A == 0) {
            unit->unk20C.unk0.unk0.unk20 = unit->unk20C.unk0.unk0.unkC;
        }
        if (unit->unk20C.unk0.unk0.unk24 < 0) {
            unit->unk20C.unk0.unk0.unk24 = 0;
        }
    }
}

void func_8002F7C8(UnkStruct_8002F184 *ctx) {
    UnkStruct_800219C4 *unit = ctx->unk8;

    if (unit->unk20C.unk0.unk0.unk2A == 0) {
        unit->unk20C.unk0.unk0.unk24 = 0;
        unit->unk20C.unk0.unk0.unk20 = 0;
    }
}

void func_8002F7F0(UnkStruct_8002F184 *ctx) {
    UnkStruct_800219C4 *unit = ctx->unk8;

    if (unit->unk248.unk0.unk0.unk2A == 0) {
        unit->unk248.unk0.unk0.unk24 = 0;
        unit->unk248.unk0.unk0.unk20 = 0;
    }
}

void func_8002F818(UnkStruct_8002F184 *ctx, s32 angle) {
    func_80057C70(&ctx->unk8->unk248, (angle << 16) >> 4);
}

void func_8002F844(UnkStruct_8002F184 *ctx) {
    UnkStruct_800219C4 *unit = ctx->unk8;

    if (unit->unk248.unk0.unk0.unk2A == 0) {
        unit->unk248.unk0.unk0.unk20 = unit->unk248.unk0.unk0.unkC;
    }
    if (unit->unk248.unk0.unk0.unk24 < 0) {
        unit->unk248.unk0.unk0.unk24 = 0;
    }
}

void func_8002F884(UnkStruct_8002F184 *ctx) {
    UnkStruct_800219C4 *unit = ctx->unk8;

    if (unit->unk248.unk0.unk0.unk2A == 0) {
        unit->unk248.unk0.unk0.unk20 = unit->unk248.unk0.unk0.unk10;
    }
    if (unit->unk248.unk0.unk0.unk24 > 0) {
        unit->unk248.unk0.unk0.unk24 = 0;
    }
}

void func_8002F8C4(UnkStruct_8002F184 *ctx, s16 arg1) {
    ctx->unk8->unk2B2 = arg1;
}

void func_8002F8D0(UnkStruct_8002F184 *ctx) {
    UnkStruct_800219C4 *unit = ctx->unk8;
    UnkStruct_800219C4 *unit2;

    if (unit->unk6C.unk8.unk2A == 0) {
        unit->unk6C.unk8.unk24 = 0;
        unit->unk6C.unk8.unk20 = 0;
    }
    unit2 = ctx->unk8;
    if (unit2->unk6C.unk60.unk0.unk0.unk2A == 0) {
        unit2->unk6C.unk60.unk0.unk0.unk24 = 0;
        unit2->unk6C.unk60.unk0.unk0.unk20 = 0;
    }
}

void func_8002F918(UnkStruct_8002F184 *ctx, s32 speed) {
    UnkStruct_800219C4 *unit = ctx->unk8;

    if (unit->unk6C.unk8.unk2A == 0) {
        if (speed == 0) {
            unit->unk6C.unk8.unk24 = 0;
            unit->unk6C.unk8.unk20 = 0;
        } else if (speed >= 0) {
            unit->unk6C.unk8.unk20 = (unit->unk6C.unk8.unkC * speed) >> 12;
        } else {
            unit->unk6C.unk8.unk20 = (unit->unk6C.unk8.unk10 * -speed) >> 12;
        }
    }
}

/* The next free message of those held for later (D_800910BC.unk244). */
static inline UnkStruct_8002BB90 *func_8002F978_pop(void) {
    UnkStruct_8002BB90 *event = D_80091300;

    D_80091300 = event->next;
    return event;
}

void func_8002F978(UnkStruct_8002F184 *ctx, s32 delay, s32 kind, s32 unused, s32 arg4, s32 arg5, s32 arg6,
                   s32 arg7) {
    UnkStruct_8002BB90 *event;
    UnkStruct_8002BB90 **at;
    UnkStruct_8002BB90 *next;
    s32 time;

    event = func_8002F978_pop();
    if (event == NULL) {
        return;
    }
    event->unk4 = kind;
    event->unk5 = arg4;
    event->unk6 = arg5;
    event->unk8 = arg6;
    event->unkC = arg7;
    event->unk10 = D_801F8538 + delay;
    if (ctx->unk78 != NULL) {
        event->unk14 = ctx->unk78->unk14;
        event->unk1C = ctx->unk78->unk1C;
    } else if (ctx->unk8 != NULL) {
        event->unk14 = ctx->unk8->unk6C.unkBC;
        event->unk1C = ctx->unk8->unk6C.unkB4;
    } else {
        event->unk14.vx = 0;
        event->unk14.vy = 0;
        event->unk14.vz = 0;
        event->unk1C.vx = 0;
        event->unk1C.vy = 0;
        event->unk1C.vz = 0;
    }
    time = event->unk10;
    at = &D_800912FC;
    while (1) {
        next = *at;
        if (next == NULL) {
            event->next = NULL;
            break;
        }
        if (next->unk10 >= time) {
            event->next = next;
            break;
        }
        at = &next->next;
    }
    *at = event;
}

#ifdef NON_MATCHING
/* 337 differing words (us 337, eu 337): the angles spill to the stack in the original, and its loads and stores are scheduled otherwise */
/* Sets up one of D924's D_800BCA54 objects from the camera's parameters
   (D_800D6368, game/tun.h) at the event's place, or the unit's (its point
   unk490[point] when point is below 16), turned its way. */
void func_8002FAF8(UnkStruct_8002F184 *ctx, u32 point) {
    UnkStruct_8001EC14 *obj;
    SVECTOR pos;
    s16 dist;

    obj = D_800BCA54.unk7304;
    if (obj == NULL) {
        return;
    }
    if (ctx->unk78 != NULL) {
        SVECTOR ang;

        if (ctx->unk78->unk4 == 1 || ctx->unk78->unk4 == 2 || ctx->unk78->unk4 == 3 || ctx->unk78->unk4 == 4
            || ctx->unk78->unk4 == 5 || ctx->unk78->unk4 == 6) {
            D_800D6368.unk10 = (D_800D6368.unk10 + ctx->unk78->unk1C.vx) & 0xFFF;
            D_800D6368.unk14 = (D_800D6368.unk14 + ctx->unk78->unk1C.vy) & 0xFFF;
            ang.vx = ctx->unk78->unk1C.vx + D_800D6368.unk60;
            ang.vy = ctx->unk78->unk1C.vy + D_800D6368.unk62 + 0x400;
            ang.vx &= 0xFFF;
            ang.vy &= 0xFFF;
            dist = D_800D6368.unk64;
            FUNC_8002FAF8_AT(pos, ctx->unk78->unk14, ang, dist);
            func_8001ECC4(obj, &pos, &D_800D6368);
            D_800D6368.unk10 = (D_800D6368.unk10 - ctx->unk78->unk1C.vx) & 0xFFF;
            D_800D6368.unk14 = (D_800D6368.unk14 - ctx->unk78->unk1C.vy) & 0xFFF;
            func_8002B760(&D_800BCA54, obj);
        }
    } else if (ctx->unk8 != NULL) {
        SVECTOR ang;

        D_800D6368.unk10 = (D_800D6368.unk10 + ctx->unk8->unk6C.unkB4.vx) & 0xFFF;
        D_800D6368.unk14 = (D_800D6368.unk14 + ctx->unk8->unk6C.unkB4.vy) & 0xFFF;
        ang.vx = ctx->unk8->unk6C.unkB4.vx + D_800D6368.unk60;
        ang.vy = ctx->unk8->unk6C.unkB4.vy + D_800D6368.unk62 + 0x400;
        ang.vx &= 0xFFF;
        ang.vy &= 0xFFF;
        dist = D_800D6368.unk64;
        if (point >= 16) {
            FUNC_8002FAF8_AT(pos, ctx->unk8->unk6C.unkBC, ang, dist);
        } else {
            FUNC_8002FAF8_AT(pos, ctx->unk8->unk490[point], ang, dist);
        }
        func_8001ECC4(obj, &pos, &D_800D6368);
        D_800D6368.unk10 = (D_800D6368.unk10 - ctx->unk8->unk6C.unkB4.vx) & 0xFFF;
        D_800D6368.unk14 = (D_800D6368.unk14 - ctx->unk8->unk6C.unkB4.vy) & 0xFFF;
        func_8002B760(&D_800BCA54, obj);
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/1F950", func_8002FAF8);
#endif

#ifdef NON_MATCHING
/* 337 differing words (us 337, eu 337): as func_8002FAF8's */
/* Sets up one of D924's D_800C3D5C objects from the camera's parameters
   (D_800D6368, game/tun.h) at the event's place, or the unit's (its point
   unk490[point] when point is below 16), turned its way. */
void func_80030274(UnkStruct_8002F184 *ctx, u32 point) {
    UnkStruct_8001EFC4 *obj;
    SVECTOR pos;
    s16 dist;

    obj = D_800C3D5C.unk3E04;
    if (obj == NULL) {
        return;
    }
    if (ctx->unk78 != NULL) {
        SVECTOR ang;

        if (ctx->unk78->unk4 == 1 || ctx->unk78->unk4 == 2 || ctx->unk78->unk4 == 3 || ctx->unk78->unk4 == 4
            || ctx->unk78->unk4 == 5 || ctx->unk78->unk4 == 6) {
            D_800D6368.unk10 = (D_800D6368.unk10 + ctx->unk78->unk1C.vx) & 0xFFF;
            D_800D6368.unk14 = (D_800D6368.unk14 + ctx->unk78->unk1C.vy) & 0xFFF;
            ang.vx = ctx->unk78->unk1C.vx + D_800D6368.unk60;
            ang.vy = ctx->unk78->unk1C.vy + D_800D6368.unk62 + 0x400;
            ang.vx &= 0xFFF;
            ang.vy &= 0xFFF;
            dist = D_800D6368.unk64;
            FUNC_8002FAF8_AT(pos, ctx->unk78->unk14, ang, dist);
            func_8001F04C(obj, &pos, &D_800D6368);
            D_800D6368.unk10 = (D_800D6368.unk10 - ctx->unk78->unk1C.vx) & 0xFFF;
            D_800D6368.unk14 = (D_800D6368.unk14 - ctx->unk78->unk1C.vy) & 0xFFF;
            func_8002B9C8(&D_800C3D5C, obj);
        }
    } else if (ctx->unk8 != NULL) {
        SVECTOR ang;

        D_800D6368.unk10 = (D_800D6368.unk10 + ctx->unk8->unk6C.unkB4.vx) & 0xFFF;
        D_800D6368.unk14 = (D_800D6368.unk14 + ctx->unk8->unk6C.unkB4.vy) & 0xFFF;
        ang.vx = ctx->unk8->unk6C.unkB4.vx + D_800D6368.unk60;
        ang.vy = ctx->unk8->unk6C.unkB4.vy + D_800D6368.unk62 + 0x400;
        ang.vx &= 0xFFF;
        ang.vy &= 0xFFF;
        dist = D_800D6368.unk64;
        if (point >= 16) {
            FUNC_8002FAF8_AT(pos, ctx->unk8->unk6C.unkBC, ang, dist);
        } else {
            FUNC_8002FAF8_AT(pos, ctx->unk8->unk490[point], ang, dist);
        }
        func_8001F04C(obj, &pos, &D_800D6368);
        D_800D6368.unk10 = (D_800D6368.unk10 - ctx->unk8->unk6C.unkB4.vx) & 0xFFF;
        D_800D6368.unk14 = (D_800D6368.unk14 - ctx->unk8->unk6C.unkB4.vy) & 0xFFF;
        func_8002B9C8(&D_800C3D5C, obj);
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/1F950", func_80030274);
#endif

INCLUDE_ASM("asm/nonmatchings/1F950", func_800309F0);

/* Clears what stands on cell [cx][cz], kinds 0x1000 and 0x5000 back to
   the level's free list, and removes D924's D_800B77B4 objects there. */
void func_80030AE4(UnkStruct_8002F184 *ctx, u32 cx, u32 cz) {
    UnkStruct_800D8DE8_5F8 *cell;
    UnkStruct_8002A88C *obj;
    s32 again;
    s32 ox;
    s32 oz;

    if (cx >= 64 || cz >= 128) {
        return;
    }
    cell = &D_800D8DE8.unk5F8[cx][cz];
    switch (cell->unk0 & 0x7000) {
        case 0x3000:
        case 0x4000:
        default:
            cell->unk0 &= 0x8FFF;
            cell->unk10.unk5000 = NULL;
            break;
        case 0x1000:
        case 0x5000:
            cell->unk0 &= 0x8FFF;
            cell->unk10.unk5000->unk0.next = D_800D8DE8.unk5EC;
            D_800D8DE8.unk5EC = cell->unk10.unk5000;
            cell->unk10.unk5000 = NULL;
            break;
    }
    do {
        again = 0;
        obj = D_800B8034;
        while (1) {
            if (obj == NULL) {
                break;
            }
            ox = obj->unk28.vx >> 8;
            oz = obj->unk28.vz >> 8;
            if (ox == cx && oz == cz) {
                func_8002A900(&D_800B77B4, obj);
                again = 1;
                break;
            }
            obj = obj->next;
        }
    } while (again);
}

void func_80030C30(UnkStruct_8002F184 *ctx) {
    if (ctx->unk78 != NULL) {
        func_80030AE4(ctx, ctx->unk78->unk14.vx >> 8, ctx->unk78->unk14.vz >> 8);
    } else if (ctx->unk8 != NULL) {
        func_80030AE4(ctx, ctx->unk8->unk6C.unkBC.vx >> 8, ctx->unk8->unk6C.unkBC.vz >> 8);
    }
}

/* Puts a UnkStruct_80030C94 on the cell at (x, z) (kind 0x5000). */
void func_80030C94(UnkStruct_8002F184 *ctx, s32 arg1, s32 x, s32 y, s32 z, s32 arg5, s32 arg6) {
    UnkStruct_800D8DE8_5F8 *cell;
    UnkStruct_80030C94 *p;
    u32 cx = x >> 8;
    u32 cz = z >> 8;

    if (cx >= 64 || cz >= 128) {
        return;
    }
    cell = &D_800D8DE8.unk5F8[cx][cz];
    func_80030AE4(ctx, cx, cz);
    p = D_800D8DE8.unk5EC;
    if (p != NULL) {
        D_800D8DE8.unk5EC = p->unk0.next;
        p->unk0.pos.vx = x;
        p->unk0.pos.vz = z;
        p->unk0.pos.vy = y;
        p->unk10 = arg1;
        p->unk8 = arg5;
        p->unkA = arg6;
        p->unkC = 0;
        cell->unk10.unk5000 = p;
        cell->unk0 |= 0x5000;
    }
}

void func_80030D94(UnkStruct_8002F184 *ctx, s32 arg1, s32 dx, s32 unused, s32 dz, s32 arg5, s32 arg6) {
    if (ctx->unk78 != NULL) {
        func_80030C94(ctx, arg1, ctx->unk78->unk14.vx + dx, ctx->unk78->unk14.vy, ctx->unk78->unk14.vz + dz, arg5,
                      arg6);
    } else if (ctx->unk8 != NULL) {
        func_80030C94(ctx, arg1, ctx->unk8->unk6C.unkBC.vx + dx, ctx->unk8->unk6C.unkBC.vy,
                      ctx->unk8->unk6C.unkBC.vz + dz, ctx->unk8->unk6C.unkB4.vx + arg5,
                      ctx->unk8->unk6C.unkB4.vy + arg6);
    }
}

s32 func_80030E44(UnkStruct_8002F184 *ctx, u32 cx, u32 cz) {
    UnkStruct_800D8DE8_5F8 *cell;

    if (cx >= 64 || cz >= 128) {
        return 0;
    }
    cell = &D_800D8DE8.unk5F8[cx][cz];
    return cell->unk0 & 0x7000;
}

s32 func_80030E98(UnkStruct_8002F184 *ctx) {
    if (ctx->unk78 != NULL) {
        return func_80030E44(ctx, ctx->unk78->unk14.vx >> 8, ctx->unk78->unk14.vz >> 8);
    }
    if (ctx->unk8 != NULL) {
        return func_80030E44(ctx, ctx->unk8->unk6C.unkBC.vx >> 8, ctx->unk8->unk6C.unkBC.vz >> 8);
    }
    return 0;
}

#ifdef NON_MATCHING
/* 13 differing words (us 13, eu 13): the halves' tests and the cell's indices in other registers */
s32 func_80030F04(UnkStruct_8002F184 *ctx, s32 x, s32 z) {
    u32 cx;
    u32 cz;
    s32 hx;
    s32 hz;
    UnkStruct_800D8DE8_5F8 *cell;
    u16 v;

    hx = (x >> 7) != 0;
    cx = x >> 8;
    hz = (z >> 7) != 0;
    cz = z >> 8;
    if (cx >= 63 || cz >= 127) {
        return 0;
    }
    cell = &D_800D8DE8.unk5F8[cx][cz];
    v = cell->unk2;
    if (hx) {
        v >>= 8;
    }
    if (hz) {
        v >>= 4;
    }
    return v & 0xF;
}
#else
INCLUDE_ASM("asm/nonmatchings/1F950", func_80030F04);
#endif

s32 func_80030F84(UnkStruct_8002F184 *ctx) {
    if (ctx->unk78 != NULL) {
        return func_80030F04(ctx, ctx->unk78->unk14.vx, ctx->unk78->unk14.vz);
    }
    if (ctx->unk8 != NULL) {
        return func_80030F04(ctx, ctx->unk8->unk6C.unkBC.vx, ctx->unk8->unk6C.unkBC.vz);
    }
    return 0;
}

s32 func_80030FE4(UnkStruct_8002F184 *ctx, s32 wheel) {
    UnkStruct_800219C4 *unit = ctx->unk8;

    if (unit == NULL) {
        return 0;
    }
    switch (wheel) {
        case 0:
            return unit->unk5C0[0].unk2E;
        case 1:
            return unit->unk5C0[1].unk2E;
        case 2:
            return unit->unk5C0[2].unk2E;
        case 3:
            return unit->unk5C0[3].unk2E;
    }
    return 0;
}

s32 func_8003106C(UnkStruct_8002F184 *ctx, u32 flag) {
    if (flag >= 10) {
        return 0;
    }
    return ctx->unk1C[flag] != 0;
}

s32 func_80031094(UnkStruct_8002F184 *ctx) {
    /* 0 when there is no unit: the null pointer itself */
    s32 speed = (s32) ctx->unk8;

    if (ctx->unk8 != NULL) {
        speed = ctx->unk8->unk6C.unk8.unk24;
    }
    return speed;
}

#ifdef NON_MATCHING
/* 13 differing words (us 13, eu 13): the nibbles' shifts in other registers */
void func_800310B0(UnkStruct_8002F184 *ctx, s32 x, s32 z, s32 v) {
    u32 cx = x >> 8;
    u32 cz = z >> 8;
    UnkStruct_800D8DE8_5F8 *cell;

    if (cx >= 63 || cz >= 127) {
        return;
    }
    cell = &D_800D8DE8.unk5F8[cx][cz];
    cell->unk2 = (((((cell->unk2 & 0xFFF0) | v) & ~0xF0 | (v << 4)) & ~0xF00 | (v << 8)) & 0xFFF) | (v << 12);
}
#else
INCLUDE_ASM("asm/nonmatchings/1F950", func_800310B0);
#endif

void func_80031134(UnkStruct_8002F184 *ctx, s32 v) {
    if (ctx->unk78 != NULL) {
        func_800310B0(ctx, ctx->unk78->unk14.vx, ctx->unk78->unk14.vz, v);
    } else if (ctx->unk8 != NULL) {
        func_800310B0(ctx, ctx->unk8->unk6C.unkBC.vx, ctx->unk8->unk6C.unkBC.vz, v);
    }
}

void func_8003118C(UnkStruct_8002F184 *ctx, u32 i) {
    if (i < 8) {
        D_800D6368 = D_800D4288[i];
    }
}

void func_80031204(UnkStruct_8002F184 *ctx, s32 arg1) {
    D_800D6368.unk0 = arg1;
}

void func_80031214(UnkStruct_8002F184 *ctx, s32 arg1) {
    D_800D6368.unk4 = arg1;
}

void func_80031224(UnkStruct_8002F184 *ctx, s32 arg1) {
    D_800D6368.unk8 = arg1;
}

void func_80031234(UnkStruct_8002F184 *ctx, s32 arg1) {
    D_800D6368.unkC = arg1;
}

void func_80031244(UnkStruct_8002F184 *ctx, s32 arg1) {
    D_800D6368.unk10 = arg1;
}

void func_80031254(UnkStruct_8002F184 *ctx, s32 arg1) {
    D_800D6368.unk14 = arg1;
}

void func_80031264(UnkStruct_8002F184 *ctx, s32 arg1, s32 arg2) {
    D_800D6368.unk18 = arg1;
    D_800D6368.unk1C = arg2;
}

void func_8003127C(UnkStruct_8002F184 *ctx, s32 arg1, s32 arg2) {
    D_800D6368.unk20 = arg1;
    D_800D6368.unk24 = arg2;
}

void func_80031294(UnkStruct_8002F184 *ctx, s32 arg1, s32 arg2) {
    D_800D6368.unk28 = arg1;
    D_800D6368.unk34 = arg2;
}

void func_800312AC(UnkStruct_8002F184 *ctx, s32 arg1, s32 arg2) {
    D_800D6368.unk2C = arg1;
    D_800D6368.unk38 = arg2;
}

void func_800312C4(UnkStruct_8002F184 *ctx, s32 arg1, s32 arg2) {
    D_800D6368.unk30 = arg1;
    D_800D6368.unk3C = arg2;
}

void func_800312DC(UnkStruct_8002F184 *ctx, s16 arg1) {
    D_800D6368.unk40 = arg1;
}

void func_800312EC(UnkStruct_8002F184 *ctx, s16 arg1, s16 arg2, s16 arg3) {
    D_800D6368.unk60 = arg1;
    D_800D6368.unk62 = arg2;
    D_800D6368.unk64 = arg3;
}

void func_8003130C(UnkStruct_8002F184 *ctx, s16 arg1) {
    D_800D6368.unk42 = arg1;
}

void func_8003131C(UnkStruct_8002F184 *ctx, s16 arg1) {
    D_800D6368.unk44 = arg1;
}

void func_8003132C(UnkStruct_8002F184 *ctx, s16 arg1) {
    D_800D6368.unk46 = arg1;
}

void func_8003133C(UnkStruct_8002F184 *ctx, s32 arg1) {
    D_800D6368.unk48 = arg1;
}

void func_8003134C(UnkStruct_8002F184 *ctx, s32 arg1) {
    D_800D6368.unk4C = arg1;
}

void func_8003135C(UnkStruct_8002F184 *ctx, s32 arg1) {
    D_800D6368.unk50 = arg1;
}

void func_8003136C(UnkStruct_8002F184 *ctx, s32 arg1) {
    D_800D6368.unk54 = arg1;
}

void func_8003137C(UnkStruct_8002F184 *ctx, s32 arg1) {
    D_800D6368.unk58 = arg1;
}

void func_8003138C(UnkStruct_8002F184 *ctx, s32 bit, s32 set) {
    s32 mask;

    if (ctx->unk8 != NULL) {
        if (bit < 32) {
            mask = 1;
            mask <<= bit;
        } else {
            mask = 0;
        }
        if (set != 0) {
            ctx->unk8->unk5B0 |= mask;
        } else {
            ctx->unk8->unk5B0 &= ~mask;
        }
    }
}

#ifdef NON_MATCHING
/* 464 differing words (us 464, eu 464): as func_8002FAF8's; the frame is 8 bytes larger */
/* As func_80030274, with the camera's parameters' unk4C set to arg1 and
   unk48 to the event's unk6 or the unit's kind for the while; an event
   only of kind 2, turned by what it points at. */
void func_800313F8(UnkStruct_8002F184 *ctx, s32 arg1, u32 point) {
    UnkStruct_8001EFC4 *obj;
    s32 saved4C;
    s32 saved48;
    s16 dist;

    obj = D_800C3D5C.unk3E04;
    if (obj == NULL) {
        return;
    }
    if (ctx->unk78 != NULL && ctx->unk78->unk4 == 2) {
        UnkStruct_800313F8 *what;
        SVECTOR pos;
        SVECTOR ang;

        saved4C = D_800D6368.unk4C;
        D_800D6368.unk4C = arg1;
        saved48 = D_800D6368.unk48;
        D_800D6368.unk48 = ctx->unk78->unk6;
        what = (UnkStruct_800313F8 *) ctx->unk78->unk8;
        D_800D6368.unk10 = (D_800D6368.unk10 + what->unk10->unk8) & 0xFFF;
        D_800D6368.unk14 = (D_800D6368.unk14 + what->unk10->unkA) & 0xFFF;
        ang.vx = ctx->unk78->unk1C.vx + D_800D6368.unk60;
        ang.vy = ctx->unk78->unk1C.vy + D_800D6368.unk62 + 0x400;
        ang.vx &= 0xFFF;
        ang.vy &= 0xFFF;
        dist = D_800D6368.unk64;
        FUNC_8002FAF8_AT(pos, ctx->unk78->unk14, ang, dist);
        func_8001F04C(obj, &pos, &D_800D6368);
        D_800D6368.unk10 = (D_800D6368.unk10 - what->unk10->unk8) & 0xFFF;
        D_800D6368.unk14 = (D_800D6368.unk14 - what->unk10->unkA) & 0xFFF;
        func_8002B9C8(&D_800C3D5C, obj);
        D_800D6368.unk4C = saved4C;
        D_800D6368.unk48 = saved48;
    } else if (ctx->unk8 != NULL) {
        SVECTOR pos;
        SVECTOR ang;

        saved4C = D_800D6368.unk4C;
        D_800D6368.unk4C = arg1;
        saved48 = D_800D6368.unk48;
        D_800D6368.unk48 = ctx->unk8->unk8;
        D_800D6368.unk10 = (D_800D6368.unk10 + ctx->unk8->unk6C.unkB4.vx) & 0xFFF;
        D_800D6368.unk14 = (D_800D6368.unk14 + ctx->unk8->unk6C.unkB4.vy) & 0xFFF;
        ang.vx = ctx->unk8->unk6C.unkB4.vx + D_800D6368.unk60;
        ang.vy = ctx->unk8->unk6C.unkB4.vy + D_800D6368.unk62 + 0x400;
        ang.vx &= 0xFFF;
        ang.vy &= 0xFFF;
        dist = D_800D6368.unk64;
        if (point >= 16) {
            FUNC_8002FAF8_AT(pos, ctx->unk8->unk6C.unkBC, ang, dist);
        } else {
            FUNC_8002FAF8_AT(pos, ctx->unk8->unk490[point], ang, dist);
        }
        func_8001F04C(obj, &pos, &D_800D6368);
        D_800D6368.unk10 = (D_800D6368.unk10 - ctx->unk8->unk6C.unkB4.vx) & 0xFFF;
        D_800D6368.unk14 = (D_800D6368.unk14 - ctx->unk8->unk6C.unkB4.vy) & 0xFFF;
        func_8002B9C8(&D_800C3D5C, obj);
        D_800D6368.unk4C = saved4C;
        D_800D6368.unk48 = saved48;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/1F950", func_800313F8);
#endif

void func_80031C18(UnkStruct_8002F184 *ctx, s32 arg1) {
    D_800D6368.unk5C = arg1;
}

void func_80031C28(void) {
}

void func_80031C30(UnkStruct_8002F184 *ctx, s32 on) {
    UnkStruct_800219C4 *unit = ctx->unk8;

    if (unit != NULL) {
        if (on != 0) {
            unit->unk552 = 3;
        } else {
            unit->unk552 = 0;
        }
    }
}

void func_80031C5C(UnkStruct_8002F184 *ctx, SVECTOR *from, SVECTOR *to) {
    UnkStruct_800219C4 *unit = ctx->unk8;
    UnkStruct_8001D7C4 *path = unit->unk564;
    s32 i;

    if (path != NULL) {
        i = unit->unk560;
        if (i >= 0 && i < path->unk50 - 1) {
            to = &path->unk54[i];
            from = &path->unk54[i + 1];
        }
        ctx->unk8->unk6C.unk60.unk0.unk2C = ratan2(to->vx - from->vx, from->vz - to->vz) << 16 >> 4;
    }
}

void func_80031D00(UnkStruct_8002F184 *ctx, s32 point) {
    UnkStruct_800219C4 *unit = ctx->unk8;
    UnkStruct_800219C4 *unit2;

    if (unit->unk564 != NULL && unit->unk564->unk50 != 0) {
        if (point <= 0 || unit->unk564->unk50 < point) {
            unit->unk560 = unit->unk560 + 1;
        } else {
            unit->unk560 = point - 1;
        }
        unit2 = ctx->unk8;
        if (unit2->unk560 >= unit2->unk564->unk50) {
            unit2->unk560 = 0;
        }
    }
}

void func_80031D80(void) {
    D_8008E6C8 = 1;
}

s32 func_80031D94(UnkStruct_8002F184 *ctx) {
    UnkStruct_800219C4 *unit = ctx->unk8;

    if (unit->unk564 != NULL && unit->unk564->unk50 != 0) {
        return unit->unk560 >= unit->unk564->unk50 - 1;
    }
    return 1;
}

void func_80031DDC(UnkStruct_8002F184 *ctx, s32 angle, s32 speed) {
    UnkStruct_800219C4 *unit;

    func_80057C70(&ctx->unk8->unk6C.unk60, ((ctx->unk72 + angle) << 16) >> 4);
    unit = ctx->unk8;
    if (unit->unk6C.unk8.unk2A == 0) {
        if (speed == 0) {
            unit->unk6C.unk8.unk24 = 0;
            unit->unk6C.unk8.unk20 = 0;
        } else if (speed >= 0) {
            unit->unk6C.unk8.unk20 = (unit->unk6C.unk8.unkC * speed) >> 12;
        } else {
            unit->unk6C.unk8.unk20 = (unit->unk6C.unk8.unk10 * -speed) >> 12;
        }
    }
}

void func_80031E80(UnkStruct_8002F184 *ctx) {
    if (ctx->unk8->unk55C != NULL) {
        ctx->unk8->unk68 = ctx->unk8->unk55C->unk6C.unkBC.vx;
        ctx->unk8->unk6A = ctx->unk8->unk55C->unk6C.unkBC.vz;
    }
}

void func_80031EC8(UnkStruct_8002F184 *ctx, s32 angle) {
    UnkStruct_800219C4 *unit = ctx->unk8;

    func_80057C70(&ctx->unk8->unk6C.unk60,
                  ((angle + ratan2(-unit->unk68 + unit->unk6C.unkBC.vx, unit->unk6A - unit->unk6C.unkBC.vz)) << 16) >> 4);
}

s32 func_80031F30(UnkStruct_8002F184 *ctx) {
    UnkStruct_800219C4 *unit = ctx->unk8;
    s32 dx = unit->unk68 - unit->unk6C.unkBC.vx;
    s32 dz = unit->unk6A - unit->unk6C.unkBC.vz;

    return dist_(dx, dz);
}

void func_80031FAC(UnkStruct_8002F184 *ctx, s32 i) {
    ctx->unk8->unk7A8[i].unk0 = 1;
    ctx->unk8->unk7A8[i].unk2 = ctx->unk8->unk7A8[i].unk4;
    if (ctx->unk8->unk7A8[i].unkC == 0) {
        ctx->unk8->unk7A8[i].unkC = ctx->unk8->unk7A8[i].unkA;
    }
    ctx->unk8->unk7A0 = i;
}

void func_80032018(UnkStruct_8002F184 *ctx) {
    s32 n;

    if (ctx->unkC == NULL) {
        return;
    }
    ctx->unk8->unk558 = ctx->unkC;
    ctx->unk8->unk55C = ctx->unkC;
    n = ctx->unkC->unk568;
    if (n > 0 && ctx->unk8->unk7A0 != 10 && ctx->unk8->unk7A0 != 17 && ctx->unk8->unk298[n - 1] == 0) {
        return;
    }
    if (ctx->unk8->unk7A0 == 4 || ctx->unk8->unk7A0 == 0 || ctx->unk8->unk7A0 == 1) {
        func_800250C4(ctx->unk8, 0);
    } else {
        func_80024F7C(ctx->unk8);
    }
}

void func_800320E0(UnkStruct_8002F184 *ctx, s16 arg1) {
    ctx->unk8->unk53E = arg1;
}

s32 func_800320EC(UnkStruct_8002F184 *ctx, s32 id) {
    s32 i = 0;

    while (1) {
        if (i >= D_80101484.unk10) {
            break;
        }
        if (D_80101484.unk1C[i].unk8 == id) {
            return dist_(D_80101484.unk1C[i].unk0 - D_80101484.unk0[0]->unk6C.unkBC.vx,
                         D_80101484.unk1C[i].unk4 - D_80101484.unk0[0]->unk6C.unkBC.vz);
        }
        i++;
    }
    return 0x7FFFFFFF;
}

s32 func_800321AC(UnkStruct_8002F184 *ctx, s32 x, s32 z) {
    s16 dx;
    s16 dz;

    if (ctx->unkC == NULL) {
        return 32000;
    }
    dx = ctx->unkC->unk6C.unkBC.vx - x;
    dz = ctx->unkC->unk6C.unkBC.vz - z;
    return SquareRoot0(dx * dx + dz * dz);
}

s32 func_80032214(UnkStruct_8002F184 *ctx, s32 point) {
    SVECTOR *p;
    s16 dx;
    s16 dz;

    if (ctx->unkC == NULL) {
        return 32000;
    }
    if (point <= 0 || ctx->unk8->unk564->unk50 < point) {
        if (ctx->unk8->unk564->unk50 <= 0) {
            return 0;
        }
        point = ctx->unk8->unk560;
    }
    p = &ctx->unk8->unk564->unk54[point - 1];
    dx = ctx->unkC->unk6C.unkBC.vx - p->vx;
    dz = ctx->unkC->unk6C.unkBC.vz - p->vz;
    return SquareRoot0(dx * dx + dz * dz);
}

void func_800322F4(UnkStruct_8002F184 *ctx, s32 id) {
    s32 i;

    for (i = 0; i < D_80101484.unk10; i++) {
        if (D_80101484.unk1C[i].unk8 == id) {
            D_80101484.unk1C[i].unkA = 1;
        }
    }
}

void func_80032360(UnkStruct_8002F184 *ctx, s32 id) {
    s32 i;

    for (i = 0; i < D_80101484.unk10; i++) {
        if (D_80101484.unk1C[i].unk8 == id) {
            D_80101484.unk1C[i].unkA = 0;
        }
    }
}

void func_800323C8(UnkStruct_8002F184 *ctx, s32 id) {
    s32 i;

    for (i = 0; i < D_80101484.unkC; i++) {
        if (D_80101484.unk18[i].unk0.unk0 == id) {
            D_80101484.unk18[i].unk44 = 1;
        }
    }
}

void func_80032434(UnkStruct_8002F184 *ctx, s32 id) {
    s32 i;

    for (i = 0; i < D_80101484.unkC; i++) {
        if (D_80101484.unk18[i].unk0.unk0 == id) {
            D_80101484.unk18[i].unk0.unk32 = D_80101484.unk18[i].unk0.unk20;
            D_80101484.unk18[i].unk44 = 0;
        }
    }
}

s32 func_800324B8(UnkStruct_8002F184 *ctx, s32 id) {
    s32 i;

    for (i = 0; i < D_80101484.unkC; i++) {
        if (D_80101484.unk18[i].unk0.unk0 == id) {
            return D_80101484.unk18[i].unk44 == 0 && D_80101484.unk18[i].unk0.unk32 > 0;
        }
    }
    return 0;
}

void func_80032534(UnkStruct_8002F184 *ctx, s32 id) {
    s32 i;

    for (i = 0; i < D_80101484.unk8; i++) {
        if (D_80101484.unk14[i].unk0.unk0 == id) {
            func_8001D790(&D_80101484.unk14[i], ctx->unkC);
        }
    }
}

#ifdef NON_MATCHING
/* 35 differing words (us 35, eu 35): the found spawn point's code goes after the step to the next, not before; D_80101484.unk8's address in a register */
void func_800325CC(UnkStruct_8002F184 *ctx, s32 id) {
    s32 i = 0;
    UnkStruct_800219C4 *unit;

    if (ctx->unk8 == NULL) {
        return;
    }
    while (1) {
        if (i >= D_80101484.unk8) {
            break;
        }
        if (D_80101484.unk14[i].unk0.unk0 != id) {
            i++;
            continue;
        }
        unit = func_8001D8D4(&D_80101484.unk14[i], ctx->unkC, &ctx->unk8->unk6C.unkBC);
        if (unit != NULL) {
            unit->unk6C.unk60.unk0.unk2C = ((ctx->unk8->unk6C.unk60.unk0.unk2C << 4) >> 16) << 12;
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/1F950", func_800325CC);
#endif

void func_80032694(UnkStruct_8002F184 *ctx, s32 id) {
    s32 i;

    for (i = 0; i < D_80101484.unk8; i++) {
        if (D_80101484.unk14[i].unk0.unk0 == id) {
            D_80101484.unk14[i].unk0.unk32 = D_80101484.unk14[i].unk0.unk20;
        }
    }
}

void func_80032704(UnkStruct_8002F184 *ctx, s32 id, s32 angle, s32 dist) {
    s32 i;
    SVECTOR pos;

    if (ctx->unkC == NULL) {
        return;
    }
    i = 0;
    while (1) {
        if (i >= D_80101484.unk8) {
            break;
        }
        if (D_80101484.unk14[i].unk0.unk0 == id) {
            splace_(&pos, &ctx->unkC->unk6C.unkBC, angle, dist);
            func_8001D8D4(&D_80101484.unk14[i], ctx->unkC, &pos);
            break;
        }
        i++;
    }
}

void func_80032850(UnkStruct_8002F184 *ctx, s32 id) {
    UnkStruct_800219C4 *unit;
    UnkStruct_800219C4 *next;

    func_80032694(ctx, id);
    unit = D_800B77AC;
    while (1) {
        if (unit == NULL) {
            break;
        }
        next = unit->next;
        if (unit->unk564 != NULL && unit->unk564->unk0.unk0 == id) {
            func_8001D70C(unit->unk564);
            func_8002A6E4(&D_800934AC, unit);
        }
        unit = next;
    }
}

void func_800328DC(UnkStruct_8002F184 *ctx, s32 id, s32 arg2) {
    UnkStruct_800219C4 *unit;
    UnkStruct_800219C4 *next;

    func_80032694(ctx, id);
    unit = D_800B77AC;
    while (1) {
        if (unit == NULL) {
            break;
        }
        next = unit->next;
        if (unit->unk564 != NULL && unit->unk564->unk0.unk0 == id) {
            func_800292A8(unit, arg2, 0);
        }
        unit = next;
    }
}

s32 func_8003295C(UnkStruct_8002F184 *ctx, s32 id) {
    UnkStruct_800219C4 *unit;
    UnkStruct_800219C4 *next;
    s32 n = 0;

    unit = D_800B77AC;
    while (1) {
        if (unit == NULL) {
            break;
        }
        next = unit->next;
        if (unit->unk564 != NULL && unit->unk564->unk0.unk0 == id) {
            n++;
        }
        unit = next;
    }
    return n;
}

s32 func_800329A4(UnkStruct_8002F184 *ctx, s32 id) {
    s32 i = 0;

    while (1) {
        if (i >= D_80101484.unk8) {
            break;
        }
        if (D_80101484.unk14[i].unk0.unk0 == id) {
            return dist_(D_80101484.unk14[i].unk0.unk4.vx - ctx->unk8->unk6C.unkBC.vx,
                         D_80101484.unk14[i].unk0.unk4.vz - ctx->unk8->unk6C.unkBC.vz);
        }
        i++;
    }
    return 0x7FFFFFFF;
}

void func_80032A60(UnkStruct_8002F184 *ctx) {
    func_80032F44(&D_800D63D0, ctx);
    func_8002A6E4(&D_800934AC, ctx->unk8);
}

#ifdef NON_MATCHING
/* 7 differing words (us 7, eu 7): the target's heading's 0x800 folded into the subtraction */
/* Where the target and the path's point are from the unit (unk58..unk62,
   unk68..unk72), each frame before the scripts run. */
void func_80032AA8(UnkStruct_8002F184 *ctx) {
    SVECTOR *point;
    s32 n;

    if (ctx->unkC != NULL) {
        ctx->unk58 = ctx->unkC->unk6C.unkBC.vx - ctx->unk8->unk6C.unkBC.vx;
        ctx->unk5A = (s16) (ctx->unkC->unk6C.unkBC.vy + ctx->unkC->unk532 + 0x40) - ctx->unk8->unk6C.unkBC.vy;
        ctx->unk5C = ctx->unkC->unk6C.unkBC.vz - ctx->unk8->unk6C.unkBC.vz;
        n = ctx->unkC->unk568;
        if (n > 0) {
            ctx->unk48 = ctx->unk8->unk29C[n - 1];
            ctx->unk62 = (ctx->unk8->unk294[ctx->unkC->unk568 - 1] + 0x800) & 0xFFF;
        } else {
            ctx->unk48 = SquareRoot0(ctx->unk58 * ctx->unk58 + ctx->unk5C * ctx->unk5C);
            ctx->unk62 = ratan2(-ctx->unk58, ctx->unk5C);
        }
        ctx->unk60 = ratan2(-ctx->unk5A, ctx->unk48);
        ctx->unk4E = ctx->unk8->unk6C.unkB4.vy;
        ctx->unk4C = (ctx->unk62 - ((ctx->unkC->unk6C.unk60.unk0.unk2C >> 12) - 0x800)) & 0xFFF;
    }
    ctx->unk72 = 0;
    ctx->unk70 = 0;
    ctx->unk74 = 0;
    ctx->unk50 = 0;
    if (ctx->unk8->unk564 != NULL) {
        if (ctx->unk8->unk560 >= 0) {
            point = &ctx->unk8->unk564->unk54[ctx->unk8->unk560];
        } else {
            point = &ctx->unk8->unk564->unk0.unk4;
        }
        ctx->unk68 = point->vx - ctx->unk8->unk6C.unkBC.vx;
        ctx->unk6A = point->vy - ctx->unk8->unk6C.unkBC.vy;
        ctx->unk6C = point->vz - ctx->unk8->unk6C.unkBC.vz;
        ctx->unk50 = dist_(ctx->unk68, ctx->unk6C);
        ctx->unk72 = ratan2(-ctx->unk68, ctx->unk6C);
        ctx->unk70 = ratan2(-ctx->unk6A, ctx->unk50);
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/1F950", func_80032AA8);
#endif

void func_80032D00(UnkStruct_8002F184 *ctx, s32 path) {
    UnkStruct_800219C4 *unit;

    if (path < 0) {
        ctx->unkC = ctx->unk10 = D_80101484.unk0[0];
        return;
    }
    for (unit = D_800B77AC; unit != NULL; unit = unit->next) {
        if (unit->unk564 != NULL && unit->unk564->unk0.unk0 == path) {
            ctx->unkC = ctx->unk10 = unit;
            return;
        }
    }
}

void func_80032D78(UnkStruct_8002F184 *ctx) {
    ctx->unkC = ctx->unk8->unk558;
}

void func_80032D8C(UnkStruct_8002F184 *ctx) {
    if (ctx->unk8->unk56C != NULL) {
        ctx->unkC = ctx->unk8->unk56C;
        ctx->unk8->unk56C = NULL;
    }
}

s32 func_80032DB4(UnkStruct_8002F184 *ctx) {
    if (ctx->unkC != NULL) {
        return ctx->unkC->unk2B6 == 0;
    }
    return 0;
}

void func_80032DE0(void) {
    UnkStruct_8002F184 *ctx;
    UnkStruct_8002F184 *next;

    D_800D8DD4 = NULL;
    func_800331D0(&D_800D82D8);
    ctx = D_800D82D0;
    while (1) {
        if (ctx == NULL) {
            break;
        }
        next = (UnkStruct_8002F184 *) ctx->unk0.unk0;
        func_8002F248(ctx);
        ctx = next;
    }
}

void func_80032E40(UnkStruct_800D63D0 *pool) {
    s32 i;

    pool->unk1F00 = NULL;
    pool->unk1F04 = NULL;
    for (i = 0; i < 64; i++) {
        func_8002F150(&pool->unk0[i]);
    }
    for (i = 0; i < 64; i++) {
        if (pool->unk1F04 != NULL) {
            func_800559D0(&pool->unk1F04->unk0, &pool->unk0[i].unk0);
        }
        pool->unk1F04 = &pool->unk0[i];
    }
}

void func_80032ED0(UnkStruct_800D63D0 *pool, UnkStruct_8002F184 *ctx) {
    if (ctx != NULL) {
        if (pool->unk1F04 == ctx) {
            pool->unk1F04 = (UnkStruct_8002F184 *) ctx->unk0.unk0;
        }
        func_80055AF8(&ctx->unk0);
        if (pool->unk1F00 != NULL) {
            func_800559D0(&pool->unk1F00->unk0, &ctx->unk0);
        }
        pool->unk1F00 = ctx;
    }
}

void func_80032F44(UnkStruct_800D63D0 *pool, UnkStruct_8002F184 *ctx) {
    if (ctx != NULL) {
        if (pool->unk1F00 == ctx) {
            pool->unk1F00 = (UnkStruct_8002F184 *) ctx->unk0.unk0;
        }
        func_80055AF8(&ctx->unk0);
        if (pool->unk1F04 != NULL) {
            func_800559D0(&pool->unk1F04->unk0, &ctx->unk0);
        }
        pool->unk1F04 = ctx;
    }
}

/* Counts the contexts in both lists, up to 64 (and does nothing with it). */
void func_80032FB8(UnkStruct_800D63D0 *pool) {
    UnkStruct_80055930 *node;
    s32 n = 0;

    for (node = &pool->unk1F00->unk0; node != NULL; node = node->unk0) {
        n++;
        if (n >= 65) {
            break;
        }
    }
    for (node = &pool->unk1F04->unk0; node != NULL; node = node->unk0) {
        n++;
        if (n >= 65) {
            break;
        }
    }
}

void func_80033028(UnkStruct_800D82D8 *scripts) {
    s32 i;
    s32 j;

    for (i = 0; i < 7; i++) {
        scripts->unk4[i] = -1;
    }
    for (i = 0; i < 0x21; i++) {
        for (j = 0; j < 18; j++) {
            scripts->unk20[i][j] = -1;
        }
    }
}

void func_8003307C(UnkStruct_800D82D8 *scripts) {
    scripts->unkAF4 = NULL;
    D_80103050 = scripts->unkAEC;
}

/* Takes words off the heap's bottom: D_80103050 is its unk4 (game/heap.h),
   reached as a symbol of its own.  game/heap.h's heap_alloc_bottom makes
   other code here (the count copied, the cast). */
static inline s32 *func_80033094_alloc(UnkStruct_8010304C *heap, s32 size) {
    u32 words = (u32) (size + 3) >> 2;
    u32 n = words;

    if ((u32) (heap->unk0 - heap->unk4) < n) {
        D_801DE738 = 1;
        return NULL;
    }
    heap->unk4 += n;
    return (s32 *) &heap->unk8[heap->unk4] - n;
}

void func_80033094(UnkStruct_800D82D8 *scripts, char *name) {
    UnkStruct_800584B8 file;
    u8 unused[8]; /* not used: the frame has room for it */
    s32 size;

    scripts->unkAEC = D_80103050;
    size = func_80058244(&D_801F88F0, name) - 0xA68;
    scripts->unkAF0 = size >> 2;
    scripts->unkAF4 = func_80033094_alloc(&D_8010304C, size);
    if (func_800584B8(&file, name) == 0) {
        func_8003307C(scripts);
    } else {
        func_800585B4(&file, scripts, 0xA68);
        func_800585B4(&file, scripts->unkAF4, size);
        func_80058618(&file);
        if (scripts->unk0 != 0xA12C) {
            func_8003307C(scripts);
        }
    }
    scripts->unkAF8 = 1;
    D_801F8628 = D_80103050 - scripts->unkAEC;
}

void func_800331C8(void) {
}

void func_800331D0(UnkStruct_800D82D8 *scripts) {
    s32 i;

    if (scripts->unkAF4 == NULL) {
        return;
    }
    if (scripts->unkAFC != NULL) {
        func_80032AA8(scripts->unkAFC);
        func_80033388(scripts, scripts->unk20[0][0]);
        if (!(scripts->unkAFC->unk8->unk584 & 0x20) || (u32) (scripts->unkAFC->unk14 - 0x13) < 2) {
            func_80033388(scripts, scripts->unk20[scripts->unkAFC->unk14][0]);
            func_80033388(scripts, scripts->unk20[scripts->unkAFC->unk14][scripts->unkAFC->unk18]);
        }
    } else if ((scripts->unkAFC = D_800D82D0) != NULL) {
        func_80032AA8(D_800D82D0);
        func_80033388(scripts, scripts->unk4[0]);
        func_80033388(scripts, scripts->unk4[scripts->unkAF8]);
        for (i = 0; i < D_80090E78.unk240; i++) {
            scripts->unkAFC->unk78 = &D_80090E78.unk0[i];
            func_80033388(scripts, scripts->unk4[6]);
        }
        scripts->unkAFC->unk78 = NULL;
        func_8002BB50(&D_80090E78);
        scripts->unkAFC = NULL;
    }
}

INCLUDE_ASM("asm/nonmatchings/1F950", func_80033388);
