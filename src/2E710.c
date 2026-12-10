/* 2E710: the ground (include/2E710.h). */
#include "common.h"
#include "2E710.h"

/* The ground's height at (x, z): the cell's corners and centre make four
   triangles. */
s16 func_8003DF10(UnkStruct_800D8DE8 *map, s16 x, s16 z) {
    s32 cx;
    s32 cz;
    s32 fx;
    s32 fz;
    s32 rx;
    s32 h;
    s32 size;
    s32 mid;
    s32 h00;
    s32 h10;
    s32 h01;
    s32 h11;
    UnkStruct_800D8DE8_5F8 *cell;

    cx = x >> 8;
    cz = z >> 8;
    fx = x - (cx << 8);
    fz = z - (cz << 8);
    if (cx < 0) {
        cx = 0;
    } else if (cx > map->unk5F0 - 2) {
        cx = map->unk5F0 - 2;
    }
    if (cz < 0) {
        cz = 0;
    } else if (cz > map->unk5F4 - 2) {
        cz = map->unk5F4 - 2;
    }
    size = 0x100;
    cell = &map->unk5F8[cx][cz];
    rx = size - fx;
    mid = cell->unk8;
    h00 = cell->unk6;
    h10 = map->unk5F8[cx + 1][cz].unk6;
    h01 = map->unk5F8[cx][cz + 1].unk6;
    h11 = map->unk5F8[cx + 1][cz + 1].unk6;
    if (fz < fx) {
        if (fz < rx) {
            h = h00 + ((fx * (h10 - h00) + (fz << 1) * (mid - ((h10 + h00) >> 1))) >> 8);
        } else {
            h = h10 + (((rx << 1) * (mid - ((h11 + h10) >> 1)) + fz * (h11 - h10)) >> 8);
        }
    } else if (fz < rx) {
        h = h00 + (((fx << 1) * (mid - ((h01 + h00) >> 1)) + fz * (h01 - h00)) >> 8);
    } else {
        h = h01 + ((fx * (h11 - h01) + ((size - fz) << 1) * (mid - ((h11 + h01) >> 1))) >> 8);
    }
    return h;
}

s16 func_8003E0FC(UnkStruct_800D8DE8 *map, s16 x, s16 z, s16 y) {
    s32 cx;
    s32 cz;
    s16 h;
    UnkStruct_800D8DE8_5F8 *cell;

    cx = x >> 8;
    cz = z >> 8;
    if (cx < 0) {
        cx = 0;
    } else if (cx > map->unk5F0 - 2) {
        cx = map->unk5F0 - 2;
    }
    if (cz < 0) {
        cz = 0;
    } else if (cz > map->unk5F4 - 2) {
        cz = map->unk5F4 - 2;
    }
    cell = &map->unk5F8[cx][cz];
    switch (cell->unk0 & 0x7000) {
    case 0x2000:
        h = cell->unk8 - (cell->unk10.unk2000->unk0 << 8);
        break;
    case 0x1000:
        h = cell->unk10.unk1000->unk0;
        if (h < y) {
            h = func_8003DF10(map, x, z);
        }
        break;
    default:
        h = func_8003DF10(map, x, z);
        break;
    }
    return h;
}

INCLUDE_ASM("asm/nonmatchings/2E710", func_8003E214);

s16 func_8003E404(UnkStruct_800D8DE8 *map, s16 x, s16 z, s16 y) {
    s32 cx;
    s32 cz;
    s16 h;
    UnkStruct_800D8DE8_5F8 *cell;

    cx = x >> 8;
    cz = z >> 8;
    if (cx < 0) {
        cx = 0;
    } else if (cx > map->unk5F0 - 2) {
        cx = map->unk5F0 - 2;
    }
    if (cz < 0) {
        cz = 0;
    } else if (cz > map->unk5F4 - 2) {
        cz = map->unk5F4 - 2;
    }
    cell = &map->unk5F8[cx][cz];
    if ((cell->unk0 & 0x7000) == 0x1000) {
        h = cell->unk10.unk1000->unk0;
        if (h < y) {
            h = func_8003DF10(map, x, z);
        }
    } else {
        h = func_8003DF10(map, x, z);
    }
    return h;
}

INCLUDE_ASM("asm/nonmatchings/2E710", func_8003E4F8);

s16 func_8003E80C(UnkStruct_800D8DE8 *map, s16 x, s16 z, s16 y, s16 *on) {
    s32 cx;
    s32 cz;
    s16 h;
    UnkStruct_800D8DE8_5F8 *cell;

    cx = x >> 8;
    cz = z >> 8;
    if (cx < 0) {
        cx = 0;
    } else if (cx > map->unk5F0 - 2) {
        cx = map->unk5F0 - 2;
    }
    if (cz < 0) {
        cz = 0;
    } else if (cz > map->unk5F4 - 2) {
        cz = map->unk5F4 - 2;
    }
    cell = &map->unk5F8[cx][cz];
    *on = 0;
    if ((cell->unk0 & 0x7000) == 0x1000) {
        h = cell->unk10.unk1000->unk0;
        if (h < y) {
            *on = -1;
            h = func_8003DF10(map, x, z);
        } else {
            *on = 1;
        }
    } else {
        h = func_8003DF10(map, x, z);
    }
    return h;
}

INCLUDE_ASM("asm/nonmatchings/2E710", func_8003E920);

INCLUDE_ASM("asm/nonmatchings/2E710", func_8003E9EC);

INCLUDE_ASM("asm/nonmatchings/2E710", func_8003EC44);

INCLUDE_ASM("asm/nonmatchings/2E710", func_8003ED90);

INCLUDE_ASM("asm/nonmatchings/2E710", func_8003EF94);

INCLUDE_ASM("asm/nonmatchings/2E710", func_8003F0BC);

INCLUDE_ASM("asm/nonmatchings/2E710", func_8003F17C);

INCLUDE_ASM("asm/nonmatchings/2E710", func_8003F498);

INCLUDE_ASM("asm/nonmatchings/2E710", func_8003F4C0);

INCLUDE_ASM("asm/nonmatchings/2E710", func_8003F61C);

INCLUDE_ASM("asm/nonmatchings/2E710", func_8003F64C);

INCLUDE_ASM("asm/nonmatchings/2E710", func_8003F7B0);

INCLUDE_ASM("asm/nonmatchings/2E710", func_8003F958);

INCLUDE_ASM("asm/nonmatchings/2E710", func_8003F9C0);

INCLUDE_ASM("asm/nonmatchings/2E710", func_8003FCDC);

INCLUDE_ASM("asm/nonmatchings/2E710", func_800406AC);

INCLUDE_ASM("asm/nonmatchings/2E710", func_800415E4);

INCLUDE_ASM("asm/nonmatchings/2E710", func_8004173C);

INCLUDE_ASM("asm/nonmatchings/2E710", func_80041A74);

INCLUDE_ASM("asm/nonmatchings/2E710", func_80041AA8);

INCLUDE_ASM("asm/nonmatchings/2E710", func_800423D8);

INCLUDE_ASM("asm/nonmatchings/2E710", func_800426F0);
