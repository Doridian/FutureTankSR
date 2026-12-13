/* D924: the pools of objects (include/D924.h). */
#include "common.h"
#include "psyq/libgte.h"
#include "psyq/libc.h"
#include "D924.h"
#include "1F950.h"
#include "28D28.h"
#include "33060.h"
#include "4B16C.h"
#include "49BA0.h"
#include "1C4B8.h"

s32 D_801F885C = 0;
UnkStruct_8001F670 *D_801F8860 = NULL;

/* A random number from 0 up to (not including) range. */
static inline s32 func_8001F2C8_rand(s32 range) {
    return (rand() * range) >> 15;
}

/* |dx| and |dz|'s larger plus a quarter of the smaller: about the distance */
static inline s32 func_8001DA78_dist(s16 dx, s16 dz) {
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

void func_8001D124(UnkStruct_8001D124 *p) {
    p->unk2 -= p->unk8;
    if (p->unk2 <= 0) {
        p->unk2 = 0;
        p->unk1 = 1;
    }
    if (p->unkA > 0 && p->unkC > 0) {
        p->unkC--;
    }
}

void func_8001D184(UnkStruct_8001D124 *p) {
    if (p->unk0 != 0) {
        if (D_801F8550 != 0) {
            p->unk1 = 0;
            p->unk2 = p->unk4;
            p->unkC = p->unkA;
            return;
        }
        p->unk2 += p->unk6 * D_801F8540;
        if (p->unk2 >= p->unk4) {
            p->unk2 = p->unk4;
            p->unk1 = 0;
        }
    }
}

s32 func_8001D210(UnkStruct_8001D124 *p) {
    if (p->unkA != 0) {
        return p->unkC <= 0;
    }
    return 0;
}

s32 func_8001D234(UnkStruct_8001D124 *p) {
    if (p->unk0 == 0 || p->unk1 != 0) {
        return 0;
    }
    if (p->unkA == 0) {
        return 1;
    }
    return p->unkC > 0;
}

s32 func_8001D27C(s32 id) {
    UnkStruct_8001D7C4 *p;
    s32 i;
    s32 n = 0;

    for (i = 0; i < D_8010148C; i++) {
        p = &D_80101498[i];
        if (p->unk0.unk0 == id) {
            if (p->unk0.unk32 == 0) {
                return 0;
            }
            if (p->unk0.unk32 < p->unk0.unk20 || p->unk58 != 0) {
                n++;
            }
        }
    }
    return n == 0;
}

UnkStruct_800219C4 *func_8001D310(void) {
    s32 i;

    for (i = 0; i < D_8010148C; i++) {
        if (D_80101498[i].unk40 == 31) {
            return func_8001D7C4(&D_80101498[i]);
        }
    }
    /* fake: no return when none is found (the original falls off its end
       with v0 whatever the loop's test left; `return NULL` adds a move) */
#ifdef TARGET_PC
    return NULL;
#endif
}

s32 func_8001D388(SVECTOR pos) {
    s32 x = pos.vx >> 8;
    s32 z = pos.vz >> 8;
    UnkStruct_800D8DE8_5F8 *cell = &D_800D8DE8.unk5F8[x][z];

    if ((cell->unk0 & 0x7000) == 0x4000) {
        return func_8003F498(cell->unk10.unk4000) == 0;
    }
    if ((cell->unk0 & 0x7000) == 0x5000) {
        return func_8003F61C(cell->unk10.unk5000) == 0;
    }
    return 0;
}

s32 func_8001D42C(UnkStruct_8001D42C *p, s32 dist) {
    UnkStruct_800219C4 *unit;

    if (p->unk32 >= p->unk20) {
        return 0;
    }
    if (p->unk1C >= dist) {
        return 0;
    }
    if (p->unk14 != 0) {
        if (p->unk32 != 0) {
            if (p->unk2C + p->unk24 < D_801F8538) {
                p->unk32++;
                p->unk2C = D_801F8538;
                return 1;
            }
        } else if (func_8001D388(p->unk4) != 0) {
            p->unk32++;
            p->unk2C = D_801F8538;
            return 1;
        }
    }
    if (p->unk16 != 0) {
        if (p->unk32 != 0) {
            if (p->unk2C + p->unk24 < D_801F8538) {
                p->unk32++;
                p->unk2C = D_801F8538;
                return 1;
            }
        } else if (func_8001D27C(p->unk16) != 0) {
            p->unk32++;
            p->unk2C = D_801F8538;
            for (unit = D_800934AC.unk24300; unit != NULL; unit = unit->next) {
                if (unit->unk2B6 != 0 && unit->unk564 != NULL && unit->unk564->unk0.unk0 == p->unk16) {
                    p->unk4 = unit->unk6C.unkBC;
                    break;
                }
            }
            return 1;
        }
    }
    if (p->unkC != 0) {
        if (p->unk2C != 0) {
            if (p->unk24 != 0 && p->unk2C + p->unk24 < D_801F8538) {
                p->unk32++;
                p->unk2C = D_801F8538;
                return 1;
            }
        } else if (p->unkC + p->unk28 < D_801F8538) {
            p->unk2C = D_801F8538;
            p->unk32++;
            return 1;
        }
    }
    if (p->unk1A == 0) {
        return 0;
    }
    if (p->unk24 != 0) {
        if (p->unk32 != 0) {
            if (p->unk2C + p->unk24 < D_801F8538) {
                p->unk32++;
                p->unk2C = D_801F8538;
                return 1;
            }
        } else if (dist < p->unk1A) {
            p->unk32++;
            p->unk2C = D_801F8538;
            return 1;
        }
    } else if (dist < p->unk1A) {
        if (p->unk30 != 0) {
            return 0;
        }
        p->unk30 = 1;
        p->unk32++;
        p->unk2C = D_801F8538;
        return 1;
    } else {
        p->unk30 = 0;
    }
    return 0;
}

void func_8001D70C(UnkStruct_8001D7C4 *p) {
    p->unk58--;
    p->unk0.unk2C = D_801F8538;
}

void func_8001D728(UnkStruct_8001D7C4 *p, SVECTOR *pos) {
    if (p->unk50 != 0) {
        *pos = *p->unk54;
    } else {
        *pos = p->unk0.unk4;
    }
}

UnkStruct_800219C4 *func_8001D790(UnkStruct_8001D7C4 *p, UnkStruct_800219C4 *target) {
    return func_8001D8D4(p, target, p->unk50 ? p->unk54 : &p->unk0.unk4);
}

UnkStruct_800219C4 *func_8001D7C4(UnkStruct_8001D7C4 *p) {
    SVECTOR pos;
    UnkStruct_800219C4 *unit;
    UnkStruct_8002F184 *brain;

    func_8001D728(p, &pos);
    unit = D_800934AC.unk24304;
    brain = D_800D82D4;
    if (unit == NULL || brain == NULL) {
        return NULL;
    }
    p->unk3C = D_801F8514[0];
    func_80021D9C(unit, 1, p->unk3C, pos.vx, pos.vz, brain);
    unit->unk560 = -(p->unk50 == 0);
    unit->unk564 = p;
    if (unit->unk540 & 1) {
        unit->unk2B0 = func_8003DF10(&D_800D8DE8, pos.vx, pos.vz);
    }
    p->unk58++;
    func_8002F1B8(brain, unit);
    func_8002F218(brain, NULL, p->unk40);
    func_80032ED0(&D_800D63D0, brain);
    func_8002A64C(&D_800934AC, unit);
    return unit;
}

UnkStruct_800219C4 *func_8001D8D4(UnkStruct_8001D7C4 *p, UnkStruct_800219C4 *target, SVECTOR *pos) {
    UnkStruct_800219C4 *unit;
    UnkStruct_8002F184 *brain;

    if (p->unk40 != 31 && p->unk3C < 122) {
        unit = D_800934AC.unk24304;
        brain = D_800D82D4;
        if (unit != NULL) {
            if (brain == NULL) {
                return NULL;
            }
            if ((u32) (p->unk0.unk0 - 500) < 6) {
                D_800D1EFC[p->unk0.unk0 - 500].unk0 = 1;
                D_800D1EFC[p->unk0.unk0 - 500].unk4 = 1;
                func_8001D728(p, &D_800D1EFC[p->unk0.unk0 - 500].unk8);
            }
            func_80021D9C(unit, 0, p->unk3C, pos->vx, pos->vz, brain);
            unit->unk560 = -(p->unk50 == 0);
            unit->unk564 = p;
            if (unit->unk540 & 1) {
                unit->unk2B0 = func_8003DF10(&D_800D8DE8, pos->vx, pos->vz);
            }
            p->unk58++;
            func_8002F1B8(brain, unit);
            func_8002F218(brain, target, p->unk40);
            p->unk0.unk2C = D_801F8538;
            func_80032ED0(&D_800D63D0, brain);
            func_8002A64C(&D_800934AC, unit);
            return unit;
        }
    }
    return NULL;
}

void func_8001DA78(UnkStruct_8001D7C4 *p, UnkStruct_800219C4 *unit) {
    s32 dist = func_8001DA78_dist(unit->unk6C.unkBC.vx - p->unk0.unk4.vx,
                                  unit->unk6C.unkBC.vz - p->unk0.unk4.vz);

    if (p->unk58 < p->unk44 && func_8001D42C(&p->unk0, dist) != 0) {
        func_8001D790(p, unit);
    }
}

void func_8001DB40(UnkStruct_8001DB40 *p, UnkStruct_800219C4 *unit, UnkStruct_80043310 *view) {
    s16 dx;
    s16 dz;
    s32 dist;

    if (D_801F8558 != 0 || p->unk3C != 8) {
        dx = p->unk0.unk4.vx - view->unk8.vx;
        dz = p->unk0.unk4.vz - view->unk8.vz;
        p->unk48 = SquareRoot0(dx * dx + dz * dz);
        p->unk40 = (p->unk40 + (D_801F8540 << 5)) & 0xFFF;
        dist = func_8001DA78_dist(unit->unk6C.unkBC.vx - p->unk0.unk4.vx,
                                  unit->unk6C.unkBC.vz - p->unk0.unk4.vz);
        if (p->unk44 == 0 && func_8001D42C(&p->unk0, dist) != 0) {
            p->unk44 = 1;
        }
    }
}

/* The sound of a pickup taken. */
static inline void func_8001DC80_ding(void) {
    func_8005A1CC(&D_8008EBD0, 0x1F, 0xFF, 0xFF);
}

void func_8001DC80(UnkStruct_8001DB40 *p, UnkStruct_800219C4 *unit) {
    s32 d;
    s32 i;
    s32 less6CC;
    s32 less6BC;
    s32 n;
    s32 msg;
    s32 full;
    UnkStruct_8001D124 *w;

    d = func_8001DA78_dist(unit->unk6C.unkBC.vx - p->unk0.unk4.vx, unit->unk6C.unkBC.vz - p->unk0.unk4.vz);
    if (p->unk44 != 0 && d < 0x5C
        && unit->unk5C0[0].unk36 + unit->unk5C0[1].unk36 + unit->unk5C0[2].unk36 + unit->unk5C0[3].unk36 <= 0) {
        if (p->unk3C == 11) {
            less6CC = 0;
            less6BC = 0;
            for (i = 0; i < 4; i++) {
                if (unit->unk6B4.unk0[i] < unit->unk6BC.unk0[i]) {
                    less6BC = 1;
                }
                if (unit->unk6C4.unk0[i] < unit->unk6CC.unk0[i]) {
                    less6CC = 1;
                }
            }
            if (less6CC || less6BC) {
                p->unk44 = 0;
                p->unk0.unk2C = D_801F8538;
                func_800231A8(unit);
                func_8005A644(&D_8008EBD0, 2, unit->unk568, 0);
                func_8001DC80_ding();
                func_8005B9C0(&D_801014A4, p->unk0.unk0);
            } else if (func_8005A6C8(&D_8008EBD0, 0) != 2) {
                func_8005A644(&D_8008EBD0, 3, unit->unk568, 0);
            }
        } else if (p->unk3C == 8) {
            n = (p->unk0.unk0 % 100) & 0xF;
            msg = 0;
            switch (n) {
                case 3:
                    msg = 0x23;
                    break;
                case 4:
                    msg = 0x24;
                    break;
                case 5:
                    msg = 0x25;
                    break;
                case 6:
                    msg = 0x26;
                    break;
                case 7:
                    msg = 0x27;
                    break;
                case 8:
                    msg = 0x28;
                    break;
                case 9:
                    msg = 0x29;
                    break;
                case 10:
                    msg = 0x2A;
                    break;
            }
            p->unk44 = 0;
            if (msg != 0) {
                func_8001DC80_ding();
                func_8005A644(&D_8008EBD0, msg, unit->unk568, 0);
                D_801014A4.unk278[n] = 1;
            }
        } else {
            w = &unit->unk7A8[p->unk3C];
            full = 0;
            if (w->unkA > 0) {
                if (w->unkC >= w->unkA) {
                    full = 1;
                } else {
                    w->unk1 = 1;
                    w->unk2 = 0;
                    w->unkC += w->unkE;
                    if (w->unkC > w->unkA) {
                        w->unkC = w->unkA;
                    }
                    unit->unk7A4 = p->unk3C;
                }
            }
            if (w->unk0 == 0) {
                func_8005A644(&D_8008EBD0, 6, unit->unk568, 0);
            } else if (full) {
                switch (p->unk3C) {
                    case 5:
                    case 6:
                    case 17:
                        func_8005A644(&D_8008EBD0, 5, unit->unk568, 0);
                        break;
                    case 0:
                    case 1:
                    case 2:
                    case 3:
                    case 4:
                    case 7:
                    case 8:
                    case 9:
                    case 10:
                        func_8005A644(&D_8008EBD0, 4, unit->unk568, 0);
                        break;
                }
            } else {
                func_8001DC80_ding();
                p->unk44 = 0;
                p->unk0.unk2C = D_801F8538;
                switch (p->unk3C) {
                    case 0:
                        func_8005A644(&D_8008EBD0, 0xE, unit->unk568, 0);
                        break;
                    case 1:
                        func_8005A644(&D_8008EBD0, 0xF, unit->unk568, 0);
                        break;
                    case 2:
                        func_8005A644(&D_8008EBD0, 0xB, unit->unk568, 0);
                        break;
                    case 3:
                        func_8005A644(&D_8008EBD0, 0xC, unit->unk568, 0);
                        break;
                    case 7:
                        func_8005A644(&D_8008EBD0, 0x10, unit->unk568, 0);
                        break;
                    case 9:
                        func_8005A644(&D_8008EBD0, 0x11, unit->unk568, 0);
                        break;
                    case 10:
                        func_8005A644(&D_8008EBD0, 0xD, unit->unk568, 0);
                        break;
                    case 5:
                        func_8005A644(&D_8008EBD0, 0xA, unit->unk568, 0);
                        break;
                    case 6:
                        func_8005A644(&D_8008EBD0, 9, unit->unk568, 0);
                        break;
                }
                func_8005B9C0(&D_801014A4, p->unk0.unk0);
            }
        }
    }
}

void func_8001E154(UnkStruct_8001E154 *p) {
    func_80055930((UnkStruct_80055930 *) p);
    func_8001E154_initE(&p->unk8);
    func_8001E154_initE(&p->unk60);
    func_8005779C(&p->unkCC);
    p->unkB8 = 0;
}

void func_8001E1C0(UnkStruct_8001E154 *p, UnkStruct_800219C4 *by, s32 kind) {
    func_8001E1E4(p, by, NULL, kind);
}

/* The heading a unit's weapon points: its own plus its turret's. */
static inline void func_8002411C_heading(s16 *out, UnkStruct_800219C4 *unit) {
    *out = (unit->unk6C.unkB4.vy + (unit->unk20C.unk0.unk2C >> 12)) & 0xFFF;
}

/* A unit's heading (its own plus its turret's) turned by turn, within a turn. */
static inline void func_8002119C_heading(s16 *out, UnkStruct_800219C4 *unit, s16 turn) {
    *out = (turn + (unit->unk6C.unkB4.vy + (unit->unk20C.unk0.unk2C >> 12))) & 0xFFF;
}

/* a starts playing anim. */
static inline void func_8001E1E4_play(UnkStruct_8005779C *a, UnkStruct_80102C9C *anim) {
    func_8005779C(a);
    a->unk8 = anim;
    a->unk10 = D_801F8538;
}

void func_8001E1E4(UnkStruct_8001E154 *p, UnkStruct_800219C4 *by, UnkStruct_80043310 *view, s32 kind) {
    s32 speed;
    s16 rise;
    SVECTOR from;
    s16 h;
    s16 pitch;
    s16 yaw;
    s16 dir;
    s16 t;
    UnkStruct_8002BB90 *msg;

    speed = 0x40;
    rise = 0x30;
    p->unkBC = kind;
    switch (kind) {
        case 4:
            p->unkC8 = D_801F8538 + 60;
            p->unkC0.r = 0xFF;
            p->unkC0.g = 0xFF;
            p->unkC0.b = 0xFF;
            p->unkC4.r = 0x20;
            p->unkC4.g = 0x20;
            p->unkC4.b = 0x20;
            break;
        case 7:
            speed = 0x5C;
            p->unkC8 = D_801F8538 + 120;
            p->unkC0.r = 0xFF;
            p->unkC0.g = 0;
            p->unkC0.b = 0;
            p->unkC4.r = 0x20;
            p->unkC4.g = 0;
            p->unkC4.b = 0;
            rise = 0x20;
            if (D_80102C9C[6].unkC == NULL) {
                func_8001E1E4_play(&p->unkCC, &D_80102C9C[4]);
            } else {
                func_8001E1E4_play(&p->unkCC, &D_80102C9C[6]);
            }
            break;
        case 15:
            p->unkC8 = D_801F8538 + 70;
            p->unkC0.r = 0xFF;
            p->unkC0.g = 0xFF;
            p->unkC0.b = 0xFF;
            p->unkC4.r = 0x20;
            p->unkC4.g = 0x20;
            p->unkC4.b = 0x20;
            if (D_80102C9C[6].unkC == NULL) {
                func_8001E1E4_play(&p->unkCC, &D_80102C9C[4]);
            } else {
                func_8001E1E4_play(&p->unkCC, &D_80102C9C[6]);
            }
            break;
    }
    p->unkB8 = by;
    func_80021380(by, &from, &h, kind, view);
    {
        SVECTOR pos = from;

        func_8002119C(by, &pitch, &yaw, &from, h);
        func_8002119C_heading(&dir, by, yaw);
        pos.vy -= (speed * trig_sin(pitch)) >> 12;
        t = (speed * trig_cos(pitch)) >> 12;
        pos.vx -= (t * trig_sin(dir)) >> 12;
        pos.vz += (t * trig_cos(dir)) >> 12;
        func_80057EE4(&p->unk8, &pos, rise, pitch, dir);
        func_80057EE4(&p->unk60, &from, rise, pitch, dir);
        p->unk8.unk8.unk0.unk20 = 0;
        p->unk60.unk8.unk0.unk20 = 0;
    }
    msg = func_8002BB90_new();
    if (msg != NULL) {
        s16 heading;
        s16 tilt;

        msg->unk4 = 4;
        tilt = (u32) by->unk248.unk0.unk2C >> 12;
        func_8002411C_heading(&heading, by);
        msg->unk1C.vz = 0;
        msg->unk1C.vx = tilt;
        msg->unk1C.vy = heading;
        msg->unk14 = from;
        msg->unk6 = p->unkBC;
    }
}

void func_8001E62C(UnkStruct_8001E62C *p) {
    func_80055930((UnkStruct_80055930 *) p);
    func_8001E154_initE(&p->unk8);
    func_8005779C(&p->unk60);
    p->unk80 = 0;
    p->unk78 = 0x30;
    p->unk7A = 0x30;
}

void func_8001E688(UnkStruct_8001E62C *p, UnkStruct_800219C4 *by, s32 kind, UnkStruct_80102C9C *anim) {
    func_8001E6A8(p, by, kind, anim, NULL);
}

/* *v kept within 0..n-1: whether it was. */
static inline s32 func_80021420_clamp(s32 *v, s32 n) {
    if (*v < 0) {
        *v = 0;
        return 0;
    }
    if (*v >= n) {
        *v = n - 1;
        return 0;
    }
    return 1;
}

/* *v kept below n: whether it was. */
static inline s32 func_80021420_below(s32 *v, s32 n) {
    if (*v >= n) {
        *v = n - 1;
        return 0;
    }
    return 1;
}

/* A random number from n up to (not including) 2 * n. */
static inline s32 func_8001E6A8_more(s32 n) {
    return func_8001F2C8_rand(n) + n;
}

/* A random number from -2 * n up to (not including) -n. */
static inline s32 func_8001E6A8_spread(s32 n) {
    return func_8001F2C8_rand(n) - 2 * n;
}

void func_8001E6A8(UnkStruct_8001E62C *p, UnkStruct_800219C4 *by, s32 kind, UnkStruct_80102C9C *anim, UnkStruct_80043310 *view) {
    SVECTOR from;
    s16 h;
    s16 pitch;
    s16 yaw;
    s16 dir;
    s32 dy;
    s32 d;
    s32 ok;
    s16 v;
    s32 n;
    s32 speed;
    s16 tilt;
    UnkStruct_800219C4 *t;
    UnkStruct_8002BB90 *msg;

    n = D_801F885C;
    func_8005779C(&p->unk60);
    p->unk60.unk8 = anim;
    p->unk60.unk10 = D_801F8538;
    p->unk60.unk10 -= ((u32) n % p->unk60.unk8->unk0) << p->unk60.unk8->unk2;
    D_801F885C += 2;
    p->unk80 = by;
    p->unk74 = kind;
    func_80021380(by, &from, &h, kind, view);
    func_8002119C(by, &pitch, &yaw, &from, h);
    func_8002119C_heading(&dir, by, yaw);
    p->unk78 = 0x30;
    p->unk7A = 0x30;
    p->unk7C.b = 0x80;
    p->unk7C.g = 0x80;
    p->unk7C.r = 0x80;
    if (kind == 3) {
        speed = 0x18;
        t = by->unk558;
        p->unk84 = D_801F8538 + 180;
        if (func_80021330(by) != kind) {
            if (p->unk80 != NULL && t != NULL && func_80021330(by) != kind) {
                SVECTOR pos = t->unk6C.unkBC;
                s16 dx;
                s16 dz;

                pos.vy += D_80091304[t->unk8].unk14.vy;
                dx = pos.vx - from.vx;
                dz = pos.vz - from.vz;
                dy = pos.vy - from.vy;
                d = SquareRoot0(dx * dx + dz * dz);
                ok = 0;
                dy = (dy >> 6) + 24;
                if (func_80021420_clamp(&dy, 48)) {
                    d >>= 6;
                    if (func_80021420_below(&d, 48)) {
                        ok = 1;
                    }
                }
                if (ok) {
                    v = D_800D50E0.unk0[dy][d];
                    if (v != 0x800) {
                        pitch = v;
                    }
                }
            } else {
                pitch += 0x38;
            }
        }
        func_80057EE4(&p->unk8, &from, speed, pitch, dir);
        p->unk8.unk8.unk0.unk20 = 0x200;
    } else if (kind == 7) {
        switch (p->unk80->unk8) {
            case 0:
            case 1:
            case 2:
            case 4:
            case 5:
            case 7:
            case 8:
            case 11:
            case 12:
            case 13:
            case 14:
            case 15:
                break;
            case 6:
                speed = (p->unk80->unk6C.unk8.unk18 >> 12) + func_8001E6A8_more(8);
                p->unk84 = D_801F8538 + 60;
                func_80057EE4(&p->unk8, &from, speed, pitch + func_8001E6A8_spread(11), dir + func_8001E6A8_spread(11));
                p->unk8.unk8.unk0.unk20 = 0;
                break;
            case 9:
                speed = (p->unk80->unk6C.unk8.unk18 >> 12) + func_8001E6A8_more(8);
                p->unk84 = D_801F8538 + 120;
                func_80057EE4(&p->unk8, &from, speed, pitch, dir);
                p->unk7C.r = 0xFF;
                p->unk8.unk8.unk0.unk20 = 0;
                p->unk7C.b = 0;
                p->unk7C.g = 0;
                p->unk78 <<= 1;
                p->unk7A <<= 1;
                break;
            case 3:
            case 10:
                p->unk84 = D_801F8538 + 120;
                func_80057EE4(&p->unk8, &from, 0x20, pitch, dir);
                p->unk8.unk8.unk0.unk20 = 0;
                break;
        }
    } else {
        p->unk84 = D_801F8538 + 120;
        func_80057EE4(&p->unk8, &from, 0x20, pitch, dir);
        p->unk8.unk8.unk0.unk20 = 0;
    }
    msg = func_8002BB90_new();
    if (msg != NULL) {
        s16 heading;

        msg->unk4 = 4;
        func_8002411C_heading(&heading, by);
        tilt = (u32) by->unk248.unk0.unk2C >> 12;
        msg->unk1C.vz = 0;
        msg->unk1C.vx = tilt;
        msg->unk1C.vy = heading;
        msg->unk14 = from;
        msg->unk6 = p->unk74;
    }
}

void func_8001EC14(UnkStruct_8001EC14 *p) {
    func_80055930((UnkStruct_80055930 *) p);
    func_8001E154_initE(&p->unk8);
    func_8005779C(&p->unk60);
    func_8001E154_initC(&p->unk74[0]);
    func_8001E154_initC(&p->unk74[1]);
    func_8001E154_initC(&p->unk74[2]);
    func_8001E154_initC(&p->unk74[3]);
    func_8001E154_initC(&p->unk74[4]);
}

static inline void func_8001ECC4_axis(UnkStruct_80057C00 *a, s32 v, s32 rate) {
    a->unk34 = 0;
    a->unk30 = 0;
    a->unk2C = v;
    a->unk0.unk18 = a->unk0.unk24 = rate;
}

void func_8001ECC4(UnkStruct_8001EC14 *p, SVECTOR *pos, UnkStruct_800D6368 *def) {
    UnkStruct_80102C9C *anim = &D_80102C9C[def->unk0];
    u32 when;
    u32 end;

    func_8005779C(&p->unk60);
    p->unk60.unk8 = anim;
    p->unk60.unk10 = D_801F8538;
    if (def->unk4 <= 0) {
        if (p->unk60.unk8 != NULL) {
            when = p->unk60.unk8->unk0 << p->unk60.unk8->unk2;
        } else {
            when = 0;
        }
        end = D_801F8538 + when;
    } else {
        end = def->unk4 + D_801F8538;
    }
    p->unk18C = end;
    func_80057EE4(&p->unk8, pos, def->unkC, def->unk10, def->unk14);
    p->unk8.unk8.unk0.unk20 = def->unk8;
    func_8001ECC4_axis(&p->unk74[0], (def->unk18 << 16) >> 4, ((def->unk1C - def->unk18) << 12) / def->unk4);
    func_8001ECC4_axis(&p->unk74[1], (def->unk20 << 16) >> 4, ((def->unk24 - def->unk20) << 12) / def->unk4);
    func_8001ECC4_axis(&p->unk74[2], (def->unk28 << 16) >> 4, ((def->unk34 - def->unk28) << 12) / def->unk4);
    p->unk74[2].unk30 = 0;
    p->unk74[2].unk34 = 0xFF000;
    func_8001ECC4_axis(&p->unk74[3], (def->unk2C << 16) >> 4, ((def->unk38 - def->unk2C) << 12) / def->unk4);
    p->unk74[3].unk30 = 0;
    p->unk74[3].unk34 = 0xFF000;
    func_8001ECC4_axis(&p->unk74[4], (def->unk30 << 16) >> 4, ((def->unk3C - def->unk30) << 12) / def->unk4);
    p->unk74[4].unk30 = 0;
    p->unk74[4].unk34 = 0xFF000;
    func_8001ECC4_axis(&p->unk190.unk0, ((u16) def->unk40 << 16) >> 4, ((u16) def->unk42 << 16) >> 4);
}

void func_8001EFC4(UnkStruct_8001EFC4 *p) {
    func_80055930((UnkStruct_80055930 *) p);
    func_8001E154_initE(&p->unk8);
    func_8001E154_initC(&p->unk70.unk0);
    func_8001E154_initC(&p->unkAC.unk0);
    p->unk68 = 0;
    p->unk60 = 0;
    p->unk6C = 0;
    p->unkE8 = -1;
    p->unkEC = 0;
    p->unkF0 = 0;
}

static inline void func_8001F04C_axis(UnkStruct_80057C00 *a, s16 v, s16 lim) {
    a->unk34 = 0;
    a->unk30 = 0;
    a->unk2C = (v << 16) >> 4;
    a->unk0.unk18 = a->unk0.unk24 = (lim << 16) >> 4;
}

void func_8001F04C(UnkStruct_8001EFC4 *p, SVECTOR *pos, UnkStruct_800D6368 *def) {
    if ((u32) def->unk48 < 0x7A && D_80091304[def->unk48].unk8 != NULL) {
        p->unk6C = D_801F8538 + def->unk4;
        func_80057EE4(&p->unk8, pos, def->unkC, def->unk10, def->unk14);
        p->unk8.unk8.unk0.unk20 = def->unk8;
        func_8001F04C_axis(&p->unkAC.unk0, def->unk40, def->unk42);
        func_8001F04C_axis(&p->unk70.unk0, def->unk44, def->unk46);
        p->unkE8 = def->unk58;
        p->unk68 = def->unk4C;
        p->unk60 = &D_80091304[def->unk48];
        p->unk64 = def->unk48;
        if (def->unk50 != -1) {
            p->unkEC = &D_80091304[def->unk50];
        } else {
            p->unkEC = NULL;
        }
        p->unkF0 = def->unk54;
        p->unkF4 = def->unk5C;
    }
}

void func_8001F1DC(UnkStruct_8001EFC4 *p) {
    UnkStruct_8001F240 *q;

    if (p->unkF4 != 0) {
        q = D_800C7B64.unk9004;
        if (q != NULL) {
            func_8001F2C8(q, &p->unk8.unk48, 6);
            func_8002B0F0(&D_800C7B64, q);
        }
    }
}

void func_8001F240(UnkStruct_8001F240 *p) {
    func_80055930((UnkStruct_80055930 *) p);
    func_8001E154_initE(&p->unk8);
    func_8005779C(&p->unk60);
    func_8001E154_initC(&p->unk74[0]);
    func_8001E154_initC(&p->unk74[1]);
    func_8001E154_initC(&p->unk74[2]);
}

void func_8001F2C8(UnkStruct_8001F240 *p, SVECTOR *pos, s32 kind) {
    UnkStruct_800D4BD4 *def = &D_800D4BD4[kind];
    UnkStruct_80102C9C *sound = &D_80102C9C[def->unk0];
    u32 when;
    u32 end;
    s16 a;
    s32 v;

    func_8005779C(&p->unk60);
    p->unk60.unk8 = sound;
#ifdef TARGET_PC
    port_timing_now(); /* (the stamps below: a blank can come between two of these in a frame's work, eu's missions at 16932) */
#endif
    p->unk60.unk10 = D_801F8538;
    if (def->unk4 <= 0) {
        if (p->unk60.unk8 != NULL) {
            when = p->unk60.unk8->unk0 << p->unk60.unk8->unk2;
        } else {
            when = 0;
        }
        end = D_801F8538 + when;
    } else {
        end = def->unk4 + D_801F8538;
    }
    p->unk11C = end;
    func_80057EE4(&p->unk8, pos, def->unk14 + func_8001F2C8_rand(def->unk18), def->unk1C + func_8001F2C8_rand(def->unk20), def->unk24 + func_8001F2C8_rand(def->unk28));
    p->unk8.unk8.unk0.unk20 = def->unk10;
    a = def->unk2C + func_8001F2C8_rand(def->unk30);
    v = def->unk34 + func_8001F2C8_rand(def->unk38);
    func_8001ECC4_axis(&p->unk74[0], a << 12, v);
    a = def->unk3C + func_8001F2C8_rand(def->unk40);
    v = def->unk44 + func_8001F2C8_rand(def->unk48);
    func_8001ECC4_axis(&p->unk74[1], a << 12, v);
    func_8001ECC4_axis(&p->unk74[2], (def->unk8 << 16) >> 4, (-def->unk8 << 12) / def->unk4);
}

void func_8001F550(UnkStruct_8001F550 *p) {
    func_80055930((UnkStruct_80055930 *) p);
    p->unk8 = NULL;
    func_8005779C(&p->unkC);
}

void func_8001F584(UnkStruct_8001F550 *p, UnkStruct_800219C4 *unit, s32 kind) {
    UnkStruct_80090E48 *def = &D_80090E48[kind];
    UnkStruct_80102C9C *sound = &D_80102C9C[def->unk0];
    u32 when;

    func_8005779C(&p->unkC);
    p->unkC.unk8 = sound;
    p->unkC.unk10 = D_801F8538;
    if (def->unk4 <= 0) {
        if (p->unkC.unk8 != NULL) {
            when = p->unkC.unk8->unk0 << p->unkC.unk8->unk2;
        } else {
            when = 0;
        }
        p->unk24 = D_801F8538 + when;
    } else {
        p->unk24 = def->unk4 + D_801F8538;
    }
    p->unk20 = def->unk10;
    p->unk22 = def->unk14;
    p->unk8 = unit;
}

void func_8001F670(UnkStruct_8001F670 *p) {
    func_80055930(&p->unk0);
    p->unk8 = NULL;
    p->unkC = 0;
    p->unk10 = 0;
    p->unk14 = 1;
    p->unk18 = p->unk1C = D_801F8538;
}

void func_8001F6BC(UnkStruct_8001F670 *p, UnkStruct_800219C4 *unit, UnkStruct_80102C9C *a, UnkStruct_80102C9C *b) {
    UnkStruct_8001F550 *q;

    p->unk14 = 8;
    p->unkC = a;
    p->unk10 = b;
    p->unk8 = unit;
    p->unk18 = D_801F8538 + 480;
    if (p->unkC != NULL) {
        q = func_8002B370_free(&D_800D0B6C);
        if (q != NULL) {
            func_8001F584(q, p->unk8, 0);
            func_8002B370(&D_800D0B6C, q);
        }
    }
}

void func_8001F73C(UnkStruct_8001F670 *p) {
    UnkStruct_8001F240 *q;

    if (D_801F8538 - p->unk1C >= p->unk14) {
        q = D_800C7B64.unk9004;
        if (q != NULL && p->unk10 != NULL) {
            func_8001F2C8(q, &p->unk8->unk6C.unkBC, 2);
            func_8002B0F0(&D_800C7B64, q);
        }
        p->unk1C = D_801F8538;
    }
}

void func_8001F7DC(UnkStruct_8001F670 *p) {
    if (D_801F8860 != NULL) {
        func_800559D0(&D_801F8860->unk0, &p->unk0);
    }
    D_801F8860 = p;
}

void func_8001F818(UnkStruct_8001F670 *p) {
    if (D_801F8860 == p) {
        D_801F8860 = (UnkStruct_8001F670 *) p->unk0.unk0;
    }
    func_80055AF8(&p->unk0);
}

void func_8001F84C(UnkStruct_8001F84C *p) {
    func_80055930((UnkStruct_80055930 *) p);
    func_8001E154_initE(&p->unk8);
    p->unk60 = 0;
    p->unk64 = 0;
    p->unk68 = 1;
    p->unk6C = p->unk70 = D_801F8538;
}

void func_8001F8B0(UnkStruct_8001F84C *p, SVECTOR *pos, UnkStruct_80102C9C *a, UnkStruct_80102C9C *b) {
    UnkStruct_8001F240 *q;

    p->unk68 = 8;
    p->unk60 = a;
    p->unk64 = b;
#ifdef TARGET_PC
    port_timing_now(); /* (as func_8001F2C8's stamps, which follow) */
#endif
    p->unk6C = D_801F8538 + 120;
    if (p->unk60 != NULL) {
        q = D_800C7B64.unk9004;
        if (q != NULL) {
            func_8001F2C8(q, pos, 3);
            p->unk8 = q->unk8;
            func_8002B0F0(&D_800C7B64, q);
        }
    }
}

void func_8001F978(UnkStruct_8001F84C *p, SVECTOR *pos, UnkStruct_80102C9C *a, UnkStruct_80102C9C *b) {
    UnkStruct_8001F240 *q;

    p->unk68 = 6;
    p->unk60 = a;
    p->unk64 = b;
#ifdef TARGET_PC
    port_timing_now(); /* (as func_8001F2C8's stamps, which follow) */
#endif
    p->unk6C = D_801F8538 + 120;
    if (p->unk60 != NULL) {
        q = D_800C7B64.unk9004;
        if (q != NULL) {
            func_8001F2C8(q, pos, 4);
            p->unk8 = q->unk8;
            func_8002B0F0(&D_800C7B64, q);
        }
    }
}

void func_8001FA40(UnkStruct_8001F84C *p) {
    UnkStruct_8001F240 *q;

    if (D_801F8538 - p->unk70 >= p->unk68) {
        q = D_800C7B64.unk9004;
        if (q != NULL && p->unk64 != NULL) {
            func_8001F2C8(q, &p->unk8.unk48, 0);
            func_8002B0F0(&D_800C7B64, q);
        }
        p->unk70 = D_801F8538;
    }
}

void func_8001FADC(UnkStruct_8001FADC *p) {
    func_80055930((UnkStruct_80055930 *) p);
    func_8001E154_initE(&p->unk10);
    func_8001E154_initC(&p->unk68.unk0);
    func_8001FB48(p, 1);
    p->unkA4 = 0;
    p->unkA6 = 0;
}

void func_8001FB48(UnkStruct_8001FADC *p, s32 kind) {
    switch (kind) {
        case 1:
            p->unk68.unk0.unk0.unk8 = 0x200;
            p->unk68.unk0.unk0.unkC = 0x3000;
            p->unk68.unk0.unk0.unk10 = -0x3000;
            p->unk68.unk0.unk0.unk18 = 0x20000;
            p->unk68.unk0.unk0.unk14 = 0;
            p->unk68.unk0.unk0.unk1C = -0x20000;
            break;
        case 2:
            p->unk68.unk0.unk0.unk8 = 0x200;
            p->unk68.unk0.unk0.unkC = 0x1000;
            p->unk68.unk0.unk0.unk10 = -0x1000;
            p->unk68.unk0.unk0.unk18 = 0x10000;
            p->unk68.unk0.unk0.unk14 = 0;
            p->unk68.unk0.unk0.unk1C = -0x10000;
            break;
    }
}

/* Sparks where p is (of kind) and halfway back to where it was (of
   kind2; unkB8, worked out in mid), which then moves up to where it is.
   A macro: its arguments are worked out at each use, its mid is the
   caller's. */
#define FUNC_8001FBBC_TRAIL(p, q, mid, kind, kind2)                                 \
    do {                                                                            \
        q = func_8002B0F0_free(&D_800C7B64);                                        \
        if (q != NULL) {                                                            \
            func_8001F2C8(q, &(p)->unk10.unk48, kind);                              \
            func_8002B0F0(&D_800C7B64, q);                                          \
        }                                                                           \
        (mid).vx = ((p)->unkB8.vx + (p)->unk10.unk48.vx) >> 1;                      \
        (mid).vy = ((p)->unkB8.vy + (p)->unk10.unk48.vy) >> 1;                      \
        (mid).vz = ((p)->unkB8.vz + (p)->unk10.unk48.vz) >> 1;                      \
        q = func_8002B0F0_free(&D_800C7B64);                                        \
        if (q != NULL) {                                                            \
            func_8001F2C8(q, &(mid), kind2);                                        \
            func_8002B0F0(&D_800C7B64, q);                                          \
        }                                                                           \
        (p)->unkB8 = (p)->unk10.unk48;                                              \
    } while (0)

/* Keeps *cur and *to within a turn: how far *to is past *cur. */
static inline s16 func_8001FBBC_wrap(s16 *to, s16 *cur) {
    *cur &= 0xFFF;
    *to &= 0xFFF;
    return *to - *cur;
}

/* p turns toward its target (unkB4), lim at most each way, aiming unkA6
   off.  A macro, as FUNC_8001FBBC_TRAIL; step is compared as an s16. */
#define FUNC_8001FBBC_HOME(p, lim)                                                  \
    do {                                                                            \
        UnkStruct_800219C4 *t = (p)->unkB4;                                         \
        s16 dz = t->unk6C.unkBC.vz - (p)->unk10.unk48.vz - (p)->unkA6;              \
        s16 dx = t->unk6C.unkBC.vx - (p)->unk10.unk48.vx - (p)->unkA6;              \
        s16 dy = t->unk6C.unkBC.vy + t->unk532 - (p)->unk10.unk48.vy - (p)->unkA6;  \
        s16 d = SquareRoot0(dz * dz + dx * dx);                                     \
        s16 a;                                                                      \
        s32 step;                                                                   \
                                                                                    \
        a = ratan2(-dx, dz);                                                        \
        step = func_8001FBBC_wrap(&a, &(p)->unk10.unk44);                           \
        if (step > 0x800) {                                                         \
            step -= 0x1000;                                                         \
        } else if (step < -0x800) {                                                 \
            step += 0x1000;                                                         \
        }                                                                           \
        if ((s16) step > (lim)) {                                                   \
            step = (lim);                                                           \
        } else if ((s16) step < -(lim)) {                                           \
            step = -(lim);                                                          \
        }                                                                           \
        (p)->unk10.unk44 = ((p)->unk10.unk44 + step) & 0xFFF;                       \
        a = ratan2(-dy, d);                                                         \
        step = func_8001FBBC_wrap(&a, &(p)->unk10.unk46);                           \
        if (step > 0x800) {                                                         \
            step -= 0x1000;                                                         \
        } else if (step < -0x800) {                                                 \
            step += 0x1000;                                                         \
        }                                                                           \
        if ((s16) step > (lim)) {                                                   \
            step = (lim);                                                           \
        } else if ((s16) step < -(lim)) {                                           \
            step = -(lim);                                                          \
        }                                                                           \
        func_80058004(&(p)->unk10, (s16) ((p)->unk10.unk46 + step));                \
    } while (0)

void func_8001FBBC(UnkStruct_8001FADC *p) {
    s16 on;
    s16 y;
    s16 g;
    UnkStruct_800D8DE8_5F8 *cell;
    UnkStruct_800219C4 *u;
    UnkStruct_800219C4 *next;
    UnkStruct_8001F240 *q;
    s32 late;

    if (p->unkC == 18) {
        p->unk10.unk42 = 0;
    } else if (p->unkC == 5) {
        p->unk10.unk44 = p->unk68.unk0.unk2C >> 12;
        p->unkA4 = (p->unkA4 + D_801F8540 * 8) & 0xFFF;
        y = func_8003E80C(&D_800D8DE8, p->unk10.unk48.vx, p->unk10.unk48.vz, p->unk10.unk48.vy, &on) - 0x20;
        p->unk10.unk48.vy = y;
        p->unk10.unk8.unk2C = y << 12;
    } else if (p->unkC == 9) {
        if (p->unkA8 == 0) {
            g = func_8003DF10(&D_800D8DE8, p->unk10.unk48.vx, p->unk10.unk48.vz);
            p->unk10.unk46 += D_801F8540 << 6;
            if (g < p->unk10.unk48.vy) {
                p->unkA8 = 1;
                p->unk10.unk48.vy = g - 8;
            } else {
                s32 cx = p->unk10.unk48.vx >> 8;
                s32 cz = p->unk10.unk48.vz >> 8;

                cell = &D_800D8DE8.unk5F8[cx][cz];
                if ((cell->unk0 & 0x7000) == 0x1000) {
                    if (cell->unk10.unk1000->unk0 < p->unk10.unk48.vy && cell->unk10.unk1000->unk0 >= p->unk10.unk50.vy) {
                        goto hit;
                    }
                } else if ((cell->unk0 & 0x7000) == 0x2000 && g - (cell->unk10.unk2000->unk0 << 8) < p->unk10.unk48.vy) {
                hit:
                    p->unk10.unk48 = p->unk10.unk50;
                    p->unkA8 = 1;
                }
            }
            if (p->unkA8 == 1) {
                func_8005A1CC(&D_8008EBD0, 7, 0xFF, 0xFF);
                func_80057E9C(&p->unk10);
                func_80057E24(&p->unk68);
                p->unkAC = D_801F8538 + 99;
            }
        } else if (p->unkA8 == 1) {
            if (p->unkAC - 9 < D_801F8538) {
                func_8003F9C0(&D_800D8DE8, &p->unk10.unk48, p->unkB0);
                func_8003F7B0(&D_800D8DE8, &p->unk10.unk48, p->unkC);
                func_8005A1CC(&D_8008EBD0, 9, 0xFF, 0xFF);
                u = D_800B77AC;
                while (1) {
                    if (u == NULL) {
                        break;
                    }
                    next = u->next;
                    if (func_8001DA78_dist(u->unk6C.unkBC.vx - p->unk10.unk48.vx, u->unk6C.unkBC.vz - p->unk10.unk48.vz) <= 0x100) {
                        func_80029944(u, p->unkB0, 9, (rand() << 13) >> 16);
                    }
                    u = next;
                }
                if (p->unkB0 != NULL) {
                    p->unkB0->unk57C++;
                }
                p->unkA8 = 2;
                p->unkAC = D_801F8538 - 1;
            }
        }
    } else if (p->unkC == 10) {
        s16 dx = p->unk10.unk48.vx - p->unk10.unk50.vx;
        s16 dz = p->unk10.unk48.vz - p->unk10.unk50.vz;

        p->unk10.unk44 = p->unk68.unk0.unk2C >> 12;
        p->unkA4 = (p->unkA4 + (D_801F8540 << 6)) & 0xFFF;
        p->unk10.unk46 = ratan2(p->unk10.unk50.vy - p->unk10.unk48.vy, SquareRoot0(dx * dx + dz * dz));
    } else if (p->unkC == 17) {
        SVECTOR mid;

        FUNC_8001FBBC_TRAIL(p, q, mid, 8, 7);
    } else if (p->unkC == 7) {
        if (p->unkB0 != NULL) {
            switch (p->unkB0->unk8) {
                case 1:
                case 2:
                case 3:
                case 4:
                case 5:
                case 6:
                case 9:
                case 10:
                case 11:
                case 12:
                case 13:
                case 14:
                case 15:
                    break;
                case 0: {
                    SVECTOR mid;

                    FUNC_8001FBBC_TRAIL(p, q, mid, 9, 9);
                    if (p->unkB0 != NULL && p->unkB4 != NULL) {
                        FUNC_8001FBBC_HOME(p, 0xB6);
                    }
                    break;
                }
                case 7:
                    {
                        SVECTOR mid;

                        FUNC_8001FBBC_TRAIL(p, q, mid, 12, 12);
                    }
                    break;
                case 8: {
                    SVECTOR mid;

                    late = D_801F8538 > p->unkB0->unk54C;
                    FUNC_8001FBBC_TRAIL(p, q, mid, late ? 12 : 5, late ? 12 : 5);
                    if (p->unkB0 != NULL && p->unkB4 != NULL && late) {
                        FUNC_8001FBBC_HOME(p, 0xB6);
                    }
                    break;
                }
            }
        }
    } else if (p->unkC == 6) {
        SVECTOR mid;

        FUNC_8001FBBC_TRAIL(p, q, mid, 5, 5);
        if (p->unkB0 != NULL && p->unkB4 != NULL) {
            FUNC_8001FBBC_HOME(p, 0x5B);
        }
    }
}

/* Whether p is inside the box of half sizes *half about c moved by *off
   (a vehicle kind's box: D_80091304's unkC and unk14, or unk1C and unk24,
   about the unit's position; 5DD08's in_box). */
static inline s32 func_8002092C_in_box(SVECTOR *half, SVECTOR c, SVECTOR *off, SVECTOR *p) {
    c.vx += off->vx;
    c.vy += off->vy;
    c.vz += off->vz;
    return p->vx > c.vx - half->vx && p->vx < c.vx + half->vx
        && p->vz > c.vz - half->vz && p->vz < c.vz + half->vz
        && p->vy > c.vy - half->vy && p->vy < c.vy + half->vy;
}

/* Whether p hits the unit: its position, or halfway between it and unk50,
   inside one of the unit's kind's two boxes. */
static inline s32 func_8002092C_hits(UnkStruct_8001FADC *p, UnkStruct_800219C4 *unit, UnkStruct_80091304 *kind) {
    s32 hit;

    hit = func_8002092C_in_box(&kind->unkC, unit->unk6C.unkBC, &kind->unk14, &p->unk10.unk48)
       || func_8002092C_in_box(&kind->unk1C, unit->unk6C.unkBC, &kind->unk24, &p->unk10.unk48);
    if (!hit) {
        SVECTOR mid;

        mid.vx = (p->unk10.unk48.vx + p->unk10.unk50.vx) >> 1;
        mid.vy = (p->unk10.unk48.vy + p->unk10.unk50.vy) >> 1;
        mid.vz = (p->unk10.unk48.vz + p->unk10.unk50.vz) >> 1;
        hit = 1; /* fake: a dead store, so that the || below still clears hit (known 0 here) where the original does, in the branch's delay slot */
        hit = func_8002092C_in_box(&kind->unkC, unit->unk6C.unkBC, &kind->unk14, &mid)
           || func_8002092C_in_box(&kind->unk1C, unit->unk6C.unkBC, &kind->unk24, &mid);
    }
    return hit;
}

/* The unit the thing p (D_800B803C's) runs into, which is told where
   (its unk574): of kind 5 or 7, any unit but the one in it (unkB0);
   otherwise only unkB4.  NULL for none. */
UnkStruct_800219C4 *func_8002092C(UnkStruct_8001FADC *p) {
    UnkStruct_800219C4 *unit;
    UnkStruct_80091304 *kind;
    UnkStruct_800219C4 *other;
    s32 hit;

    if (p->unkC == 5 || p->unkC == 7) {
        unit = D_800B77AC;
        while (1) {
            if (unit == NULL) {
                return NULL;
            }
            if (unit != p->unkB0) {
                kind = &D_80091304[unit->unk8];
                if (func_8002092C_hits(p, unit, kind)) {
                    unit->unk574 = p->unk10.unk48;
                    return unit;
                }
            }
            unit = unit->next;
        }
    }
    if (p->unkB0 == NULL || p->unkB4 == NULL) {
        return NULL;
    }
    other = p->unkB4;
    if (other != p->unkB0) {
        kind = &D_80091304[other->unk8];
        hit = func_8002092C_in_box(&kind->unkC, other->unk6C.unkBC, &kind->unk14, &p->unk10.unk48)
           || func_8002092C_in_box(&kind->unk1C, other->unk6C.unkBC, &kind->unk24, &p->unk10.unk48);
        if (!hit) {
            SVECTOR mid;

            mid.vx = (p->unk10.unk48.vx + p->unk10.unk50.vx) >> 1;
            mid.vy = (p->unk10.unk48.vy + p->unk10.unk50.vy) >> 1;
            mid.vz = (p->unk10.unk48.vz + p->unk10.unk50.vz) >> 1;
            hit = 1; /* fake: as in func_8002092C_hits */
            hit = func_8002092C_in_box(&kind->unkC, other->unk6C.unkBC, &kind->unk14, &mid)
               || func_8002092C_in_box(&kind->unk1C, other->unk6C.unkBC, &kind->unk24, &mid);
        }
        if (hit) {
            other->unk574 = p->unk10.unk48;
            return other;
        }
    }
    return NULL;
}

void func_8002119C(UnkStruct_800219C4 *unit, s16 *pitch, s16 *yaw, SVECTOR *from, s16 h) {
    SVECTOR d;
    s32 dist;

    if (func_80021330(unit) != 3 && unit->unk558 != NULL) {
        d.vx = unit->unk558->unk6C.unkBC.vx - from->vx;
        d.vy = unit->unk558->unk6C.unkBC.vy + unit->unk558->unk532 - from->vy;
        d.vz = unit->unk558->unk6C.unkBC.vz - from->vz;
        dist = SquareRoot0(d.vx * d.vx + d.vz * d.vz);
        *yaw = ratan2(h, dist);
        *pitch = ratan2(-d.vy, dist);
    } else {
        *pitch = unit->unk248.unk0.unk2C >> 12;
        *yaw = ratan2(h, 0x300);
    }
}

void func_800212DC(UnkStruct_800219C4 *unit, SVECTOR *out, s32 i) {
    *out = unit->unk490[D_800D2F60[i].unk0[unit->unk478[i]]];
}

s32 func_80021330(UnkStruct_800219C4 *unit) {
    s32 kind = unit->unk568;

    if (kind == 0) {
        return unit->unk552;
    }
    if (D_801F8538 < unit->unk290) {
        return 3;
    }
    /* (kind 1 or 2: the player's; GCC takes the -1 into the address, the
       label D_801F8590 the disassembly gave it) */
    return D_801F8594[kind - 1];
}

void func_80021380(UnkStruct_800219C4 *unit, SVECTOR *out, s16 *arg2, s32 i, UnkStruct_80043310 *view) {
    s32 j = D_800D2F60[i].unk0[unit->unk478[i]];

    *out = unit->unk490[j];
    *arg2 = unit->unk510[j];
    unit->unk478[i] = (unit->unk478[i] + 1) & 3;
    j = D_800D2F60[i].unk0[unit->unk478[i]];
    if (!((unit->unk48C >> j) & 1)) {
        unit->unk478[i] = 0;
    }
}

void func_80021420(UnkStruct_8001FADC *p, UnkStruct_800219C4 *by, s32 kind, UnkStruct_80043310 *view, s32 arg4) {
    SVECTOR from;
    s16 h;
    s16 pitch;
    s16 yaw;
    s16 dir;
    s32 dy;
    s32 d;
    s16 speed;
    s32 rate;
    s32 ok;
    s16 v;
    UnkStruct_8002BB90 *msg;

    func_80021380(by, &from, &h, kind, view);
    func_8002119C(by, &pitch, &yaw, &from, h);
    func_8002119C_heading(&dir, by, yaw);
    p->unkA8 = 0;
    p->unkB0 = by;
    p->unkB4 = by->unk558;
    p->unkC = kind;
    if (kind == 5) {
        speed = 0x18;
        p->unk8 = 0x20;
        p->unk68.unk0.unk2C = dir << 12;
        pitch = 0;
        if (D_801F8550 != 0) {
            p->unkAC = D_801F8538 + 5000;
        } else {
            p->unkAC = D_801F8538 + 480;
        }
        rate = 0;
        func_8001FB48(p, 1);
    } else if (kind == 6) {
        speed = 0x20;
        rate = 0;
        p->unk8 = 0x20;
        p->unkA6 = arg4;
        p->unkAC = D_801F8538 + 120;
    } else if (kind == 7) {
        if (p->unkB0 != NULL) {
            switch (p->unkB0->unk8) {
                case 1:
                case 2:
                case 3:
                case 4:
                case 5:
                case 6:
                case 9:
                case 10:
                case 11:
                case 12:
                case 13:
                case 14:
                case 15:
                    break;
                case 0:
                    p->unk8 = 0x20;
                    p->unkA6 = 0;
                    p->unkAC = D_801F8538 + 180;
                    pitch += func_8001F2C8_rand(0x200);
                    speed = 0x18;
                    rate = 0;
                    dir += func_8001F2C8_rand(0x2AA) - 0x155;
                    break;
                case 7:
                    speed = 0x20;
                    rate = 0;
                    p->unk8 = 0x20;
                    p->unkA6 = 0;
                    p->unkAC = D_801F8538 + 120;
                    break;
                case 8:
                    p->unk8 = 0x20;
                    speed = 0x12;
                    p->unkA6 = 0;
                    p->unkAC = D_801F8538 + 240;
                    rate = 0;
                    if (p->unkB0->unk548 != 0) {
                        dir += 0xE3;
                    } else {
                        dir -= 0xE3;
                    }
                    break;
            }
        }
    } else if (kind == 17) {
        speed = 0x10;
        pitch = by->unk248.unk0.unk2C >> 12;
        p->unk8 = 0x72;
        rate = 0;
        p->unkA6 = 0;
        p->unkAC = D_801F8538 + 240;
    } else if (kind == 10) {
        p->unk8 = 0x21;
        p->unk68.unk0.unk2C = dir << 12;
        func_8001FB48(p, 2);
        speed = 0x18;
        if (p->unk68.unk0.unk0.unk2A == 0) {
            p->unk68.unk0.unk0.unk24 = 0;
            p->unk68.unk0.unk0.unk20 = 0;
        }
        rate = 0x200;
        p->unkA6 = arg4;
        p->unkAC = D_801F8538 + 360;
        if (func_80021330(by) != 3) {
            UnkStruct_800219C4 *t;

            if (p->unkB0 != NULL && (t = p->unkB4) != NULL) {
                s16 dx;
                s16 dz;

                dy = t->unk6C.unkBC.vy - from.vy;
                dx = p->unkB4->unk6C.unkBC.vx - from.vx;
                dz = p->unkB4->unk6C.unkBC.vz - from.vz;
                d = SquareRoot0(dx * dx + dz * dz);
                ok = 0;
                dy = (dy >> 6) + 24;
                if (func_80021420_clamp(&dy, 48)) {
                    d >>= 6;
                    if (func_80021420_below(&d, 48)) {
                        ok = 1;
                    }
                }
                if (ok) {
                    v = D_800D50E0.unk0[dy][d];
                    if (v != 0x800) {
                        pitch = v;
                    }
                }
            } else {
                pitch += 0x38;
            }
        }
    } else if (kind == 9) {
        speed = 6;
        rate = 0x200;
        p->unk8 = 0x39;
        pitch = 0x155;
        dir += 0x155;
        p->unkAC = D_801F8538 + 240;
    }
    func_80057EE4(&p->unk10, &from, speed, pitch, dir);
    p->unk10.unk8.unk0.unk20 = rate;
    p->unkB8 = from;
    msg = func_8002BB90_new();
    if (msg != NULL) {
        s16 heading;
        s16 tilt;

        msg->unk4 = 4;
        func_8002411C_heading(&heading, by);
        tilt = (u32) by->unk248.unk0.unk2C >> 12;
        msg->unk1C.vz = 0;
        msg->unk1C.vx = tilt;
        msg->unk1C.vy = heading;
        msg->unk14 = from;
        msg->unk6 = p->unkC;
    }
}

void func_800219C4(UnkStruct_800219C4 *unit) {
    SVECTOR v;
    s32 i;

#ifdef TARGET_PC
    port_timing_mark("func_800219C4"); /* (the stamps below: the pools' reset is long enough for a blank to come inside it) */
#endif
    func_80055930((UnkStruct_80055930 *) unit);
    func_8001F670(&unit->unk8EC);
    unit->unk6C.unkBC.vx = 0;
    unit->unk6C.unkBC.vy = 0;
    unit->unk6C.unkBC.vz = 0;
    unit->unk6C.unkB4.vx = 0;
    unit->unk6C.unkB4.vy = 0;
    unit->unk6C.unkB4.vz = 0;
    func_80057A14(&unit->unk3C4, &unit->unk6C.unkBC.vy);
    func_80057A14(&unit->unk3F0[0], &unit->unk6C.unkB4.vx);
    func_80057A14(&unit->unk3F0[1], &unit->unk6C.unkB4.vy);
    func_80057A14(&unit->unk3F0[2], &unit->unk6C.unkB4.vz);
    v.vx = 0;
    v.vy = 0;
    v.vz = 0;
    func_80058148(&unit->unk13C);
    func_80058194(&unit->unk13C, v, -0x100, 0x100, -0x100, 0x100);
    func_8001E154_initE(&unit->unk2B8);
    func_8001E154_initC(&unit->unk310[0].unk0);
    func_8001E154_initC(&unit->unk310[1].unk0);
    func_8001E154_initC(&unit->unk310[2].unk0);
    for (i = 0; i < 4; i++) {
        func_80057A14(&unit->unk6EC[i], &unit->unk6E4[i]);
    }
    func_8001E154_initC(&unit->unk20C.unk0);
    func_8001E154_initC(&unit->unk248.unk0);
    func_8001E154_initC(&unit->unk248.unk0);
    func_80058148(&unit->unk6C);
}

void func_80021B78(UnkStruct_800219C4 *unit) {
    unit->unk554 = 0x7D00;
    unit->unk7A0 = 4;
    unit->unk2B6 = 0;
    unit->unk558 = NULL;
    unit->unk55C = 0;
    unit->unk580 = 0;
    unit->unk7A4 = 2;
    unit->unk5B0 = 0;
}

void func_80021BA8(UnkStruct_800219C4 *unit, s32 kind, s32 scale) {
    unit->unk6C.unk8.unk8 = 0x40;
    unit->unk6C.unk8.unk14 = 0x800;
    unit->unk6C.unk8.unk18 = 0x12000;
    unit->unk6C.unk8.unk1C = -0x12000;
    unit->unk6C.unk8.unkC = 0x2AA;
    unit->unk6C.unk8.unk10 = -0x2AA;
    unit->unk6C.unk8.unk14 = scale * unit->unk6C.unk8.unk14 * D_800D38B0.unk0[kind].unk8 / 100;
    unit->unk6C.unk8.unk8 = scale * unit->unk6C.unk8.unk8 * D_800D38B0.unk0[kind].unkA / 100;
    unit->unk6C.unk8.unkC = scale * unit->unk6C.unk8.unkC * D_800D38B0.unk0[kind].unk8 / 100;
    unit->unk6C.unk8.unk10 = scale * unit->unk6C.unk8.unk10 * D_800D38B0.unk0[kind].unk8 / 100;
    unit->unk6C.unk8.unk18 = scale * unit->unk6C.unk8.unk18 * D_800D38B0.unk0[kind].unk4 / 100;
    unit->unk6C.unk8.unk1C = scale * unit->unk6C.unk8.unk1C * D_800D38B0.unk0[kind].unk6 / 100;
}

/* Sets unk540's flag `bit` to `on` (already shifted into place).  The
   original's unk540 is likely a struct of 1-bit bitfields: GCC stores one
   by reading the word into a register, clearing and setting the bit there
   and writing it back, and only a flags variable read, changed and written
   (not one expression) schedules the same way. */
static inline void func_80021D9C_flag(UnkStruct_800219C4 *unit, s32 bit, s32 on) {
    s32 flags = unit->unk540;

    flags &= ~bit;
    flags |= on;
    unit->unk540 = flags;
}

static inline void func_80021D9C_tilt(UnkStruct_800219C4 *unit, s16 h) {
    if (h == -1) {
        unit->unk20C.unk0.unk2C = 0;
        unit->unk20C.unk0.unk30 = 0;
        unit->unk20C.unk0.unk34 = 0;
    } else {
        unit->unk20C.unk0.unk30 = (s16) -h << 12;
        unit->unk20C.unk0.unk2C = 0;
        unit->unk20C.unk0.unk34 = h << 12;
    }
}

void func_80021D9C(UnkStruct_800219C4 *unit, s32 arg1, u32 kind, s16 x, s16 z, struct UnkStruct_8002F184 *arg5) {
    SVECTOR pos;
    UnkStruct_80091304 *v;
    s32 i;
    s32 k;
    s32 j;
    s32 n;
    s16 vy;

    unit->unk5B0 = 0;
    unit->unk5BC = 0;
    unit->unk8EC.unk18 = D_801F8538;
    func_80021B78(unit);
    unit->unk2B0 = 0x7D00;
    unit->unk8 = kind;
    unit->unk568 = arg1;
    unit->unk2B4 = 0;
    unit->unk2B2 = 0x180;
    unit->unk57C = 0;
    unit->unk552 = 0;
    unit->unk548 = 0;
    unit->unk54C = 0;
    i = unit->unk8;
    unit->unk64 = arg5;
    func_80021D9C_flag(unit, 0x10, (D_800D2190.unk0[i].unk8[0] & 1) << 4);
    func_80021D9C_flag(unit, 1, D_800D2190.unk0[i].unk8[1] & 1);
    func_80021D9C_flag(unit, 2, (D_800D2190.unk0[i].unk8[2] & 1) << 1);
    func_80021D9C_flag(unit, 4, (D_800D2190.unk0[i].unk8[3] & 1) << 2);
    func_80021D9C_flag(unit, 8, (D_800D2190.unk0[i].unk8[4] & 1) << 3);
    func_80021D9C_flag(unit, 0x80, (D_800D2190.unk0[i].unk8[5] & 1) << 7);
    func_80021D9C_flag(unit, 0x20, (D_800D2190.unk0[i].unkE & 1) << 5);
    func_80021D9C_flag(unit, 0x40, (D_800D2190.unk0[i].unkF & 1) << 6);
    func_80021D9C_flag(unit, 0x100, (D_800D2190.unk0[i].unk10 & 1) << 8);
    func_80021D9C_flag(unit, 0x200, (D_800D2190.unk0[i].unk14 & 1) << 9);
    unit->unk2B6 = D_800D2190.unk0[i].unk11;
    unit->unk550 = D_800D2190.unk0[i].unk16;
    for (i = 0; i < 18; i++) {
        unit->unk478[i] = 0;
    }
    if (unit->unk8 == 0x76) {
        unit->unk540 |= 0x400;
        func_8005789C(&unit->unk48, &D_80102C9C[18]);
        func_80057990(&unit->unk48);
    } else {
        unit->unk540 &= ~0x400;
    }
    unit->unk6A0 = 8;
    unit->unk6A8 = 9;
    unit->unk6A4 = 0xA;
    unit->unk6AC = 0xB;
    unit->unk6B0 = 0x10;
    if (unit->unk540 & 2) {
        unit->unk6A0 = 0xC;
        unit->unk6A8 = 0xD;
        unit->unk6A4 = 0xE;
        unit->unk6AC = 0xF;
        unit->unk6B0 = 0x10;
    }
    unit->unk2AE = 0x221B;
    unit->unk2AC = 0;
    unit->unk5AE = 0;
    unit->unk5B8 = 0;
    if (D_801F8578 == 1) {
        s32 count = 2;

        if (D_801F8570 == 0) {
            count = D_801F85B4[0];
        }
        unit->unkC = count;
    } else if (unit->unk568 == 0) {
        unit->unkC = 2;
    } else {
        unit->unkC = D_801F85B4[unit->unk568];
    }
    unit->unk534 = 0;
    unit->unk530 = 0;
    vy = D_80091304[unit->unk8].unk14.vy;
    unit->unk53E = 0;
    unit->unk290 = 0;
    unit->unk5A0 = 0;
    unit->unk588 = NULL;
    unit->unk58C = NULL;
    unit->unk544 = 0;
    unit->unk584 &= ~1;
    unit->unk584 &= ~2;
    unit->unk532 = vy;
    unit->unk584 &= ~0x80;
    unit->unk584 &= ~0x200;
    unit->unk584 &= ~0x100;
    unit->unk584 &= ~8;
    unit->unk584 &= ~0x10;
    unit->unk584 &= ~0x20;
    for (i = 0; i < 4; i++) {
        unit->unk590[i] = NULL;
    }
    for (k = 0; D_800D38B0.unk0[k].unk0 != kind && D_800D38B0.unk0[k].unk0 != 0x7A; k++) {
    }
    j = -1;
    for (i = 0; i < 16; i++) {
        if (D_800D45DC.unk0[i].unk0 == unit->unk8) {
            j = i;
            break;
        }
    }
    for (i = 0; i < 18; i++) {
        if (unit->unk568 != 0 && i == 7) {
            unit->unk7A8[7] = D_800D4AB4.unk0[unit->unk8];
        } else {
            unit->unk7A8[i] = D_800D495C.unk0[i];
        }
#ifdef TARGET_PC
        /* no kind (j -1): the PlayStation reads the row before the table,
           the end of D_800D45DC, which comes before it in .data */
        unit->unk7A8[i].unkA *= (j >= 0 ? &D_800D475C.unk0[j] : &D_800D45DC.unk0[15])->unk4[i];
#else
        unit->unk7A8[i].unkA *= D_800D475C.unk0[j].unk4[i];
#endif
        if (j >= 0) {
            unit->unk7A8[i].unkC = D_800D45DC.unk0[j].unk4[i];
        } else {
            unit->unk7A8[i].unkC = 0;
        }
        if (unit->unk7A8[i].unkA < unit->unk7A8[i].unkC) {
            unit->unk7A8[i].unkC = unit->unk7A8[i].unkA;
        }
        if (unit->unk568 == 0 || j < 0) {
            unit->unk7A8[i].unk0 = 1;
        } else {
            unit->unk7A8[i].unk0 = D_800D475C.unk0[j].unk4[i] != 0;
        }
    }
    unit->unk6BC = D_800D38B0.unk0[k].unk24;
    unit->unk6CC = D_800D38B0.unk0[k].unk2C;
    unit->unk79C = 4;
    if (arg1 == 0) {
        switch (D_801F854C) {
            case 0:
                unit->unk79C = 2;
                break;
            case 1:
                break;
            case 2:
                unit->unk79C = 6;
                break;
            case 3:
                unit->unk79C = 2;
                break;
        }
    } else {
        switch (D_801F854C) {
            case 0:
                unit->unk79C = 6;
                break;
            case 1:
                unit->unk79C = 4;
                break;
            case 2:
                unit->unk79C = 2;
                break;
            case 3:
                unit->unk79C = 6;
                break;
        }
    }
    for (i = 0; i < 4; i++) {
        unit->unk6BC.unk0[i] = (unit->unk6BC.unk0[i] * unit->unk79C) >> 2;
        unit->unk6CC.unk0[i] = (unit->unk6CC.unk0[i] * unit->unk79C) >> 2;
        unit->unk6D4[i] = 0;
    }
    func_800231A8(unit);
    unit->unk56C = NULL;
    unit->unk570 = 0;
    unit->unk560 = -1;
    unit->unk564 = NULL;
    for (n = 0; n < 0x21; n++) {
        if (D_800D2FA8.unk0[n].unk0 == 0x7A || D_800D2FA8.unk0[n].unk0 == unit->unk8) {
            break;
        }
    }
    unit->unk3F0[0].unk8 = D_800D2FA8.unk0[n].unk4[1][3];
    unit->unk3F0[0].unkC = D_800D2FA8.unk0[n].unk4[1][2];
    unit->unk3F0[0].unk10 = D_800D2FA8.unk0[n].unk4[1][1];
    unit->unk3F0[0].unk14 = D_800D2FA8.unk0[n].unk4[1][0];
    unit->unk3F0[1].unk8 = D_800D2FA8.unk0[n].unk4[2][3];
    unit->unk3F0[1].unkC = D_800D2FA8.unk0[n].unk4[2][2];
    unit->unk3F0[1].unk10 = D_800D2FA8.unk0[n].unk4[2][1];
    unit->unk3F0[1].unk14 = D_800D2FA8.unk0[n].unk4[2][0];
    unit->unk3F0[2].unk8 = D_800D2FA8.unk0[n].unk4[3][3];
    unit->unk3F0[2].unkC = D_800D2FA8.unk0[n].unk4[3][2];
    unit->unk3F0[2].unk10 = D_800D2FA8.unk0[n].unk4[3][1];
    unit->unk3F0[2].unk14 = D_800D2FA8.unk0[n].unk4[3][0];
    unit->unk3C4.unk8 = D_800D2FA8.unk0[n].unk4[0][3];
    unit->unk3C4.unkC = D_800D2FA8.unk0[n].unk4[0][2];
    unit->unk3C4.unk10 = D_800D2FA8.unk0[n].unk4[0][1];
    unit->unk3C4.unk14 = D_800D2FA8.unk0[n].unk4[0][0];
    func_80021D9C_tilt(unit, D_800D38B0.unk0[k].unk34);
    unit->unk20C.unk0.unk0.unk8 = 0x200;
    unit->unk20C.unk0.unk0.unkC = 0x2000;
    unit->unk20C.unk0.unk0.unk10 = -0x2000;
    unit->unk20C.unk0.unk0.unk18 = 0x10000;
    unit->unk20C.unk0.unk0.unk1C = -0x10000;
    unit->unk20C.unk0.unk0.unk14 = 0;
    if (D_800D38B0.unk0[k].unk34 == -1) {
        unit->unk248.unk0.unk2C = 0;
        unit->unk248.unk0.unk30 = 0;
        unit->unk248.unk0.unk34 = 0;
    } else {
        unit->unk248.unk0.unk30 = -0xAA000;
        unit->unk248.unk0.unk2C = 0;
        unit->unk248.unk0.unk34 = 0x200000;
    }
    unit->unk248.unk0.unk0.unk8 = 0x200;
    unit->unk248.unk0.unk0.unkC = 0x1000;
    unit->unk248.unk0.unk0.unk10 = -0x1000;
    unit->unk248.unk0.unk0.unk14 = 0;
    unit->unk248.unk0.unk0.unk18 = 0x10000;
    unit->unk248.unk0.unk0.unk1C = -0x10000;
    if (unit->unk540 & 1) {
        unit->unk248.unk0.unk30 = -0x400000;
        unit->unk248.unk0.unk34 = 0x2AA000;
        unit->unk248.unk0.unk2C = 0;
        unit->unk20C.unk0.unk0.unkC *= 2;
        unit->unk20C.unk0.unk0.unk10 *= 2;
        unit->unk20C.unk0.unk0.unk18 *= 2;
        unit->unk20C.unk0.unk0.unk1C *= 2;
        unit->unk248.unk0.unk0.unkC *= 2;
        unit->unk248.unk0.unk0.unk10 *= 2;
        unit->unk248.unk0.unk0.unk18 *= 2;
        unit->unk248.unk0.unk0.unk1C *= 2;
    }
    func_80021BA8(unit, k, 1);
    unit->unk6C.unk34.unk8 = unit->unk6C.unk8.unk8;
    unit->unk6C.unk34.unkC = unit->unk6C.unk8.unkC;
    unit->unk6C.unk34.unk10 = -unit->unk6C.unk8.unkC;
    unit->unk6C.unk34.unk14 = unit->unk6C.unk8.unk14;
    unit->unk6C.unk34.unk18 = unit->unk6C.unk8.unk18;
    unit->unk6C.unk34.unk1C = -unit->unk6C.unk8.unk18;
    if (!(unit->unk540 & 0x40)) {
        unit->unk6C.unk60.unk0.unk0.unkC = 0x2000;
        unit->unk6C.unk60.unk0.unk0.unk8 = 0x200;
        unit->unk6C.unk60.unk0.unk0.unk10 = -0x2000;
        unit->unk6C.unk60.unk0.unk0.unk14 = 0;
        unit->unk6C.unk60.unk0.unk0.unk18 = 0x10000;
        unit->unk6C.unk60.unk0.unk0.unk1C = -0x10000;
    } else {
        unit->unk6C.unk60.unk0.unk0.unk8 = 0x200;
        unit->unk6C.unk60.unk0.unk0.unkC = 0;
        unit->unk6C.unk60.unk0.unk0.unk10 = 0;
        unit->unk6C.unk60.unk0.unk0.unk14 = 0;
        unit->unk6C.unk60.unk0.unk0.unk18 = 0;
        unit->unk6C.unk60.unk0.unk0.unk1C = 0;
    }
    unit->unk20C.unk0.unk0.unk14 = unit->unk20C.unk0.unk0.unk14 * D_800D38B0.unk0[k].unk10 / 100;
    unit->unk20C.unk0.unk0.unk8 = unit->unk20C.unk0.unk0.unk8 * D_800D38B0.unk0[k].unk12 / 100;
    unit->unk20C.unk0.unk0.unkC = unit->unk20C.unk0.unk0.unkC * D_800D38B0.unk0[k].unk10 / 100;
    unit->unk20C.unk0.unk0.unk10 = unit->unk20C.unk0.unk0.unk10 * D_800D38B0.unk0[k].unk10 / 100;
    unit->unk20C.unk0.unk0.unk18 = unit->unk20C.unk0.unk0.unk18 * D_800D38B0.unk0[k].unkC / 100;
    unit->unk20C.unk0.unk0.unk1C = unit->unk20C.unk0.unk0.unk1C * D_800D38B0.unk0[k].unkC / 100;
    unit->unk248.unk0.unk0.unk14 = unit->unk248.unk0.unk0.unk14 * D_800D38B0.unk0[k].unk18 / 100;
    unit->unk248.unk0.unk0.unk8 = unit->unk248.unk0.unk0.unk8 * D_800D38B0.unk0[k].unk1A / 100;
    unit->unk248.unk0.unk0.unkC = unit->unk248.unk0.unk0.unkC * D_800D38B0.unk0[k].unk18 / 100;
    unit->unk248.unk0.unk0.unk10 = unit->unk248.unk0.unk0.unk10 * D_800D38B0.unk0[k].unk18 / 100;
    unit->unk248.unk0.unk0.unk18 = unit->unk248.unk0.unk0.unk18 * D_800D38B0.unk0[k].unk14 / 100;
    unit->unk248.unk0.unk0.unk1C = unit->unk248.unk0.unk0.unk1C * D_800D38B0.unk0[k].unk14 / 100;
    unit->unk6C.unk60.unk0.unk0.unk14 = unit->unk6C.unk60.unk0.unk0.unk14 * D_800D38B0.unk0[k].unk20 / 100;
    unit->unk6C.unk60.unk0.unk0.unk8 = unit->unk6C.unk60.unk0.unk0.unk8 * D_800D38B0.unk0[k].unk22 / 100;
    unit->unk6C.unk60.unk0.unk0.unkC = unit->unk6C.unk60.unk0.unk0.unkC * D_800D38B0.unk0[k].unk20 / 100;
    unit->unk6C.unk60.unk0.unk0.unk10 = unit->unk6C.unk60.unk0.unk0.unk10 * D_800D38B0.unk0[k].unk20 / 100;
    unit->unk6C.unk60.unk0.unk0.unk18 = unit->unk6C.unk60.unk0.unk0.unk18 * D_800D38B0.unk0[k].unk1C / 100;
    unit->unk6C.unk60.unk0.unk0.unk1C = unit->unk6C.unk60.unk0.unk0.unk1C * D_800D38B0.unk0[k].unk1C / 100;
    unit->unk288 = unit->unk6C.unk8.unk8;
    unit->unk28C = unit->unk6C.unk60.unk0.unk0.unk8;
    pos.vx = x;
    pos.vy = 0;
    pos.vz = z;
    func_80058194(&unit->unk6C, pos, 0x100, (D_801F85E0 - 2) << 8, 0x100, (D_801F85E4 - 2) << 8);
    if (unit->unk568 != 0) {
        unit->unk6C.unk60.unk0.unk2C = D_800D8DE8.unk5C0[unit->unk568 - 1] << 12;
    }
    unit->unk284 = 0;
    v = &D_80091304[unit->unk8];
    unit->unk5C0[0].unk0.vx = -v->unkC.vx;
    unit->unk5C0[0].unk0.vz = v->unkC.vz;
    unit->unk5C0[0].unk0.vy = 0;
    unit->unk5C0[1].unk0.vx = v->unkC.vx;
    unit->unk5C0[1].unk0.vz = v->unkC.vz;
    unit->unk5C0[1].unk0.vy = 0;
    unit->unk5C0[2].unk0.vx = -v->unkC.vx;
    unit->unk5C0[2].unk0.vz = -v->unkC.vz;
    unit->unk5C0[2].unk0.vy = 0;
    unit->unk5C0[3].unk0.vx = v->unkC.vx;
    unit->unk5C0[3].unk0.vz = -v->unkC.vz;
    unit->unk5C0[3].unk0.vy = 0;
    unit->unk5C0[1].unk28 = ratan2(-unit->unk5C0[1].unk0.vx, unit->unk5C0[1].unk0.vz) & 0xFFF;
    unit->unk5C0[0].unk28 = ratan2(-unit->unk5C0[0].unk0.vx, unit->unk5C0[0].unk0.vz) & 0xFFF;
    unit->unk5C0[2].unk28 = ratan2(-unit->unk5C0[2].unk0.vx, unit->unk5C0[2].unk0.vz) & 0xFFF;
    unit->unk5C0[3].unk28 = ratan2(-unit->unk5C0[3].unk0.vx, unit->unk5C0[3].unk0.vz) & 0xFFF;
    unit->unk5C0[1].unk2A = SquareRoot0((s16) unit->unk5C0[1].unk0.vx * (s16) unit->unk5C0[1].unk0.vx + (s16) unit->unk5C0[1].unk0.vz * (s16) unit->unk5C0[1].unk0.vz);
    unit->unk5C0[0].unk2A = SquareRoot0((s16) unit->unk5C0[0].unk0.vx * (s16) unit->unk5C0[0].unk0.vx + (s16) unit->unk5C0[0].unk0.vz * (s16) unit->unk5C0[0].unk0.vz);
    unit->unk5C0[2].unk2A = SquareRoot0((s16) unit->unk5C0[2].unk0.vx * (s16) unit->unk5C0[2].unk0.vx + (s16) unit->unk5C0[2].unk0.vz * (s16) unit->unk5C0[2].unk0.vz);
    unit->unk5C0[3].unk2A = SquareRoot0((s16) unit->unk5C0[3].unk0.vx * (s16) unit->unk5C0[3].unk0.vx + (s16) unit->unk5C0[3].unk0.vz * (s16) unit->unk5C0[3].unk0.vz);
    unit->unk5C0[0].unk10.vy = 0;
    unit->unk5C0[1].unk10.vy = 0;
    unit->unk5C0[2].unk10.vy = 0;
    unit->unk5C0[3].unk10.vy = 0;
    unit->unk5C0[0].unk10.vx = x + unit->unk5C0[0].unk0.vx;
    unit->unk5C0[0].unk10.vz = z + unit->unk5C0[0].unk0.vz;
    unit->unk5C0[1].unk10.vx = x + unit->unk5C0[1].unk0.vx;
    unit->unk5C0[1].unk10.vz = z + unit->unk5C0[1].unk0.vz;
    unit->unk5C0[2].unk10.vx = x + unit->unk5C0[2].unk0.vx;
    unit->unk5C0[2].unk10.vz = z + unit->unk5C0[2].unk0.vz;
    unit->unk5C0[3].unk10.vx = x + unit->unk5C0[3].unk0.vx;
    unit->unk5C0[3].unk10.vz = z + unit->unk5C0[3].unk0.vz;
}

void func_80023044(UnkStruct_800219C4 *unit) {
    s32 i;

    func_80058058(&unit->unk6C);
    func_80058058(&unit->unk13C);
    func_80057DE8(&unit->unk20C);
    func_80057DE8(&unit->unk248);
    func_80057AE8(&unit->unk3C4);
    func_80057A78(&unit->unk3F0[0]);
    func_80057A78(&unit->unk3F0[1]);
    func_80057A78(&unit->unk3F0[2]);
    if (unit->unk568 != 0) {
        for (i = 0; i < 4; i++) {
            func_80057AE8(&unit->unk6EC[i]);
        }
    }
}

void func_800230E4(UnkStruct_800219C4 *unit) {
    s32 i;

    func_800580AC(&unit->unk6C);
    func_800580AC(&unit->unk13C);
    func_80057E24(&unit->unk20C);
    func_80057E24(&unit->unk248);
    func_80057B24(&unit->unk3C4);
    func_80057AB4(&unit->unk3F0[0]);
    func_80057AB4(&unit->unk3F0[1]);
    func_80057AB4(&unit->unk3F0[2]);
    if (unit->unk568 != 0) {
        for (i = 0; i < 4; i++) {
            func_80057B24(&unit->unk6EC[i]);
        }
    }
    func_80057E9C(&unit->unk2B8);
    func_80057E24(&unit->unk310[0]);
    func_80057E24(&unit->unk310[1]);
    func_80057E24(&unit->unk310[2]);
}

void func_800231A8(UnkStruct_800219C4 *unit) {
    s32 i;

    for (i = 0; i < 4; i++) {
        unit->unk6B4.unk0[i] = unit->unk6BC.unk0[i];
        unit->unk6C4.unk0[i] = unit->unk6CC.unk0[i];
        if (unit->unk568 != 0) {
            unit->unk6E4[i] = (D_801F85A4[D_800D8EA6].unk2C * 181) >> 8;
            func_80057A54(&unit->unk6EC[i], &unit->unk6E4[i]);
            unit->unk6EC[i].unk8 = D_800D45C8[3];
            unit->unk6EC[i].unkC = D_800D45C8[2];
            unit->unk6EC[i].unk10 = D_800D45C8[1];
            unit->unk6EC[i].unk14 = D_800D45C8[0];
        }
    }
}

void func_800232E0(UnkStruct_800219C4 *unit) {
    if (unit->unk6C.unk8.unk2A == 0) {
        unit->unk6C.unk8.unk24 = 0;
        unit->unk6C.unk8.unk20 = 0;
    }
    if (unit->unk6C.unk60.unk0.unk0.unk2A == 0) {
        unit->unk6C.unk60.unk0.unk0.unk24 = 0;
        unit->unk6C.unk60.unk0.unk0.unk20 = 0;
    }
    if (unit->unk248.unk0.unk0.unk2A == 0) {
        unit->unk248.unk0.unk0.unk24 = 0;
        unit->unk248.unk0.unk0.unk20 = 0;
    }
    if (unit->unk20C.unk0.unk0.unk2A == 0) {
        unit->unk20C.unk0.unk0.unk24 = 0;
        unit->unk20C.unk0.unk0.unk20 = 0;
    }
}

void func_80023348(UnkStruct_800219C4 *unit, s32 k) {
    if (k != 0) {
        unit->unk6C.unk8.unk24 = (unit->unk6C.unk8.unk24 * k) >> 12;
        unit->unk6C.unk34.unk24 = (unit->unk6C.unk34.unk24 * k) >> 12;
    }
}

/* Keeps an angle within a turn. */
static inline void func_80023388_wrap(s16 *a) {
    *a &= 0xFFF;
}

void func_80023388(UnkStruct_800219C4 *unit) {
    SVECTOR pos;
    s16 h;
    s16 angle;
    UnkStruct_8001F240 *q;
    UnkStruct_8001FADC *obj;
    UnkStruct_800219C4 *t;
    s32 sound5;
    s32 i;
    s32 vol;
    s16 dx;
    s16 dz;
    s16 d;

    sound5 = 0;
    if (unit->unk540 & 0x400) {
        if (unit->unk2B6 != 0) {
            if (unit->unk48.unkC < unit->unk48.unk8->unk8) {
                if (unit->unk8 != 0x78) {
                    func_800579E0(&unit->unk48.unk0);
                    func_8005789C(&unit->unk48, &D_80102C9C[20]);
                    func_80057990(&unit->unk48);
                    unit->unk8 = 0x78;
                }
            } else if (unit->unk8 != 0x79) {
                func_800579E0(&unit->unk48.unk0);
                func_8005789C(&unit->unk48, &D_80102C9C[21]);
                func_80057990(&unit->unk48);
                unit->unk8 = 0x79;
            }
        } else if (unit->unk6C.unk8.unk24 != 0) {
            if (unit->unk8 != 0x76) {
                func_800579E0(&unit->unk48.unk0);
                func_8005789C(&unit->unk48, &D_80102C9C[18]);
                func_80057990(&unit->unk48);
                unit->unk8 = 0x76;
            }
        } else if (unit->unk8 != 0x77) {
            func_800579E0(&unit->unk48.unk0);
            func_8005789C(&unit->unk48, &D_80102C9C[19]);
            func_80057990(&unit->unk48);
            unit->unk8 = 0x77;
        }
    }
    if (unit->unk2B6 != 0) {
        if (unit->unk568 > 0) {
            func_80028C44(unit);
        }
        unit->unk580 = NULL;
        unit->unk584 &= ~0x20;
        unit->unk584 &= ~8;
        unit->unk584 &= ~0x10;
        return;
    }
    if (unit->unk2B4 < unit->unk2B2) {
        unit->unk2B4 += 20;
        if (unit->unk2B4 > unit->unk2B2) {
            unit->unk2B4 = unit->unk2B2;
        }
    } else if (unit->unk2B4 > unit->unk2B2) {
        unit->unk2B4 -= 20;
        if (unit->unk2B4 < unit->unk2B2) {
            unit->unk2B4 = unit->unk2B2;
        }
    }
    if (D_800D2190.unk0[unit->unk8].unk12 != 0 && unit->unk6C.unk8.unk24 > 0) {
        unit->unk584 |= 0x400;
    }
    if ((unit->unk584 & 0x20) && D_801F8538 > unit->unk544) {
        unit->unk584 &= ~0x20;
    }
    if (unit->unk568 != 0) {
        if (D_801F8580 == 1 && D_801F8578 == D_801F8580 && D_801F8538 > 180 && D_801F8538 < 360 && D_801F8570 == 0) {
            func_8005A644(&D_8008EBD0, 0x1B, unit->unk568, 0);
        }
        if (unit->unk580 != NULL) {
            func_8005A280(&D_8008EBD0, 4, 0x7F);
        } else {
            func_8005A280(&D_8008EBD0, 4, 0);
        }
        if (unit->unk6C.unk8.unk24 > 0) {
            vol = (unit->unk6C.unk8.unk18 << 7) / unit->unk6C.unk8.unk24;
            func_8005A280(&D_8008EBD0, unit->unk6A8, 0);
            func_8005A280(&D_8008EBD0, unit->unk6A4, 0);
            func_8005A280(&D_8008EBD0, unit->unk6A0, vol);
        } else if (unit->unk6C.unk8.unk24 < 0) {
            func_8005A280(&D_8008EBD0, unit->unk6A8, 0);
            func_8005A280(&D_8008EBD0, unit->unk6A0, 0);
            func_8005A280(&D_8008EBD0, unit->unk6A4, 0x7F);
        } else {
            func_8005A280(&D_8008EBD0, unit->unk6A0, 0);
            func_8005A280(&D_8008EBD0, unit->unk6A4, 0);
            func_8005A280(&D_8008EBD0, unit->unk6A8, 0x7F);
        }
        if (unit->unk6C.unk34.unk24 == 0) {
            func_8005A280(&D_8008EBD0, unit->unk6B0, 0);
        } else {
            func_8005A280(&D_8008EBD0, unit->unk6B0, 0x7F);
        }
        if (unit->unk6C.unk60.unk0.unk0.unk20 != 0) {
            func_8005A280(&D_8008EBD0, unit->unk6AC, 0x7F);
        } else {
            func_8005A280(&D_8008EBD0, unit->unk6AC, 0);
        }
        if (unit->unk5A4.h.unk0 != 0) {
            if (unit->unk5AE != 3) {
                func_8005A14C(&D_8008EBD0, 0x19, 0x3C);
            }
            func_8005A280(&D_8008EBD0, 0x11, 0x7F);
        } else if (unit->unk5A4.h.unk2 != 0) {
            func_8005A280(&D_8008EBD0, 0x11, 0x7F);
        } else {
            func_8005A280(&D_8008EBD0, 0x11, 0);
        }
        if (unit->unk558 != NULL && unit->unk558->unk8 == 0x13) {
            func_8005A280(&D_8008EBD0, 6, 0x7F - (unit->unk558->unk29C[unit->unk568 - 1] >> 4));
        } else {
            func_8005A280(&D_8008EBD0, 6, 0);
        }
        t = unit->unk558;
        if (t != NULL && t->unk8 == 0x14) {
            func_8005A280(&D_8008EBD0, 5, 0x7F - (t->unk29C[unit->unk568 - 1] >> 4));
            sound5 = 1;
        } else {
            func_8005A280(&D_8008EBD0, 5, 0);
        }
        switch (unit->unk8) {
            case 0:
            case 1:
            case 3:
            case 4:
            case 5:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
            case 15:
                break;
            case 2:
                if (!(unit->unk584 & 8)) {
                    func_80021BA8(unit, unit->unk8, 1);
                    if (!sound5) {
                        func_8005A280(&D_8008EBD0, 5, 0);
                    }
                } else {
                    if (unit->unk5AA != 0 || unit->unk5A4.h.unk0 != 0) {
                        func_80021BA8(unit, unit->unk8, 1);
                    } else {
                        func_80021BA8(unit, unit->unk8, 2);
                    }
                    func_8005A280(&D_8008EBD0, 5, 0x7F);
                    func_80021380(unit, &pos, &h, 6, NULL);
                    q = func_8002B0F0_free(&D_800C7B64);
                    if (q != NULL) {
                        func_8001F2C8(q, &pos, unit->unk5A4.h.unk0 != 0 ? 11 : 10);
                        func_8002B0F0(&D_800C7B64, q);
                    }
                    func_80021380(unit, &pos, &h, 6, NULL);
                    q = func_8002B0F0_free(&D_800C7B64);
                    if (q != NULL) {
                        func_8001F2C8(q, &pos, unit->unk5A4.h.unk0 != 0 ? 11 : 10);
                        func_8002B0F0(&D_800C7B64, q);
                    }
                }
                break;
            case 6:
                if (unit->unk584 & 0x10) {
                    func_8005A280(&D_8008EBD0, 5, 0x7F);
                } else if (!sound5) {
                    func_8005A280(&D_8008EBD0, 5, 0);
                }
                break;
            case 7:
                if (unit->unk54C != 0 && unit->unk54C < D_801F8538) {
                    unit->unk54C = 0;
                    obj = func_8002AA74_free(&D_800B803C);
                    if (obj != NULL) {
                        func_80021420(obj, unit, 7, NULL, 0);
                        func_8002AA74(&D_800B803C, obj);
                        func_8005A1CC(&D_8008EBD0, 4, 0xFF, 0xFF);
                    }
                }
                break;
        }
    }
    {
        s16 step = unit->unk2AE;

        unit->unk2AC = (unit->unk2AC + step) & 0xFFF;
    }
    for (i = 0; i < 18; i++) {
        func_8001D184(&unit->unk7A8[i]);
    }
    if (unit->unk580 != NULL && unit->unk580->unkAC != 0 && unit->unk580->unkAC - 10 < D_801F8538) {
        unit->unk580 = NULL;
    }
    unit->unk6C.unk8.unk8 = unit->unk288;
    unit->unk6C.unk34.unk8 = unit->unk288;
    unit->unk6C.unk60.unk0.unk0.unk8 = unit->unk28C;
    if (unit->unk13C.unk8.unk2A == 0) {
        unit->unk13C.unk8.unk24 = 0;
        unit->unk13C.unk8.unk20 = 0;
    }
    if (unit->unk13C.unk34.unk2A == 0) {
        unit->unk13C.unk34.unk24 = 0;
        unit->unk13C.unk34.unk20 = 0;
    }
    if (unit->unk13C.unk60.unk0.unk0.unk2A == 0) {
        unit->unk13C.unk60.unk0.unk0.unk24 = 0;
        unit->unk13C.unk60.unk0.unk0.unk20 = 0;
    }
    if (unit->unk5A4.h.unk0 != 0) {
        if (unit->unk5AE != 3) {
            unit->unk13C.unkA0 = 0;
            func_8005A14C(&D_8008EBD0, 0x19, 0x3C);
        }
        unit->unk13C.unk60.unk0.unk2C = 0;
        unit->unk13C.unk8.unkC = unit->unk5A4.h.unk0 << 8;
        unit->unk13C.unk8.unk18 = unit->unk5A4.h.unk0 << 8;
        unit->unk6C.unk8.unk8 = unit->unk288 * (unit->unk5A4.h.unk0 + 2) * 2;
        unit->unk6C.unk34.unk8 = unit->unk288 * (unit->unk5A4.h.unk0 + 2) * 2;
        unit->unk6C.unk60.unk0.unk0.unk8 = unit->unk28C * unit->unk5A4.h.unk0;
        if (unit->unk13C.unk8.unk2A == 0) {
            unit->unk13C.unk8.unk20 = unit->unk13C.unk8.unkC;
        }
        if (unit->unk13C.unk8.unk24 < 0) {
            unit->unk13C.unk8.unk24 = 0;
        }
        unit->unk5AE = 3;
        if (unit->unk568 != 0 && unit->unk13C.unkA0 > 0x40000) {
            if (D_801F8578 == 1) {
                D_801F8548 = 4;
            }
            unit->unk2B6 = 1;
            func_80028D28(unit, (unit->unk13C.unkA0 * 16) >> 16);
        }
    } else if (unit->unk5AA != 0) {
        dx = unit->unk5C0[0].unk30 + unit->unk5C0[1].unk30 + unit->unk5C0[2].unk30 + unit->unk5C0[3].unk30;
        dz = unit->unk5C0[0].unk32 + unit->unk5C0[1].unk32 + unit->unk5C0[2].unk32 + unit->unk5C0[3].unk32;
        if (unit->unk5AE == 2) {
            unit->unk6C.unk9C += unit->unk13C.unk9C;
            unit->unk6C.unkA0 += unit->unk13C.unkA0;
        } else {
            unit->unk13C.unk8.unk8 = unit->unk6C.unk8.unk8;
            unit->unk13C.unk8.unkC = unit->unk6C.unk8.unkC;
            unit->unk13C.unk8.unk10 = unit->unk6C.unk8.unk10;
            unit->unk13C.unk8.unk14 = unit->unk6C.unk8.unk14;
            unit->unk13C.unk8.unk18 = unit->unk6C.unk8.unk18;
            unit->unk13C.unk8.unk1C = unit->unk6C.unk8.unk1C;
        }
        unit->unk13C.unk9C = 0;
        unit->unk13C.unkA0 = 0;
        if (dx == 0 && dz == 0) {
            angle = (u32) unit->unk6C.unk60.unk0.unk2C >> 12;
        } else {
            angle = ratan2(-dx, dz);
        }
        func_80023388_wrap(&angle);
        unit->unk13C.unk60.unk0.unk2C = angle << 12;
        d = func_8001DA78_dist(dx, dz);
        if (d < 0x200) {
            d = 0x100;
            unit->unk6C.unk8.unk2A = 0;
            unit->unk6C.unk34.unk2A = 0;
        } else {
            unit->unk6C.unk8.unk20 = 0;
            unit->unk6C.unk8.unk2A = 10;
            unit->unk6C.unk34.unk20 = 0;
            unit->unk6C.unk34.unk2A = 10;
        }
        unit->unk13C.unk8.unkC = d << 2;
        if (unit->unk13C.unk8.unk2A == 0) {
            unit->unk13C.unk8.unk20 = unit->unk13C.unk8.unkC;
        }
        if (unit->unk13C.unk8.unk24 < 0) {
            unit->unk13C.unk8.unk24 = 0;
        }
        unit->unk5AE = 2;
    } else if (unit->unk5A4.h.unk2 != 0) {
        unit->unk5AE = 4;
    } else if (unit->unk5A8 != 0 && !(unit->unk540 & 1)) {
        unit->unk5AE = 5;
        if (unit->unk6C.unk8.unk24 != 0 && D_801F8538 > unit->unk5B8 && func_8001F2C8_rand(12) < unit->unk5A8) {
            unit->unk5B8 = D_801F8538 + 30;
            func_8005A1CC(&D_8008EBD0, 9, 0xFF, 0xFF);
            func_80029944(unit, NULL, 9, (rand() << 13) >> 16);
            func_8003ED90(&D_800D8DE8, &unit->unk5C0[0].unk10, 0);
            func_8003ED90(&D_800D8DE8, &unit->unk5C0[1].unk10, 0);
            func_8003ED90(&D_800D8DE8, &unit->unk5C0[2].unk10, 0);
            func_8003ED90(&D_800D8DE8, &unit->unk5C0[3].unk10, 0);
        }
    } else {
        unit->unk5AE = 0;
    }
    if (D_800D8DE8.unk5F8[unit->unk6C.unkBC.vx >> 8][unit->unk6C.unkBC.vz >> 8].unk0 & 0x80) {
        if (unit->unk5BC == 0) {
            func_8005A644(&D_8008EBD0, 7, unit->unk568, 0);
            unit->unk5BC = 1;
        }
    } else {
        unit->unk5BC = 0;
    }
}

void func_8002411C(UnkStruct_800219C4 *unit, s32 weapon, UnkStruct_80043310 *camera, s32 arg3) {
    UnkStruct_8001D124 *w = &unit->unk7A8[weapon];
    UnkStruct_800219C4 *t;
    UnkStruct_800219C4 *to;
    UnkStruct_8002BB90 *msg;
    UnkStruct_8001E154 *beam;
    UnkStruct_8001E62C *shot;
    UnkStruct_8001FADC *obj;
    s16 angle;
    s16 pitch;
    s32 i;

    if (arg3 != 0) {
        if (!func_8001D234(w)) {
            return;
        }
        switch (weapon) {
        case 0:
        case 1:
            t = unit->unk55C;
            if (t != NULL) {
                angle = ratan2((s16) (unit->unk6C.unkBC.vx - t->unk6C.unkBC.vx),
                               -(s16) (unit->unk6C.unkBC.vz - t->unk6C.unkBC.vz));
                func_8001D124(w);
                func_80029944(unit->unk55C, unit, weapon, angle);
                if (weapon == 0) {
                    unit->unk584 |= 0x101;
                } else {
                    unit->unk584 |= 0x202;
                }
                msg = func_8002BB90_new();
                if (msg != NULL) {
                    s16 yaw;

                    msg->unk4 = 4;
                    func_8002411C_heading(&yaw, unit);
                    pitch = (u32) unit->unk248.unk0.unk2C >> 12;
                    msg->unk1C.vz = 0;
                    msg->unk1C.vx = pitch;
                    msg->unk1C.vy = yaw;
                    msg->unk14 = unit->unk6C.unkBC;
                    msg->unk6 = weapon;
                }
                msg = func_8002BB90_new();
                if (msg != NULL) {
                    msg->unk4 = 1;
                    to = unit->unk55C;
                    msg->unk14.vx = to->unk6C.unkBC.vx + to->unk530;
                    msg->unk14.vy = to->unk6C.unkBC.vy + to->unk532;
                    msg->unk14.vz = to->unk6C.unkBC.vz + to->unk534;
                    msg->unk1C.vx = 0;
                    msg->unk1C.vy = 0;
                    msg->unk1C.vz = 0;
                    msg->unk6 = weapon;
                    msg->unk5 = 5;
                    msg->unk8.value = unit->unk55C->unk568;
                    msg->unkC = ((u32) unit->unk55C->unk584 >> 6) & 1;
                }
            }
            break;
        case 4:
            unit->unk584 |= 0x80;
            if (unit->unk5A0 + 7 < D_801F8538) {
                unit->unk5A0 = D_801F8538;
                beam = func_8002AC7C_free(&D_800B8C44);
                if (beam != NULL) {
                    if (unit->unk568 != 0) {
                        func_8001E1E4(beam, unit, camera, 15);
                    } else {
                        func_8001E1E4(beam, unit, camera, 4);
                    }
                    func_8002AC7C(&D_800B8C44, beam);
                    func_8001D124(w);
                }
            }
            break;
        case 7:
            switch (unit->unk8) {
                case 0:
                case 5:
                case 7:
                case 8:
                case 9:
                case 12:
                case 13:
                case 14:
                case 15:
                    break;
                case 1:
                    unit->unk584 |= 0x80;
                    if (D_801F8538 > unit->unk54C) {
                        unit->unk54C = D_801F8538 + 7;
                        beam = func_8002AC7C_free(&D_800B8C44);
                        if (beam != NULL) {
                            if (unit->unk568 != 0) {
                                func_8001E1E4(beam, unit, camera, 7);
                            } else {
                                func_8001E1E4(beam, unit, camera, weapon);
                            }
                            func_8002AC7C(&D_800B8C44, beam);
                            func_8001D124(w);
                        }
                    }
                    break;
                case 2:
                    unit->unk584 |= 8;
                    unit->unk548 = D_801F8538 + 9;
                    func_8001D124(w);
                    if (unit->unk5A4.w == 0) {
                        unit->unk6C.unk8.unk2A = 0;
                        if (unit->unk6C.unk8.unk20 >= 0) {
                            unit->unk6C.unk8.unk20 = unit->unk6C.unk8.unkC;
                            if (unit->unk6C.unk8.unk24 < 0) {
                                unit->unk6C.unk8.unk24 = 0;
                            }
                        } else {
                            unit->unk6C.unk8.unk20 = unit->unk6C.unk8.unk10;
                            if (unit->unk6C.unk8.unk24 > 0) {
                                unit->unk6C.unk8.unk24 = 0;
                            }
                        }
                        unit->unk6C.unk8.unk2A = 9;
                    }
                    break;
                case 3:
                    shot = func_8002AEC4_free(&D_800BA84C);
                    if (shot != NULL) {
                        func_8001E6A8(shot, unit, weapon, &D_80102C9C[1], camera);
                        func_8002AEC4(&D_800BA84C, shot);
                        func_8005A1CC(&D_8008EBD0, 0, 0xFF, 0xFF);
                        func_8001D124(w);
                    }
                    break;
                case 4:
                    i = 0;
                    while (1) {
                        if (i >= 4) {
                            break;
                        }
                        if (D_8009344C[D_801F857C + 1][i] != NULL) {
                            if (i == 0) {
                                func_8001D124(w);
                            }
                            t = D_8009344C[D_801F857C + 1][i];
                            func_80029944(D_8009344C[D_801F857C + 1][i], unit, weapon,
                                          ratan2((s16) (unit->unk6C.unkBC.vx - t->unk6C.unkBC.vx),
                                                 -(s16) (unit->unk6C.unkBC.vz - t->unk6C.unkBC.vz)));
                            unit->unk584 |= 0x204;
                            msg = func_8002BB90_new();
                            if (msg != NULL) {
                                s16 yaw;

                                msg->unk4 = 4;
                                func_8002411C_heading(&yaw, unit);
                                pitch = (u32) unit->unk248.unk0.unk2C >> 12;
                                msg->unk1C.vz = 0;
                                msg->unk1C.vx = pitch;
                                msg->unk1C.vy = yaw;
                                msg->unk14 = unit->unk6C.unkBC;
                                msg->unk6 = weapon;
                            }
                            msg = func_8002BB90_new();
                            if (msg != NULL) {
                                msg->unk4 = 1;
                                to = D_8009344C[D_801F857C + 1][i];
                                msg->unk14.vx = to->unk6C.unkBC.vx + to->unk530;
                                msg->unk14.vy = to->unk6C.unkBC.vy + to->unk532;
                                msg->unk14.vz = to->unk6C.unkBC.vz + to->unk534;
                                msg->unk1C.vx = 0;
                                msg->unk1C.vy = 0;
                                msg->unk1C.vz = 0;
                                msg->unk6 = weapon;
                                msg->unk5 = 5;
                                msg->unk8.value = D_8009344C[D_801F857C + 1][i]->unk568;
                                msg->unkC = ((u32) D_8009344C[D_801F857C + 1][i]->unk584 >> 6) & 1;
                            }
                        }
                        i++;
                    }
                    break;
                case 6:
                    unit->unk584 |= 0x10;
                    shot = func_8002AEC4_free(&D_800BA84C);
                    if (shot != NULL) {
                        func_8001E6A8(shot, unit, weapon, &D_80102C9C[4], camera);
                        func_8002AEC4(&D_800BA84C, shot);
                        func_8001D124(w);
                    }
                    shot = func_8002AEC4_free(&D_800BA84C);
                    if (shot != NULL) {
                        func_8001E6A8(shot, unit, weapon, &D_80102C9C[1], camera);
                        func_8002AEC4(&D_800BA84C, shot);
                        func_8001D124(w);
                    }
                    break;
                case 10:
                    shot = func_8002AEC4_free(&D_800BA84C);
                    if (shot != NULL) {
                        func_8001E6A8(shot, unit, weapon, &D_80102C9C[0], camera);
                        func_8002AEC4(&D_800BA84C, shot);
                        func_8005A1CC(&D_8008EBD0, 0, 0xFF, 0xFF);
                        func_8001D124(w);
                    }
                    break;
                case 11:
                    if (unit->unk55C != NULL) {
                        unit->unk55C->unk584 |= 0x20;
                        unit->unk55C->unk544 = D_801F8538 + 300;
                        t = unit->unk55C;
                        ratan2((s16) (unit->unk6C.unkBC.vx - t->unk6C.unkBC.vx),
                               -(s16) (unit->unk6C.unkBC.vz - t->unk6C.unkBC.vz));
                        func_8001D124(w);
                        if (weapon == 0) {
                            unit->unk584 |= 0x101;
                        } else {
                            unit->unk584 |= 0x202;
                        }
                        msg = func_8002BB90_new();
                        if (msg != NULL) {
                            s16 yaw;

                            msg->unk4 = 4;
                            func_8002411C_heading(&yaw, unit);
                            pitch = (u32) unit->unk248.unk0.unk2C >> 12;
                            msg->unk1C.vz = 0;
                            msg->unk1C.vx = pitch;
                            msg->unk1C.vy = yaw;
                            msg->unk14 = unit->unk6C.unkBC;
                            msg->unk6 = weapon;
                        }
                        msg = func_8002BB90_new();
                        if (msg != NULL) {
                            msg->unk4 = 1;
                            to = unit->unk55C;
                            msg->unk14.vx = to->unk6C.unkBC.vx + to->unk530;
                            msg->unk14.vy = to->unk6C.unkBC.vy + to->unk532;
                            msg->unk14.vz = to->unk6C.unkBC.vz + to->unk534;
                            msg->unk1C.vx = 0;
                            msg->unk1C.vy = 0;
                            msg->unk1C.vz = 0;
                            msg->unk6 = weapon;
                            msg->unk5 = 5;
                            msg->unk8.value = unit->unk55C->unk568;
                            msg->unkC = ((u32) unit->unk55C->unk584 >> 6) & 1;
                        }
                    }
                    break;
            }
            break;
        }
        return;
    }
    if (!func_8001D234(w)) {
        func_8005A1CC(&D_8008EBD0, 5, 0xFF, 0xFF);
        return;
    }
    switch (weapon) {
        default:
            return;
        case 2:
            shot = func_8002AEC4_free(&D_800BA84C);
            if (shot != NULL) {
                func_8001E6A8(shot, unit, weapon, &D_80102C9C[0], camera);
                func_8002AEC4(&D_800BA84C, shot);
                func_8005A1CC(&D_8008EBD0, 1, 0xFF, 0xFF);
                func_8001D124(w);
            }
            return;
        case 3:
            shot = func_8002AEC4_free(&D_800BA84C);
            if (shot != NULL) {
                func_8001E6A8(shot, unit, weapon, &D_80102C9C[1], camera);
                func_8002AEC4(&D_800BA84C, shot);
                func_8005A1CC(&D_8008EBD0, 0, 0xFF, 0xFF);
                func_8001D124(w);
            }
            return;
        case 5:
            unit->unk580 = func_8002AA74_free(&D_800B803C);
            if (unit->unk580 != NULL) {
                func_80021420(unit->unk580, unit, weapon, camera, 0);
                func_8002AA74(&D_800B803C, unit->unk580);
                func_8005A1CC(&D_8008EBD0, 4, 0xFF, 0xFF);
                func_8001D124(w);
            }
            return;
        case 6:
        case 17:
            obj = func_8002AA74_free(&D_800B803C);
            if (obj != NULL) {
                func_80021420(obj, unit, weapon, camera, unit->unk53E);
                func_8002AA74(&D_800B803C, obj);
                func_8005A1CC(&D_8008EBD0, 4, 0xFF, 0xFF);
                func_8001D124(w);
            }
            return;
        case 7:
            switch (unit->unk8) {
                case 1:
                case 2:
                case 3:
                case 4:
                case 6:
                case 10:
                case 11:
                case 12:
                case 13:
                case 14:
                case 15:
                default:
                    return;
                case 0:
                    i = 0;
                    while (1) {
                        if (i >= 4) {
                            break;
                        }
                        obj = func_8002AA74_free(&D_800B803C);
                        if (obj != NULL) {
                            func_80021420(obj, unit, weapon, camera, unit->unk53E);
                            if (D_8009344C[D_801F857C + 1][i] != NULL) {
                                obj->unkB4 = D_8009344C[D_801F857C + 1][i];
                            }
                            func_8002AA74(&D_800B803C, obj);
                            func_8005A1CC(&D_8008EBD0, 4, 0xFF, 0xFF);
                            if (i == 0) {
                                func_8001D124(w);
                            }
                        }
                        i++;
                    }
                    return;
                case 5:
                    unit->unk580 = func_8002AA74_free(&D_800B803C);
                    if (unit->unk580 != NULL) {
                        func_80021420(unit->unk580, unit, 10, camera, 0);
                        func_8002AA74(&D_800B803C, unit->unk580);
                        func_8005A1CC(&D_8008EBD0, 2, 0xFF, 0xFF);
                        break;
                    }
                    return;
                case 7:
                    obj = func_8002AA74_free(&D_800B803C);
                    if (obj != NULL) {
                        func_80021420(obj, unit, weapon, camera, unit->unk53E);
                        func_8002AA74(&D_800B803C, obj);
                        func_8005A1CC(&D_8008EBD0, 4, 0xFF, 0xFF);
                        func_8001D124(w);
                    }
                    unit->unk54C = D_801F8538 + 30;
                    return;
                case 8:
                    unit->unk548 = 1;
                    unit->unk54C = D_801F8538 + 15;
                    obj = func_8002AA74_free(&D_800B803C);
                    if (obj != NULL) {
                        func_80021420(obj, unit, weapon, camera, unit->unk53E);
                        func_8002AA74(&D_800B803C, obj);
                        func_8005A1CC(&D_8008EBD0, 4, 0xFF, 0xFF);
                        func_8001D124(w);
                    }
                    unit->unk548 = 0;
                    obj = func_8002AA74_free(&D_800B803C);
                    if (obj != NULL) {
                        func_80021420(obj, unit, weapon, camera, unit->unk53E);
                        func_8002AA74(&D_800B803C, obj);
                        func_8005A1CC(&D_8008EBD0, 4, 0xFF, 0xFF);
                        func_8001D124(w);
                    }
                    return;
                case 9:
                    shot = func_8002AEC4_free(&D_800BA84C);
                    if (shot != NULL) {
                        func_8001E6A8(shot, unit, weapon, &D_80102C9C[1], camera);
                        func_8002AEC4(&D_800BA84C, shot);
                        func_8005A1CC(&D_8008EBD0, 0, 0xFF, 0xFF);
                        func_8001D124(w);
                    }
                    return;
            }
            break;
        case 9:
            obj = func_8002AA74_free(&D_800B803C);
            if (obj != NULL) {
                func_80021420(obj, unit, weapon, camera, 0);
                func_8002AA74(&D_800B803C, obj);
                func_8005A1CC(&D_8008EBD0, 6, 0xFF, 0xFF);
                func_8001D124(w);
            }
            return;
        case 10:
            obj = func_8002AA74_free(&D_800B803C);
            if (obj != NULL) {
                func_80025344(unit);
                func_80021420(obj, unit, weapon, camera, 0);
                func_8002AA74(&D_800B803C, obj);
                func_8005A1CC(&D_8008EBD0, 2, 0xFF, 0xFF);
                break;
            }
            return;
    }
    func_8005A1CC(&D_8008EBD0, 8, 0xFF, 0xFF);
    func_8001D124(w);
}

void func_80024F7C(UnkStruct_800219C4 *unit) {
    func_8002411C(unit, unit->unk7A0, NULL, 0);
}

void func_80024FA4(UnkStruct_800219C4 *unit) {
    func_8002411C(unit, unit->unk7A4, NULL, 0);
}

void func_80024FCC(UnkStruct_800219C4 *unit, UnkStruct_80043310 *camera) {
    func_8002411C(unit, unit->unk7A0, camera, 0);
    if (func_8001D210(&unit->unk7A8[unit->unk7A0]) != 0) {
        func_800252E0(unit, 1, 1);
    }
}

void func_80025034(UnkStruct_800219C4 *unit, UnkStruct_80043310 *camera) {
    func_8002411C(unit, unit->unk7A4, camera, 0);
    if (func_8001D210(&unit->unk7A8[unit->unk7A4]) != 0) {
        func_80025310(unit, 1, 1);
        if (unit->unk7A4 == 15 || unit->unk7A4 == 4) {
            func_80025310(unit, 1, 1);
        }
    }
}

void func_800250C4(UnkStruct_800219C4 *unit, UnkStruct_80043310 *camera) {
    func_8002411C(unit, unit->unk7A0, camera, 1);
}

void func_800250EC(UnkStruct_800219C4 *unit, UnkStruct_80043310 *camera) {
    func_8002411C(unit, unit->unk7A4, camera, 1);
}

void func_80025114(UnkStruct_800219C4 *unit, s32 *slot, s32 step, s32 skip, s32 which) {
    s32 i;
    s32 s;
    s32 msg;
    s32 count;

    i = 18;
    while (1) {
        i--;
        if (i == -1) {
            break;
        }
        s = *slot + step;
        if (s >= 11) {
            s = 0;
        } else if (s < 0) {
            s = 10;
        }
        *slot = s;
        if (!skip) {
            break;
        }
        if (unit->unk7A8[s].unk0 != 0 && (unit->unk7A8[s].unkA <= 0 || unit->unk7A8[s].unkC > 0)) {
            break;
        }
    }
    msg = 0;
    switch (*slot) {
        case 0:
            msg = 14;
            count = 0;
            break;
        case 1:
            msg = 15;
            count = 0;
            break;
        case 2:
            msg = 11;
            count = 0;
            break;
        case 3:
            msg = 12;
            count = 0;
            break;
        case 4:
            msg = 18;
            count = 0;
            break;
        case 5:
            msg = 21;
            count = 1;
            break;
        case 6:
            msg = 20;
            count = 1;
            break;
        case 7:
            msg = 22;
            count = 1;
            break;
        case 9:
            msg = 23;
            count = 1;
            break;
        case 10:
            msg = 19;
            count = 1;
            break;
        case 15:
            msg = 18;
            count = 0;
            break;
        case 8:
        case 11:
        case 12:
        case 13:
        case 14:
        case 16:
        case 17:
            msg = 0;
            count = 0;
            break;
    }
    if (msg != 0) {
        if (count) {
            func_8005A5E0(&D_8008EBD0, msg, unit->unk568, which + 1, unit->unk7A8[*slot].unkC);
        } else {
            func_8005A644(&D_8008EBD0, msg, unit->unk568, which + 1);
        }
    }
    func_8005A1CC(&D_8008EBD0, 28, 0xFF, 0xFF);
}

void func_800252E0(UnkStruct_800219C4 *unit, s32 step, s32 skip) {
    func_80025114(unit, &unit->unk7A0, step, skip, 0);
}

void func_80025310(UnkStruct_800219C4 *unit, s32 step, s32 skip) {
    func_80025114(unit, &unit->unk7A4, step, skip, 1);
}

void func_80025344(UnkStruct_800219C4 *unit) {
    func_80025370(unit, unit->unk20C.unk0.unk2C >> 12);
}

void func_80025370(UnkStruct_800219C4 *unit, s16 angle) {
    unit->unk3F0[0].unk28 = ((trig_cos(angle) * 3) >> 9) << 12;
    unit->unk3F0[2].unk28 = ((trig_sin(angle) * 3) >> 9) << 12;
}

void func_80025410(UnkStruct_800219C4 *unit) {
    unit->unk3F0[1].unk28 = 0x40000;
    unit->unk3F0[2].unk28 = 0x40000;
    unit->unk3C4.unk28 = 0x40000;
}

void func_80025424(UnkStruct_800219C4 *unit) {
    unit->unk3F0[1].unk10 += 16;
    unit->unk3F0[1].unk14 -= 16;
    unit->unk3F0[2].unk10 += 16;
    unit->unk3F0[2].unk14 -= 16;
    unit->unk3C4.unk10 += 16;
    unit->unk3C4.unk14 -= 16;
}

static inline void func_80025A70_move(UnkStruct_80058058 *f) {
    s32 v;
    s16 angle;
    s16 *pa;

    v = (f->unkCC * f->unk8.unk24 * trig_cos(f->unkB4.vx)) >> 12;
    if (v != 0) {
        s32 sn = trig_sin(f->unkB4.vy);
        s32 cs = trig_cos(f->unkB4.vy);

        f->unk9C -= D_801F8540 * ((v * sn) >> 12);
        f->unkA0 += D_801F8540 * ((v * cs) >> 12);
    }
    pa = &angle; /* angle lives on the stack, as in 46130 */
    *pa = (f->unkB4.vy + 0x400) & 0xFFF;
    v = (f->unkCC * f->unk34.unk24 * trig_cos(f->unkB4.vz)) >> 12;
    if (v != 0) {
        s32 sn = trig_sin(angle);
        s32 cs = trig_cos(angle);

        f->unk9C -= D_801F8540 * ((v * sn) >> 12);
        f->unkA0 += D_801F8540 * ((v * cs) >> 12);
    }
    if (f->unk9C < f->unkA4) {
        f->unk9C = f->unkA4;
    } else if (f->unkA8 < f->unk9C) {
        f->unk9C = f->unkA8;
    }
    if (f->unkA0 < f->unkAC) {
        f->unkA0 = f->unkAC;
    } else if (f->unkB0 < f->unkA0) {
        f->unkA0 = f->unkB0;
    }
    f->unkBC.vx = f->unk9C >> 12;
    f->unkBC.vz = f->unkA0 >> 12;
    f->unkB4.vy = f->unk60.unk0.unk2C >> 12;
}

static inline s32 func_80025470_blocked(SVECTOR *pos) {
    s32 cx = pos->vx >> 8;
    s32 cz = pos->vz >> 8;
    UnkStruct_800D8DE8_5F8 *cell = &D_800D8DE8.unk5F8[cx][cz];
    s16 y = pos->vy;
    s16 h;

    if ((cell->unk0 & 0x7000) == 0x2000) {
        return 1;
    }
    if (cell->unk2 != 0 && ((cell->unk2 & 0xF000) == 0x1000 || (cell->unk2 & 0xF00) == 0x100 ||
                            (cell->unk2 & 0xF0) == 0x10 || (cell->unk2 & 0xF) == 1)) {
        if ((cell->unk0 & 0x7000) == 0x1000) {
            return cell->unk10.unk1000->unk0 < y;
        }
        return 1;
    }
    if ((cell->unk0 & 0x7000) == 0x1000) {
        h = cell->unk10.unk1000->unk0;
        if (h < y) {
            return y < h + 0x80;
        }
    }
    return 0;
}

void func_80025470(UnkStruct_800219C4 *unit) {
    s32 i;

    if (unit->unk6C.unk8.unk24 != 0 || unit->unk6C.unk34.unk24 != 0) {
        unit->unk6C.unk8.unk24 = -unit->unk6C.unk8.unk24;
        unit->unk6C.unk34.unk24 = -unit->unk6C.unk34.unk24;
    } else {
        if (unit->unk6C.unkBC.vx > D_800D8DE8.unk1C >> 1 && unit->unk6C.unkBC.vz > D_800D8DE8.unk1E >> 1) {
            unit->unk6C.unkB4.vy = 0x600;
            unit->unk6C.unk60.unk0.unk2C = 0x600 << 12;
        } else if (unit->unk6C.unkBC.vx < D_800D8DE8.unk1C >> 1 && unit->unk6C.unkBC.vz < D_800D8DE8.unk1E >> 1) {
            unit->unk6C.unkB4.vy = 0xE00;
            unit->unk6C.unk60.unk0.unk2C = 0xE00 << 12;
        } else if (unit->unk6C.unkBC.vx < D_800D8DE8.unk1C >> 1 && unit->unk6C.unkBC.vz > D_800D8DE8.unk1E >> 1) {
            unit->unk6C.unkB4.vy = 0xA00;
            unit->unk6C.unk60.unk0.unk2C = 0xA00 << 12;
        } else if (unit->unk6C.unkBC.vx > D_800D8DE8.unk1C >> 1 && unit->unk6C.unkBC.vz < D_800D8DE8.unk1E >> 1) {
            unit->unk6C.unkB4.vy = 0x200;
            unit->unk6C.unk60.unk0.unk2C = 0x200 << 12;
        }
        unit->unk6C.unk8.unk24 = unit->unk6C.unk8.unk18;
    }
    i = 0;
    while (1) {
        if (i >= 60) {
            break;
        }
        unit->unk6C.unkC4 = unit->unk6C.unkBC;
        func_80025A70_move(&unit->unk6C);
        if (!func_80025470_blocked(&unit->unk6C.unkBC)) {
            break;
        }
        i++;
    }
}

void func_800259C8(UnkStruct_800219C4 *unit) {
    if (unit->unk5C0[0].unk24 != 0) {
        if (unit->unk5C0[1].unk24 == 0 || unit->unk5C0[0].unk18.unkA > unit->unk5C0[1].unk18.unkA) {
            func_80026A58(unit);
        } else {
            func_800272DC(unit);
        }
    } else if (unit->unk5C0[1].unk24 != 0) {
        func_800272DC(unit);
    } else if (unit->unk5AC == 0) {
        unit->unk6EC[0].unk28 = (s16) D_800D45C8[4] << 12;
        func_80025A70(unit);
    }
}

void func_80025A70(UnkStruct_800219C4 *unit) {
    if (unit->unk6C.unk8.unk24 > 0) {
        unit->unk6C.unk8.unk24 = -unit->unk6C.unk8.unk24;
    } else if (unit->unk6C.unk8.unk24 < 0) {
        unit->unk6C.unk8.unk24 *= 2;
    } else {
        unit->unk6C.unk8.unk24 = unit->unk6C.unk8.unk1C >> 2;
    }
    unit->unk6C.unk8.unk20 = 0;
    if (unit->unk6C.unk34.unk2A == 0) {
        unit->unk6C.unk34.unk24 = 0;
        unit->unk6C.unk34.unk20 = 0;
    }
    unit->unk6C.unkC4 = unit->unk6C.unkBC;
    func_80025A70_move(&unit->unk6C);
}

void func_80025DEC(UnkStruct_800219C4 *unit) {
    if (unit->unk5C0[2].unk24 != 0) {
        if (unit->unk5C0[3].unk24 == 0 || unit->unk5C0[2].unk18.unkA > unit->unk5C0[1].unk18.unkA) {
            func_8002837C(unit);
        } else {
            func_80027B24(unit);
        }
    } else if (unit->unk5C0[1].unk24 != 0) {
        func_80027B24(unit);
    } else if (unit->unk5AC == 0) {
        unit->unk6EC[2].unk28 = (s16) D_800D45C8[4] << 12;
        func_80025E94(unit);
    }
}

void func_80025E94(UnkStruct_800219C4 *unit) {
    if (unit->unk6C.unk8.unk24 < 0) {
        unit->unk6C.unk8.unk24 = -unit->unk6C.unk8.unk24;
    } else if (unit->unk6C.unk8.unk24 > 0) {
        unit->unk6C.unk8.unk24 *= 2;
    } else {
        unit->unk6C.unk8.unk24 = unit->unk6C.unk8.unk18 >> 2;
    }
    unit->unk6C.unk8.unk20 = 0;
    if (unit->unk6C.unk34.unk2A == 0) {
        unit->unk6C.unk34.unk24 = 0;
        unit->unk6C.unk34.unk20 = 0;
    }
    unit->unk6C.unkC4 = unit->unk6C.unkBC;
    func_80025A70_move(&unit->unk6C);
}

void func_80026210(UnkStruct_800219C4 *unit) {
    if (unit->unk5C0[1].unk24 != 0) {
        if (unit->unk5C0[3].unk24 == 0 || unit->unk5C0[3].unk18.unkA <= unit->unk5C0[1].unk18.unkA) {
            func_800272DC(unit);
        } else {
            func_80027B24(unit);
        }
    } else if (unit->unk5C0[3].unk24 != 0) {
        func_80027B24(unit);
    } else if (unit->unk5AC == 0) {
        unit->unk6EC[1].unk28 = (s16) D_800D45C8[4] << 12;
        func_800262B8(unit);
    }
}

void func_800262B8(UnkStruct_800219C4 *unit) {
    if (unit->unk6C.unk34.unk24 > 0) {
        unit->unk6C.unk34.unk24 = unit->unk6C.unk34.unk24 * 2;
    } else if (unit->unk6C.unk34.unk24 < 0) {
        unit->unk6C.unk34.unk24 = -unit->unk6C.unk34.unk24;
    } else {
        unit->unk6C.unk34.unk24 = unit->unk6C.unk34.unk18 >> 2;
    }
    unit->unk6C.unk34.unk20 = 0;
    if (unit->unk6C.unk8.unk2A == 0) {
        unit->unk6C.unk8.unk24 = 0;
        unit->unk6C.unk8.unk20 = 0;
    }
    unit->unk6C.unkC4 = unit->unk6C.unkBC;
    func_80025A70_move(&unit->unk6C);
}

void func_80026634(UnkStruct_800219C4 *unit) {
    if (unit->unk5C0[0].unk24 != 0) {
        if (unit->unk5C0[2].unk24 == 0 || unit->unk5C0[2].unk18.unkA <= unit->unk5C0[0].unk18.unkA) {
            func_80026A58(unit);
        } else {
            func_8002837C(unit);
        }
    } else if (unit->unk5C0[3].unk24 != 0) {
        func_8002837C(unit);
    } else if (unit->unk5AC == 0) {
        unit->unk6EC[3].unk28 = (s16) D_800D45C8[4] << 12;
        func_800266DC(unit);
    }
}

void func_800266DC(UnkStruct_800219C4 *unit) {
    if (unit->unk6C.unk34.unk24 < 0) {
        unit->unk6C.unk34.unk24 = unit->unk6C.unk34.unk24 * 2;
    } else if (unit->unk6C.unk34.unk24 > 0) {
        unit->unk6C.unk34.unk24 = -unit->unk6C.unk34.unk24;
    } else {
        unit->unk6C.unk34.unk24 = unit->unk6C.unk34.unk1C >> 2;
    }
    unit->unk6C.unk34.unk20 = 0;
    if (unit->unk6C.unk8.unk2A == 0) {
        unit->unk6C.unk8.unk24 = 0;
        unit->unk6C.unk8.unk20 = 0;
    }
    unit->unk6C.unkC4 = unit->unk6C.unkBC;
    func_80025A70_move(&unit->unk6C);
}

/* Pushes pos k along angle and moves the unit there (the four
   unk5C0 functions: func_80026A58, func_800272DC, func_80027B24,
   func_8002837C). */
static inline void func_80026A58_push(UnkStruct_800219C4 *unit, SVECTOR *pos, s16 k, s16 angle) {
    pos->vx -= (k * trig_sin(angle)) >> 12;
    pos->vz += (k * trig_cos(angle)) >> 12;
    func_80058104(&unit->unk6C, *pos);
}

/* Turns the unit's heading by n. */
static inline void func_80026A58_turn(UnkStruct_800219C4 *unit, s32 n) {
    unit->unk6C.unk60.unk0.unk2C = (((unit->unk6C.unk60.unk0.unk2C >> 12) + n) & 0xFFF) << 12;
}

/* The turn from angle a[0] to angle a[1], -0x800..0x800, as 2E710's
   func_800406AC_turn but unconverted (the callers make it an s16). */
static inline s32 func_80026A58_diff(s16 *a) {
    s16 d;
    s32 r;

    a[0] &= 0xFFF;
    a[1] &= 0xFFF;
    d = a[1] - a[0];
    if (d > 0x800) {
        r = d - 0x1000;
    } else if (d < -0x800) {
        r = d + 0x1000;
    } else {
        r = d;
    }
    return r;
}

void func_80026A58(UnkStruct_800219C4 *unit) {
    s16 ang[2];
    s32 d1;
    s16 d2;
    s32 h;
    s32 sp;
    s32 dir;
    s32 side;
    s32 f;
    s16 n;
    s32 t;

    if (unit->unk5C0[0].unk24 != 0) {
        if (unit->unk5C0[3].unk2E == 1 && unit->unk5C0[1].unk2E != 1 && unit->unk5C0[2].unk2E != 1) {
            s32 a = unit->unk5C0[0].unk18.unk8;
            s32 b = unit->unk6C.unkB4.vy;
            s32 lo = a - 0x400;

            ang[0] = b;
            ang[1] = a + 0x400;
            d1 = (s16) func_80026A58_diff(ang);
            ang[0] = b;
            ang[1] = lo;
            d2 = func_80026A58_diff(ang);
            func_80026A58_turn(unit, (u16) (d1 >= 0 ? d1 : -d1) < (u16) (d2 < 0 ? -d2 : d2) ? d1 >> 2 : d2 >> 2);
            if (unit->unk6C.unk34.unk2A == 0) {
                unit->unk6C.unk34.unk24 = 0;
                unit->unk6C.unk34.unk20 = 0;
            }
            return;
        }
        h = unit->unk6C.unkB4.vy;
        sp = unit->unk6C.unk8.unk24;
        dir = (h + unit->unk5C0[0].unk28) & 0xFFF;
        if (sp < 0) {
            h = (h + 0x800) & 0xFFF;
        }
        side = unit->unk5C0[0].unk18.unk8;
        if (((side - h) & 0xFFF) > 0x400 || sp == 0) {
            SVECTOR pos;

            pos = unit->unk6C.unkBC;
            func_80026A58_push(unit, &pos, unit->unk5C0[0].unk18.unkA + 5, (side + 0x800) & 0xFFF);
            if (unit->unk6C.unk34.unk2A == 0) {
                unit->unk6C.unk34.unk24 = 0;
                unit->unk6C.unk34.unk20 = 0;
            }
        } else {
            s32 u = (dir - h) & 0xFFF;
            s32 x = (side - dir) & 0xFFF;

            if (u < 0x800 && x < 0x800) {
                SVECTOR pos;

                f = (x << 12) / (0x400 - unit->unk5C0[0].unk28);
                if (f > 0x1000) {
                    f = 0x1000;
                }
                ang[0] = h;
                ang[1] = side - 0x414;
                n = func_80026A58_diff(ang);
                t = n >> 2;
                f = (sp * f) >> 12;
                func_80025370(unit, (side + 0x800) & 0xFFF);
                unit->unk6C.unk8.unk24 = f;
                pos = unit->unk6C.unkBC;
                func_80026A58_push(unit, &pos, unit->unk5C0[0].unk18.unkA + 5, (side + 0x800) & 0xFFF);
                func_80026A58_turn(unit, t);
            } else {
                SVECTOR pos;
                s32 turn;

                f = h; /* fake: f, otherwise the speed factor, as a copy of h raises f's allocation priority above unit's (f in s1, unit in s2, as in the original) */
                turn = side - f;
                turn <<= 20;
                turn >>= 21;
                unit->unk6C.unk60.unk0.unk0.unk24 = 0;
                unit->unk6C.unk60.unk0.unk0.unk20 = 0;
                func_80026A58_turn(unit, turn);
                func_80025370(unit, (side + 0x800) & 0xFFF);
                pos = unit->unk6C.unkBC;
                func_80026A58_push(unit, &pos, unit->unk5C0[0].unk18.unkA + 5, (side + 0x800) & 0xFFF);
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
                unit->unk6C.unk8.unk2A = 15;
                unit->unk6C.unk34.unk2A = 15;
                unit->unk6C.unk60.unk0.unk0.unk2A = 15;
            }
        }
    } else if (unit->unk5AC == 0) {
        unit->unk6EC[0].unk28 = (s16) (D_800D45C8[4] >> 1) << 12;
        unit->unk6EC[3].unk28 = (s16) (D_800D45C8[4] >> 1) << 12;
        func_80027120(unit);
        func_800266DC(unit);
        func_80025A70(unit);
    }
}

static inline void func_80027120_turn(UnkStruct_80057DE8 *a) {
    a->unk0.unk2C += D_801F8540 * a->unk0.unk0.unk24;
    if (a->unk0.unk30 == a->unk0.unk34) {
        a->unk0.unk2C &= 0xFFFFFF;
        a->unk38 = a->unk0.unk2C & 0xFFFFFF;
        if (a->unk38 > 0x800000) {
            a->unk38 += 0xFF000000;
        }
    } else {
        a->unk0.unk2C &= 0xFFFFFF;
        if (a->unk0.unk2C > 0x800000) {
            a->unk0.unk2C += 0xFF000000;
        }
        if (a->unk0.unk2C < a->unk0.unk30) {
            a->unk0.unk2C = a->unk0.unk30;
        } else if (a->unk0.unk2C > a->unk0.unk34) {
            a->unk0.unk2C = a->unk0.unk34;
        }
        a->unk38 = a->unk0.unk2C;
        a->unk0.unk2C &= 0xFFFFFF;
    }
}

static inline void func_80027120_spin(UnkStruct_800219C4 *unit, s32 start) {
    UnkStruct_80057DE8 *a = &unit->unk6C.unk60;

    unit->unk6C.unk60.unk0.unk0.unk20 = 0;
    unit->unk6C.unk60.unk0.unk0.unk24 = start;
    if ((unit->unk6C.unk60.unk0.unk0.unk2A -= D_801F8540) < 0) {
        unit->unk6C.unk60.unk0.unk0.unk2A = 0;
    }
    unit->unk6C.unk60.unk0.unk0.unk24 += D_801F8540 * (unit->unk6C.unk60.unk0.unk0.unk20 - ((unit->unk6C.unk60.unk0.unk0.unk24 * unit->unk6C.unk60.unk0.unk0.unk8) >> 12));
    if (unit->unk6C.unk60.unk0.unk0.unk28 == 0) {
        if (unit->unk6C.unk60.unk0.unk0.unk24 < unit->unk6C.unk60.unk0.unk0.unk1C) {
            unit->unk6C.unk60.unk0.unk0.unk24 = unit->unk6C.unk60.unk0.unk0.unk1C;
        } else if (unit->unk6C.unk60.unk0.unk0.unk24 > unit->unk6C.unk60.unk0.unk0.unk18) {
            unit->unk6C.unk60.unk0.unk0.unk24 = unit->unk6C.unk60.unk0.unk0.unk18;
        }
    } else if ((unit->unk6C.unk60.unk0.unk0.unk24 < 0 && unit->unk6C.unk60.unk0.unk0.unk20 < 0) ||
               (unit->unk6C.unk60.unk0.unk0.unk24 > 0 && unit->unk6C.unk60.unk0.unk0.unk20 > 0)) {
        a->unk0.unk0.unk24 = 0;
        a->unk0.unk0.unk20 = 0;
    }
    func_80027120_turn(a);
}

void func_80027120(UnkStruct_800219C4 *unit) {
    func_80027120_spin(unit, unit->unk6C.unk60.unk0.unk0.unk1C);
}

void func_800272DC(UnkStruct_800219C4 *unit) {
    s16 ang[2];
    s32 d1;
    s16 d2;
    s32 h;
    s32 sp;
    s32 dir;
    s32 side;
    s32 f;
    s16 n;
    s32 t;
    s32 k;

    if (unit->unk5C0[1].unk24 != 0) {
        if (unit->unk5C0[2].unk2E == 1 && unit->unk5C0[0].unk2E != 1 && unit->unk5C0[3].unk2E != 1) {
            s32 a = unit->unk5C0[1].unk18.unk8;
            s32 b = unit->unk6C.unkB4.vy;
            s32 lo = a - 0x400;

            ang[0] = b;
            ang[1] = a + 0x400;
            d1 = (s16) func_80026A58_diff(ang);
            ang[0] = b;
            ang[1] = lo;
            d2 = func_80026A58_diff(ang);
            func_80026A58_turn(unit, (u16) (d1 >= 0 ? d1 : -d1) < (u16) (d2 < 0 ? -d2 : d2) ? d1 >> 2 : d2 >> 2);
            if (unit->unk6C.unk34.unk2A == 0) {
                unit->unk6C.unk34.unk24 = 0;
                unit->unk6C.unk34.unk20 = 0;
            }
            return;
        }
        h = unit->unk6C.unkB4.vy;
        sp = unit->unk6C.unk8.unk24;
        dir = (h + unit->unk5C0[1].unk28) & 0xFFF;
        if (sp < 0) {
            h = (h + 0x800) & 0xFFF;
        }
        side = unit->unk5C0[1].unk18.unk8;
        if (((h - side) & 0xFFF) > 0x400 || sp == 0) {
            SVECTOR pos;

            pos = unit->unk6C.unkBC;
            func_80026A58_push(unit, &pos, unit->unk5C0[1].unk18.unkA + 5, (side + 0x800) & 0xFFF);
            if (unit->unk6C.unk34.unk2A == 0) {
                unit->unk6C.unk34.unk24 = 0;
                unit->unk6C.unk34.unk20 = 0;
            }
        } else {
            s32 u = (h - dir) & 0xFFF;
            s32 x = (dir - side) & 0xFFF;

            if (u < 0x800 && x < 0x800) {
                SVECTOR pos;

                f = (x << 12) / (unit->unk5C0[1].unk28 - 0xC00);
                if (f > 0x1000) {
                    f = 0x1000;
                }
                k = h - 0x410;
                t = (side - k) & 0xFFF;
                t >>= 2;
                t += 5;
                sp = (sp * f) >> 12;
                func_80025370(unit, (side + 0x800) & 0xFFF);
                unit->unk6C.unk8.unk24 = sp;
                pos = unit->unk6C.unkBC;
                func_80026A58_push(unit, &pos, unit->unk5C0[1].unk18.unkA + 5, (side + 0x800) & 0xFFF);
                sp = t; /* fake: sp (dead here) as a copy of t, with the copy of h below, raises sp's allocation priority above unit's (sp in s1, unit in s2, as in the original) */
                func_80026A58_turn(unit, sp);
            } else {
                SVECTOR pos;

                sp = h; /* fake: sp (dead here) as a copy of h: see the copy of t above */
                dir = side - sp;
                dir <<= 20;
                dir >>= 21;
                unit->unk6C.unk60.unk0.unk0.unk24 = 0;
                unit->unk6C.unk60.unk0.unk0.unk20 = 0;
                func_80026A58_turn(unit, dir);
                func_80025370(unit, (side + 0x800) & 0xFFF);
                pos = unit->unk6C.unkBC;
                func_80026A58_push(unit, &pos, unit->unk5C0[1].unk18.unkA + 5, (side + 0x800) & 0xFFF);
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
                unit->unk6C.unk8.unk2A = 15;
                unit->unk6C.unk34.unk2A = 15;
                unit->unk6C.unk60.unk0.unk0.unk2A = 15;
            }
        }
    } else if (unit->unk5AC == 0) {
        unit->unk6EC[0].unk28 = (s16) (D_800D45C8[4] >> 1) << 12;
        unit->unk6EC[1].unk28 = (s16) (D_800D45C8[4] >> 1) << 12;
        func_80027968(unit);
        func_800262B8(unit);
        func_80025A70(unit);
    }
}

void func_80027968(UnkStruct_800219C4 *unit) {
    func_80027120_spin(unit, unit->unk6C.unk60.unk0.unk0.unk18);
}

void func_80027B24(UnkStruct_800219C4 *unit) {
    s16 ang[2];
    s32 d1;
    s16 d2;
    s32 h;
    s32 sp;
    s32 dir;
    s32 side;
    s32 f;
    s16 n;
    s32 t;

    if (unit->unk5C0[3].unk24 != 0) {
        if (unit->unk5C0[0].unk2E == 1 && unit->unk5C0[1].unk2E != 1 && unit->unk5C0[2].unk2E != 1) {
            s32 a = unit->unk5C0[3].unk18.unk8;
            s32 b = unit->unk6C.unkB4.vy;
            s32 lo = a - 0x400;

            ang[0] = b;
            ang[1] = a + 0x400;
            d1 = (s16) func_80026A58_diff(ang);
            ang[0] = b;
            ang[1] = lo;
            d2 = func_80026A58_diff(ang);
            func_80026A58_turn(unit, (u16) (d1 >= 0 ? d1 : -d1) < (u16) (d2 < 0 ? -d2 : d2) ? d1 >> 2 : d2 >> 2);
            unit->unk6C.unk34.unk24 = 0;
            return;
        }
        h = unit->unk6C.unkB4.vy;
        sp = unit->unk6C.unk8.unk24;
        dir = (h + unit->unk5C0[3].unk28) & 0xFFF;
        if (sp < 0) {
            h = (h + 0x800) & 0xFFF;
        }
        side = unit->unk5C0[3].unk18.unk8;
        if (((side - h) & 0xFFF) > 0x400 || sp == 0) {
            SVECTOR pos;

            pos = unit->unk6C.unkBC;
            func_80026A58_push(unit, &pos, unit->unk5C0[3].unk18.unkA + 5, (side + 0x800) & 0xFFF);
            unit->unk6C.unk34.unk24 = 0;
        } else {
            s32 u = (dir - h) & 0xFFF;
            s32 x = (side - dir) & 0xFFF;

            if (u < 0x800 && x < 0x800) {
                SVECTOR pos;

                f = (x << 12) / (0xC00 - unit->unk5C0[3].unk28);
                if (f > 0x1000) {
                    f = 0x1000;
                }
                ang[0] = h;
                ang[1] = side - 0x414;
                n = func_80026A58_diff(ang);
                t = n >> 2;
                f = (sp * f) >> 12;
                func_80025370(unit, (side + 0x800) & 0xFFF);
                unit->unk6C.unk8.unk24 = f;
                pos = unit->unk6C.unkBC;
                func_80026A58_push(unit, &pos, unit->unk5C0[3].unk18.unkA + 5, (side + 0x800) & 0xFFF);
                func_80026A58_turn(unit, t);
            } else {
                SVECTOR pos;
                s32 turn;

                f = h; /* fake: f, otherwise the speed factor, as a copy of h raises f's allocation priority above unit's (f in s1, unit in s2, as in the original) */
                turn = side - f;
                turn <<= 20;
                turn >>= 21;
                unit->unk6C.unk60.unk0.unk0.unk24 = 0;
                unit->unk6C.unk60.unk0.unk0.unk20 = 0;
                func_80026A58_turn(unit, turn);
                func_80025370(unit, (side + 0x800) & 0xFFF);
                pos = unit->unk6C.unkBC;
                func_80026A58_push(unit, &pos, unit->unk5C0[3].unk18.unkA + 5, (side + 0x800) & 0xFFF);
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
                unit->unk6C.unk8.unk2A = 15;
                unit->unk6C.unk34.unk2A = 15;
                unit->unk6C.unk60.unk0.unk0.unk2A = 15;
            }
        }
    } else if (unit->unk5AC == 0) {
        unit->unk6EC[2].unk28 = (s16) (D_800D45C8[4] >> 1) << 12;
        unit->unk6EC[1].unk28 = (s16) (D_800D45C8[4] >> 1) << 12;
        func_800281C0(unit);
        func_800262B8(unit);
        func_80025E94(unit);
    }
}

void func_800281C0(UnkStruct_800219C4 *unit) {
    func_80027120_spin(unit, unit->unk6C.unk60.unk0.unk0.unk1C);
}

void func_8002837C(UnkStruct_800219C4 *unit) {
    s16 ang[2];
    s32 d1;
    s16 d2;
    s32 h;
    s32 sp;
    s32 dir;
    s32 side;
    s32 f;
    s16 n;
    s32 t;

    if (unit->unk5C0[2].unk24 != 0) {
        if (unit->unk5C0[1].unk2E == 1 && unit->unk5C0[0].unk2E != 1 && unit->unk5C0[3].unk2E != 1) {
            s32 a = unit->unk5C0[2].unk18.unk8;
            s32 b = unit->unk6C.unkB4.vy;
            s32 lo = a - 0x400;

            ang[0] = b;
            ang[1] = a + 0x400;
            d1 = (s16) func_80026A58_diff(ang);
            ang[0] = b;
            ang[1] = lo;
            d2 = func_80026A58_diff(ang);
            func_80026A58_turn(unit, (u16) (d1 >= 0 ? d1 : -d1) < (u16) (d2 < 0 ? -d2 : d2) ? d1 >> 2 : d2 >> 2);
            unit->unk6C.unk34.unk24 = 0;
            return;
        }
        h = unit->unk6C.unkB4.vy;
        sp = unit->unk6C.unk8.unk24;
        dir = (h + unit->unk5C0[2].unk28) & 0xFFF;
        if (sp < 0) {
            h = (h + 0x800) & 0xFFF;
        }
        side = unit->unk5C0[2].unk18.unk8;
        if (((h - side) & 0xFFF) > 0x400 || sp == 0) {
            SVECTOR pos;

            pos = unit->unk6C.unkBC;
            func_80026A58_push(unit, &pos, unit->unk5C0[2].unk18.unkA + 5, (side + 0x800) & 0xFFF);
            unit->unk6C.unk34.unk24 = 0;
        } else {
            s32 u = (h - dir) & 0xFFF;
            s32 x = (dir - side) & 0xFFF;

            if (u < 0x800 && x < 0x800) {
                SVECTOR pos;

                f = (x << 12) / (unit->unk5C0[2].unk28 - 0x400);
                if (f > 0x1000) {
                    f = 0x1000;
                }
                ang[0] = h;
                ang[1] = side + 0x414;
                n = func_80026A58_diff(ang);
                t = n >> 2;
                f = (sp * f) >> 12;
                func_80025370(unit, (side + 0x800) & 0xFFF);
                unit->unk6C.unk8.unk24 = f;
                pos = unit->unk6C.unkBC;
                func_80026A58_push(unit, &pos, unit->unk5C0[2].unk18.unkA + 5, (side + 0x800) & 0xFFF);
                func_80026A58_turn(unit, t);
            } else {
                SVECTOR pos;
                s32 turn;

                f = h; /* fake: f, otherwise the speed factor, as a copy of h raises f's allocation priority above unit's (f in s1, unit in s2, as in the original) */
                turn = side - f;
                turn <<= 20;
                turn >>= 21;
                unit->unk6C.unk60.unk0.unk0.unk24 = 0;
                unit->unk6C.unk60.unk0.unk0.unk20 = 0;
                func_80026A58_turn(unit, turn);
                func_80025370(unit, (side + 0x800) & 0xFFF);
                pos = unit->unk6C.unkBC;
                func_80026A58_push(unit, &pos, unit->unk5C0[2].unk18.unkA + 5, (side + 0x800) & 0xFFF);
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
                unit->unk6C.unk8.unk2A = 15;
                unit->unk6C.unk34.unk2A = 15;
                unit->unk6C.unk60.unk0.unk0.unk2A = 15;
            }
        }
    } else if (unit->unk5AC == 0) {
        unit->unk6EC[2].unk28 = (s16) (D_800D45C8[4] >> 1) << 12;
        unit->unk6EC[3].unk28 = (s16) (D_800D45C8[4] >> 1) << 12;
        func_80028A14(unit);
        func_800266DC(unit);
        func_80025E94(unit);
    }
}

void func_80028A14(UnkStruct_800219C4 *unit) {
    func_80027120_spin(unit, unit->unk6C.unk60.unk0.unk0.unk18);
}

void func_80028BD0(UnkStruct_800219C4 *unit) {
    UnkStruct_8001F550 *q;

    if (unit->unk568 == 0 && !(unit->unk540 & 0x400)) {
        q = func_8002B370_free(&D_800D0B6C);
        if (q != NULL) {
            func_8001F584(q, unit, 1);
            func_8002B370(&D_800D0B6C, q);
        }
    }
}

void func_80028C44(UnkStruct_800219C4 *unit) {
    UnkStruct_8001F550 *q;

    if (unit->unk568 == 0 && !(unit->unk540 & 0x400)) {
        if (D_801F8860 == &unit->unk8EC || list_linked(&unit->unk8EC.unk0)) {
            unit->unk8EC.unk18 += 15;
            q = func_8002B370_free(&D_800D0B6C);
            if (q != NULL) {
                func_8001F584(q, unit, 1);
                func_8002B370(&D_800D0B6C, q);
            }
        } else {
            func_8001F6BC(&unit->unk8EC, unit, &D_80102C9C[4], &D_80102C9C[7]);
            func_8001F7DC(&unit->unk8EC);
        }
    }
}

void func_80028D28(UnkStruct_800219C4 *unit, s32 dy) {
    UnkStruct_80057E58 *e;
    s16 rx;
    s16 ry;

    if (D_801F88E0 != &unit->unk2B8.unk0 && !list_linked(&unit->unk2B8.unk0)) {
        e = &unit->unk2B8;
        rx = unit->unk6C.unkB4.vx;
        unit->unk310[0].unk0.unk34 = 0;
        unit->unk310[0].unk0.unk30 = 0;
        unit->unk310[0].unk0.unk0.unk24 = 0;
        unit->unk310[0].unk0.unk0.unk18 = 0;
        unit->unk310[1].unk0.unk34 = 0;
        unit->unk310[1].unk0.unk30 = 0;
        unit->unk310[1].unk0.unk0.unk24 = 0x40000;
        unit->unk310[1].unk0.unk0.unk18 = 0x40000;
        unit->unk310[2].unk0.unk34 = 0;
        unit->unk310[2].unk0.unk30 = 0;
        unit->unk310[2].unk0.unk0.unk24 = 0;
        unit->unk310[2].unk0.unk0.unk18 = 0;
        unit->unk310[0].unk0.unk2C = rx << 12;
        unit->unk310[1].unk0.unk2C = ((u16) unit->unk6C.unkB4.vy << 16) >> 4;
        unit->unk310[2].unk0.unk2C = ((u16) unit->unk6C.unkB4.vz << 16) >> 4;
        ry = unit->unk6C.unkB4.vy;
        unit->unk6C.unkBC.vy += dy;
        func_80057EE4(e, &unit->unk6C.unkBC, 0, rx, ry);
        e->unk8.unk0.unk20 = 0x800;
        func_80057E58(e);
        func_80057DE8(&unit->unk310[0]);
        func_80057DE8(&unit->unk310[1]);
        func_80057DE8(&unit->unk310[2]);
    }
}

void func_80028E4C(UnkStruct_800219C4 *unit) {
    UnkStruct_80057E58 *e;
    u16 yaw;
    s32 drop;
    u16 pitch;
    s32 speed;
    u16 rx;
    u16 ry;
    u16 rz;
    u16 sx;
    u16 sy;
    u16 sz;

    if (D_801F88E0 != &unit->unk2B8.unk0 && !list_linked(&unit->unk2B8.unk0)) {
        if (unit->unk540 & 0x400) {
            if (unit->unk56C != NULL) {
                yaw = unit->unk56C->unk6C.unkB4.vy;
                speed = 12;
                pitch = 0x200;
            } else {
                speed = 0;
                yaw = unit->unk6C.unkB4.vy;
                pitch = unit->unk6C.unkB4.vx;
            }
            sx = 0;
            sy = 0;
            drop = 0x800;
            rx = unit->unk6C.unkB4.vx;
            ry = unit->unk6C.unkB4.vy;
            rz = unit->unk6C.unkB4.vz;
            sz = 0;
        } else if (unit->unk540 & 1) {
            yaw = unit->unk6C.unkB4.vy;
            pitch = func_8001F2C8_rand(0x155) + 0x400;
            speed = func_8001F2C8_rand(12) + 12;
            drop = 0x800;
            rx = unit->unk6C.unkB4.vx;
            sx = rand() >> 10;
            ry = unit->unk6C.unkB4.vy;
            sy = func_8001F2C8_rand(32) + 0x80;
            rz = unit->unk6C.unkB4.vz;
            sz = rand() >> 10;
        } else {
            speed = 0;
            if (unit->unk540 & 0x10) {
                yaw = unit->unk6C.unkB4.vy;
                pitch = func_8001F2C8_rand(0x155);
                speed = func_8001F2C8_rand(12) + 6;
                sy = 0;
                drop = 0x800;
                rx = unit->unk6C.unkB4.vx;
                sx = rand() >> 10;
                ry = unit->unk6C.unkB4.vy;
                rz = unit->unk6C.unkB4.vz;
                sz = rand() >> 10;
            } else {
                sx = 0;
                sy = 0;
                drop = 0x800;
                yaw = unit->unk6C.unkB4.vy;
                sz = 0;
                pitch = unit->unk6C.unkB4.vx;
                rz = unit->unk6C.unkB4.vz;
                ry = yaw;
                rx = pitch;
            }
        }
        e = &unit->unk2B8;
        func_8001ECC4_axis(&unit->unk310[0].unk0, (rx << 16) >> 4, (sx << 16) >> 4);
        func_8001ECC4_axis(&unit->unk310[1].unk0, (ry << 16) >> 4, (sy << 16) >> 4);
        func_8001ECC4_axis(&unit->unk310[2].unk0, (rz << 16) >> 4, (sz << 16) >> 4);
        func_80057EE4(e, &unit->unk6C.unkBC, speed, pitch, yaw);
        e->unk8.unk0.unk20 = drop;
        func_80057E58(e);
        func_80057DE8(&unit->unk310[0]);
        func_80057DE8(&unit->unk310[1]);
        func_80057DE8(&unit->unk310[2]);
    }
}

void func_8002911C(UnkStruct_800219C4 *unit, s32 how, UnkStruct_800219C4 *by, s16 heading) {
    switch (how) {
        case 0: /* the table starts at 0 */
            break;
        case 2:
        case 3:
            func_8005A1CC(&D_8008EBD0, 10, 0xFF, 0xFF);
            func_80025370(unit, heading + 0x800);
            break;
        case 4:
        case 15:
            func_8005A1CC(&D_8008EBD0, 10, 0xFF, 0xFF);
            func_80028BD0(unit);
            break;
        case 5:
            func_8005A1CC(&D_8008EBD0, 10, 0xFF, 0xFF);
            func_80028BD0(unit);
            break;
        case 6:
        case 17:
            func_8005A1CC(&D_8008EBD0, 10, 0xFF, 0xFF);
            func_80028BD0(unit);
            break;
        case 7:
            if (by != NULL) {
                switch (by->unk8) {
                    case 0:
                    case 1:
                    case 7:
                    case 8:
                    case 9:
                    case 10:
                        func_8005A1CC(&D_8008EBD0, 10, 0xFF, 0xFF);
                        break;
                    case 15: /* and ends at 15 */
                        break;
                }
            }
            break;
        case 9:
            func_8005A1CC(&D_8008EBD0, 9, 0xFF, 0xFF);
            func_80028BD0(unit);
            break;
        case 10:
            func_8005A1CC(&D_8008EBD0, 9, 0xFF, 0xFF);
            func_80025424(unit);
            func_80028BD0(unit);
            func_8003F9C0(&D_800D8DE8, &unit->unk6C.unkBC, unit->unk56C);
            break;
        case 12:
            func_8005A14C(&D_8008EBD0, 24, 60);
            break;
    }
}

static inline s32 func_800292A8_rand(s32 range) {
    return (rand() * range) >> 15;
}

void func_800292A8(UnkStruct_800219C4 *unit, s32 how, s16 angle) {
    UnkStruct_8001F84C *q;
    s32 r;
    s32 n;

    if (unit->unk2B6 == 0 && unit->unk564 != NULL && unit->unk564->unk58 != 0) {
        func_8001D70C(unit->unk564);
        if ((u32) (unit->unk564->unk0.unk0 - 500) < 6) {
            func_8005B750(&D_801014A4, unit->unk564->unk0.unk0);
        } else if (!(unit->unk540 & 0x40) && (unit->unk540 & 0x28)) {
            func_8005B98C(&D_801014A4, unit->unk564->unk0.unk0);
        }
    }
    unit->unk2B6 = 1;
    unit->unk584 &= ~0x20;
    if (unit->unk568 != 0 && unit->unkC != 3) {
        if (D_801F8578 == 1) {
            D_801F85B4[0] = unit->unkC;
        } else {
            D_801F85B4[unit->unk568] = unit->unkC;
        }
    }
    unit->unkC = 3;
    if (unit->unk540 & 0x400) {
        n = 100;
        r = func_800292A8_rand(n);
        if (r <= 32) {
            func_8005A1CC(&D_8008EBD0, 11, 0xFF, 0xFF);
        } else if (r <= 65) {
            func_8005A1CC(&D_8008EBD0, 12, 0xFF, 0xFF);
        } else {
            func_8005A1CC(&D_8008EBD0, 13, 0xFF, 0xFF);
        }
    } else if (how == 12) {
        func_8005A1CC(&D_8008EBD0, 24, 0xFF, 0xFF);
    } else {
        func_8005A1CC(&D_8008EBD0, 9, 0xFF, 0xFF);
    }
    switch (how) {
        case 2:
            if (!(unit->unk540 & 0x400)) {
                how = 0;
                while (1) {
                    if (how >= 5) {
                        break;
                    }
                    q = D_800D1EF8;
                    if (q != NULL) {
                        func_8001F978(q, &unit->unk574, &D_80102C9C[4], &D_80102C9C[7]);
                        func_8002B568(&D_800D1074, q);
                    }
                    how++;
                }
            }
            func_80025370(unit, angle + 0x800);
            break;
        case 3:
            if (!(unit->unk540 & 0x400)) {
                how = 0;
                while (1) {
                    if (how >= 5) {
                        break;
                    }
                    q = D_800D1EF8;
                    if (q != NULL) {
                        func_8001F978(q, &unit->unk574, &D_80102C9C[4], &D_80102C9C[7]);
                        func_8002B568(&D_800D1074, q);
                    }
                    how++;
                }
            }
            func_80025370(unit, angle + 0x800);
            break;
        case 4:
            func_80028C44(unit);
            func_80025370(unit, angle + 0x800);
            break;
        case 10:
            func_80028C44(unit);
            func_8003F9C0(&D_800D8DE8, &unit->unk6C.unkBC, unit->unk56C);
            break;
        case 12:
            if (!(unit->unk540 & 0x400)) {
                func_80028C44(unit);
            }
            break;
        case 0:
        case 1:
        case 5:
        case 6:
        case 7:
        case 9:
        case 17:
            func_80028C44(unit);
            break;
    }
    if (unit->unk540 & 0x400) {
        func_800579E0(&unit->unk48.unk0);
        func_8005789C(&unit->unk48, &D_80102C9C[20]);
        func_80057990(&unit->unk48);
    }
    if (unit->unk64 != NULL) {
        if (unit->unk568 != 0) {
            func_8002F218(unit->unk64, NULL, 20);
        } else {
            func_8002F218(unit->unk64, NULL, 19);
        }
    }
    func_80028E4C(unit);
}

void func_80029660(UnkStruct_800219C4 *unit) {
    func_8001F818(&unit->unk8EC);
    func_80057E9C(&unit->unk2B8);
    func_80057E24(&unit->unk310[0]);
    func_80057E24(&unit->unk310[1]);
    func_80057E24(&unit->unk310[2]);
}

void func_800296AC(UnkStruct_800219C4 *unit) {
    func_80057E9C(&unit->unk2B8);
    func_80057E24(&unit->unk310[0]);
    func_80057E24(&unit->unk310[1]);
    func_80057E24(&unit->unk310[2]);
}

void func_800296F0(UnkStruct_800219C4 *unit) {
    UnkStruct_8002A88C *item;
    UnkStruct_8002A88C *old;
    s32 d;

    func_8002A6E4(&D_800934AC, unit);
    func_80029660(unit);
    if (unit->unk64 != NULL) {
        func_80032F44(&D_800D63D0, unit->unk64);
    }
    item = D_800B77B4.unk884;
    if (item == NULL) {
        old = D_800B77B4.unk880;
        if (old != NULL) {
            old = (UnkStruct_8002A88C *) func_80055BB0((UnkStruct_80055930 *) old);
            d = func_8001DA78_dist(old->unk28.vx - unit->unk2B8.unk48.vx, old->unk28.vz - unit->unk2B8.unk48.vz);
            if (d > 0x9C4) {
                if (old->unk38 != 0) {
                    func_800579E0(&old->unkC.unk0);
                }
                func_8002A900(&D_800B77B4, old);
                item = D_800B77B4.unk884;
            }
        }
        if (item == NULL) {
            return;
        }
    }
    func_8002A88C(&D_800B77B4, item);
    item->unk8 = unit->unk8;
    item->unkC = unit->unk48;
    item->unk38 = ((u32) unit->unk540 >> 10) & 1;
    if (unit->unk540 & 0x400) {
        func_8005789C(&item->unkC, &D_80102C9C[21]);
        func_80057990(&item->unkC);
        item->unk8 = 0x79;
    }
    item->unk3C = ((u32) unit->unk540 >> 4) & 1;
    item->unk28 = unit->unk6C.unkBC;
    item->unk30 = unit->unk310[0].unk0.unk2C >> 12;
    item->unk32 = unit->unk310[1].unk0.unk2C >> 12;
    item->unk34 = unit->unk310[2].unk0.unk2C >> 12;
}

static inline void func_80029944_flash(UnkStruct_800219C4 *unit, u16 side) {
    (unit->unk6EC + side)->unk28 = (s16) D_800D45C8[4] << 12;
    unit->unk6D4[side] = D_801F8538 + 6;
}

static inline s32 func_80029944_side(s16 *dir, UnkStruct_800219C4 *unit, s16 heading) {
    u16 d = (unit->unk6C.unkB4.vy - heading + 0xA00) & 0xFFF;

    *dir = d;
    return d >> 10;
}

void func_80029944(UnkStruct_800219C4 *unit, UnkStruct_800219C4 *by, s32 kind, s16 heading) {
    UnkStruct_800D20E8_0 *hit;
    s16 dir;
    s32 side;
    s32 i;
    s16 left;
    s32 s;

#ifdef TARGET_PC
    port_timing_mark("func_80029944"); /* (the hit's stamps below: the frame's work took time the port's doesn't) */
#endif
    unit->unk584 &= ~0x40;
    if (unit->unk2B6 != 0) {
        func_80025410(unit);
        return;
    }
    if (unit->unk568 != 0 && (D_801F854C == 3 || D_801F8554 != 0)) {
        return;
    }
    if (by != NULL) {
        if ((unit->unk540 & 0x400) && (by->unk540 & 0x400)) {
            return;
        }
        if (unit->unk568 == 0 && by->unk568 == 0 && (u32) kind < 2) {
            return;
        }
        unit->unk56C = by;
        unit->unk570 = D_801F8538;
    } else {
        func_80025410(unit);
    }
    s = func_80029944_side(&dir, unit, heading);
    side = s;
    if (s < 0) {
        side = 0;
    } else if (s >= 4) {
        side = 3;
    }
    if (kind == 7 && by != NULL && by->unk568 != 0) {
        hit = &D_800D48DC.unk0[by->unk8];
    } else {
        hit = &D_800D20E8.unk0[kind];
    }
    if (unit->unk6C4.unk0[side] > 0 && hit->unk0 == 0) {
        unit->unk584 |= 0x40;
        left = unit->unk6C4.unk0[side] -= hit->unk4;
        if (left <= 0) {
            unit->unk6C4.unk0[side] = 0;
            unit->unk6B4.unk0[side] += left;
            if (unit->unk568 != 0) {
                func_8005A644(&D_8008EBD0, 1, unit->unk568, 0);
            }
            if (unit->unk540 & 2) {
                for (i = 0; i < 4; i++) {
                    unit->unk6E4[i] >>= 1;
                }
            } else {
                unit->unk6E4[side] >>= 1;
            }
        }
        if (unit->unk540 & 2) {
            for (i = 0; i < 4; i++) {
                unit->unk6C4.unk0[i] = unit->unk6C4.unk0[side];
            }
        }
        func_80029944_flash(unit, side);
    } else {
        unit->unk6B4.unk0[side] -= hit->unk6;
    }
    if (unit->unk6B4.unk0[side] <= 0) {
        unit->unk6B4.unk0[side] = 0;
        if (unit->unk568 != 0) {
            func_8005A644(&D_8008EBD0, 8, unit->unk568, 0);
        }
        func_800292A8(unit, kind, dir);
    }
    if (unit->unk2B6 == 0) {
        func_8002911C(unit, kind, by, dir);
    }
    left = s; /* fake: a dead use of s after side's last, so that CSE keeps testing s, not its copy in side (s is 0..3 anyway) */
}

static inline s32 func_80029CC0_dist(s16 dx, s16 dz) {
    return SquareRoot0(dx * dx + dz * dz);
}

void func_80029CC0(UnkStruct_80043310 *views) {
    UnkStruct_800219C4 *unit;
    UnkStruct_800219C4 *player;
    s32 i;
    s32 dx;
    s32 dz;

    unit = D_800934AC.unk24300;
    while (1) {
        if (unit == NULL) {
            break;
        }
        i = 0;
        while (1) {
            if (i >= D_801F8578) {
                break;
            }
            player = D_80101484.unk0[i];
            if (player != NULL) {
                dx = unit->unk6C.unkBC.vx - player->unk6C.unkBC.vx;
                dz = unit->unk6C.unkBC.vz - player->unk6C.unkBC.vz;
                unit->unk29C[i] = func_80029CC0_dist(dx, dz);
                unit->unk294[i] = ratan2(-dx, dz);
                dx = views[i].unk8.vx - player->unk6C.unkBC.vx;
                dz = views[i].unk8.vz - player->unk6C.unkBC.vz;
                unit->unk2A4[i] = func_80029CC0_dist(dx, dz);
            }
            i++;
        }
        unit = unit->next;
    }
}

/* Player i's unit: an inline taking the table's address, so each read
   loads it afresh (lui/lw), as the original does. */
static inline UnkStruct_800219C4 *func_80029E2C_player(UnkStruct_80101484 *players, s32 i) {
    return players->unk0[i];
}

void func_80029E2C(s16 range) {
    UnkStruct_800219C4 *unit;
    s32 i;
    s16 seen;
    UnkStruct_800219C4 *player;

    unit = D_800934AC.unk24300;
    while (1) {
        if (unit == NULL) {
            break;
        }
        if (unit->unk568 == 0) {
            i = 0;
            while (1) {
                if (i >= D_801F8578) {
                    break;
                }
                player = D_80101484.unk0[i];
                if (range < unit->unk29C[i]) {
                    unit->unk298[i] = 0;
                } else {
                    unit->unk298[i] = func_8003E920(&D_800D8DE8, player + i, unit) == 0;
                }
                i++;
            }
        }
        unit = unit->next;
    }
    if (D_801F8578 == 2) {
        {
            UnkStruct_800219C4 *a;
            UnkStruct_800219C4 *b;

            b = func_80029E2C_player(&D_80101484, 1);
            a = func_80029E2C_player(&D_80101484, 0);
            b->unk298[1] = 0;
            a->unk298[0] = 0;
        }
        seen = func_8003E920(&D_800D8DE8, func_80029E2C_player(&D_80101484, 0), func_80029E2C_player(&D_80101484, 1)) == 0;
        {
            UnkStruct_800219C4 *a;
            UnkStruct_800219C4 *b;

            a = func_80029E2C_player(&D_80101484, 0);
            b = func_80029E2C_player(&D_80101484, 1);
            b->unk298[0] = seen;
            a->unk298[1] = seen;
        }
    }
}

/* Frees the pools' objects whose time is up (and D_801F8860's).  An object
   without a time goes when its animation is over: the original waits for
   that in a loop that never reloads unkE. */
void func_80029FA0(void) {
    UnkStruct_8001F670 *a;
    UnkStruct_8001F670 *a2;
    UnkStruct_8001FADC *b;
    UnkStruct_8001FADC *b2;
    UnkStruct_8001E154 *c;
    UnkStruct_8001E154 *c2;
    UnkStruct_8001E62C *d;
    UnkStruct_8001E62C *d2;
    UnkStruct_8001EC14 *e;
    UnkStruct_8001EC14 *e2;
    UnkStruct_8001F240 *f;
    UnkStruct_8001F240 *f2;
    UnkStruct_8001F550 *g;
    UnkStruct_8001F550 *g2;
    UnkStruct_8001F84C *h;
    UnkStruct_8001F84C *h2;
    UnkStruct_8001EFC4 *k;
    UnkStruct_8001EFC4 *k2;

    a = D_801F8860;
    while (1) {
        if (a == NULL) {
            break;
        }
        if (a->unk18 != 0 && a->unk18 < D_801F8538) {
            a2 = a;
            a = (UnkStruct_8001F670 *) a->unk0.unk0;
            func_8001F818(a2);
        } else {
            a = (UnkStruct_8001F670 *) a->unk0.unk0;
        }
    }
    b = D_800B803C.unkC00;
    while (1) {
        if (b == NULL) {
            break;
        }
        if (D_801F8538 > b->unkAC) {
            b2 = b;
            b = b->next;
            func_8002AAF8(&D_800B803C, b2);
        } else {
            b = b->next;
        }
    }
    c = D_800B8C44.unk1C00;
    while (1) {
        if (c == NULL) {
            break;
        }
        if (D_801F8538 > c->unkC8) {
            c2 = c;
            c = c->next;
            func_8002AD20(&D_800B8C44, c2);
        } else {
            c = c->next;
        }
    }
    d = D_800BA84C.unk2200;
    while (1) {
        if (d == NULL) {
            break;
        }
        if (D_801F8538 > d->unk84) {
            d2 = d;
            d = d->next;
            func_8002AF48(&D_800BA84C, d2);
        } else {
            d = d->next;
        }
    }
    e = D_800BCA54.unk7300;
    while (1) {
        if (e == NULL) {
            break;
        }
        if (e->unk18C == 0) {
            do {
            } while (e->unk60.unkE == 0);
            e2 = e;
            e = e->next;
            func_8002B814(&D_800BCA54, e2);
        } else if (e->unk18C < D_801F8538) {
            e2 = e;
            e = e->next;
            func_8002B814(&D_800BCA54, e2);
        } else {
            e = e->next;
        }
    }
    f = D_800C7B64.unk9000;
    while (1) {
        if (f == NULL) {
            break;
        }
        if (f->unk11C == 0) {
            do {
            } while (f->unk60.unkE == 0);
            f2 = f;
            f = f->next;
            func_8002B1A8(&D_800C7B64, f2);
        } else if (f->unk11C < D_801F8538) {
            f2 = f;
            f = f->next;
            func_8002B1A8(&D_800C7B64, f2);
        } else {
            f = f->next;
        }
    }
    g = D_800D0B6C.unk500;
    while (1) {
        if (g == NULL) {
            break;
        }
        if (g->unk24 == 0) {
            do {
            } while (g->unkC.unkE == 0);
            g2 = g;
            g = g->next;
            func_8002B3EC(&D_800D0B6C, g2);
        } else if (g->unk24 < D_801F8538) {
            g2 = g;
            g = g->next;
            func_8002B3EC(&D_800D0B6C, g2);
        } else {
            g = g->next;
        }
    }
    h = D_800D1074.unkE80;
    while (1) {
        if (h == NULL) {
            break;
        }
        if (D_801F8538 > h->unk6C) {
            h2 = h;
            h = h->next;
            func_8002B5E4(&D_800D1074, h2);
        } else {
            h = h->next;
        }
    }
    k = D_800C3D5C.unk3E00;
    while (1) {
        if (k == NULL) {
            break;
        }
        if (D_801F8538 > k->unk6C) {
            k2 = k;
            k = k->next;
            func_8002BA54(&D_800C3D5C, k2);
        } else {
            k = k->next;
        }
    }
    a = D_801F8860;
    while (1) {
        if (a == NULL) {
            break;
        }
        if (a->unk18 != 0 && a->unk18 < D_801F8538) {
            a2 = a;
            a = (UnkStruct_8001F670 *) a->unk0.unk0;
            func_8001F818(a2);
        } else {
            a = (UnkStruct_8001F670 *) a->unk0.unk0;
        }
    }
}

void func_8002A398(void) {
    UnkStruct_800219C4 *unit;
    UnkStruct_800219C4 *nextUnit;
    UnkStruct_8002A88C *p2;
    UnkStruct_8001FADC *p3;
    UnkStruct_8001FADC *next3;
    UnkStruct_8001EFC4 *p10;
    UnkStruct_8001EFC4 *next10;
    UnkStruct_8001F84C *p8;
    UnkStruct_8001F84C *next8;
    UnkStruct_8001F670 *h;
    UnkStruct_8001F670 *nextH;

    unit = D_800934AC.unk24300;
    while (1) {
        if (unit == NULL) {
            break;
        }
        nextUnit = unit->next;
        func_80023388(unit);
        unit = nextUnit;
    }
    p2 = D_800B77B4.unk880;
    while (1) {
        if (p2 == NULL) {
            break;
        }
        p2 = p2->next;
    }
    p3 = D_800B803C.unkC00;
    while (1) {
        if (p3 == NULL) {
            break;
        }
        next3 = p3->next;
        func_8001FBBC(p3);
        p3 = next3;
    }
    p10 = D_800C3D5C.unk3E00;
    while (1) {
        if (p10 == NULL) {
            break;
        }
        next10 = p10->next;
        func_8001F1DC(p10);
        p10 = next10;
    }
    p8 = D_800D1074.unkE80;
    while (1) {
        if (p8 == NULL) {
            break;
        }
        next8 = p8->next;
        func_8001FA40(p8);
        p8 = next8;
    }
    h = D_801F8860;
    while (1) {
        if (h == NULL) {
            break;
        }
        nextH = (UnkStruct_8001F670 *) h->unk0.unk0;
        func_8001F73C(h);
        h = nextH;
    }
    func_8002BB90(&D_800910BC);
}

void func_8002A4A8(void) {
#ifdef TARGET_PC
    port_timing_mark("func_8002A4A8"); /* (the stamps below: the load's work took time the port's doesn't) */
#endif
    func_800568E8();
    func_8002A594(&D_800934AC);
    func_8002A7FC(&D_800B77B4);
    func_8002A9E4(&D_800B803C);
    func_8002ABEC(&D_800B8C44);
    func_8002AE34(&D_800BA84C);
    func_8002B03C(&D_800C7B64);
    func_8002B2E0(&D_800D0B6C);
    func_8002B4D8(&D_800D1074);
    func_8002B6D0(&D_800BCA54);
    func_8002B938(&D_800C3D5C);
    func_8002BB50(&D_80090E78);
    func_8002BB58(&D_800910BC);
    func_80071CA0();
    D_801F8860 = NULL;
}

void func_8002A594(UnkStruct_800934AC *pool) {
    s32 i;

    pool->unk24300 = NULL;
    pool->unk24304 = NULL;
    for (i = 0; i < 64; i++) {
        func_800219C4(&pool->unk0[i]);
    }
    for (i = 0; i < 64; i++) {
        if (pool->unk24304 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk24304, (UnkStruct_80055930 *) &pool->unk0[i]);
        }
        pool->unk24304 = &pool->unk0[i];
    }
}

