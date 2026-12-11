/* 33060: a vehicle's height and tilt from its wheels, the cameras that
   follow it, and the two grids' index lists (include/33060.h). */
#include "common.h"
#include "psyq/libgte.h"
#include "33060.h"

/* out = pos moved dist backwards along heading angle (in x and z) */
static inline void place_(VECTOR *out, SVECTOR *pos, s16 angle, s16 dist) {
    out->vx = pos->vx - ((dist * trig_sin(angle)) >> 12);
    out->vz = pos->vz + ((dist * trig_cos(angle)) >> 12);
}

static inline void splace_(SVECTOR *out, SVECTOR *pos, s16 angle, s16 dist) {
    out->vx = pos->vx - ((dist * trig_sin(angle)) >> 12);
    out->vz = pos->vz + ((dist * trig_cos(angle)) >> 12);
}

#ifdef NON_MATCHING
/* 136 differing words (us 136, eu 136): the wheels' height sums scheduled differently, registers */
void func_80042860(UnkStruct_800D8DE8 *ground, UnkStruct_800219C4 *vehicle) {
    s16 height;
    s16 out;
    s32 dx;
    s32 dz;
    s32 front;
    s32 back;
    s32 left;
    s32 right;
    s32 len0;
    s32 len1;
    s32 tilt;


    if (vehicle->unk6C.unkBC.vx < 0) {
        vehicle->unk6C.unkBC.vx = 0;
    } else if (ground->unk1C < vehicle->unk6C.unkBC.vx) {
        vehicle->unk6C.unkBC.vx = ground->unk1C;
    }
    if (vehicle->unk6C.unkBC.vz < 0) {
        vehicle->unk6C.unkBC.vz = 0;
    } else if (ground->unk1E < vehicle->unk6C.unkBC.vz) {
        vehicle->unk6C.unkBC.vz = ground->unk1E;
    }

    vehicle->unk5C0[0].unk34 = vehicle->unk5C0[0].unk36;
    vehicle->unk5C0[0].unk10.vy = func_8003E80C(ground, vehicle->unk5C0[0].unk10.vx, vehicle->unk5C0[0].unk10.vz, vehicle->unk6C.unkBC.vy, &vehicle->unk5C0[0].unk36);
    vehicle->unk5C0[1].unk34 = vehicle->unk5C0[1].unk36;
    vehicle->unk5C0[1].unk10.vy = func_8003E80C(ground, vehicle->unk5C0[1].unk10.vx, vehicle->unk5C0[1].unk10.vz, vehicle->unk6C.unkBC.vy, &vehicle->unk5C0[1].unk36);
    vehicle->unk5C0[3].unk34 = vehicle->unk5C0[3].unk36;
    vehicle->unk5C0[3].unk10.vy = func_8003E80C(ground, vehicle->unk5C0[3].unk10.vx, vehicle->unk5C0[3].unk10.vz, vehicle->unk6C.unkBC.vy, &vehicle->unk5C0[3].unk36);
    vehicle->unk5C0[2].unk34 = vehicle->unk5C0[2].unk36;
    vehicle->unk5C0[2].unk10.vy = func_8003E80C(ground, vehicle->unk5C0[2].unk10.vx, vehicle->unk5C0[2].unk10.vz, vehicle->unk6C.unkBC.vy, &vehicle->unk5C0[2].unk36);
    height = func_8003E80C(ground, vehicle->unk6C.unkBC.vx, vehicle->unk6C.unkBC.vz, vehicle->unk6C.unkBC.vy, &out);
    if (!(vehicle->unk540 & 1)) {
        func_80041A74(vehicle);
    }
    vehicle->unk5A4 = 0;
    vehicle->unk5A6 = 0;
    vehicle->unk5A8 = 0;
    vehicle->unk5AA = 0;
    vehicle->unk5AC = 0;
    func_800406AC(ground, vehicle, &vehicle->unk5C0[0]);
    func_800406AC(ground, vehicle, &vehicle->unk5C0[1]);
    func_800406AC(ground, vehicle, &vehicle->unk5C0[3]);
    func_800406AC(ground, vehicle, &vehicle->unk5C0[2]);
    {
        vehicle->unk5C0[0].unk10.vy = vehicle->unk5C0[0].unk10.vy - D_800114CC[vehicle->unk5C0[0].unk2E] - vehicle->unk5C0[0].unk2C;
        vehicle->unk5C0[0].unk2C = 0;
        vehicle->unk5C0[1].unk10.vy = vehicle->unk5C0[1].unk10.vy - D_800114CC[vehicle->unk5C0[1].unk2E] - vehicle->unk5C0[1].unk2C;
        vehicle->unk5C0[1].unk2C = 0;
        vehicle->unk5C0[3].unk10.vy = vehicle->unk5C0[3].unk10.vy - D_800114CC[vehicle->unk5C0[3].unk2E] - vehicle->unk5C0[3].unk2C;
        vehicle->unk5C0[3].unk2C = 0;
        vehicle->unk5C0[2].unk10.vy = vehicle->unk5C0[2].unk10.vy - D_800114CC[vehicle->unk5C0[2].unk2E] - vehicle->unk5C0[2].unk2C;
        vehicle->unk5C0[2].unk2C = 0;
    }
    vehicle->unk6C.unkBC.vy = (vehicle->unk5C0[0].unk10.vy + vehicle->unk5C0[1].unk10.vy + vehicle->unk5C0[2].unk10.vy + vehicle->unk5C0[3].unk10.vy) >> 2;
    if (height < vehicle->unk6C.unkBC.vy) {
        vehicle->unk6C.unkBC.vy = height;
    }
    if (vehicle->unk5AE == 3) {
        vehicle->unk6C.unkBC.vy += vehicle->unk13C.unkA0 >> 12;
    }
    if (vehicle->unk540 & 0x40) {
        vehicle->unk6C.unkB4.vx = 0;
        vehicle->unk6C.unkB4.vz = 0;
    } else if (vehicle->unk540 & 0x10) {
        dx = (s16)(vehicle->unk5C0[0].unk10.vx - vehicle->unk5C0[2].unk10.vx);
        dz = (s16)(vehicle->unk5C0[0].unk10.vz - vehicle->unk5C0[2].unk10.vz);
        front = (vehicle->unk5C0[0].unk10.vy + vehicle->unk5C0[1].unk10.vy) >> 1;
        left = (vehicle->unk5C0[0].unk10.vy + vehicle->unk5C0[2].unk10.vy) >> 1;
        back = (vehicle->unk5C0[2].unk10.vy + vehicle->unk5C0[3].unk10.vy) >> 1;
        right = (vehicle->unk5C0[1].unk10.vy + vehicle->unk5C0[3].unk10.vy) >> 1;
        len0 = SquareRoot0(dx * dx + dz * dz);
        dx = (s16)(vehicle->unk5C0[0].unk10.vx - vehicle->unk5C0[1].unk10.vx);
        dz = (s16)(vehicle->unk5C0[0].unk10.vz - vehicle->unk5C0[1].unk10.vz);
        len1 = SquareRoot0(dx * dx + dz * dz);
        tilt = (vehicle->unk284 + ratan2(back - front, (s16)len0)) >> 1;
        vehicle->unk6C.unkB4.vx = tilt;
        vehicle->unk284 = tilt;
        tilt = (vehicle->unk286 + ratan2(right - left, (s16)len1)) >> 1;
        vehicle->unk6C.unkB4.vz = tilt;
        vehicle->unk286 = tilt;
    } else {
        if (vehicle->unk8 == 0x13) {
            vehicle->unk6C.unkB4.vx = 0;
            if (vehicle->unk6C.unk8.unk24 > 0) {
                vehicle->unk6C.unkB4.vx = -0xAA;
            }
            if (vehicle->unk6C.unk8.unk24 < 0) {
                vehicle->unk6C.unkB4.vx = 0xAA;
            }
        }
        vehicle->unk6C.unkB4.vz = 0;
        if (vehicle->unk6C.unk60.unk0.unk0.unk24 > 0) {
            vehicle->unk6C.unkB4.vz = -0xAA;
        } else if (vehicle->unk6C.unk60.unk0.unk0.unk24 < 0) {
            vehicle->unk6C.unkB4.vz = 0xAA;
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/33060", func_80042860);
#endif

void func_80042CF4(u16 *angle, s32 target) {
    s16 d;
    s32 t;
    s16 *p = &d;
    s32 step;

    t = (target - *angle) & 0xFFF;
    *p = t;
    if (t > 0x800) {
        *p = t - 0x1000;
    }
    t = *p;
    step = 4;
    if (t > 0) {
        if (t > step) {
            *angle += 4;
        } else {
            *angle = target;
        }
    } else if (t < 0) {
        if (t < 4) {
            *angle -= 4;
        } else {
            *angle = target;
        }
    }
}

void func_80042D7C(u16 *angles, UnkStruct_80042D7C target) {
    func_80042CF4(&angles[0], target.unk0);
    func_80042CF4(&angles[1], target.unk2);
    func_80042CF4(&angles[2], target.unk4);
}

#ifdef NON_MATCHING
/* 89 differing words (us 89, eu 89): registers (the ground and the step swap) */
void func_80042DC8(UnkStruct_800D8DE8 *ground, UnkStruct_80043310 *camera, s32 arg2, s32 arg3, s32 arg4, s32 arg5) {
    SVECTOR ang;
    s32 step;
    s16 ground_y;
    s16 h;
    s16 dist;
    s16 rise;
    s16 target;
    s16 d;
    s32 y;
    s32 turn;
    s16 x;
    s16 z;

    step = D_801F8540 * 32;
    if (camera->unk8.vx < 0) {
        camera->unk8.vx = 0;
    } else if (ground->unk1C < camera->unk8.vx) {
        camera->unk8.vx = ground->unk1C;
    }
    if (camera->unk8.vz < 0) {
        camera->unk8.vz = 0;
    } else if (ground->unk1E < camera->unk8.vz) {
        camera->unk8.vz = ground->unk1E;
    }
    ground_y = func_8003E404(ground, camera->unk8.vx, camera->unk8.vz, camera->unk8.vy);
    dist = (camera->unk38 * 5) / 4;
    ang.vx = camera->unk0.vy;
    x = camera->unk8.vx - ((dist * trig_sin(ang.vx)) >> 12);
    z = camera->unk8.vz + ((dist * trig_sin(ang.vx + 0x400)) >> 12);
    h = func_8003E404(ground, x, z, camera->unk8.vy);
    rise = h - ground_y;
    if (h < ground_y) {
        ground_y = h;
    }
    ang.vx = (ang.vx + 0x200) & 0xFFF;
    x = camera->unk8.vx - ((dist * trig_sin(ang.vx)) >> 12);
    z = camera->unk8.vz + ((dist * trig_sin(ang.vx + 0x400)) >> 12);
    h = func_8003E404(ground, x, z, camera->unk8.vy);
    if (h < ground_y) {
        ground_y = h;
    }
    ang.vx = (ang.vx - 0x400) & 0xFFF;
    x = camera->unk8.vx - ((dist * trig_sin(ang.vx)) >> 12);
    z = camera->unk8.vz + ((dist * trig_sin(ang.vx + 0x400)) >> 12);
    h = func_8003E404(ground, x, z, camera->unk8.vy);
    if (h < ground_y) {
        ground_y = h;
    }
    target = ground_y - arg2;
    if (arg5 == 0) {
        y = camera->unk8.vy;
        d = target - y;
        if (d > 0x100) {
            camera->unk8.vy = y + d / 2;
        } else if (d > step) {
            camera->unk8.vy = y + step;
        } else if (d < 0x100) {
            camera->unk8.vy = y + d / 2;
        } else if (d < step) {
            camera->unk8.vy = y + step;
        } else {
            camera->unk8.vy = target;
        }
    }
    if (arg4 == 0) {
        turn = D_801F8540 * 16;
        y = ratan2(rise, dist) & 0xFFF;
        ang.vy = y;
        if (y > 0x800) {
            ang.vy = y - 0x1000;
        }
        y = ((u16)camera->unk0.vx - arg3) & 0xFFF;
        camera->unk0.vx = y;
        if (y > 0x800) {
            camera->unk0.vx = y - 0x1000;
        }
        if (ang.vy > 0xAA) {
            ang.vy = 0xAA;
        }
        if (ang.vy < -0xAA) {
            ang.vy = -0xAA;
        }
        if (ang.vy > camera->unk0.vx + turn) {
            camera->unk0.vx += turn;
        } else if (ang.vy < camera->unk0.vx - turn) {
            camera->unk0.vx -= turn;
        } else {
            camera->unk0.vx = ang.vy;
        }
        camera->unk0.vx = ((u16)camera->unk0.vx + arg3) & 0xFFF;
    } else {
        camera->unk0.vx = arg3 & 0xFFF;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/33060", func_80042DC8);
#endif

#ifdef NON_MATCHING
/* 448 differing words (us 448, eu 448): registers and scheduling, 7 words short (the frame is 8 bytes smaller) */
void func_80043310(UnkStruct_800D8DE8 *ground, UnkStruct_800219C4 *vehicle, UnkStruct_80043310 *camera) {
    SVECTOR rot;
    SVECTOR ang;
    SVECTOR pos;
    UnkStruct_8001FADC *target;
    UnkStruct_80091304 *kind;
    s16 dist;
    s16 d;
    s16 h;
    s32 y;

    target = vehicle->unk580;
    if (target != NULL) {
        d = -0x40;
        if (target->unkC == 10) {
            camera->unk0.vz = 0;
            camera->unk0.vy = target->unk10.unk44;
            camera->unk0.vx = 0xE3;
            place_(&camera->unk8, &target->unk10.unk50, camera->unk0.vy, d);
            camera->unk8.vy = target->unk10.unk48.vy - 0x5C;
        } else if (target->unkC == 5) {
            camera->unk0.vy = target->unk10.unk44;
            camera->unk0.vx = 0;
            camera->unk0.vz = 0;
            place_(&camera->unk8, &target->unk10.unk48, camera->unk0.vy, d);
            y = target->unk10.unk48.vy;
            camera->unk8.vy = (D_801F8578 == 2) ? y - 0xC : y - 0x18;
        }
    } else {
        kind = &D_80091304[vehicle->unk8];
        switch (vehicle->unkC) {
        case 3:
            dist = 0x400;
            h = -0x200;
            ang.vx = (D_801F8538 * 10) & 0xFFF;
            camera->unk8.vx = vehicle->unk6C.unkBC.vx - ((dist * trig_sin(ang.vx)) >> 12);
            camera->unk8.vz = vehicle->unk6C.unkBC.vz + ((dist * trig_sin(ang.vx + 0x400)) >> 12);
            camera->unk8.vy = func_8003E214(ground, camera->unk8.vx, camera->unk8.vz, h, vehicle);
            ang.vx = (ang.vx + 0x800) & 0xFFF;
            camera->unk0.vy = ang.vx;
            y = camera->unk8.vy + 0x40;
            camera->unk0.vx = ratan2(vehicle->unk6C.unkBC.vy - y, dist);
            camera->unk0.vz = 0;
            break;
        case 0:
            camera->unk8.vx = vehicle->unk6C.unkBC.vx;
            camera->unk8.vz = vehicle->unk6C.unkBC.vz;
            camera->unk8.vy = vehicle->unk6C.unkBC.vy - 0x40;
            if (func_80021330(vehicle) == 0) {
                camera->unk0.vy = vehicle->unk6C.unkB4.vy;
            } else {
                camera->unk0.vy = vehicle->unk6C.unkB4.vy + (vehicle->unk20C.unk0.unk2C >> 12);
            }
            camera->unk0.vz = 0;
            camera->unk0.vx = -(vehicle->unk248.unk0.unk2C >> 12);
            break;
        case 1:
            if (func_80021330(vehicle) == 0) {
                ang.vx = vehicle->unk6C.unkB4.vy;
            } else {
                ang.vx = vehicle->unk6C.unkB4.vy + (vehicle->unk20C.unk0.unk2C >> 12);
            }
            dist = kind->unk10 * 2;
            ang.vx = (ang.vx + 0x800) & 0xFFF;
            if (dist < 0x100) {
                dist = 0x100;
            }
            place_(&camera->unk8, &vehicle->unk6C.unkBC, ang.vx, dist);
            h = -0x80;
            if (D_801F8578 == 1) {
                h = -0xE0;
                ang.vx = 0xAA;
            } else {
                ang.vx = 0x71;
            }
            camera->unk8.vy = func_8003E214(ground, camera->unk8.vx, camera->unk8.vz, h, vehicle);
            if (func_80021330(vehicle) == 0) {
                camera->unk0.vy = vehicle->unk6C.unkB4.vy;
            } else {
                camera->unk0.vy = vehicle->unk6C.unkB4.vy + (vehicle->unk20C.unk0.unk2C >> 12);
            }
            camera->unk0.vz = 0;
            camera->unk0.vx = ang.vx - (vehicle->unk248.unk0.unk2C >> 12);
            break;
        case 2:
            if (func_80021330(vehicle) == 0) {
                ang.vx = vehicle->unk6C.unkB4.vy;
            } else {
                ang.vx = vehicle->unk6C.unkB4.vy + (vehicle->unk20C.unk0.unk2C >> 12);
            }
            dist = kind->unk10 * 2 + 0x20;
            ang.vx = (ang.vx + 0x800) & 0xFFF;
            place_(&camera->unk8, &vehicle->unk6C.unkBC, ang.vx, dist);
            h = kind->unk16 - kind->unkE * 2;
            if (vehicle->unk8 == 9) {
                h -= 0x20;
            }
            camera->unk8.vy = func_8003E214(ground, camera->unk8.vx, camera->unk8.vz, h, vehicle);
            if (func_80021330(vehicle) == 0) {
                rot.vy = vehicle->unk6C.unkB4.vy;
            } else {
                rot.vy = vehicle->unk6C.unkB4.vy + (vehicle->unk20C.unk0.unk2C >> 12);
            }
            rot.vz = 0;
            if (func_80021330(vehicle) == 0) {
                ang.vx = vehicle->unk6C.unkB4.vy;
            } else {
                ang.vx = vehicle->unk6C.unkB4.vy + (vehicle->unk20C.unk0.unk2C >> 12);
            }
            splace_(&pos, &vehicle->unk6C.unkBC, ang.vx, 0x80);
            pos.vy = func_8003E404(ground, pos.vx, pos.vz, vehicle->unk6C.unkBC.vy);
            if ((vehicle->unk540 & 1) && vehicle->unk6C.unkBC.vy < pos.vy) {
                pos.vy = vehicle->unk6C.unkBC.vy;
            }
            pos.vy -= h;
            y = camera->unk8.vy + 0x5C;
            rot.vx = ratan2(vehicle->unk6C.unkBC.vy - y, dist) - (vehicle->unk248.unk0.unk2C >> 12);
            camera->unk0 = rot;
            break;
        case 4:
            break;
        }
    }
    if (camera->unk8.vx < 0) {
        camera->unk8.vx = 0;
    } else if (ground->unk1C < camera->unk8.vx) {
        camera->unk8.vx = ground->unk1C;
    }
    if (camera->unk8.vz < 0) {
        camera->unk8.vz = 0;
    } else if (ground->unk1E < camera->unk8.vz) {
        camera->unk8.vz = ground->unk1E;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/33060", func_80043310);
#endif

#define SETP(t, i, idx, u, v) \
    (t).unk4[i].unk4 = (idx); \
    (t).unk4[i].unk0 = (u); \
    (t).unk4[i].unk2 = (v)

#ifdef NON_MATCHING
/* 4 differing words (us 4, eu 4): two induction variables stepped in the other order */
void func_80043C68(void) {
    s32 row;
    s32 col;
    s32 nq;
    s32 nt;

    nt = 0;
    nq = 0;
    for (row = 0; row < 8; row++) {
        for (col = 0; col < 8; col++) {
            if (row == col) {
                D_80101D20[nt].unk0 = row * 8 + col;
                SETP(D_80101D20[nt], 0, (row + 1) * 9 + col, 0, 0);
                SETP(D_80101D20[nt], 1, (row + 1) * 9 + col + 1, 0xFF, 0);
                SETP(D_80101D20[nt], 2, row * 9 + col, 0, 0xFF);
                nt++;
                D_80101D20[nt].unk0 = row * 8 + col;
                SETP(D_80101D20[nt], 0, (row + 1) * 9 + col + 1, 0xFF, 0);
                SETP(D_80101D20[nt], 1, row * 9 + col + 1, 0xFF, 0xFF);
                SETP(D_80101D20[nt], 2, row * 9 + col, 0, 0xFF);
                nt++;
            } else if (7 - row == col) {
                D_80101D20[nt].unk0 = row * 8 + col;
                SETP(D_80101D20[nt], 0, row * 9 + col, 0, 0xFF);
                SETP(D_80101D20[nt], 1, (row + 1) * 9 + col, 0, 0);
                SETP(D_80101D20[nt], 2, row * 9 + col + 1, 0xFF, 0xFF);
                nt++;
                D_80101D20[nt].unk0 = row * 8 + col;
                SETP(D_80101D20[nt], 0, (row + 1) * 9 + col, 0, 0);
                SETP(D_80101D20[nt], 1, (row + 1) * 9 + col + 1, 0xFF, 0);
                SETP(D_80101D20[nt], 2, row * 9 + col + 1, 0xFF, 0xFF);
                nt++;
            } else {
                D_80101B34[nq].unk4 = (row + 1) * 9 + col + 1;
                D_80101B34[nq].unk0 = row * 8 + col;
                D_80101B34[nq].unk2 = (row + 1) * 9 + col;
                D_80101B34[nq].unk8 = row * 9 + col;
                D_80101B34[nq].unk6 = row * 9 + col + 1;
                nq++;
            }
        }
    }
    nq = 0;
    nt = 0;
    for (row = 0; row < 4; row++) {
        for (col = 0; col < 4; col++) {
            if (row == col) {
                D_80102118[nt].unk0 = row * 4 + col;
                SETP(D_80102118[nt], 0, (row + 1) * 5 + col, 0, 0);
                SETP(D_80102118[nt], 1, (row + 1) * 5 + col + 1, 0xFF, 0);
                SETP(D_80102118[nt], 2, row * 5 + col, 0, 0xFF);
                nt++;
                D_80102118[nt].unk0 = row * 4 + col;
                SETP(D_80102118[nt], 0, (row + 1) * 5 + col + 1, 0xFF, 0);
                SETP(D_80102118[nt], 1, row * 5 + col + 1, 0xFF, 0xFF);
                SETP(D_80102118[nt], 2, row * 5 + col, 0, 0xFF);
                nt++;
            } else if (3 - row == col) {
                D_80102118[nt].unk0 = row * 4 + col;
                SETP(D_80102118[nt], 0, row * 5 + col, 0, 0xFF);
                SETP(D_80102118[nt], 1, (row + 1) * 5 + col, 0, 0);
                SETP(D_80102118[nt], 2, row * 5 + col + 1, 0xFF, 0xFF);
                nt++;
                D_80102118[nt].unk0 = row * 4 + col;
                SETP(D_80102118[nt], 0, (row + 1) * 5 + col, 0, 0);
                SETP(D_80102118[nt], 1, (row + 1) * 5 + col + 1, 0xFF, 0);
                SETP(D_80102118[nt], 2, row * 5 + col + 1, 0xFF, 0xFF);
                nt++;
            } else {
                D_801020BC[nq].unk4 = (row + 1) * 5 + col + 1;
                D_801020BC[nq].unk0 = row * 4 + col;
                D_801020BC[nq].unk2 = (row + 1) * 5 + col;
                D_801020BC[nq].unk8 = row * 5 + col;
                D_801020BC[nq].unk6 = row * 5 + col + 1;
                nq++;
            }
        }
    }
    D_801020BC[8] = D_801020BC[7];
    D_80102118[16] = D_80102118[15];
    D_80101B34[48] = D_80101B34[47];
    D_80101D20[32] = D_80101D20[31];
}
#else
INCLUDE_ASM("asm/nonmatchings/33060", func_80043C68);
#endif
