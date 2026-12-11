/* 1CCE8: the players' controls and the cameras' set-up (include/1CCE8.h). */
#include "common.h"
#include "psyq/libgte.h"
#include "game/globals.h"
#include "game/level.h"
#include "game/list.h"
#include "game/pad.h"
#include "game/trig.h"
#include "3370.h"
#include "1C4B8.h"
#include "49BA0.h"
#include "D924.h"
#include "1CCE8.h"

/* The screen's centre down (eu's PAL screen is 256 lines, us's 240), and
   a view's unk1C. */
#if VERSION_EU
#define SCREEN_CY 128
#define VIEW_1C 0x33
#else
#define SCREEN_CY 0x78
#define VIEW_1C 0x30
#endif

void func_8002C4E8(UnkStruct_8002C4E8 *view, UnkStruct_80043310 *camera) {
    view->unk8 = 8;
    view->unkC = 4;
    view->unk10 = 8;
    view->unk14 = 2;
    view->unk18 = 4;
    view->unk1C = VIEW_1C;
    view->unk20 = 0;
    view->unk24 = 1;
    view->unk28 = 0;
    camera->unk38 = 0x40;
    camera->unk3C = 0x180;
    camera->unk40 = camera->unk38 * 3;
    SetGeomOffset(0x100, SCREEN_CY);
    SetGeomScreen(camera->unk38);
    camera->unk18.t[0] = 0;
    camera->unk18.t[1] = 0;
    camera->unk18.t[2] = 0x200;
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

/* A controlled quantity driven at its full rate forwards or backwards (and
   stopped at once from the other way). */
static inline void forwards(UnkStruct_80057B58 *q) {
    if (q->unk2A == 0) {
        q->unk20 = q->unkC;
    }
    if (q->unk24 < 0) {
        q->unk24 = 0;
    }
}

static inline void backwards(UnkStruct_80057B58 *q) {
    if (q->unk2A == 0) {
        q->unk20 = q->unk10;
    }
    if (q->unk24 > 0) {
        q->unk24 = 0;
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

/* The debug camera's view->unk1C up or down by a step, times unk1C / 256
   above 0x100 (the step a parameter: its register is the original's). */
static inline void view_up(UnkStruct_8002C4E8 *view, s32 step) {
    view->unk1C = view->unk1C > 0x100 ? view->unk1C + step * (view->unk1C / 256) : view->unk1C + step;
}

static inline void view_down(UnkStruct_8002C4E8 *view, s32 step) {
    view->unk1C = view->unk1C > 0x100 ? view->unk1C - step * (view->unk1C / 256) : view->unk1C - step;
}

/* The debug camera moved by its step along a direction across the ground
   (its sine and cosine, parameters: both are computed before either is
   used), and back. */
static inline void ahead(UnkStruct_8002C4E8 *view, UnkStruct_80043310 *camera, s16 s, s16 c) {
    camera->unk8.vx -= view->unk0 * s / 4096;
    camera->unk8.vz += view->unk0 * c / 4096;
}

static inline void back(UnkStruct_8002C4E8 *view, UnkStruct_80043310 *camera, s16 s, s16 c) {
    camera->unk8.vx += view->unk0 * s / 4096;
    camera->unk8.vz -= view->unk0 * c / 4096;
}

/* The debug camera, on pad 1: up and down move it along its heading, left
   and right turn it, circle and square move it sideways, triangle and cross
   turn unk20, L1 and L2 change unk1C (with unk28, the camera's height
   with it), R1 and R2 its screen distance (both: faster); start pauses,
   select sets D_80101484's first unkC to 2. */
void func_8002C59C(UnkStruct_8002C4E8 *view, UnkStruct_80043310 *camera) {
    s32 fast;
    SVECTOR ang;

    func_80017EEC(&D_8008E6AC);
    if (pressed(&D_8008E6AC, 0, 0x800)) {
        D_801F8544 = 0x16;
        D_801F8590[0] = 0;
    }
    if (pressed(&D_8008E6AC, 0, 0x100)) {
        D_80101484.unk0[0]->unkC = 2;
    }
    fast = 0;
    if (held(&D_8008E6AC, 0, 8)) {
        fast = held(&D_8008E6AC, 0, 2) != 0;
    }
    if (fast) {
        view->unk0 = view->unk8 * 3;
        view->unk4 = view->unkC * 3;
    } else {
        view->unk0 = view->unk8;
        view->unk4 = view->unkC * 3;
    }
    if (view->unk1C > 0x100) {
        view->unk0 *= 4;
    }
    view->unk0 *= D_801F8540;
    view->unk4 *= D_801F8540;
    if (held(&D_8008E6AC, 0, 0x1000)) {
        ahead(view, camera, trig_sin(camera->unk0.vy), trig_cos(camera->unk0.vy));
    }
    if (held(&D_8008E6AC, 0, 0x4000)) {
        back(view, camera, trig_sin(camera->unk0.vy), trig_cos(camera->unk0.vy));
    }
    if (held(&D_8008E6AC, 0, 0x8000)) {
        camera->unk0.vy = (camera->unk0.vy + view->unk4) & 0xFFF;
    }
    if (held(&D_8008E6AC, 0, 0x2000)) {
        camera->unk0.vy = (camera->unk0.vy - view->unk4) & 0xFFF;
    }
    if (held(&D_8008E6AC, 0, 0x20)) {
        ang.vx = (camera->unk0.vy + 0x400) & 0xFFF;
        back(view, camera, trig_sin(ang.vx), trig_cos(ang.vx));
    }
    if (held(&D_8008E6AC, 0, 0x80)) {
        ang.vy = (camera->unk0.vy + 0x400) & 0xFFF;
        ahead(view, camera, trig_sin(ang.vy), trig_cos(ang.vy));
    }
    if (held(&D_8008E6AC, 0, 0x10)) {
        view->unk20 = (view->unk20 + view->unk10 * D_801F8540) & 0xFFF;
    }
    if (held(&D_8008E6AC, 0, 0x40)) {
        view->unk20 = (view->unk20 - view->unk10 * D_801F8540) & 0xFFF;
    }
    if (held(&D_8008E6AC, 0, 4)) {
        if (view->unk28 != 0) {
            camera->unk8.vy += view->unk1C;
            view_up(view, D_801F8540 * view->unk18);
            camera->unk8.vy -= view->unk1C;
        } else {
            view_up(view, D_801F8540 * view->unk18);
        }
    }
    if (held(&D_8008E6AC, 0, 1)) {
        if (view->unk28 != 0) {
            camera->unk8.vy += view->unk1C;
            view_down(view, D_801F8540 * view->unk18);
            camera->unk8.vy -= view->unk1C;
        } else {
            view_down(view, D_801F8540 * view->unk18);
        }
    }
    if (held(&D_8008E6AC, 0, 8)) {
        if (camera->unk38 < 0x400) {
            camera->unk38 += 4;
        }
        camera->unk3C = camera->unk38 * 6;
        camera->unk40 = camera->unk38 * 3;
        SetGeomScreen(camera->unk38);
    }
    if (held(&D_8008E6AC, 0, 2)) {
        if (camera->unk38 > 0x20) {
            camera->unk38 -= 4;
        }
        camera->unk3C = camera->unk38 * 6;
        camera->unk40 = camera->unk38 * 3;
        SetGeomScreen(camera->unk38);
    }
    D_801F8638 = camera->unk38;
}

void func_8002CF00(UnkStruct_8002C4E8 *view, UnkStruct_80043310 *camera) {
    view->unk8 = 8;
    view->unkC = 4;
    view->unk10 = 8;
    view->unk14 = 2;
    view->unk18 = 4;
    view->unk1C = VIEW_1C;
    view->unk20 = 0;
    view->unk24 = 1;
    view->unk28 = 0;
    camera->unk8.vy = SCREEN_CY;
    camera->unk8.vz = 0x100;
    camera->unk38 = 0x40;
    camera->unk8.vx = 0;
    camera->unk0.vx = 0;
    camera->unk0.vy = 0;
    camera->unk0.vz = 0;
    camera->unk3C = 0x180;
    camera->unk40 = camera->unk38 * 3;
    SetGeomOffset(0x100, SCREEN_CY);
    SetGeomScreen(camera->unk38);
    camera->unk18.t[0] = 0;
    camera->unk18.t[1] = 0;
    camera->unk18.t[2] = 0x200;
    D_801F8638 = camera->unk38;
}

/* The free camera, on pad 1: the d-pad turns it (left or right with down rolls it), L1/L2 and R1/R2 move it; start pauses. */
void func_8002CFD4(UnkStruct_8002C4E8 *view, UnkStruct_80043310 *camera) {
    s32 roll_left;
    s32 roll_right;

    func_80017EEC(&D_8008E6AC);
    view->unk0 = view->unk8;
    view->unk4 = view->unkC * 3;
    view->unk0 *= D_801F8540;
    view->unk4 *= D_801F8540;
    if (pressed(&D_8008E6AC, 0, 0x800)) {
        D_801F8544 = 0x16;
        D_801F8590[0] = 0;
    }
    pressed(&D_8008E6AC, 0, 0x100);
    view->unk0 *= D_801F8540;
    view->unk4 *= D_801F8540;
    roll_left = 0;
    if (held(&D_8008E6AC, 0, 0x8000)) {
        roll_left = held(&D_8008E6AC, 0, 0x4000) != 0;
    }
    if (roll_left) {
        camera->unk0.vz = (camera->unk0.vz + view->unk4) & 0xFFF;
    } else {
        roll_right = 0;
        if (held(&D_8008E6AC, 0, 0x2000)) {
            roll_right = held(&D_8008E6AC, 0, 0x4000) != 0;
        }
        if (roll_right) {
            camera->unk0.vz = (camera->unk0.vz - view->unk4) & 0xFFF;
        } else {
            if (held(&D_8008E6AC, 0, 0x1000)) {
                camera->unk0.vx = (camera->unk0.vx + view->unk4) & 0xFFF;
            }
            if (held(&D_8008E6AC, 0, 0x4000)) {
                camera->unk0.vx = (camera->unk0.vx - view->unk4) & 0xFFF;
            }
            if (held(&D_8008E6AC, 0, 0x8000)) {
                camera->unk0.vy = (camera->unk0.vy + view->unk4) & 0xFFF;
            }
            if (held(&D_8008E6AC, 0, 0x2000)) {
                camera->unk0.vy = (camera->unk0.vy - view->unk4) & 0xFFF;
            }
        }
    }
    if (held(&D_8008E6AC, 0, 4)) {
        camera->unk8.vz += view->unk0;
    }
    if (held(&D_8008E6AC, 0, 1)) {
        camera->unk8.vz -= view->unk0;
    }
    if (held(&D_8008E6AC, 0, 8)) {
        camera->unk8.vy += view->unk0;
    }
    if (held(&D_8008E6AC, 0, 2)) {
        camera->unk8.vy -= view->unk0;
    }
    D_801F8638 = camera->unk38;
}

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
            drive(&ctl->unk18->unk580->unk68.unk0.unk0, -func_800182AC(pads, ctl->unk0, 6));
            break;
        case 2:
            drive(&ctl->unk18->unk580->unk68.unk0.unk0, -func_800182AC(pads, ctl->unk0, 4));
            break;
        case 0:
            drive(&ctl->unk18->unk580->unk68.unk0.unk0, (func_800182AC(pads, ctl->unk0, 7) - func_800182AC(pads, ctl->unk0, 5)) >> 1);
            break;
        }
    } else if (func_80017D0C(pads, ctl->unk0) == 2) {
        switch (ctl->unk14) {
        case 1:
        case 2:
            drive(&ctl->unk18->unk580->unk68.unk0.unk0, -func_800182AC(pads, ctl->unk0, 6));
            break;
        case 0:
            drive(&ctl->unk18->unk580->unk68.unk0.unk0, (func_800182AC(pads, ctl->unk0, 7) - func_800182AC(pads, ctl->unk0, 5)) >> 1);
            break;
        }
    } else if (held(&D_8008E6AC, ctl->unk0, ctl->unk4->unk10)) {
        q = &ctl->unk18->unk580->unk68.unk0.unk0;
        if (q->unk2A == 0) {
            q->unk20 = q->unkC;
        }
        if (q->unk24 < 0) {
            q->unk24 = 0;
        }
    } else if (held(&D_8008E6AC, ctl->unk0, ctl->unk4->unk14)) {
        q = &ctl->unk18->unk580->unk68.unk0.unk0;
        if (q->unk2A == 0) {
            q->unk20 = q->unk10;
        }
        if (q->unk24 > 0) {
            q->unk24 = 0;
        }
    } else {
        stop(&ctl->unk18->unk580->unk68.unk0.unk0);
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

/* The buttons drive the unit: forwards, backwards (it coasts down to half its top speed), left, right. */
void func_8002E048(UnkStruct_8002D324 *ctl) {
    UnkStruct_80057B58 *q;

    if (held(&D_8008E6AC, ctl->unk0, ctl->unk4->unk8)) {
        q = &ctl->unk18->unk6C.unk8;
        if (q->unk2A == 0) {
            q->unk20 = q->unkC;
        }
        if (q->unk24 < 0) {
            q->unk24 = 0;
        }
    } else if (held(&D_8008E6AC, ctl->unk0, ctl->unk4->unkC)) {
        q = &ctl->unk18->unk6C.unk8;
        if (q->unk2A == 0) {
            q->unk20 = q->unk10;
        }
        if (q->unk24 > 0) {
            q->unk24 = 0;
        }
    } else {
        q = &ctl->unk18->unk6C.unk8;
        if (q->unk2A == 0) {
            q->unk20 = 0;
            if (q->unk24 > 0) {
                if (q->unk24 < q->unk18 >> 1) {
                    q->unk24 = 0;
                }
            } else if (q->unk24 < 0) {
                if (q->unk24 > q->unk1C >> 1) {
                    q->unk24 = 0;
                }
            }
        }
    }
    if (held(&D_8008E6AC, ctl->unk0, ctl->unk4->unk10)) {
        q = &ctl->unk18->unk6C.unk60.unk0.unk0;
        if (q->unk2A == 0) {
            q->unk20 = q->unkC;
        }
        if (q->unk24 < 0) {
            q->unk24 = 0;
        }
    } else if (held(&D_8008E6AC, ctl->unk0, ctl->unk4->unk14)) {
        q = &ctl->unk18->unk6C.unk60.unk0.unk0;
        if (q->unk2A == 0) {
            q->unk20 = q->unk10;
        }
        if (q->unk24 > 0) {
            q->unk24 = 0;
        }
    } else {
        stop(&ctl->unk18->unk6C.unk60.unk0.unk0);
    }
}

/* The buttons drive the turret: up and down (not in the first second), and left and right, or a flying unit's climb. */
void func_8002E240(UnkStruct_8002D324 *ctl) {
    s32 left;
    s32 both;

    if (ctl->unk24 != 0) {
        if (held(&D_8008E6AC, ctl->unk0, ctl->unk4->unk20)) {
            if (D_801F8538 > 30) {
                forwards(&ctl->unk18->unk248.unk0.unk0);
                ctl->unk18->unk290 = D_801F8538 + 0x78;
            }
        } else if (held(&D_8008E6AC, ctl->unk0, ctl->unk4->unk24)) {
            backwards(&ctl->unk18->unk248.unk0.unk0);
            ctl->unk18->unk290 = D_801F8538 + 0x78;
        } else if (func_80021330(ctl->unk18) == 3) {
            stop(&ctl->unk18->unk248.unk0.unk0);
        }
    }
    if (ctl->unk1C != 0) {
        stop(&ctl->unk18->unk20C.unk0.unk0);
        if (held(&D_8008E6AC, ctl->unk0, ctl->unk4->unk1C)) {
            backwards(&ctl->unk18->unk6C.unk34);
        } else if (held(&D_8008E6AC, ctl->unk0, ctl->unk4->unk18)) {
            forwards(&ctl->unk18->unk6C.unk34);
        } else {
            stop(&ctl->unk18->unk6C.unk34);
        }
    } else {
        stop(&ctl->unk18->unk6C.unk34);
        if (ctl->unk20 != 0) {
            left = held(&D_8008E6AC, ctl->unk0, ctl->unk4->unk2C);
            both = 0;
            if (left) {
                both = held(&D_8008E6AC, ctl->unk0, ctl->unk4->unk28) != 0;
            }
            if (both) {
                func_80057C70(&ctl->unk18->unk20C, 0);
            } else if (left) {
                backwards(&ctl->unk18->unk20C.unk0.unk0);
            } else if (held(&D_8008E6AC, ctl->unk0, ctl->unk4->unk28)) {
                forwards(&ctl->unk18->unk20C.unk0.unk0);
            } else {
                stop(&ctl->unk18->unk20C.unk0.unk0);
            }
        }
    }
}

#ifdef NON_MATCHING
/* 0 differing words (us 0, eu 0): it matches, but D924.h's func_80024FCC, func_80025034, func_800250C4 and func_800250EC (and func_8002411C) take the camera as an s32 (D924's to retype), hence the casts */
void func_8002E5E0(UnkStruct_8002D324 *ctl) {
    if (pressed(&D_8008E6AC, ctl->unk0, ctl->unk4->unk3C)) {
        func_800252E0(ctl->unk18, held(&D_8008E6AC, ctl->unk0, ctl->unk4->unk38) ? -1 : 1, 1);
    }
    if (pressed(&D_8008E6AC, ctl->unk0, ctl->unk4->unk38)) {
        func_80024FCC(ctl->unk18, (s32)ctl->unk28);
    }
    if (held(&D_8008E6AC, ctl->unk0, ctl->unk4->unk38)) {
        func_800250C4(ctl->unk18, (s32)ctl->unk28);
        if (func_80021330(ctl->unk18) == 3) {
            ctl->unk18->unk290 = D_801F8538 + 0x78;
        }
    }
    if (pressed(&D_8008E6AC, ctl->unk0, ctl->unk4->unk34)) {
        func_80025310(ctl->unk18, held(&D_8008E6AC, ctl->unk0, ctl->unk4->unk30) ? -1 : 1, 1);
    }
    if (pressed(&D_8008E6AC, ctl->unk0, ctl->unk4->unk30)) {
        func_80025034(ctl->unk18, (s32)ctl->unk28);
    }
    if (held(&D_8008E6AC, ctl->unk0, ctl->unk4->unk30)) {
        func_800250EC(ctl->unk18, (s32)ctl->unk28);
        if (func_80021330(ctl->unk18) == 3) {
            ctl->unk18->unk290 = D_801F8538 + 0x78;
        }
    }
    if (func_80017D0C(&D_8008E6AC, ctl->unk0) == 2) {
        if (pressed(&D_8008E6AC, ctl->unk0, 0x400)) {
            func_80024FCC(ctl->unk18, (s32)ctl->unk28);
        }
        if (held(&D_8008E6AC, ctl->unk0, 0x400)) {
            func_800250C4(ctl->unk18, (s32)ctl->unk28);
        }
        if (pressed(&D_8008E6AC, ctl->unk0, 0x200)) {
            func_80025034(ctl->unk18, (s32)ctl->unk28);
        }
        if (held(&D_8008E6AC, ctl->unk0, 0x200)) {
            func_800250EC(ctl->unk18, (s32)ctl->unk28);
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/1CCE8", func_8002E5E0);
#endif

/* One frame of a player's controls in their unit: the weapons, the turret's aim (at the unit aimed at, or back to the middle), and the sticks' or the buttons' driving. */
void func_8002EAF8(UnkStruct_8002D324 *ctl) {
    func_8002E5E0(ctl);
    if (ctl->unk1C == 0) {
        stop(&ctl->unk18->unk6C.unk34);
    }
    if (func_80021330(ctl->unk18) != 3) {
        if (ctl->unk2C != NULL) {
            func_8002D390(ctl);
            func_8002D460(ctl);
        } else {
            func_80057C70(&ctl->unk18->unk248, 0);
        }
    }
    if (ctl->unk1C != 0) {
        stop(&ctl->unk18->unk20C.unk0.unk0);
    } else if (func_80021330(ctl->unk18) == 0) {
        if (ctl->unk2C != NULL) {
            func_8002D48C(ctl);
        } else {
            func_80057C70(&ctl->unk18->unk20C, 0);
        }
    }
    if (func_80017D0C(&D_8008E6AC, ctl->unk0) == 1) {
        func_8002DBD8(ctl);
        func_8002DD88(ctl);
    } else if (func_80017D0C(&D_8008E6AC, ctl->unk0) == 2) {
        func_8002DBD8(ctl);
        if (ctl->unk14 == 0) {
            func_8002DD88(ctl);
        } else {
            func_8002E240(ctl);
        }
    } else {
        func_8002E048(ctl);
        func_8002E240(ctl);
    }
}

/* The unit's speed, turning and climb stopped. */
void func_8002EC98(UnkStruct_8002D324 *ctl) {
    stop(&ctl->unk18->unk6C.unk60.unk0.unk0);
    stop(&ctl->unk18->unk6C.unk8);
    stop(&ctl->unk18->unk6C.unk34);
}

/* 1 when pad 1's buttons down are exactly these (3370's func_80017EEC_only). */
static inline s32 only(UnkStruct_8008E6AC *pads, s32 buttons) {
    return (pads->unk0 & 0xFFFF) == buttons;
}

/* start and select held for more than two seconds (pads->unkC: when they
   last weren't, func_80017EEC) */
static inline s32 since(UnkStruct_8008E6AC *pads) {
    return D_801F853C - pads->unkC > 120;
}

/* A frame of a player's controls: the unit stopped while its unk584 bit 5
   is set; else the buttons for the pad's kind, start and select held (the
   CD stopped, the game left), pause, the camera (or, one player, with
   unk40, state 0x18), and the unit driven. */
void func_8002ED00(UnkStruct_8002D324 *ctl, UnkStruct_80043310 *camera) {
    s32 both;
    s32 kind;
    UnkStruct_800219C4 *unit;
    UnkStruct_8008E6AC *pads;

    unit = ctl->unk18;
    if (unit != NULL) {
        pads = &D_8008E6AC;
        if (pads->unk68[ctl->unk0].unk0[0] == 0) {
            if (unit->unk584 & 0x20) {
                stop(&unit->unk6C.unk8);
                stop(&unit->unk6C.unk34);
                stop(&unit->unk6C.unk60.unk0.unk0);
                stop(&ctl->unk18->unk20C.unk0.unk0);
                stop(&ctl->unk18->unk248.unk0.unk0);
            } else {
                ctl->unk28 = camera;
                ctl->unk2C = ctl->unk18->unk55C;
                switch (func_80017D0C(pads, ctl->unk0)) {
                case 0:
                    ctl->unk4 = ctl->unk8;
                    break;
                case 1:
                    ctl->unk4 = ctl->unk10;
                    break;
                case 2:
                    ctl->unk4 = ctl->unkC;
                    break;
                default:
                    return; /* (and D_801F8638 isn't set) */
                }
                if (only(&D_8008E6AC, 0x900)) {
                    if (since(&D_8008E6AC)) {
                        func_80059F64(&D_8008EBD0);
                        func_80059E24(&D_8008EBD0);
                        D_801F8544 = 0;
                    }
                } else if (pressed(&D_8008E6AC, ctl->unk0, ctl->unk4->unk0)) {
                    D_801F8544 = 0x16;
                    D_801F8590[0] = ctl->unk0;
                } else {
                    both = 0;
                    if (D_801F8578 == 1 && held(&D_8008E6AC, ctl->unk0, ctl->unk4->unk4)) {
                        both = held(&D_8008E6AC, ctl->unk0, ctl->unk4->unk40) != 0;
                    }
                    if (both) {
                        D_801F8544 = 0x18;
                    } else if (pressed(&D_8008E6AC, ctl->unk0, ctl->unk4->unk4)) {
                        /* the camera's view: 0, 1, 2, and back (cases of their
                           own: one label for 2 to 4 makes no jump table) */
                        switch (ctl->unk18->unkC) {
                        case 0:
                            ctl->unk18->unkC = 1;
                            break;
                        case 1:
                            ctl->unk18->unkC = 2;
                            break;
                        case 2:
                            ctl->unk18->unkC = 0;
                            break;
                        case 3:
                            ctl->unk18->unkC = 0;
                            break;
                        case 4:
                            ctl->unk18->unkC = 0;
                            break;
                        }
                    }
                    kind = func_80021330(ctl->unk18);
                    ctl->unk20 = kind != 0;
                    ctl->unk24 = kind == 2 || kind == 3;
                    if (ctl->unk18->unk2B6 != 0) {
                        func_800232E0(ctl->unk18);
                    } else if (ctl->unk18->unk580 != NULL) {
                        func_8002D4C8(ctl);
                    } else {
                        func_8002EAF8(ctl);
                    }
                }
            }
        }
    }
    D_801F8638 = camera->unk38;
}