void func_8002A64C(UnkStruct_800934AC *pool, UnkStruct_800219C4 *item) {
    if (item != NULL) {
        if (pool->unk24304 == item) {
            pool->unk24304 = item->next;
        }
        func_80055AF8((UnkStruct_80055930 *) item);
        if (pool->unk24300 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk24300, (UnkStruct_80055930 *) item);
        }
        pool->unk24300 = item;
        func_80023044(item);
    }
}

void func_8002A6E4(UnkStruct_800934AC *pool, UnkStruct_800219C4 *item) {
    if (item != NULL) {
        if (pool->unk24300 == item) {
            pool->unk24300 = item->next;
        }
        func_80055AF8((UnkStruct_80055930 *) item);
        if (pool->unk24304 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk24304, (UnkStruct_80055930 *) item);
        }
        pool->unk24304 = item;
        func_800230E4(item);
    }
}

void func_8002A77C(UnkStruct_800934AC *pool) {
    UnkStruct_800219C4 *item;
    s32 count = 0;

    for (item = pool->unk24300; item != NULL; item = item->next) {
        count++;
        if (count > 64) {
            break;
        }
    }
    for (item = pool->unk24304; item != NULL; item = item->next) {
        count++;
        if (count > 64) {
            break;
        }
    }
}

void func_8002A7FC(UnkStruct_800B77B4 *pool) {
    s32 i;

    pool->unk880 = NULL;
    pool->unk884 = NULL;
    for (i = 0; i < 32; i++) {
        func_80055930((UnkStruct_80055930 *) &pool->unk0[i]);
    }
    for (i = 0; i < 32; i++) {
        if (pool->unk884 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk884, (UnkStruct_80055930 *) &pool->unk0[i]);
        }
        pool->unk884 = &pool->unk0[i];
    }
}

