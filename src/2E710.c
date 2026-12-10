/* 2E710: the ground (include/2E710.h). */
#include "common.h"
#include "psyq/libgte.h"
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

#ifdef NON_MATCHING
/* 73 differing words (us 73, eu 73): the loops are while (1)s, as the original's aren't rotated; the effect pool's counter is loaded late and registers differ */
s32 func_8003ED90(UnkStruct_800D8DE8 *map, SVECTOR *pos, s32 all) {
    UnkStruct_800D8DE8_5F8 *cell;
    UnkStruct_80090E78 *e;
    SVECTOR p;
    s32 n;
    s32 i;
    s32 j;
    u16 bits;
    s32 mask;
    s32 value;

    n = 0;
    cell = &map->unk5F8[pos->vx >> 8][pos->vz >> 8];
    i = 0;
    while (1) {
        if (i >= 2) {
            break;
        }
        j = 0;
        while (1) {
            if (j >= 2) {
                break;
            }
            bits = cell->unk2;
            if (i != 0) {
                bits >>= 8;
            }
            if (j != 0) {
                bits >>= 4;
            }
            if ((bits & 0xF) == 5 || all != 0) {
                p = *pos;
                p.vx += i * 0x80 - 0x40;
                p.vz += j * 0x80 - 0x40;
                n++;
                if (D_800910B8 < 16) {
                    e = &D_80090E78[D_800910B8++];
                } else {
                    e = NULL;
                }
                if (e != NULL) {
                    e->unk4 = 1;
                    e->unk1C.vx = 0;
                    e->unk1C.vy = 0;
                    e->unk1C.vz = 0;
                    e->unk14 = p;
                    e->unk6 = 9;
                    e->unk5 = 1;
                    e->unk8 = 0;
                    e->unkC = 0;
                }
                value = 0;
                mask = 0xF;
                if (i != 0) {
                    mask = 0xF00;
                }
                if (j != 0) {
                    mask <<= 4;
                }
                cell->unk2 = (cell->unk2 & ~mask) | value;
                if (cell->unk8 - cell->unk6 < 0x80) {
                    cell->unk8 += 0x20;
                }
            }
            j++;
        }
        i++;
    }
    if (n != 0) {
        func_8003EF94(map, pos);
    }
    return n;
}
#else
INCLUDE_ASM("asm/nonmatchings/2E710", func_8003ED90);
#endif

#ifdef NON_MATCHING
/* 4 differing words (us 4, eu 4): two operand orders; the loops are gotos, as the original's aren't rotated */
void func_8003EF94(UnkStruct_800D8DE8 *map, SVECTOR *pos) {
    UnkStruct_800D8DE8_5F8 *cell;
    UnkStruct_800D8DE8_5F8 *row;
    UnkStruct_800D8DE8_5F8 *c;
    s32 cx;
    s32 cz;
    s32 i;
    s32 j;
    s16 next;
    u16 bits;

    if (map->unk50 == 0) {
        cx = pos->vx >> 8;
        cz = pos->vz >> 8;
        cell = &map->unk5F8[cx][cz];
        next = D_801F85D4[cell->unk4].unkA2;
        if (next >= 0) {
            cell->unk4 = next;
        }
        i = 0;
    next_i:
        if (i < 2) {
            j = 0;
            do {
                row = map->unk5F8[cx + i];
            next_j:
                if (j < 2) {
                    bits = cell->unk2;
                    c = &row[cz + j];
                    if (i != 0) {
                        bits >>= 8;
                    }
                    if (j != 0) {
                        bits >>= 4;
                    }
                    if (c->unkA > 0x30 && (u32) ((bits & 0xF) - 3) >= 2) {
                        c->unkA -= 0x10;
                    }
                    j++;
                    goto next_j;
                }
                i++;
            } while (0);
            goto next_i;
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/2E710", func_8003EF94);
#endif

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
