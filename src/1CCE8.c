/* 1CCE8: the players' controls and the cameras' set-up (include/1CCE8.h). */
#include "common.h"
#include "psyq/libgte.h"
#include "game/globals.h"
#include "game/list.h"
#include "game/pad.h"
#include "3370.h"
#include "D924.h"
#include "1CCE8.h"

void func_8002C4E8(UnkStruct_8002C4E8 *view, UnkStruct_80043310 *camera) {
    view->unk8 = 8;
    view->unkC = 4;
    view->unk10 = 8;
    view->unk14 = 2;
    view->unk18 = 4;
    view->unk1C = 0x30;
    view->unk20 = 0;
    view->unk24 = 1;
    view->unk28 = 0;
    camera->unk38 = 0x40;
    camera->unk3C = 0x180;
    camera->unk40 = camera->unk38 * 3;
    SetGeomOffset(0x100, 0x78);
    SetGeomScreen(camera->unk38);
    camera->unk2C = 0;
    camera->unk30 = 0;
    camera->unk34 = 0x200;
    D_801F8638 = camera->unk38;
}

/* A command (-0x1000..0x1000) to the rate of one of a unit's controlled
   quantities, unless it is held. */
static inline void drive(UnkStruct_80057B58 *q, s32 v) {
    if (q->unk2A == 0) {
        if (v == 0) {
            q->unk24 = 0;
            q->unk20 = 0;
        } else {
            q->unk20 = (v >= 0 ? q->unkC * v : q->unk10 * -v) >> 12;
        }
    }
}

static inline void stop(UnkStruct_80057B58 *q) {
    if (q->unk2A == 0) {
        q->unk24 = 0;
        q->unk20 = 0;
    }
}

static inline s32 held(UnkStruct_8008E6AC *pads, s32 i, s32 button) {
    s32 down = pads->unk0;

    return down & (button << (i * 16));
}