void func_8002A88C(UnkStruct_800B77B4 *pool, UnkStruct_8002A88C *item) {
    if (item != NULL) {
        if (pool->unk884 == item) {
            pool->unk884 = item->next;
        }
        func_80055AF8((UnkStruct_80055930 *) item);
        if (pool->unk880 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk880, (UnkStruct_80055930 *) item);
        }
        pool->unk880 = item;
    }
}

void func_8002A900(UnkStruct_800B77B4 *pool, UnkStruct_8002A88C *item) {
    if (item != NULL) {
        if (pool->unk880 == item) {
            pool->unk880 = item->next;
        }
        func_80055AF8((UnkStruct_80055930 *) item);
        if (pool->unk884 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk884, (UnkStruct_80055930 *) item);
        }
        pool->unk884 = item;
    }
}

void func_8002A974(UnkStruct_800B77B4 *pool) {
    UnkStruct_8002A88C *item;
    s32 count = 0;

    for (item = pool->unk880; item != NULL; item = item->next) {
        count++;
        if (count > 32) {
            break;
        }
    }
    for (item = pool->unk884; item != NULL; item = item->next) {
        count++;
        if (count > 32) {
            break;
        }
    }
}

void func_8002A9E4(UnkStruct_800B803C *pool) {
    s32 i;

    pool->unkC00 = NULL;
    pool->unkC04 = NULL;
    for (i = 0; i < 16; i++) {
        func_8001FADC(&pool->unk0[i]);
    }
    for (i = 0; i < 16; i++) {
        if (pool->unkC04 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unkC04, (UnkStruct_80055930 *) &pool->unk0[i]);
        }
        pool->unkC04 = &pool->unk0[i];
    }
}

