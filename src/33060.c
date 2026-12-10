#include "common.h"
#include "psyq/libgte.h"
#include "33060.h"

INCLUDE_ASM("asm/nonmatchings/33060", func_80042860);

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

INCLUDE_ASM("asm/nonmatchings/33060", func_80042DC8);

INCLUDE_ASM("asm/nonmatchings/33060", func_80043310);

INCLUDE_ASM("asm/nonmatchings/33060", func_80043C68);
