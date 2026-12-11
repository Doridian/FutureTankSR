/* 1F950: the units' scripts (include/1F950.h). */
#include "common.h"
#include "psyq/libgte.h"
#include "game/heap.h"
#include "48A24.h"
#include "1F950.h"
#include "1C4B8.h"
#include "49BA0.h"
#include "psyq/libc.h"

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

/* out = pos moved dist along the angles *pax (up and down) and *pay
   (around); pos is read anew for each.  The angles are s16 locals the
   original keeps on the stack, ax at the lower address: their addresses
   taken, ax's first (the bare (pax)). */
#define FUNC_8002FAF8_AT(out, pos, pax, pay, dist)                                                 \
    {                                                                                              \
        (pax);                                                                                     \
        (out).vx = (pos).vx + ((((dist * trig_cos(*(pay))) >> 12) * trig_cos(*(pax))) >> 12);     \
        (out).vy = (pos).vy - ((dist * trig_sin(*(pax))) >> 12);                                   \
        (out).vz = (pos).vz + ((((dist * trig_sin(*(pay))) >> 12) * trig_cos(*(pax))) >> 12);     \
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

void func_8002F8C4(UnkStruct_8002F184 *ctx, s32 arg1) {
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
/* 75 differing words (us 75, eu 75): dist in a1, loaded late, in the original (ours a2 or a3, loaded early); point moved to a2 (ours a3) */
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
        s16 ay;
        s16 ax;

        if (ctx->unk78->unk4 == 1 || ctx->unk78->unk4 == 2 || ctx->unk78->unk4 == 3 || ctx->unk78->unk4 == 4
            || ctx->unk78->unk4 == 5 || ctx->unk78->unk4 == 6) {
            D_800D6368.unk10 = (D_800D6368.unk10 + ctx->unk78->unk1C.vx) & 0xFFF;
            D_800D6368.unk14 = (D_800D6368.unk14 + ctx->unk78->unk1C.vy) & 0xFFF;
            ax = ctx->unk78->unk1C.vx + D_800D6368.unk60;
            ay = ctx->unk78->unk1C.vy + D_800D6368.unk62 + 0x400;
            ax &= 0xFFF;
            ay &= 0xFFF;
            dist = D_800D6368.unk64;
            FUNC_8002FAF8_AT(pos, ctx->unk78->unk14, &ax, &ay, dist);
            func_8001ECC4(obj, &pos, &D_800D6368);
            D_800D6368.unk10 = (D_800D6368.unk10 - ctx->unk78->unk1C.vx) & 0xFFF;
            D_800D6368.unk14 = (D_800D6368.unk14 - ctx->unk78->unk1C.vy) & 0xFFF;
            func_8002B760(&D_800BCA54, obj);
        }
    } else if (ctx->unk8 != NULL) {
        s16 ay;
        s16 ax;

        D_800D6368.unk10 = (D_800D6368.unk10 + ctx->unk8->unk6C.unkB4.vx) & 0xFFF;
        D_800D6368.unk14 = (D_800D6368.unk14 + ctx->unk8->unk6C.unkB4.vy) & 0xFFF;
        ax = ctx->unk8->unk6C.unkB4.vx + D_800D6368.unk60;
        ay = ctx->unk8->unk6C.unkB4.vy + D_800D6368.unk62 + 0x400;
        ax &= 0xFFF;
        ay &= 0xFFF;
        dist = D_800D6368.unk64;
        if (point >= 16) {
            FUNC_8002FAF8_AT(pos, ctx->unk8->unk6C.unkBC, &ax, &ay, dist);
        } else {
            FUNC_8002FAF8_AT(pos, ctx->unk8->unk490[point], &ax, &ay, dist);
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
/* 75 differing words (us 75, eu 75): as func_8002FAF8's */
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
        s16 ay;
        s16 ax;

        if (ctx->unk78->unk4 == 1 || ctx->unk78->unk4 == 2 || ctx->unk78->unk4 == 3 || ctx->unk78->unk4 == 4
            || ctx->unk78->unk4 == 5 || ctx->unk78->unk4 == 6) {
            D_800D6368.unk10 = (D_800D6368.unk10 + ctx->unk78->unk1C.vx) & 0xFFF;
            D_800D6368.unk14 = (D_800D6368.unk14 + ctx->unk78->unk1C.vy) & 0xFFF;
            ax = ctx->unk78->unk1C.vx + D_800D6368.unk60;
            ay = ctx->unk78->unk1C.vy + D_800D6368.unk62 + 0x400;
            ax &= 0xFFF;
            ay &= 0xFFF;
            dist = D_800D6368.unk64;
            FUNC_8002FAF8_AT(pos, ctx->unk78->unk14, &ax, &ay, dist);
            func_8001F04C(obj, &pos, &D_800D6368);
            D_800D6368.unk10 = (D_800D6368.unk10 - ctx->unk78->unk1C.vx) & 0xFFF;
            D_800D6368.unk14 = (D_800D6368.unk14 - ctx->unk78->unk1C.vy) & 0xFFF;
            func_8002B9C8(&D_800C3D5C, obj);
        }
    } else if (ctx->unk8 != NULL) {
        s16 ay;
        s16 ax;

        D_800D6368.unk10 = (D_800D6368.unk10 + ctx->unk8->unk6C.unkB4.vx) & 0xFFF;
        D_800D6368.unk14 = (D_800D6368.unk14 + ctx->unk8->unk6C.unkB4.vy) & 0xFFF;
        ax = ctx->unk8->unk6C.unkB4.vx + D_800D6368.unk60;
        ay = ctx->unk8->unk6C.unkB4.vy + D_800D6368.unk62 + 0x400;
        ax &= 0xFFF;
        ay &= 0xFFF;
        dist = D_800D6368.unk64;
        if (point >= 16) {
            FUNC_8002FAF8_AT(pos, ctx->unk8->unk6C.unkBC, &ax, &ay, dist);
        } else {
            FUNC_8002FAF8_AT(pos, ctx->unk8->unk490[point], &ax, &ay, dist);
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

/* The thing the event is about (on its cell, events 2 and 3: 2E710's
   func_8003F64C and func_8003F4C0), or else the unit, becomes the kind it
   becomes when it goes. */
void func_800309F0(UnkStruct_8002F184 *ctx) {
    UnkStruct_8002BB90 *event = ctx->unk78;
    UnkStruct_800219C4 *unit;
    u32 kind;

    if (event != NULL) {
        if (event->unk4 == 2) {
            kind = D_800D2190.unk0[event->unk6].unk4;
            if (kind < 0x7A) {
                ((UnkStruct_800D8DE8_5F8 *) event->unk8)->unk10.unk5000->unk10 = kind;
            }
        } else if (event->unk4 == 3) {
            kind = D_800D2D18.unk0[event->unk6].unk0;
            if (kind < 0x48) {
                ((UnkStruct_800D8DE8_5F8 *) event->unk8)->unk10.unk4000->unk8 = kind;
            }
        }
    } else {
        unit = ctx->unk8;
        if (unit != NULL) {
            kind = D_800D2190.unk0[unit->unk8].unk4;
            if (kind < 0x7A) {
                unit->unk8 = kind;
            }
        }
    }
}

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
        p->unk8.vx = arg5;
        p->unk8.vy = arg6;
        p->unk8.vz = 0;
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

s32 func_80030F04(UnkStruct_8002F184 *ctx, s32 x, s32 z) {
    u32 cx;
    u32 cz;
    s32 hx;
    s32 hz;
    UnkStruct_800D8DE8_5F8 *cell;
    u16 v;

    cx = x >> 7;
    cz = z >> 7;
    hx = cx != 0;
    cx = x >> 8;
    hz = cz != 0;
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

/* n with its nibble at bit s set to v */
static inline u16 nibble_(u16 n, s32 v, s32 s) {
    s32 bits = v << s;

    return (n & ~(0xF << s)) | bits;
}

void func_800310B0(UnkStruct_8002F184 *ctx, s32 x, s32 z, s32 v) {
    u32 cx = x >> 8;
    u32 cz = z >> 8;
    UnkStruct_800D8DE8_5F8 *cell;

    if (cx >= 63 || cz >= 127) {
        return;
    }
    cell = &D_800D8DE8.unk5F8[cx][cz];
    cell->unk2 = nibble_(nibble_(nibble_(nibble_(cell->unk2, v, 0), v, 4), v, 8), v, 12);
}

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

void func_800312DC(UnkStruct_8002F184 *ctx, s32 arg1) {
    D_800D6368.unk40 = arg1;
}

void func_800312EC(UnkStruct_8002F184 *ctx, s32 arg1, s32 arg2, s32 arg3) {
    D_800D6368.unk60 = arg1;
    D_800D6368.unk62 = arg2;
    D_800D6368.unk64 = arg3;
}

void func_8003130C(UnkStruct_8002F184 *ctx, s32 arg1) {
    D_800D6368.unk42 = arg1;
}

void func_8003131C(UnkStruct_8002F184 *ctx, s32 arg1) {
    D_800D6368.unk44 = arg1;
}

void func_8003132C(UnkStruct_8002F184 *ctx, s32 arg1) {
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
/* 70 differing words (us 70, eu 70): as func_8002FAF8's */
/* As func_80030274, with the camera's parameters' unk4C set to arg1 and
   unk48 to the event's unk6 or the unit's kind for the while; an event
   only of kind 2, turned by what it points at. */
void func_800313F8(UnkStruct_8002F184 *ctx, s32 arg1, u32 point) {
    UnkStruct_8001EFC4 *obj;
    s16 dist;

    obj = D_800C3D5C.unk3E04;
    if (obj == NULL) {
        return;
    }
    if (ctx->unk78 != NULL && ctx->unk78->unk4 == 2) {
        UnkStruct_800D8DE8_5F8 *what; /* the cell of the thing that went (2E710's func_8003F64C) */
        SVECTOR pos;
        s16 ay;
        s16 ax;
        s32 saved4C;
        s32 saved48;

        saved4C = D_800D6368.unk4C;
        D_800D6368.unk4C = arg1;
        saved48 = D_800D6368.unk48;
        D_800D6368.unk48 = ctx->unk78->unk6;
        what = (UnkStruct_800D8DE8_5F8 *) ctx->unk78->unk8;
        D_800D6368.unk10 = (D_800D6368.unk10 + what->unk10.unk5000->unk8.vx) & 0xFFF;
        D_800D6368.unk14 = (D_800D6368.unk14 + what->unk10.unk5000->unk8.vy) & 0xFFF;
        ax = ctx->unk78->unk1C.vx + D_800D6368.unk60;
        ay = ctx->unk78->unk1C.vy + D_800D6368.unk62 + 0x400;
        ax &= 0xFFF;
        ay &= 0xFFF;
        dist = D_800D6368.unk64;
        FUNC_8002FAF8_AT(pos, ctx->unk78->unk14, &ax, &ay, dist);
        func_8001F04C(obj, &pos, &D_800D6368);
        D_800D6368.unk10 = (D_800D6368.unk10 - what->unk10.unk5000->unk8.vx) & 0xFFF;
        D_800D6368.unk14 = (D_800D6368.unk14 - what->unk10.unk5000->unk8.vy) & 0xFFF;
        func_8002B9C8(&D_800C3D5C, obj);
        D_800D6368.unk4C = saved4C;
        D_800D6368.unk48 = saved48;
    } else if (ctx->unk8 != NULL) {
        SVECTOR pos;
        s16 ay;
        s16 ax;
        s32 saved4C;
        s32 saved48;

        saved4C = D_800D6368.unk4C;
        D_800D6368.unk4C = arg1;
        saved48 = D_800D6368.unk48;
        D_800D6368.unk48 = ctx->unk8->unk8;
        D_800D6368.unk10 = (D_800D6368.unk10 + ctx->unk8->unk6C.unkB4.vx) & 0xFFF;
        D_800D6368.unk14 = (D_800D6368.unk14 + ctx->unk8->unk6C.unkB4.vy) & 0xFFF;
        ax = ctx->unk8->unk6C.unkB4.vx + D_800D6368.unk60;
        ay = ctx->unk8->unk6C.unkB4.vy + D_800D6368.unk62 + 0x400;
        ax &= 0xFFF;
        ay &= 0xFFF;
        dist = D_800D6368.unk64;
        if (point >= 16) {
            FUNC_8002FAF8_AT(pos, ctx->unk8->unk6C.unkBC, &ax, &ay, dist);
        } else {
            FUNC_8002FAF8_AT(pos, ctx->unk8->unk490[point], &ax, &ay, dist);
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

void func_80031C28(UnkStruct_8002F184 *ctx) {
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

void func_80031C5C(UnkStruct_8002F184 *ctx) {
    UnkStruct_800219C4 *unit = ctx->unk8;
    UnkStruct_8001D7C4 *path = unit->unk564;
    SVECTOR *from;
    SVECTOR *to;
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

void func_80031D80(UnkStruct_8002F184 *ctx) {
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

void func_80031EC8(UnkStruct_8002F184 *ctx, s32 angle, s32 unused) {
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

void func_800320E0(UnkStruct_8002F184 *ctx, s32 arg1) {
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
/* 7 differing words (us 7, eu 7): the original's loop has no test at its end (ours tests unit again), and unit is v0, D_80101484.unk8's address a2 (ours a2, a3) */
void func_800325CC(UnkStruct_8002F184 *ctx, s32 id) {
    s32 i = 0;
    UnkStruct_800219C4 *spawned;
    UnkStruct_800219C4 *unit = ctx->unk8;

    while (unit != NULL) {
        if (i >= D_80101484.unk8) {
            break;
        }
        if (D_80101484.unk14[i].unk0.unk0 == id) {
            spawned = func_8001D8D4(&D_80101484.unk14[i], ctx->unkC, &ctx->unk8->unk6C.unkBC);
            if (spawned != NULL) {
                spawned->unk6C.unk60.unk0.unk2C = ((ctx->unk8->unk6C.unk60.unk0.unk2C << 4) >> 16) << 12;
            }
            break;
        }
        i++;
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
        ctx->unk4C = (ctx->unk62 + (0x800 - (ctx->unkC->unk6C.unk60.unk0.unk2C >> 12))) & 0xFFF;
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

#ifdef NON_MATCHING
/* 15 differing words (us 15, eu 15): 0x3's commands 1 and 2 have the stack's count in v1 and the angle in a0 in the original (ours a0 and v1) */
/* The scripts' stack: a ring of 32 words. */
#define PUSH(s, v)                       \
    do {                                 \
        s32 v_ = (v);                    \
        stack[(s)->unkAE8++ & 0x1F] = v_; \
    } while (0)
#define POP(s) (stack[--(s)->unkAE8 & 0x1F])
static inline s32 pop_(UnkStruct_800D82D8 *scripts, s32 *stack) {
    return POP(scripts);
}
/* the two words on top, for the operators */
#define TOP2(s) ((s)->unkA68[(s)->unkAE8 - 2])
#define TOP1(s) ((s)->unkA68[(s)->unkAE8 - 1])
/* degrees to 4096ths of a turn */
#define DEG(a) (((a) << 12) / 360)

/* Runs the scripts' code from pc to an instruction that stops it: each
   word an operation (its high half) and an argument (its low half), on
   the context being run (unkAFC). */
void func_80033388(UnkStruct_800D82D8 *scripts, s32 pc) {
    s32 running;
    s32 *stack;
    s32 op;
    s32 arg;
    s32 a;
    s32 b;
    s32 c;
    s32 range;
    s32 i;

    if (pc < 0) {
        return;
    }
    running = 1;
    stack = scripts->unkA68;
    scripts->unkB00 = pc;
    scripts->unkAE8 = 0;
    scripts->unkB08 = -1;
    while (1) {
        if (!running) {
            break;
        }
        arg = scripts->unkAF4[scripts->unkB00++];
        op = arg >> 16;
        arg &= 0xFFFF;
        switch (op) {
            case 0x1:
                PUSH(scripts, arg);
                break;
            case 0x2:
                scripts->unkAE8--;
                break;
            case 0x6:
                a = POP(scripts);
                PUSH(scripts, a);
                PUSH(scripts, a);
                break;
            case 0x3:
                switch (arg) {
                    case 0:
                        PUSH(scripts, scripts->unkAFC->unk48);
                        break;
                    case 1:
                        PUSH(scripts, (scripts->unkAFC->unk4C * 45) >> 9);
                        break;
                    case 2:
                        PUSH(scripts, (scripts->unkAFC->unk4E * 45) >> 9);
                        break;
                    case 3:
                        PUSH(scripts, scripts->unkAFC->unk50);
                        break;
                    case 4:
                        PUSH(scripts, scripts->unkAFC->unk8->unk56C == scripts->unkAFC->unk10);
                        break;
                    case 5:
                        PUSH(scripts, scripts->unkAFC->unk8->unk56C != NULL);
                        break;
                    case 6:
                        PUSH(scripts, D_801F854C);
                        break;
                    case 7:
                        PUSH(scripts, D_801F8538);
                        break;
                    case 8:
                        PUSH(scripts, scripts->unkAFC->unk44);
                        break;
                    case 9:
                        PUSH(scripts, D_80101484.unk0[0]->unk57C);
                        break;
                    case 10:
                        PUSH(scripts, scripts->unkB0C);
                        break;
                    case 11:
                        PUSH(scripts, func_80032DB4(scripts->unkAFC));
                        break;
                    case 12:
                        PUSH(scripts, scripts->unkAFC->unk8->unk558 != NULL);
                        break;
                    case 13:
                        if (scripts->unkAFC != NULL && scripts->unkAFC->unk8 != NULL) {
                            PUSH(scripts, scripts->unkAFC->unk8->unk6C.unkBC.vx);
                        } else {
                            PUSH(scripts, 0);
                        }
                        break;
                    case 14:
                        if (scripts->unkAFC != NULL && scripts->unkAFC->unk8 != NULL) {
                            PUSH(scripts, scripts->unkAFC->unk8->unk6C.unkBC.vz);
                        } else {
                            PUSH(scripts, 0);
                        }
                        break;
                }
                break;
            case 0x4:
                PUSH(scripts, scripts->unk968[arg]);
                break;
            case 0x5:
                scripts->unk968[arg] = POP(scripts);
                break;
            case 0xA:
                if (POP(scripts) != 0) {
                    scripts->unkB00 = arg;
                }
                break;
            case 0xC:
                scripts->unkB00 = arg;
                break;
            case 0xB:
                if (POP(scripts) == 0) {
                    scripts->unkB00 = arg;
                }
                break;
            case 0x10:
                scripts->unkB0C = -1;
                scripts->unkB08++;
                break;
            case 0x11:
                scripts->unkB08--;
                break;
            case 0xF:
                scripts->unkB0C++;
                a = POP(scripts);
                if (a-- > 0) {
                    PUSH(scripts, a);
                } else {
                    scripts->unkB00 = arg;
                }
                break;
            case 0xD:
                switch (arg) {
                    case 0x1:
                        b = POP(scripts);
                        a = POP(scripts);
                        if (a < 0) {
                            a = 0;
                        }
                        if (a >= 10) {
                            a = 9;
                        }
                        scripts->unkAFC->unk1C[a] = D_801F8538 + b;
                        break;
                    case 0x2:
                        scripts->unkAF8 = POP(scripts);
                        break;
                    case 0x3:
                        scripts->unkAFC->unk14 = pop_(scripts, stack);
                        break;
                    case 0x4:
                        scripts->unkAFC->unk18 = pop_(scripts, stack);
                        break;
                    case 0x5:
                        func_80031D00(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x2D:
                        func_80030274(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x2E:
                        func_800309F0(scripts->unkAFC);
                        break;
                    case 0x2C:
                        func_8002FAF8(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x2F:
                        func_80031C28(scripts->unkAFC);
                        break;
                    case 0x54:
                        func_80031C30(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x30:
                        func_8003118C(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x31:
                        func_80031204(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x32:
                        func_80031214(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x33:
                        func_80031224(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x34:
                        func_80031234(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x35:
                        func_80031244(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x36:
                        func_80031254(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x3C:
                        func_800312DC(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x3D:
                        func_8003130C(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x50:
                        func_8002F8C4(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x37:
                        b = POP(scripts);
                        a = POP(scripts);
                        func_80031264(scripts->unkAFC, a, b);
                        break;
                    case 0x38:
                        b = POP(scripts);
                        a = POP(scripts);
                        func_8003127C(scripts->unkAFC, a, b);
                        break;
                    case 0x39:
                        b = POP(scripts);
                        a = POP(scripts);
                        func_80031294(scripts->unkAFC, a, b);
                        break;
                    case 0x3A:
                        b = POP(scripts);
                        a = POP(scripts);
                        func_800312AC(scripts->unkAFC, a, b);
                        break;
                    case 0x3B:
                        b = POP(scripts);
                        a = POP(scripts);
                        func_800312C4(scripts->unkAFC, a, b);
                        break;
                    case 0x48:
                        c = POP(scripts);
                        b = POP(scripts);
                        a = POP(scripts);
                        func_800312EC(scripts->unkAFC, a, b, c);
                        break;
                    case 0x3E:
                        func_8003131C(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x3F:
                        func_8003132C(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x40:
                        func_8003133C(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x41:
                        func_8003134C(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x42:
                        func_8003135C(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x43:
                        func_8003136C(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x47:
                        b = POP(scripts);
                        a = POP(scripts);
                        func_8003138C(scripts->unkAFC, a, b);
                        break;
                    case 0x44:
                        func_8003137C(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x45:
                        b = POP(scripts);
                        a = POP(scripts);
                        func_800313F8(scripts->unkAFC, a, b);
                        break;
                    case 0x46:
                        func_80031C18(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x6:
                        b = POP(scripts);
                        func_80031DDC(scripts->unkAFC, DEG(POP(scripts)), b);
                        break;
                    case 0x7:
                        b = POP(scripts);
                        func_8002F4D4(scripts->unkAFC, DEG(POP(scripts)), b);
                        break;
                    case 0x52:
                        func_80031E80(scripts->unkAFC);
                        break;
                    case 0x53:
                        b = POP(scripts);
                        func_80031EC8(scripts->unkAFC, DEG(POP(scripts)), b);
                        break;
                    case 0x9:
                        func_8002F8D0(scripts->unkAFC);
                        break;
                    case 0x51:
                        func_80031D80(scripts->unkAFC);
                        break;
                    case 0xA:
                        func_8005A1CC(&D_8008EBD0, POP(scripts), 0xFF, 0xFF);
                        break;
                    case 0x8:
                        func_8002F918(scripts->unkAFC, POP(scripts));
                        break;
                    case 0xB:
                        func_8002F600(scripts->unkAFC, DEG(POP(scripts)));
                        break;
                    case 0xC:
                        func_8002F634(scripts->unkAFC, DEG(POP(scripts)));
                        break;
                    case 0xF:
                        func_80031C5C(scripts->unkAFC);
                        break;
                    case 0xD:
                        func_8002F660(scripts->unkAFC);
                        break;
                    case 0xE:
                        func_8002F6A0(scripts->unkAFC);
                        break;
                    case 0x10:
                        func_8002F578(scripts->unkAFC, DEG(POP(scripts)));
                        break;
                    case 0x11:
                        func_8002F6E0(scripts->unkAFC, DEG(POP(scripts)));
                        break;
                    case 0x12:
                        func_8002F720(scripts->unkAFC);
                        break;
                    case 0x13:
                        func_8002F774(scripts->unkAFC);
                        break;
                    case 0x15:
                        func_8002F818(scripts->unkAFC, DEG(POP(scripts)));
                        break;
                    case 0x16:
                        func_8002F844(scripts->unkAFC);
                        break;
                    case 0x17:
                        func_8002F884(scripts->unkAFC);
                        break;
                    case 0x18:
                        func_8002F7F0(scripts->unkAFC);
                        break;
                    case 0x14:
                        func_8002F7C8(scripts->unkAFC);
                        break;
                    case 0x19:
                        func_80031FAC(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x1A:
                        func_80032018(scripts->unkAFC);
                        break;
                    case 0x1B:
                        func_800320E0(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x1C:
                        func_80032D8C(scripts->unkAFC);
                        break;
                    case 0x1D:
                        func_80032D78(scripts->unkAFC);
                        break;
                    case 0x1E:
                        func_80032D00(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x1F:
                        func_800323C8(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x20:
                        func_80032434(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x21:
                        func_800322F4(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x22:
                        func_80032360(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x23:
                        func_80032534(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x55:
                        func_800325CC(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x24:
                        func_80032694(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x26:
                        func_80032850(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x27:
                        b = POP(scripts);
                        a = POP(scripts);
                        func_800328DC(scripts->unkAFC, a, b);
                        break;
                    case 0x25:
                        c = POP(scripts);
                        b = POP(scripts);
                        a = POP(scripts);
                        func_80032704(scripts->unkAFC, a, b, c);
                        break;
                    case 0x28:
                        D_801F8548 = 6;
                        D_801F8544 = 14;
                        break;
                    case 0x29:
                        D_801F8548 = 5;
                        D_801F8544 = 14;
                        break;
                    case 0x2A:
                        a = POP(scripts);
                        if (a == 6) {
                            D_801F8548 = 2;
                        } else {
                            D_801F8548 = 3;
                        }
                        D_801F8544 = 14;
                        break;
                    case 0x2B:
                        func_80032A60(scripts->unkAFC);
                        break;
                    case 0x49:
                        {
                            s32 d;
                            s32 e;
                            s32 f;
                            s32 g;

                            g = POP(scripts);
                            f = POP(scripts);
                            e = POP(scripts);
                            d = POP(scripts);
                            c = POP(scripts);
                            b = POP(scripts);
                            a = POP(scripts);
                            func_8002F978(scripts->unkAFC, a, b, c, d, e, f, g);
                        }
                        break;
                    case 0x4E:
                        c = POP(scripts);
                        b = POP(scripts);
                        a = POP(scripts);
                        func_800310B0(scripts->unkAFC, a, b, c);
                        break;
                    case 0x4F:
                        func_80031134(scripts->unkAFC, POP(scripts));
                        break;
                    case 0x4B:
                        func_80030C30(scripts->unkAFC);
                        break;
                    case 0x4A:
                        b = POP(scripts);
                        a = POP(scripts);
                        func_80030AE4(scripts->unkAFC, a, b);
                        break;
                    case 0x4C:
                        {
                            s32 d;
                            s32 e;
                            s32 f;

                            f = POP(scripts);
                            e = POP(scripts);
                            d = POP(scripts);
                            c = POP(scripts);
                            b = POP(scripts);
                            a = POP(scripts);
                            func_80030C94(scripts->unkAFC, a, b, c, d, e, f);
                        }
                        break;
                    case 0x4D:
                        {
                            s32 d;
                            s32 e;
                            s32 f;

                            f = POP(scripts);
                            e = POP(scripts);
                            d = POP(scripts);
                            c = POP(scripts);
                            b = POP(scripts);
                            a = POP(scripts);
                            func_80030D94(scripts->unkAFC, a, b, c, d, e, f);
                        }
                        break;
                }
                break;
            case 0xE:
                switch (arg) {
                    case 5:
                        i = POP(scripts);
                        if (i < 0) {
                            i = 0;
                        }
                        if (i >= 10) {
                            i = 9;
                        }
                        if (scripts->unkAFC->unk1C[i] != 0 && (u32) scripts->unkAFC->unk1C[i] < D_801F8538) {
                            PUSH(scripts, 1);
                            scripts->unkAFC->unk1C[i] = 0;
                        } else {
                            PUSH(scripts, 0);
                        }
                        break;
                    case 0:
                        b = POP(scripts);
                        a = POP(scripts);
                        range = b - a;
                        PUSH(scripts, a + ((rand() * range) >> 15));
                        break;
                    case 21:
                        PUSH(scripts, func_80031D94(scripts->unkAFC));
                        break;
                    case 1:
                        PUSH(scripts, func_800320EC(scripts->unkAFC, POP(scripts)));
                        break;
                    case 20:
                        b = POP(scripts);
                        a = POP(scripts);
                        a = func_800321AC(scripts->unkAFC, a, b);
                        PUSH(scripts, a);
                        break;
                    case 23:
                        PUSH(scripts, func_80032214(scripts->unkAFC, POP(scripts)));
                        break;
                    case 22:
                        PUSH(scripts, func_80031F30(scripts->unkAFC));
                        break;
                    case 2:
                        PUSH(scripts, func_800329A4(scripts->unkAFC, POP(scripts)));
                        break;
                    case 24:
                        PUSH(scripts, func_8003295C(scripts->unkAFC, POP(scripts)));
                        break;
                    case 3:
                        PUSH(scripts, func_800324B8(scripts->unkAFC, POP(scripts)));
                        break;
                    case 6:
                        PUSH(scripts, func_8002F3BC(scripts->unkAFC));
                        break;
                    case 4:
                        PUSH(scripts, func_8001D27C(POP(scripts)));
                        break;
                    case 7:
                        PUSH(scripts, func_8002F3D0(scripts->unkAFC));
                        break;
                    case 8:
                        PUSH(scripts, func_8002F420(scripts->unkAFC));
                        break;
                    case 9:
                        PUSH(scripts, func_8002F444(scripts->unkAFC));
                        break;
                    case 10:
                        PUSH(scripts, func_8002F468(scripts->unkAFC));
                        break;
                    case 11:
                        PUSH(scripts, func_8002F48C(scripts->unkAFC));
                        break;
                    case 12:
                        PUSH(scripts, func_8002F4B0(scripts->unkAFC));
                        break;
                    case 13:
                        b = POP(scripts);
                        a = POP(scripts);
                        a = func_80030E44(scripts->unkAFC, a, b);
                        PUSH(scripts, a);
                        break;
                    case 14:
                        PUSH(scripts, func_80030E98(scripts->unkAFC));
                        break;
                    case 15:
                        b = POP(scripts);
                        a = POP(scripts);
                        a = func_80030F04(scripts->unkAFC, a, b);
                        PUSH(scripts, a);
                        break;
                    case 16:
                        PUSH(scripts, func_80030F84(scripts->unkAFC));
                        break;
                    case 17:
                        PUSH(scripts, func_80030FE4(scripts->unkAFC, POP(scripts)));
                        break;
                    case 19:
                        PUSH(scripts, func_80031094(scripts->unkAFC));
                        break;
                    case 18:
                        PUSH(scripts, func_8003106C(scripts->unkAFC, POP(scripts)));
                        break;
                }
                break;
            case 0x14:
                TOP2(scripts) = TOP2(scripts) == TOP1(scripts);
                scripts->unkAE8--;
                break;
            case 0x15:
                TOP2(scripts) = TOP2(scripts) != TOP1(scripts);
                scripts->unkAE8--;
                break;
            case 0x16:
                TOP2(scripts) = TOP2(scripts) > TOP1(scripts);
                scripts->unkAE8--;
                break;
            case 0x17:
                TOP2(scripts) = TOP2(scripts) >= TOP1(scripts);
                scripts->unkAE8--;
                break;
            case 0x18:
                TOP2(scripts) = TOP2(scripts) < TOP1(scripts);
                scripts->unkAE8--;
                break;
            case 0x19:
                TOP2(scripts) = TOP2(scripts) <= TOP1(scripts);
                scripts->unkAE8--;
                break;
            case 0x1E:
                TOP2(scripts) = TOP2(scripts) + TOP1(scripts);
                scripts->unkAE8--;
                break;
            case 0x1F:
                TOP2(scripts) = TOP2(scripts) - TOP1(scripts);
                scripts->unkAE8--;
                break;
            case 0x20:
                TOP2(scripts) = TOP2(scripts) * TOP1(scripts);
                scripts->unkAE8--;
                break;
            case 0x21:
                TOP2(scripts) = TOP2(scripts) / TOP1(scripts);
                scripts->unkAE8--;
                break;
            case 0x22:
                TOP1(scripts) = -TOP1(scripts);
                break;
            case 0x28:
                TOP1(scripts) = !TOP1(scripts);
                break;
            case 0x29:
                TOP2(scripts) = TOP2(scripts) && TOP1(scripts);
                scripts->unkAE8--;
                break;
            case 0x2A:
                TOP2(scripts) = TOP2(scripts) || TOP1(scripts);
                scripts->unkAE8--;
                break;
            case 0xFF:
            default:
                running = 0;
                break;
        }
    }
}

#undef PUSH
#undef POP
#undef TOP2
#undef TOP1
#undef DEG
#else
INCLUDE_ASM("asm/nonmatchings/1F950", func_80033388);
#endif