void func_8002AA74(UnkStruct_800B803C *pool, UnkStruct_8001FADC *item) {
    if (item != NULL) {
        if (pool->unkC04 == item) {
            pool->unkC04 = item->next;
        }
        func_80055AF8((UnkStruct_80055930 *) item);
        if (pool->unkC00 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unkC00, (UnkStruct_80055930 *) item);
        }
        pool->unkC00 = item;
        func_80057E58(&item->unk10);
        func_80057DE8(&item->unk68);
    }
}

void func_8002AAF8(UnkStruct_800B803C *pool, UnkStruct_8001FADC *item) {
    if (item != NULL) {
        if (pool->unkC00 == item) {
            pool->unkC00 = item->next;
        }
        func_80055AF8((UnkStruct_80055930 *) item);
        if (pool->unkC04 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unkC04, (UnkStruct_80055930 *) item);
        }
        pool->unkC04 = item;
        func_80057E9C(&item->unk10);
        func_80057E24(&item->unk68);
    }
}

void func_8002AB7C(UnkStruct_800B803C *pool) {
    UnkStruct_8001FADC *item;
    s32 count = 0;

    for (item = pool->unkC00; item != NULL; item = item->next) {
        count++;
        if (count > 16) {
            break;
        }
    }
    for (item = pool->unkC04; item != NULL; item = item->next) {
        count++;
        if (count > 16) {
            break;
        }
    }
}