/* a button pressed since the last frame (pads->unk4: the buttons seen down) */
static inline s32 pressed(UnkStruct_8008E6AC *pads, s32 i, s32 button) {
    s32 down = pads->unk0;
    s32 mask = button << (i * 16);

    if (down & mask) {
        pads->unk64 = pads->unk4;
        pads->unk4 |= mask;
        if (!(pads->unk64 & mask)) {
            return 1;
        }
    } else {
        pads->unk4 &= ~mask;
    }
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/1CCE8", func_8002C59C);

void func_8002CF00(UnkStruct_8002C4E8 *view, UnkStruct_80043310 *camera) {
    view->unk8 = 8;
    view->unkC = 4;
    view->unk10 = 8;
    view->unk14 = 2;
    view->unk18 = 4;
    view->unk1C = 0x30;
    view->unk20 = 0;
    view->unk24 = 1;
    view->unk28 = 0;
    camera->unk8.vy = 0x78;
    camera->unk8.vz = 0x100;
    camera->unk38 = 0x40;
    camera->unk8.vx = 0;
    camera->unk0.vx = 0;
    camera->unk0.vy = 0;
    camera->unk0.vz = 0;
    camera->unk3C = 0x180;
    camera->unk40 = camera->unk38 * 3;
    SetGeomOffset(0x100, 0x78);
    SetGeomScreen(camera->unk38);
    camera->unk2C = 0;
    camera->unk30 = 0;
    camera->unk34 = 0x200;
    D_801F8638 = camera->unk38;
}

INCLUDE_ASM("asm/nonmatchings/1CCE8", func_8002CFD4);

void func_8002D324(UnkStruct_8002D324 *ctl, s32 pad, UnkStruct_8002D324_4 *digital, UnkStruct_8002D324_4 *analog2,
                   UnkStruct_8002D324_4 *analog1, s32 scheme, UnkStruct_800219C4 *unit, UnkStruct_800219C4 *target) {
    s32 flies;

    ctl->unk8 = digital;
    ctl->unk18 = unit;
    ctl->unk0 = pad;
    ctl->unkC = analog2;
    ctl->unk10 = analog1;
    ctl->unk4 = ctl->unk8;
    ctl->unk14 = scheme;
    ctl->unk2C = target;
    flies = 0;
    if ((ctl->unk18->unk540 & 2) || ctl->unk18->unk8 == 0x13) {
        flies = 1;
    }
    ctl->unk1C = flies;
}

void func_8002D390(UnkStruct_8002D324 *ctl) {
    SVECTOR gun;

    func_800212DC(ctl->unk18, &gun, 10);
    ctl->unk40 = ctl->unk2C->unk6C.unkBC.vx - gun.vx;
    ctl->unk42 = ctl->unk2C->unk6C.unkBC.vy + ctl->unk2C->unk532 - gun.vy;
    ctl->unk44 = ctl->unk2C->unk6C.unkBC.vz - gun.vz;
    ctl->unk30 = SquareRoot0(ctl->unk40 * ctl->unk40 + ctl->unk44 * ctl->unk44);
    ctl->unk4A = ratan2(-ctl->unk40, ctl->unk44);
    ctl->unk48 = ratan2(-ctl->unk42, ctl->unk30);
}

void func_8002D460(UnkStruct_8002D324 *ctl) {
    func_80057C70(&ctl->unk18->unk248, ctl->unk48 << 12);
}

void func_8002D48C(UnkStruct_8002D324 *ctl) {
    UnkStruct_800219C4 *unit = ctl->unk18;

    func_80057C70(&unit->unk20C, (s16)(ctl->unk4A - (unit->unk6C.unk60.unk0.unk2C >> 12)) << 12);
}

/* Driving what the unit is in (its unk580): the sticks or the buttons; two buttons leave it. */
void func_8002D4C8(UnkStruct_8002D324 *ctl) {
    UnkStruct_80057B58 *q;
    UnkStruct_8008E6AC *pads = &D_8008E6AC;

    func_800232E0(ctl->unk18);
    if (func_80017D0C(pads, ctl->unk0) == 1) {
        switch (ctl->unk14) {
        case 1:
            drive(&ctl->unk18->unk580->unk68, -func_800182AC(pads, ctl->unk0, 6));
            break;
        case 2:
            drive(&ctl->unk18->unk580->unk68, -func_800182AC(pads, ctl->unk0, 4));
            break;
        case 0:
            drive(&ctl->unk18->unk580->unk68, (func_800182AC(pads, ctl->unk0, 7) - func_800182AC(pads, ctl->unk0, 5)) >> 1);
            break;
        }
    } else if (func_80017D0C(pads, ctl->unk0) == 2) {
        switch (ctl->unk14) {
        case 1:
        case 2:
            drive(&ctl->unk18->unk580->unk68, -func_800182AC(pads, ctl->unk0, 6));
            break;
        case 0:
            drive(&ctl->unk18->unk580->unk68, (func_800182AC(pads, ctl->unk0, 7) - func_800182AC(pads, ctl->unk0, 5)) >> 1);
            break;
        }
    } else if (held(&D_8008E6AC, ctl->unk0, ctl->unk4->unk10)) {
        q = &ctl->unk18->unk580->unk68;
        if (q->unk2A == 0) {
            q->unk20 = q->unkC;
        }
        if (q->unk24 < 0) {
            q->unk24 = 0;
        }
    } else if (held(&D_8008E6AC, ctl->unk0, ctl->unk4->unk14)) {
        q = &ctl->unk18->unk580->unk68;
        if (q->unk2A == 0) {
            q->unk20 = q->unk10;
        }
        if (q->unk24 > 0) {
            q->unk24 = 0;
        }
    } else {
        stop(&ctl->unk18->unk580->unk68);
    }
    if (pressed(&D_8008E6AC, ctl->unk0, ctl->unk4->unk3C)) {
        ctl->unk18->unk580 = NULL;
    }
    if (pressed(&D_8008E6AC, ctl->unk0, ctl->unk4->unk34)) {
        ctl->unk18->unk580 = NULL;
    }
}

void func_8002D97C(UnkStruct_8002D324 *ctl, s32 turn, s32 speed) {
    drive(&ctl->unk18->unk6C.unk8, speed);
    drive(&ctl->unk18->unk6C.unk60.unk0.unk0, turn);
}

/* Commands to the turret: turn (or, for a unit that flies, climb) and tilt. */
void func_8002DA34(UnkStruct_8002D324 *ctl, s32 turn, s32 tilt) {
    if ((u32)(tilt + 0x800) > 0x1000) {
        ctl->unk18->unk290 = D_801F8538 + 0x78;
    }
    if (ctl->unk24 != 0) {
        drive(&ctl->unk18->unk248.unk0.unk0, tilt);
    }
    if (ctl->unk1C != 0) {
        drive(&ctl->unk18->unk6C.unk34, turn);
        stop(&ctl->unk18->unk20C.unk0.unk0);
    } else {
        stop(&ctl->unk18->unk6C.unk34);
        if (ctl->unk20 != 0) {
            drive(&ctl->unk18->unk20C.unk0.unk0, turn);
        }
    }
}

/* The sticks drive the unit: one stick, or (scheme 0) both, a track each. */
void func_8002DBD8(UnkStruct_8002D324 *ctl) {
    s32 turn;
    s32 speed;
    UnkStruct_8008E6AC *pads = &D_8008E6AC;

    if (func_80017D0C(pads, ctl->unk0) == 1) {
        switch (ctl->unk14) {
        case 1:
            func_8002D97C(ctl, -func_800182AC(pads, ctl->unk0, 6), -func_800182AC(pads, ctl->unk0, 7));
            break;
        case 2:
            func_8002D97C(ctl, -func_800182AC(pads, ctl->unk0, 4), -func_800182AC(pads, ctl->unk0, 5));
            break;
        case 0:
            goto tracks;
        }
    } else {
        switch (ctl->unk14) {
        case 1:
        case 2:
            func_8002D97C(ctl, -func_800182AC(pads, ctl->unk0, 6), -func_800182AC(pads, ctl->unk0, 7));
            break;
        case 0:
        tracks:
            turn = (func_800182AC(pads, ctl->unk0, 7) - func_800182AC(pads, ctl->unk0, 5)) >> 1;
            speed = (func_800182AC(pads, ctl->unk0, 7) + func_800182AC(pads, ctl->unk0, 5)) >> 1;
            func_8002D97C(ctl, turn, -speed);
            break;
        }
    }
}

/* A stick's axis (func_800182AC), the pads' address taken as 48EB4's
   one-word view's: GCC then loads it anew for each call instead of keeping
   it in a register, as the original does (pad.h's full struct keeps it in
   s0, 14 words differ). */
static inline s32 axis(s32 pad, s32 n) {
    return func_800182AC((UnkStruct_8008E6AC *)&D_8008E6AC_48EB4, pad, n);
}

/* The sticks or the buttons drive the turret (and a flying unit's climb). */
void func_8002DD88(UnkStruct_8002D324 *ctl) {
    s32 turn;
    s32 tilt;

    switch (ctl->unk14) {
    case 1:
        if (ctl->unk24 != 0) {
            func_8002DA34(ctl, -axis(ctl->unk0, 4), axis(ctl->unk0, 5));
        } else {
            func_8002DA34(ctl, -axis(ctl->unk0, 4), 0);
        }
        break;
    case 2: {
        UnkStruct_8008E6AC *pads = &D_8008E6AC;

        if (func_80017D0C(pads, ctl->unk0) == 1) {
            if (ctl->unk24 != 0) {
                func_8002DA34(ctl, -func_800182AC(pads, ctl->unk0, 6), func_800182AC(pads, ctl->unk0, 7));
            } else {
                func_8002DA34(ctl, -func_800182AC(pads, ctl->unk0, 6), 0);
            }
        } else {
            if (ctl->unk24 != 0) {
                func_8002DA34(ctl, -func_800182AC(pads, ctl->unk0, 4), func_800182AC(pads, ctl->unk0, 5));
            } else {
                func_8002DA34(ctl, -func_800182AC(pads, ctl->unk0, 4), 0);
            }
        }
        break;
    }
    case 0:
        if (ctl->unk1C != 0) {
            turn = -axis(ctl->unk0, 6) - axis(ctl->unk0, 4);
        } else {
            turn = 0;
            if (ctl->unk20 != 0) {
                if (D_8008E6AC.unk0 & (ctl->unk4->unk2C << (ctl->unk0 * 16))) {
                    turn = -0x1000;
                } else {
                    turn = ((D_8008E6AC.unk0 & (ctl->unk4->unk28 << (ctl->unk0 * 16))) != 0) << 12;
                }
            }
        }
        tilt = 0;
        if (ctl->unk24 != 0) {
            if (D_8008E6AC.unk0 & (ctl->unk4->unk20 << (ctl->unk0 * 16))) {
                tilt = 0x1000;
            } else {
                tilt = -((D_8008E6AC.unk0 & (ctl->unk4->unk24 << (ctl->unk0 * 16))) != 0) & ~0xFFF;
            }
        }
        func_8002DA34(ctl, turn, tilt);
        break;
    }
}

INCLUDE_ASM("asm/nonmatchings/1CCE8", func_8002E048);

INCLUDE_ASM("asm/nonmatchings/1CCE8", func_8002E240);

INCLUDE_ASM("asm/nonmatchings/1CCE8", func_8002E5E0);

INCLUDE_ASM("asm/nonmatchings/1CCE8", func_8002EAF8);

/* The unit's speed, turning and climb stopped. */
void func_8002EC98(UnkStruct_8002D324 *ctl) {
    stop(&ctl->unk18->unk6C.unk60.unk0.unk0);
    stop(&ctl->unk18->unk6C.unk8);
    stop(&ctl->unk18->unk6C.unk34);
}

INCLUDE_ASM("asm/nonmatchings/1CCE8", func_8002ED00);