void func_8002ABEC(UnkStruct_800B8C44 *pool) {
    s32 i;

    pool->unk1C00 = NULL;
    pool->unk1C04 = NULL;
    for (i = 0; i < 32; i++) {
        func_8001E154(&pool->unk0[i]);
    }
    for (i = 0; i < 32; i++) {
        if (pool->unk1C04 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk1C04, (UnkStruct_80055930 *) &pool->unk0[i]);
        }
        pool->unk1C04 = &pool->unk0[i];
    }
}

void func_8002AC7C(UnkStruct_800B8C44 *pool, UnkStruct_8001E154 *item) {
    if (item != NULL) {
        if (pool->unk1C04 == item) {
            pool->unk1C04 = item->next;
        }
        func_80055AF8((UnkStruct_80055930 *) item);
        if (pool->unk1C00 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk1C00, (UnkStruct_80055930 *) item);
        }
        pool->unk1C00 = item;
        func_80057E58(&item->unk8);
        func_80057E58(&item->unk60);
        if (item->unkBC == 15 || item->unkBC == 7) {
            func_800577DC(&item->unkCC);
        }
    }
}

void func_8002AD20(UnkStruct_800B8C44 *pool, UnkStruct_8001E154 *item) {
    if (item != NULL) {
        if (pool->unk1C00 == item) {
            pool->unk1C00 = item->next;
        }
        func_80055AF8((UnkStruct_80055930 *) item);
        if (pool->unk1C04 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk1C04, (UnkStruct_80055930 *) item);
        }
        pool->unk1C04 = item;
        func_80057E9C(&item->unk8);
        func_80057E9C(&item->unk60);
        if (item->unkBC == 15 || item->unkBC == 7) {
            func_8005782C(&item->unkCC);
        }
    }
}

void func_8002ADC4(UnkStruct_800B8C44 *pool) {
    UnkStruct_8001E154 *item;
    s32 count = 0;

    for (item = pool->unk1C00; item != NULL; item = item->next) {
        count++;
        if (count > 32) {
            break;
        }
    }
    for (item = pool->unk1C04; item != NULL; item = item->next) {
        count++;
        if (count > 32) {
            break;
        }
    }
}

void func_8002AE34(UnkStruct_800BA84C *pool) {
    s32 i;

    pool->unk2200 = NULL;
    pool->unk2204 = NULL;
    for (i = 0; i < 64; i++) {
        func_8001E62C(&pool->unk0[i]);
    }
    for (i = 0; i < 64; i++) {
        if (pool->unk2204 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk2204, (UnkStruct_80055930 *) &pool->unk0[i]);
        }
        pool->unk2204 = &pool->unk0[i];
    }
}

void func_8002AEC4(UnkStruct_800BA84C *pool, UnkStruct_8001E62C *item) {
    if (item != NULL) {
        if (pool->unk2204 == item) {
            pool->unk2204 = item->next;
        }
        func_80055AF8((UnkStruct_80055930 *) item);
        if (pool->unk2200 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk2200, (UnkStruct_80055930 *) item);
        }
        pool->unk2200 = item;
        func_80057E58(&item->unk8);
        func_800577DC(&item->unk60);
    }
}

void func_8002AF48(UnkStruct_800BA84C *pool, UnkStruct_8001E62C *item) {
    if (item != NULL) {
        if (pool->unk2200 == item) {
            pool->unk2200 = item->next;
        }
        func_80055AF8((UnkStruct_80055930 *) item);
        if (pool->unk2204 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk2204, (UnkStruct_80055930 *) item);
        }
        pool->unk2204 = item;
        func_80057E9C(&item->unk8);
        func_8005782C(&item->unk60);
    }
}

void func_8002AFCC(UnkStruct_800BA84C *pool) {
    UnkStruct_8001E62C *item;
    s32 count = 0;

    for (item = pool->unk2200; item != NULL; item = item->next) {
        count++;
        if (count > 64) {
            break;
        }
    }
    for (item = pool->unk2204; item != NULL; item = item->next) {
        count++;
        if (count > 64) {
            break;
        }
    }
}

void func_8002B03C(UnkStruct_800C7B64 *pool) {
    s32 i;

    pool->unk9000 = NULL;
    pool->unk9004 = NULL;
    for (i = 0; i < 128; i++) {
        func_8001F240(&pool->unk0[i]);
    }
    for (i = 0; i < 128; i++) {
        if (pool->unk9004 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk9004, (UnkStruct_80055930 *) &pool->unk0[i]);
        }
        pool->unk9004 = &pool->unk0[i];
    }
}

void func_8002B0F0(UnkStruct_800C7B64 *pool, UnkStruct_8001F240 *item) {
    if (item != NULL) {
        if (pool->unk9004 == item) {
            pool->unk9004 = item->next;
        }
        func_80055AF8((UnkStruct_80055930 *) item);
        if (pool->unk9000 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk9000, (UnkStruct_80055930 *) item);
        }
        pool->unk9000 = item;
        func_80057E58(&item->unk8);
        func_800577DC(&item->unk60);
        func_80057C00(&item->unk74[0]);
        func_80057C00(&item->unk74[1]);
        func_80057C00(&item->unk74[2]);
    }
}

void func_8002B1A8(UnkStruct_800C7B64 *pool, UnkStruct_8001F240 *item) {
    if (item != NULL) {
        if (pool->unk9000 == item) {
            pool->unk9000 = item->next;
        }
        func_80055AF8((UnkStruct_80055930 *) item);
        if (pool->unk9004 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk9004, (UnkStruct_80055930 *) item);
        }
        pool->unk9004 = item;
        func_80057E9C(&item->unk8);
        func_8005782C(&item->unk60);
        func_80057C3C(&item->unk74[0]);
        func_80057C3C(&item->unk74[1]);
        func_80057C3C(&item->unk74[2]);
    }
}

void func_8002B260(UnkStruct_800C7B64 *pool) {
    UnkStruct_8001F240 *item;
    s32 count = 0;

    for (item = pool->unk9000; item != NULL; item = item->next) {
        count++;
        if (count > 128) {
            break;
        }
    }
    for (item = pool->unk9004; item != NULL; item = item->next) {
        count++;
        if (count > 128) {
            break;
        }
    }
}

void func_8002B2E0(UnkStruct_800D0B6C *pool) {
    s32 i;

    pool->unk500 = NULL;
    pool->unk504 = NULL;
    for (i = 0; i < 32; i++) {
        func_8001F550(&pool->unk0[i]);
    }
    for (i = 0; i < 32; i++) {
        if (pool->unk504 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk504, (UnkStruct_80055930 *) &pool->unk0[i]);
        }
        pool->unk504 = &pool->unk0[i];
    }
}

void func_8002B370(UnkStruct_800D0B6C *pool, UnkStruct_8001F550 *item) {
    if (item != NULL) {
        if (pool->unk504 == item) {
            pool->unk504 = item->next;
        }
        func_80055AF8((UnkStruct_80055930 *) item);
        if (pool->unk500 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk500, (UnkStruct_80055930 *) item);
        }
        pool->unk500 = item;
        func_800577DC(&item->unkC);
    }
}

void func_8002B3EC(UnkStruct_800D0B6C *pool, UnkStruct_8001F550 *item) {
    if (item != NULL) {
        if (pool->unk500 == item) {
            pool->unk500 = item->next;
        }
        func_80055AF8((UnkStruct_80055930 *) item);
        if (pool->unk504 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk504, (UnkStruct_80055930 *) item);
        }
        pool->unk504 = item;
        func_8005782C(&item->unkC);
    }
}

void func_8002B468(UnkStruct_800D0B6C *pool) {
    UnkStruct_8001F550 *item;
    s32 count = 0;

    for (item = pool->unk500; item != NULL; item = item->next) {
        count++;
        if (count > 32) {
            break;
        }
    }
    for (item = pool->unk504; item != NULL; item = item->next) {
        count++;
        if (count > 32) {
            break;
        }
    }
}

void func_8002B4D8(UnkStruct_800D1074 *pool) {
    s32 i;

    pool->unkE80 = NULL;
    pool->unkE84 = NULL;
    for (i = 0; i < 32; i++) {
        func_8001F84C(&pool->unk0[i]);
    }
    for (i = 0; i < 32; i++) {
        if (pool->unkE84 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unkE84, (UnkStruct_80055930 *) &pool->unk0[i]);
        }
        pool->unkE84 = &pool->unk0[i];
    }
}

void func_8002B568(UnkStruct_800D1074 *pool, UnkStruct_8001F84C *item) {
    if (item != NULL) {
        if (pool->unkE84 == item) {
            pool->unkE84 = item->next;
        }
        func_80055AF8((UnkStruct_80055930 *) item);
        if (pool->unkE80 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unkE80, (UnkStruct_80055930 *) item);
        }
        pool->unkE80 = item;
        func_80057E58(&item->unk8);
    }
}

void func_8002B5E4(UnkStruct_800D1074 *pool, UnkStruct_8001F84C *item) {
    if (item != NULL) {
        if (pool->unkE80 == item) {
            pool->unkE80 = item->next;
        }
        func_80055AF8((UnkStruct_80055930 *) item);
        if (pool->unkE84 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unkE84, (UnkStruct_80055930 *) item);
        }
        pool->unkE84 = item;
        func_80057E9C(&item->unk8);
    }
}

void func_8002B660(UnkStruct_800D1074 *pool) {
    UnkStruct_8001F84C *item;
    s32 count = 0;

    for (item = pool->unkE80; item != NULL; item = item->next) {
        count++;
        if (count > 32) {
            break;
        }
    }
    for (item = pool->unkE84; item != NULL; item = item->next) {
        count++;
        if (count > 32) {
            break;
        }
    }
}

void func_8002B6D0(UnkStruct_800BCA54 *pool) {
    s32 i;

    pool->unk7300 = NULL;
    pool->unk7304 = NULL;
    for (i = 0; i < 64; i++) {
        func_8001EC14(&pool->unk0[i]);
    }
    for (i = 0; i < 64; i++) {
        if (pool->unk7304 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk7304, (UnkStruct_80055930 *) &pool->unk0[i]);
        }
        pool->unk7304 = &pool->unk0[i];
    }
}

void func_8002B760(UnkStruct_800BCA54 *pool, UnkStruct_8001EC14 *item) {
    if (item != NULL) {
        if (pool->unk7304 == item) {
            pool->unk7304 = item->next;
        }
        func_80055AF8((UnkStruct_80055930 *) item);
        if (pool->unk7300 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk7300, (UnkStruct_80055930 *) item);
        }
        pool->unk7300 = item;
        func_80057E58(&item->unk8);
        func_800577DC(&item->unk60);
        func_80057C00(&item->unk74[0]);
        func_80057C00(&item->unk74[1]);
        func_80057C00(&item->unk74[2]);
        func_80057C00(&item->unk74[3]);
        func_80057C00(&item->unk74[4]);
        func_80057DE8(&item->unk190);
    }
}

void func_8002B814(UnkStruct_800BCA54 *pool, UnkStruct_8001EC14 *item) {
    if (item != NULL) {
        if (pool->unk7300 == item) {
            pool->unk7300 = item->next;
        }
        func_80055AF8((UnkStruct_80055930 *) item);
        if (pool->unk7304 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk7304, (UnkStruct_80055930 *) item);
        }
        pool->unk7304 = item;
        func_80057E9C(&item->unk8);
        func_8005782C(&item->unk60);
        func_80057C3C(&item->unk74[0]);
        func_80057C3C(&item->unk74[1]);
        func_80057C3C(&item->unk74[2]);
        func_80057C3C(&item->unk74[3]);
        func_80057C3C(&item->unk74[4]);
        func_80057E24(&item->unk190);
    }
}

void func_8002B8C8(UnkStruct_800BCA54 *pool) {
    UnkStruct_8001EC14 *item;
    s32 count = 0;

    for (item = pool->unk7300; item != NULL; item = item->next) {
        count++;
        if (count > 64) {
            break;
        }
    }
    for (item = pool->unk7304; item != NULL; item = item->next) {
        count++;
        if (count > 64) {
            break;
        }
    }
}

void func_8002B938(UnkStruct_800C3D5C *pool) {
    s32 i;

    pool->unk3E00 = NULL;
    pool->unk3E04 = NULL;
    for (i = 0; i < 64; i++) {
        func_8001EFC4(&pool->unk0[i]);
    }
    for (i = 0; i < 64; i++) {
        if (pool->unk3E04 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk3E04, (UnkStruct_80055930 *) &pool->unk0[i]);
        }
        pool->unk3E04 = &pool->unk0[i];
    }
}

void func_8002B9C8(UnkStruct_800C3D5C *pool, UnkStruct_8001EFC4 *item) {
    if (item != NULL) {
        if (pool->unk3E04 == item) {
            pool->unk3E04 = item->next;
        }
        func_80055AF8((UnkStruct_80055930 *) item);
        if (pool->unk3E00 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk3E00, (UnkStruct_80055930 *) item);
        }
        pool->unk3E00 = item;
        func_80057E58(&item->unk8);
        func_80057DE8(&item->unk70);
        func_80057DE8(&item->unkAC);
    }
}

void func_8002BA54(UnkStruct_800C3D5C *pool, UnkStruct_8001EFC4 *item) {
    if (item != NULL) {
        if (pool->unk3E00 == item) {
            pool->unk3E00 = item->next;
        }
        func_80055AF8((UnkStruct_80055930 *) item);
        if (pool->unk3E04 != NULL) {
            func_800559D0((UnkStruct_80055930 *) pool->unk3E04, (UnkStruct_80055930 *) item);
        }
        pool->unk3E04 = item;
        func_80057E9C(&item->unk8);
        func_80057E24(&item->unk70);
        func_80057E24(&item->unkAC);
    }
}

void func_8002BAE0(UnkStruct_800C3D5C *pool) {
    UnkStruct_8001EFC4 *item;
    s32 count = 0;

    for (item = pool->unk3E00; item != NULL; item = item->next) {
        count++;
        if (count > 64) {
            break;
        }
    }
    for (item = pool->unk3E04; item != NULL; item = item->next) {
        count++;
        if (count > 64) {
            break;
        }
    }
}

void func_8002BB50(UnkStruct_80090E78 *queue) {
    queue->unk240 = 0;
}

void func_8002BB58(UnkStruct_800910BC *pool) {
    s32 i;

    pool->unk240 = NULL;
    pool->unk244 = pool->unk0;
    for (i = 0; i < 15; i++) {
        pool->unk0[i].next = &pool->unk0[i + 1];
    }
    pool->unk240 = NULL;
}

void func_8002BB90(UnkStruct_800910BC *pool) {
    UnkStruct_8002BB90 *held;
    UnkStruct_8002BB90 *msg;
    UnkStruct_8002BB90 **waiting = &pool->unk240;

    for (;;) {
        held = *waiting;
        if (held == NULL || D_801F8538 < held->unk10) {
            return;
        }
        msg = func_8002BB90_new();
        if (msg == NULL) {
            return;
        }
        *waiting = held->next;
        msg->unk4 = held->unk4;
        msg->unk5 = held->unk5;
        msg->unk6 = held->unk6;
        msg->unk8 = held->unk8;
        msg->unkC = held->unkC;
        msg->unk10 = held->unk10;
        msg->unk14 = held->unk14;
        msg->unk1C = held->unk1C;
        held->next = pool->unk244;
        pool->unk244 = held;
    }
}
