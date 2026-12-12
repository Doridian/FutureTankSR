/* 2E710: the ground (include/2E710.h). */
#include "common.h"
#include "psyq/libgte.h"
#include "49BA0.h"
#include "33060.h"
#include "1C4B8.h"
#include "psyq/libc.h"
#include "D924.h"
#include "1F950.h"
#include "game/globals.h"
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

#ifdef NON_MATCHING
/* 63 differing words (us 63, eu 63): the map and the height in each other's saved registers, and the height plus y not computed ahead of the test */
s16 func_8003E214(UnkStruct_800D8DE8 *map, s16 x, s16 z, s16 y, UnkStruct_800219C4 *unit) {
    s16 h;
    s32 cx;
    s32 cz;
    s32 n;
    UnkStruct_800D8DE8_5F8 *cell;
    SVECTOR unused;

    h = func_8003DF10(map, x, z);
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
    if ((cell->unk0 & 0x7000) == 0x1000 && cell->unk10.unk1000->unk0 < h) {
        n = unit->unk5C0[0].unk36 + unit->unk5C0[1].unk36 + unit->unk5C0[3].unk36 + unit->unk5C0[2].unk36;
        if (n > 0) {
            return cell->unk10.unk1000->unk0 + y;
        }
        h = y + func_8003DF10(map, x, z);
        if (h < cell->unk10.unk1000->unk0 + 0x20) {
            h = cell->unk10.unk1000->unk0 + 0x20;
        }
        if (n != 0) {
            return h;
        }
    } else {
        h += y;
    }
    if (unit->unk6C.unkBC.vy + y < h) {
        return unit->unk6C.unkBC.vy + y;
    }
    return h;
}
#else
INCLUDE_ASM("asm/nonmatchings/2E710", func_8003E214);
#endif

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

/* The height of what is under (x, z) for something at height y: what
   stands on the cell, if any (*on: 1 on it, -1 under it, 0 none), less
   at its sides. */
#ifdef NON_MATCHING
/* 13 differing words (us 13, eu 13): the cell and `stop` in each other's saved registers */
s16 func_8003E4F8(UnkStruct_800D8DE8 *map, s16 x, s16 z, s16 y, s32 *on) {
    s32 stop;
    s32 cx;
    s32 cz;
    s16 h;
    s32 m;
    s32 m2;
    UnkStruct_8003E0FC *top;
    s32 fl;
    s32 idx;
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
    switch (cell->unk0 & 0x7000) {
    case 0x2000:
        m = map->unk5F8[cx + 1][cz].unk6;
        if (map->unk5F8[cx + 1][cz + 1].unk6 < m) {
            m = map->unk5F8[cx + 1][cz + 1].unk6;
        }
        m2 = m;
        if (map->unk5F8[cx][cz + 1].unk6 < m2) {
            m2 = map->unk5F8[cx][cz + 1].unk6;
        }
        if (cell->unk6 < m2) {
            m2 = cell->unk6;
        }
        if (cell->unk8 < m2) {
            m2 = cell->unk8;
        }
        h = m2 - (cell->unk10.unk2000->unk0 << 8);
        break;
    case 0x1000:
        top = cell->unk10.unk1000;
        h = top->unk0;
        if (h < y) {
            *on = -1;
            h = func_8003DF10(map, x, z);
        } else {
            *on = 1;
            if (top->unk4 >= 0 && func_8003EC44(top->unk8, x & 0xFF, z & 0xFF, NULL, 0x40)) {
                h -= 0x40;
            }
        }
        break;
    case 0x3000:
        stop = 0;
        h = func_8003DF10(map, x, z);
        fl = cell->unk10.unk3000->unk3;
        idx = cell->unk10.unk3000->unk0;
        if ((fl & 2) && idx >= 0) {
            stop = D_801F85D4[idx].unkA2 < 0;
        }
        if (!stop && !(cell->unk10.unk3000->unk3 & 4) &&
            func_8003EC44(cell->unk10.unk3000->unk2, x & 0xFF, z & 0xFF, NULL, 0x40)) {
            h -= 0x80;
        }
        break;
    default:
        h = func_8003DF10(map, x, z);
        break;
    }
    return h;
}
#else
INCLUDE_ASM("asm/nonmatchings/2E710", func_8003E4F8);
#endif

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

s32 func_8003E920(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *a, UnkStruct_800219C4 *b) {
    SVECTOR pa;
    SVECTOR pb;

    pa = a->unk6C.unkBC;
    pb = b->unk6C.unkBC;
    pa.vy += D_80091304[a->unk8].unk14.vy;
    pb.vy += D_80091304[b->unk8].unk14.vy;
    return func_8003E9EC(map, &pa, &pb);
}

/* Whether the ground or what stands on it is between a and b (1), or not
   (0): the line halved, depth first, four times over; a line that goes
   from on something to under it is blocked too. */
s32 func_8003E9EC(UnkStruct_800D8DE8 *map, SVECTOR *pa, SVECTOR *pb) {
    SVECTOR a[5];
    SVECTOR m[5];
    SVECTOR b[5];
    s32 second[5];
    s32 on;
    s32 i;
    s32 side;

    i = 0;
    a[0] = *pa;
    b[0] = *pb;
    side = 0;
    second[0] = 0;
    while (1) {
        m[i].vx = (a[i].vx + b[i].vx) >> 1;
        m[i].vy = (a[i].vy + b[i].vy) >> 1;
        m[i].vz = (a[i].vz + b[i].vz) >> 1;
        if (func_8003E4F8(map, m[i].vx, m[i].vz, m[i].vy, &on) < m[i].vy) {
            return 1;
        }
        if (on != 0) {
            if (side == 0) {
                side = on;
            } else if (side != on) {
                return 1;
            }
        }
        if (i >= 4) {
            while (second[i - 1] == 1) {
                if (i == 1) {
                    return 0;
                }
                i--;
            }
            second[i - 1] = 1;
            a[i] = m[i - 1];
            b[i] = b[i - 1];
            second[i] = 0;
        } else {
            i++;
            a[i] = a[i - 1];
            b[i] = m[i - 1];
            second[i] = 0;
        }
    }
}

/* Whether (x, z), in a cell, is within w of the side `side` of what stands
   on it (0-3 an edge, 4 and 5 a diagonal); if so, out (if any) gets the
   side's direction and how far in. */
s32 func_8003EC44(s32 side, s32 x, s32 z, UnkStruct_8003EC44 *out, s32 w) {
    s16 d;
    u16 ad;

    switch (side) {
    case 0:
        if (0x100 - w < z) {
            if (out != NULL) {
                out->unk8 = 0x800;
                out->unkA = (z - 0x100) + w;
            }
            return 1;
        }
        break;
    case 1:
        if (z < w) {
            if (out != NULL) {
                out->unk8 = 0;
                out->unkA = w - z;
            }
            return 1;
        }
        break;
    case 2:
        if (0x100 - w < x) {
            if (out != NULL) {
                out->unk8 = 0x400;
                out->unkA = x + (w - 0x100);
            }
            return 1;
        }
        break;
    case 3:
        if (x < w) {
            if (out != NULL) {
                out->unk8 = 0xC00;
                out->unkA = w - x;
            }
            return 1;
        }
        break;
    case 4:
        d = x - z;
        ad = d < 0 ? -d : d;
        if (ad < w) {
            if (out != NULL) {
                out->unk8 = 0x200;
                out->unkA = w - ad;
            }
            return 1;
        }
        break;
    case 5:
        d = 0x100 - z - x;
        ad = d < 0 ? -d : d;
        if (ad < w) {
            if (out != NULL) {
                out->unk8 = 0x600;
                out->unkA = w - ad;
            }
            return 1;
        }
        break;
    }
    return 0;
}

#ifdef NON_MATCHING
/* 49 differing words (us 49, eu 49): the loops are while (1)s, as the original's aren't rotated; registers differ (the message queue taken through game/message.h's inline) */
s32 func_8003ED90(UnkStruct_800D8DE8 *map, SVECTOR *pos, s32 all) {
    UnkStruct_800D8DE8_5F8 *cell;
    UnkStruct_8002BB90 *e;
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
                e = func_8002BB90_new();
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

void func_8003EF94(UnkStruct_800D8DE8 *map, SVECTOR *pos) {
    s32 cx;
    s32 cz;
    s32 i;
    s32 j;
    u32 n;
    UnkStruct_801F85D4 *rec;
    UnkStruct_800D8DE8_5F8 *cell;
    UnkStruct_800D8DE8_5F8 *row;
    UnkStruct_800D8DE8_5F8 *c;

    if (map->unk50 != 0) {
        return;
    }
    cx = pos->vx >> 8;
    cz = pos->vz >> 8;
    cell = &map->unk5F8[cx][cz];
    rec = &D_801F85D4[cell->unk4];
    if (rec->unkA2 >= 0) {
        cell->unk4 = rec->unkA2;
    }
    i = 0;
    while (1) {
        if (i >= 2) {
            break;
        }
        j = 0;
        row = map->unk5F8[cx + i];
        while (1) {
            if (j >= 2) {
                break;
            }
            n = cell->unk2;
            c = &row[cz + j];
            if (i != 0) {
                n >>= 8;
            }
            if (j != 0) {
                n >>= 4;
            }
            n &= 0xF;
            if (c->unkA > 0x30 && n != 3 && n != 4) {
                c->unkA -= 0x10;
            }
            j++;
        }
        i++;
    }
}

void func_8003F0BC(UnkStruct_800D8DE8 *map, UnkStruct_800D8DE8_5F8 *cell, s32 a, s32 b, s32 c) {
    UnkStruct_8003E4F8 *rec;
    s32 idx;
    s32 k;
    s32 fl;
    UnkStruct_801F85D4 *r;

    if ((cell->unk0 & 0x7000) == 0x3000) {
        rec = cell->unk10.unk3000;
        k = rec->unk2;
        idx = rec->unk0;
        fl = rec->unk3;
        if (idx >= 0 && (fl & 2) && (k == a || k == b || k == c)) {
            r = &D_801F85D4[idx];
            if (r->unkA2 >= 0) {
                cell->unk10.unk3000->unk0 = r->unkA2;
                func_8005A1CC(&D_8008EBD0, cell->unk10.unk3000->unk4, 0xFF, 0xFF);
            }
        }
    }
}

/* the cell under (x, z), in units of cells, kept off the map's last row
   and column (inline in func_8003F17C) */
static inline UnkStruct_800D8DE8_5F8 *cell_clamped(UnkStruct_800D8DE8 *map, s32 cx, s32 cz) {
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
    return &map->unk5F8[cx][cz];
}

void func_8003F17C(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *unit) {
    UnkStruct_80091304 *kind = &D_80091304[unit->unk8];

    func_8003F0BC(map, cell_clamped(map, (unit->unk6C.unkBC.vx - kind->unkC.vx) >> 8, (unit->unk6C.unkBC.vz + kind->unkC.vz) >> 8), 1, 2, 5);
    func_8003F0BC(map, cell_clamped(map, (unit->unk6C.unkBC.vx + kind->unkC.vx) >> 8, (unit->unk6C.unkBC.vz + kind->unkC.vz) >> 8), 1, 3, 4);
    func_8003F0BC(map, cell_clamped(map, (unit->unk6C.unkBC.vx - kind->unkC.vx) >> 8, (unit->unk6C.unkBC.vz - kind->unkC.vz) >> 8), 0, 2, 4);
    func_8003F0BC(map, cell_clamped(map, (unit->unk6C.unkBC.vx + kind->unkC.vx) >> 8, (unit->unk6C.unkBC.vz - kind->unkC.vz) >> 8), 0, 3, 5);
}

/* Whether the thing can go (its kind becomes another). */
s32 func_8003F498(UnkStruct_8003F498 *thing) {
    return D_800D2D18.unk0[thing->unk8].unk0 != thing->unk8;
}

/* The thing on the cell (kind 0x4000) goes: a message of kind 3 says so,
   or, with none free, it becomes what it becomes at once. */
void func_8003F4C0(UnkStruct_800D8DE8_5F8 *cell, SVECTOR *pos) {
    UnkStruct_8001F84C *q;
    UnkStruct_8002BB90 *e;

    q = D_800D1EF8;
    if (q != NULL) {
        func_8001F8B0(q, pos, &D_80102CFC[0], &D_80102CFC[1]);
        func_8002B568(&D_800D1074, q);
    }
    func_8005A1CC(&D_8008EBD0, 8, 0xFF, 0xFF);
    e = func_8002BB90_new();
    if (e != NULL) {
        e->unk4 = 3;
        e->unk5 = 0;
        e->unk6 = cell->unk10.unk4000->unk8;
        e->unk8 = (s32) cell;
        e->unkC = 0;
        e->unk14 = *pos;
        e->unk1C = cell->unk10.unk5000->unk8;
    } else {
        cell->unk10.unk4000->unk8 = D_800D2D18.unk0[cell->unk10.unk4000->unk8].unk0;
    }
}

/* Whether the thing can go (its kind becomes another). */
s32 func_8003F61C(UnkStruct_80030C94 *thing) {
    return D_800D2190.unk0[thing->unk10].unk4 != thing->unk10;
}

/* The thing on the cell (kind 0x5000) goes: a message of kind 2 says so,
   or, with none free, it becomes what it becomes at once. */
void func_8003F64C(UnkStruct_800D8DE8_5F8 *cell, SVECTOR *pos) {
    UnkStruct_8001F84C *q;
    UnkStruct_8002BB90 *e;

    q = D_800D1EF8;
    if (q != NULL) {
        func_8001F8B0(q, pos, &D_80102CFC[0], &D_80102CFC[1]);
        func_8002B568(&D_800D1074, q);
    }
    func_8005A1CC(&D_8008EBD0, 8, 0xFF, 0xFF);
    e = func_8002BB90_new();
    if (e != NULL) {
        e->unk4 = 2;
        e->unk5 = 0;
        e->unk6 = cell->unk10.unk5000->unk10;
        e->unk8 = (s32) cell;
        e->unkC = 0;
        e->unk14 = *pos;
        e->unk1C = cell->unk10.unk5000->unk8;
    } else {
        cell->unk10.unk5000->unk10 = D_800D2190.unk0[cell->unk10.unk5000->unk10].unk4;
    }
}

/* A hit of kind `kind` at pos: takes from the count of the cell's
   (kind 0x1000) unkA; the first to run out starts the level's unk5CC. */
void func_8003F7B0(UnkStruct_800D8DE8 *map, SVECTOR *pos, s32 kind) {
    UnkStruct_800D20E8_0 *k;
    s32 cx;
    s32 cz;
    s32 i;
    UnkStruct_800D8DE8_5F8 *cell;

    func_8005A1CC(&D_8008EBD0, 8, 0xFF, 0xFF);
    k = &D_800D20E8.unk0[kind];
    cx = pos->vx >> 8;
    cz = pos->vz >> 8;
    if (cx >= 0 && cz >= 0 && cx < 64 && cz <= 128) {
        cell = &map->unk5F8[cx][cz];
        if ((cell->unk0 & 0x7000) == 0x1000) {
            i = cell->unk10.unk1000->unkA;
            if (i >= 0 && i < map->unk5C4 && map->unk5C8[i] >= 0) {
                map->unk5C8[i] -= k->unk6;
                if (map->unk5C8[i] <= 0) {
                    if (map->unk5CC == 0) {
                        map->unk5CC = 1;
                        map->unk5D0 = 0;
                        map->unk5D8 = D_801F8538 + map->unk5D4;
                        map->unk5E4 = *pos;
                        map->unk5D4 = 0xC;
                        map->unk5DC = 0x80;
                        map->unk5E0 = i;
                    } else {
                        map->unk5C8[i] = 1;
                    }
                }
            }
        }
    }
}

void func_8003F958(UnkStruct_800D8DE8 *map, SVECTOR *pos) {
    func_8005A1CC(&D_8008EBD0, 8, 0xFF, 0xFF);
    if (func_8003ED90(map, pos, 0) == 0) {
        func_8003EF94(map, pos);
    }
}

/* |dx| and |dz|'s larger plus a quarter of the smaller: about the distance
   (as 1F950's and D924's) */
static inline s32 func_8003F9C0_dist(s16 dx, s16 dz) {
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

/* An explosion at pos (a message of kind 1): it hits the units near
   (D924's func_80029944, kind 0xD) but `by`, the things on the nine cells
   about it go, and the ground there takes it (func_8003F958). */
void func_8003F9C0(UnkStruct_800D8DE8 *map, SVECTOR *pos, UnkStruct_800219C4 *by) {
    UnkStruct_8002BB90 *e;
    UnkStruct_800219C4 *unit;
    UnkStruct_800219C4 *next;
    UnkStruct_800D8DE8_5F8 *cell;
    SVECTOR p;
    s32 d;
    s32 x0;
    s32 x1;
    s32 z0;
    s32 z1;
    s32 x;
    s32 z;

    e = func_8002BB90_new();
    if (e != NULL) {
        e->unk4 = 1;
        e->unk14 = *pos;
        e->unk1C.vx = 0;
        e->unk1C.vy = 0;
        e->unk1C.vz = 0;
        e->unk6 = 10;
        e->unk5 = 1;
        e->unk8 = 0;
        e->unkC = 0;
    }
    unit = D_800B77AC;
    while (1) {
        if (unit == NULL) {
            break;
        }
        next = unit->next;
        if (unit->unk2B6 == 0) {
            d = func_8003F9C0_dist(pos->vx - unit->unk6C.unkBC.vx, pos->vz - unit->unk6C.unkBC.vz);
            if (d < 0x300 && by != unit) {
                func_80029944(unit, by, 0xD, (rand() << 13) >> 16);
            }
        }
        unit = next;
    }
    x0 = (pos->vx >> 8) - 1;
    x1 = (pos->vx >> 8) + 1;
    z0 = (pos->vz >> 8) - 1;
    z1 = (pos->vz >> 8) + 1;
    if (x0 < 0) {
        x0 = 0;
    }
    if (z0 < 0) {
        z0 = 0;
    }
    if (x1 >= map->unk5F0 - 1) {
        x1 = map->unk5F0 - 1;
    }
    if (z1 >= map->unk5F4 - 1) {
        z1 = map->unk5F4 - 1;
    }
    x = x0;
    while (1) {
        if (x > x1) {
            break;
        }
        z = z0;
        while (1) {
            if (z > z1) {
                break;
            }
            cell = &map->unk5F8[x][z];
            if ((cell->unk0 & 0x7000) == 0x4000) {
                if (func_8003F498(cell->unk10.unk4000)) {
                    func_8003F4C0(cell, &cell->unk10.unk4000->unk0);
                }
            } else if ((cell->unk0 & 0x7000) == 0x5000) {
                if (func_8003F61C(cell->unk10.unk5000)) {
                    func_8003F64C(cell, &cell->unk10.unk5000->unk0.pos);
                }
            }
            p.vx = x << 8;
            p.vz = z << 8;
            p.vy = cell->unk8;
            func_8003F958(map, &p);
            z++;
        }
        x++;
    }
}

/* What a shot (body, of kind `kind`, from `unit`) at its position hits on
   the ground: 0 nothing, 1 the ground or what stands on it (which takes
   it, with `unit`'s shots: a message of kind 1 says so), 2 off the map. */
#ifdef NON_MATCHING
/* 487 differing words (us 487, eu 487): D_800927FC's points are four s16 fields each here; as
   SVECTORs (their address taken: &D_800927FC[t].unk8) it matches */
/* c moved by o */
static inline void func_8003FCDC_add(SVECTOR *c, SVECTOR *o) {
    c->vx += o->vx;
    c->vy += o->vy;
    c->vz += o->vz;
}

/* whether p is inside the box about c, size its half sizes */
static inline s32 func_8003FCDC_in(SVECTOR *p, SVECTOR *c, SVECTOR *size) {
    return p->vx > c->vx - size->vx && p->vx < c->vx + size->vx &&
           p->vz > c->vz - size->vz && p->vz < c->vz + size->vz &&
           p->vy > c->vy - size->vy && p->vy < c->vy + size->vy;
}

static inline UnkStruct_800D8DE8_5F8 *func_8003FCDC_cell(UnkStruct_800D8DE8 *map, s16 x, s16 z) {
    s32 cx = x >> 8;
    s32 cz = z >> 8;
    return &map->unk5F8[cx][cz];
}


s32 func_8003FCDC(UnkStruct_800D8DE8 *map, s32 kind, UnkStruct_80057E58 *body, UnkStruct_800219C4 *unit) {
    s32 hit;
    s32 own;
    s16 h;
    s16 y;
    s32 in;
    s32 t;
    s32 top;
    s32 what;
    UnkStruct_800D8DE8_5F8 *cell;
    UnkStruct_8001F84C *q;
    UnkStruct_800927FC *k;
    SVECTOR c;
    SVECTOR c2;

    hit = 0;
    own = 0;
    if (unit != NULL) {
        own = unit->unk568 != 0;
    }
    if (body->unk48.vx < 0 || body->unk48.vx > map->unk1C || body->unk48.vz < 0 || body->unk48.vz > map->unk1E) {
        hit = 2;
    } else {
        h = func_8003DF10(map, body->unk48.vx, body->unk48.vz);
        cell = func_8003FCDC_cell(map, body->unk48.vx, body->unk48.vz);
        switch (kind) {
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 10:
        case 15:
        case 17:
            y = body->unk48.vy;
            if (y > h) {
                if (own || kind == 10) {
                    if (kind != 15 && kind != 4 && kind != 7) {
                        func_8003F958(map, &body->unk48);
                    }
                    if (kind == 10) {
                        func_8003F9C0(map, &body->unk48, unit);
                        hit = 1;
                        break;
                    } else {
                        UnkStruct_8002BB90 *e = func_8002BB90_new();
                        if (e != NULL) {
                            e->unk4 = 1;
                            e->unk14 = body->unk48;
                            e->unk1C.vx = 0;
                            e->unk1C.vy = body->unk44;
                            e->unk1C.vz = 0;
                            e->unk6 = kind;
                            e->unk5 = 1;
                            e->unk8 = 0;
                            e->unkC = 0;
                        }
                    }
                }
                hit = 1;
                break;
            }
            what = cell->unk0 & 0x7000;
            if (what == 0x4000) {
                if (func_8003F498(cell->unk10.unk4000)) {
                    t = cell->unk10.unk4000->unk8;
                    c = cell->unk10.unk4000->unk0;
                    k = &D_800927FC[t];
                    c.vx += k->unk8;
                    c.vy += k->unkA;
                    c.vz += k->unkC;
                    if (body->unk48.vx > c.vx - k->unk18 && body->unk48.vx < c.vx + k->unk18 &&
                        body->unk48.vz > c.vz - k->unk1C && body->unk48.vz < c.vz + k->unk1C &&
                        body->unk48.vy > c.vy - k->unk1A && body->unk48.vy < c.vy + k->unk1A) {
                        if (own) {
                            func_8003F4C0(cell, &body->unk48);
                            if (kind == 10) {
                                func_8003F9C0(map, &body->unk48, unit);
                            }
                            {
                                UnkStruct_8002BB90 *e = func_8002BB90_new();
                                if (e != NULL) {
                                    e->unk4 = 1;
                                    e->unk14 = body->unk48;
                                    e->unk1C.vx = 0;
                                    e->unk1C.vy = body->unk44;
                                    e->unk1C.vz = 0;
                                    e->unk6 = kind;
                                    e->unk5 = 2;
                                    e->unk8 = 0;
                                    e->unkC = 0;
                                }
                            }
                        }
                        hit = 1;
                    }
                }
            } else if (what == 0x5000) {
                if (func_8003F61C(cell->unk10.unk5000)) {
                    t = cell->unk10.unk5000->unk10;
                    c = cell->unk10.unk5000->unk0.pos;
                    func_8003FCDC_add(&c, &D_80091304[t].unk24);
                    c2 = cell->unk10.unk5000->unk0.pos;
                    func_8003FCDC_add(&c2, &D_80091304[t].unk14);
                    in = func_8003FCDC_in(&body->unk48, &c, &D_80091304[t].unk1C) ||
                         func_8003FCDC_in(&body->unk48, &c2, &D_80091304[t].unkC);
                    if (in) {
                        if (own) {
                            func_8003F64C(cell, &body->unk48);
                            if (kind == 10) {
                                func_8003F9C0(map, &body->unk48, unit);
                            }
                            {
                                UnkStruct_8002BB90 *e = func_8002BB90_new();
                                if (e != NULL) {
                                    e->unk4 = 1;
                                    e->unk1C.vx = 0;
                                    e->unk1C.vy = body->unk44;
                                    e->unk1C.vz = 0;
                                    e->unk14 = body->unk48;
                                    e->unk6 = kind;
                                    e->unk5 = 3;
                                    e->unk8 = 0;
                                    e->unkC = 0;
                                }
                            }
                        }
                        hit = 1;
                    }
                }
            } else if (what == 0x2000) {
                if (h - (cell->unk10.unk2000->unk0 << 8) < y) {
                    if (own) {
                        if (kind != 15) {
                            q = D_800D1EF8;
                            if (q != NULL) {
                                func_8001F978(q, &body->unk48, &D_80102CFC[0], &D_80102CFC[1]);
                                func_8002B568(&D_800D1074, q);
                                q = D_800D1EF8;
                            }
                            {
                                UnkStruct_8001F84C *q2 = q;
                                if (q2 != NULL) {
                                    func_8001F8B0(q2, &body->unk48, &D_80102CFC[0], &D_80102CFC[1]);
                                    func_8002B568(&D_800D1074, q2);
                                    func_8005A1CC(&D_8008EBD0, 8, 0xFF, 0xFF);
                                }
                            }
                        }
                        if (kind == 10) {
                            func_8003F9C0(map, &body->unk48, unit);
                            hit = 1;
                            break;
                        } else {
                            UnkStruct_8002BB90 *e = func_8002BB90_new();
                            if (e != NULL) {
                                e->unk4 = 1;
                                e->unk14 = body->unk48;
                                e->unk1C.vx = 0;
                                e->unk1C.vy = body->unk44;
                                e->unk1C.vz = 0;
                                e->unk6 = kind;
                                e->unk5 = 4;
                                e->unk8 = 0;
                                e->unkC = 0;
                            }
                        }
                    }
                    hit = 1;
                }
            } else if (what == 0x1000) {
                top = cell->unk10.unk1000->unk0;
                if (((y - top) ^ (body->unk50.vy - top)) & 0x10000000) {
                    body->unk48.vy = top;
                    if (own) {
                        func_8003F7B0(map, &body->unk48, kind);
                        if (kind == 10) {
                            func_8003F9C0(map, &body->unk48, unit);
                            hit = 1;
                            break;
                        } else {
                            UnkStruct_8002BB90 *e = func_8002BB90_new();
                            if (e != NULL) {
                                e->unk4 = 1;
                                e->unk14 = body->unk48;
                                e->unk1C.vx = 0;
                                e->unk1C.vy = body->unk44;
                                e->unk1C.vz = 0;
                                e->unk6 = kind;
                                e->unk5 = 6;
                                e->unk8 = 0;
                                e->unkC = 0;
                            }
                        }
                    }
                    hit = 1;
                }
            }
            break;
        case 9:
            break;
        default:
            y = body->unk48.vy;
            if (y > h) {
                hit = 1;
            } else if ((cell->unk0 & 0x7000) == 0x2000 && h - (cell->unk10.unk2000->unk0 << 8) < y) {
                hit = 1;
            }
            break;
        }
    }
    return hit;
}
#else
INCLUDE_ASM("asm/nonmatchings/2E710", func_8003FCDC);
#endif

#ifdef NON_MATCHING
/* 852 differing words (us 852, eu 852): the shape is right block by block (11 words short); cx and cz swap registers, and the edge tests' nibbles and depth live in other registers */
/* whether the cell stops something at height y going onto it */
static inline s32 func_800406AC_solid(UnkStruct_800D8DE8_5F8 *cell, s16 y) {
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
        return cell->unk10.unk1000->unk0 < y && y < cell->unk10.unk1000->unk0 + 0x80;
    }
    return 0;
}

/* The ground under a wheel: what it is on (its unk2E), and what it is
   against (its unk18, unk24). */
void func_800406AC(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *unit, UnkStruct_800219C4_5C0 *wheel) {
    s16 x;
    s16 z;
    s16 qx;
    s16 qz;
    s32 cx;
    s32 cz;
    s32 fx;
    s32 fz;
    s32 hx;
    s32 hz;
    s32 d;
    s32 e;
    s32 t;
    u8 k;
    u8 what;
    u16 n;
    s16 idx;
    s32 side;
    s32 fl;
    s16 a;
    s16 b;
    UnkStruct_800D8DE8_5F8 *cell;

    if (D_801F8644 == 0) {
        wheel->unk2E = 0;
        return;
    }
    x = wheel->unk10.vx;
    z = wheel->unk10.vz;
    wheel->unk24 = 0;
    qx = x >> 7;
    cx = qx >> 1;
    qz = z >> 7;
    cz = qz >> 1;
    fx = x & 0xFF;
    fz = z & 0xFF;
    hx = qx != 0;
    hz = qz != 0;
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
    wheel->unk30 = 0;
    wheel->unk32 = 0;
    if (wheel->unk36 > 0) {
        wheel->unk2E = 0;
    } else {
        n = cell->unk2;
        if (hx) {
            n >>= 8;
        }
        if (hz) {
            n >>= 4;
        }
        wheel->unk2E = (u8)(n & 0xF);
        if (wheel->unk2E == 7) {
            if (unit->unk540 & 2) {
                wheel->unk2E = 0;
            } else {
                wheel->unk2E = 3;
            }
        }
    }
    if ((unit->unk540 & 1) && wheel->unk2E != 1) {
        wheel->unk2E = 0;
    } else if (unit->unk540 & 0x240) {
        wheel->unk2E = 0;
    } else if (unit->unk540 & 0x10) {
        if (unit->unk568 == 0 && wheel->unk2E == 3 && wheel->unk36 <= 0) {
            wheel->unk2E = 1;
            d = -1;
            if (unit->unk6C.unkBC.vx < (cx << 8) + (hx << 7)) {
                t = wheel->unk10.vx - ((cx << 8) + (hx << 7));
                if (d < t) {
                    if (hx == 1) {
                        n = map->unk5F8[cx][cz].unk2;
                    } else {
                        n = map->unk5F8[cx - 1][cz].unk2 >> 8;
                    }
                    if (hz) {
                        n >>= 4;
                    }
                    if ((u8)(n & 0xF) != 3 && (u8)(n & 0xF) != 7) {
                        wheel->unk18.unk0 = wheel->unk10;
                        d = t;
                        wheel->unk18.unk0.vx = (cx << 8) + (hx << 7);
                        wheel->unk18.unk8 = 0xC00;
                        wheel->unk18.unkA = d;
                    }
                }
            }
            e = (cx + 1) << 8;
            if (!hx) {
                e -= 0x80;
            }
            if (e < unit->unk6C.unkBC.vx) {
                t = e - wheel->unk10.vx;
                if (d < t) {
                    if (!hx) {
                        n = map->unk5F8[cx][cz].unk2 >> 8;
                    } else {
                        n = map->unk5F8[cx + 1][cz].unk2;
                    }
                    if (hz) {
                        n >>= 4;
                    }
                    if ((u8)(n & 0xF) != 3 && (u8)(n & 0xF) != 7) {
                        wheel->unk18.unk0 = wheel->unk10;
                        d = t;
                        wheel->unk18.unk0.vx = e;
                        wheel->unk18.unk8 = 0x400;
                        wheel->unk18.unkA = d;
                    }
                }
            }
            e = cz << 8;
            if (hz == 1) {
                e += 0x80;
            }
            if (unit->unk6C.unkBC.vz < e) {
                t = wheel->unk10.vz - e;
                if (d < t) {
                    if (hz == 1) {
                        n = map->unk5F8[cx][cz].unk2;
                        if (hx) {
                            n >>= 8;
                        }
                    } else {
                        n = map->unk5F8[cx][cz - 1].unk2;
                        if (hx) {
                            n >>= 8;
                        }
                        n >>= 4;
                    }
                    if ((u8)(n & 0xF) != 3 && (u8)(n & 0xF) != 7) {
                        wheel->unk18.unk0 = wheel->unk10;
                        d = t;
                        wheel->unk18.unk0.vz = e;
                        wheel->unk18.unk8 = 0;
                        wheel->unk18.unkA = d;
                    }
                }
            }
            e = (cz + 1) << 8;
            if (!hz) {
                e -= 0x80;
            }
            if (e < unit->unk6C.unkBC.vz) {
                t = e - wheel->unk10.vz;
                if (d < t) {
                    if (hz == 1) {
                        n = map->unk5F8[cx][cz].unk2;
                        if (hx) {
                            n >>= 8;
                        }
                    } else {
                        n = map->unk5F8[cx][cz - 1].unk2;
                        if (hx) {
                            n >>= 8;
                        }
                        n >>= 4;
                    }
                    if ((u8)(n & 0xF) != 3 && (u8)(n & 0xF) != 7) {
                        wheel->unk18.unk0 = wheel->unk10;
                        d = t;
                        wheel->unk18.unk0.vz = e;
                        wheel->unk18.unk8 = 0x800;
                        wheel->unk18.unkA = d;
                    }
                }
            }
            if (d >= 0) {
                goto against;
            }
        } else if (func_800406AC_solid(cell, wheel->unk10.vy)) {
            wheel->unk2E = 1;
            d = -1;
            if (unit->unk6C.unkBC.vx < cx << 8) {
                t = wheel->unk10.vx - (cx << 8);
                if (d < t && !func_800406AC_solid(&map->unk5F8[cx - 1][cz], unit->unk6C.unkBC.vy)) {
                    wheel->unk18.unk0 = wheel->unk10;
                    d = t;
                    wheel->unk18.unk0.vx = cx << 8;
                    wheel->unk18.unk8 = 0xC00;
                    wheel->unk18.unkA = d;
                }
            }
            if ((cx + 1) << 8 < unit->unk6C.unkBC.vx) {
                t = ((cx + 1) << 8) - wheel->unk10.vx;
                if (d < t && !func_800406AC_solid(&map->unk5F8[cx + 1][cz], unit->unk6C.unkBC.vy)) {
                    wheel->unk18.unk0 = wheel->unk10;
                    d = t;
                    wheel->unk18.unk0.vx = (cx + 1) << 8;
                    wheel->unk18.unk8 = 0x400;
                    wheel->unk18.unkA = d;
                }
            }
            if (unit->unk6C.unkBC.vz < cz << 8) {
                t = wheel->unk10.vz - (cz << 8);
                if (d < t && !func_800406AC_solid(&map->unk5F8[cx][cz - 1], unit->unk6C.unkBC.vy)) {
                    wheel->unk18.unk0 = wheel->unk10;
                    d = t;
                    wheel->unk18.unk0.vz = cz << 8;
                    wheel->unk18.unk8 = 0;
                    wheel->unk18.unkA = d;
                }
            }
            if ((cz + 1) << 8 < unit->unk6C.unkBC.vz) {
                t = ((cz + 1) << 8) - wheel->unk10.vz;
                if (d < t && !func_800406AC_solid(&map->unk5F8[cx][cz + 1], unit->unk6C.unkBC.vy)) {
                    wheel->unk18.unk0 = wheel->unk10;
                    d = t;
                    wheel->unk18.unk0.vz = (cz + 1) << 8;
                    wheel->unk18.unk8 = 0x800;
                    wheel->unk18.unkA = d;
                }
            }
            if (d >= 0) {
                goto against;
            }
        } else {
            idx = -1;
            if ((cell->unk0 & 0x7000) == 0x1000 && wheel->unk36 > 0) {
                if (cell->unk10.unk1000->unk4 >= 0) {
                    idx = cell->unk10.unk1000->unk4;
                    side = cell->unk10.unk1000->unk8;
                    fl = 0;
                } else {
                    wheel->unk2E = 0;
                }
            } else if ((cell->unk0 & 0x7000) == 0x3000) {
                side = cell->unk10.unk3000->unk2;
                idx = cell->unk10.unk3000->unk0;
                fl = cell->unk10.unk3000->unk3;
            }
            if (idx >= 0) {
                what = 1;
                if (fl & 2) {
                    what = 6;
                }
                if (func_8003EC44(side, fx, fz, &wheel->unk18, 0x40)) {
                    wheel->unk2E = what;
                    if (unit->unk568 != 0 && what == 6) {
                        if (D_801F85D4[idx].unkA2 >= 0) {
                            cell->unk10.unk3000->unk0 = D_801F85D4[idx].unkA2;
                            func_8005A1CC(&D_8008EBD0, 0x17, 0xFF, 0xFF);
                        }
                    } else if (what == 1) {
                        wheel->unk18.unk0 = wheel->unk10;
                        a = (unit->unk6C.unkB4.vy + wheel->unk28) & 0xFFF;
                        b = wheel->unk18.unk8;
                        a &= 0xFFF;
                        b &= 0xFFF;
                        t = (s16)(b - a);
                        if (t > 0x800) {
                            t -= 0x1000;
                        } else if (t < -0x800) {
                            t += 0x1000;
                        }
                        t = (s16)t;
                        if (t < 0) {
                            t = -t;
                        }
                        if ((u16)t > 0x400) {
                            wheel->unk18.unk8 = (wheel->unk18.unk8 + 0x800) & 0xFFF;
                        }
                    against:
                        wheel->unk24 = 1;
                        unit->unk5AC++;
                    }
                }
            }
        }
    }
    if (wheel->unk2E == 2) {
        unit->unk5AA++;
        wheel->unk30 = map->unk5F8[cx + 1][cz + 1].unk6 + (map->unk5F8[cx + 1][cz].unk6 - map->unk5F8[cx][cz].unk6) -
                       map->unk5F8[cx][cz + 1].unk6;
        wheel->unk32 = map->unk5F8[cx + 1][cz + 1].unk6 + (map->unk5F8[cx][cz + 1].unk6 - map->unk5F8[cx][cz].unk6) -
                       map->unk5F8[cx + 1][cz].unk6;
    } else if (wheel->unk2E == 4) {
        unit->unk5A6++;
    } else if (wheel->unk2E == 3) {
        unit->unk5A4++;
    } else if (wheel->unk2E == 5) {
        unit->unk5A8++;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/2E710", func_800406AC);
#endif

void func_800415E4(UnkStruct_800219C4 *unit, s32 lo, s32 target, s32 hi) {
    SVECTOR a;
    SVECTOR b;
    s32 mid;
    s32 t;

    if (lo < hi) {
        a = unit->unk6C.unkC4;
        b = unit->unk6C.unkBC;
    } else {
        b = unit->unk6C.unkC4;
        a = unit->unk6C.unkBC;
        t = lo;
        lo = hi;
        hi = t;
    }
    while (1) {
        if (hi - lo <= 2 && hi - lo >= -2) {
            break;
        }
        mid = (hi + lo) >> 1;
        if (mid < target) {
            lo = mid;
            a.vx = (a.vx + b.vx) >> 1;
            a.vz = (a.vz + b.vz) >> 1;
        } else {
            hi = mid;
            b.vx = (a.vx + b.vx) >> 1;
            b.vz = (a.vz + b.vz) >> 1;
        }
    }
    unit->unk6C.unkBC = a;
}

#ifdef NON_MATCHING
/* 137 differing words (us 137, eu 137): the x and z distances in each other's registers; its jump table follows func_8003FCDC's, still asm */
/* Whether the unit, moving from unkC4 to unkBC, ran into the side of what
   stands on the cell (cx, cz) (func_8003EC44's sides); if so, it is put
   back where it met it (func_800415E4). */
s32 func_8004173C(UnkStruct_800219C4 *unit, s32 cx, s32 cz) {
    UnkStruct_800D8DE8_5F8 *cell;
    s16 idx;
    s16 side;
    s32 fl;
    u8 k;
    s32 z0;
    s32 x0;
    s32 z1;
    s32 x1;

    cell = &D_800D8DE8.unk5F8[cx][cz];
    idx = -1;
    if ((cell->unk0 & 0x7000) == 0x1000 && cell->unk10.unk1000->unk0 >= unit->unk6C.unkBC.vy) {
        if (cell->unk10.unk1000->unk4 < 0) {
            return 0;
        }
        idx = cell->unk10.unk1000->unk4;
        side = cell->unk10.unk1000->unk8;
        fl = 0;
    } else if ((cell->unk0 & 0x7000) == 0x3000) {
        side = cell->unk10.unk3000->unk2;
        idx = cell->unk10.unk3000->unk0;
        fl = cell->unk10.unk3000->unk3;
    }
    if (idx < 0) {
        return 0;
    }
    k = (fl & 2) ? 6 : 1;
    if (k == 6) {
        return 0;
    }
    x0 = unit->unk6C.unkBC.vx - (cx << 8);
    z0 = unit->unk6C.unkBC.vz - (cz << 8);
    z1 = unit->unk6C.unkC4.vz - (cz << 8);
    x1 = unit->unk6C.unkC4.vx - (cx << 8);
    switch (side) {
    case 0:
        if (z0 > 0xD0 && z1 < 0xD0) {
            func_800415E4(unit, z1, 0xBE, z0);
            return 1;
        }
        if (z0 < 0x100 && z1 > 0xD0) {
            func_800415E4(unit, z1, 0x112, z0);
            return 1;
        }
        break;
    case 1:
        if (z0 < 0x30 && z1 > 0x30) {
            func_800415E4(unit, z1, 0x42, z0);
            return 1;
        }
        if (z0 > 0 && z1 < 0) {
            func_800415E4(unit, z1, -0x12, z0);
            return 1;
        }
        break;
    case 2:
        if (x0 > 0xD0 && x1 < 0xD0) {
            func_800415E4(unit, x1, 0xBE, x0);
            return 1;
        }
        if (x0 < 0x100 && x1 > 0xD0) {
            func_800415E4(unit, x1, 0x112, x0);
            return 1;
        }
        break;
    case 3:
        if (x0 < 0x30 && x1 > 0x30) {
            func_800415E4(unit, x1, 0x42, x0);
            return 1;
        }
        if (x0 > 0 && x1 < 0) {
            func_800415E4(unit, x1, -0x12, x0);
            return 1;
        }
        break;
    case 4:
        if (z1 < x1 - 0x30 && x0 - 0x30 < z0) {
            func_800415E4(unit, 0, x1 - (z1 + 0x30), (x1 - (z1 + 0x30)) + (z0 - x0 + 0x30));
            return 1;
        }
        if (x1 + 0x30 < z1 && z0 < x0 + 0x30) {
            func_800415E4(unit, 0, z1 - x1 - 0x30, (z1 - x1 - 0x30) + (x0 - (z0 - 0x30)));
            return 1;
        }
        break;
    case 5:
        if (0xD0 - x0 < z0 && z1 < 0xD0 - x1) {
            func_800415E4(unit, 0, 0xD0 - z1 - x1, (0xD0 - z1 - x1) + (z0 - 0xD0 + x0));
            return 1;
        }
        if (0x130 - x1 < z1 && z0 < 0x130 - x0) {
            func_800415E4(unit, 0, z1 - 0x130 + x1, (z1 - 0x130 + x1) + (0x130 - z0 - x0));
            return 1;
        }
        break;
    }
    return 0;
}
#else
INCLUDE_ASM("asm/nonmatchings/2E710", func_8004173C);
#endif

void func_80041A74(UnkStruct_800219C4 *unit) {
    func_8004173C(unit, unit->unk6C.unkBC.vx >> 8, unit->unk6C.unkBC.vz >> 8);
}

/* whether v is within h of c */
#define WITHIN(c, h, v) ((c) - (h) < (v) && (v) < (c) + (h))

/* The units against the things on the cells they are on (kinds 0x4000
   and 0x5000): a box about each, unk14.. and unk8.. (unk24..) from their
   positions, unkC.. and unk18.. (unk1C..) its half sizes.  A thing that
   can goes (1C4B8's tables), the wheels within it climb it or bounce off,
   and the unit takes the thing's damage (D924's func_80023348). */
#ifdef NON_MATCHING
/* 566 differing words (us 566, eu 566): scheduled and allocated otherwise throughout (D_80091304 kept in a register, the wheels' tests' operands) */
void func_80041AA8(UnkStruct_800D8DE8 *map) {
    UnkStruct_800219C4 *unit;
    UnkStruct_800219C4 *next;
    UnkStruct_800D8DE8_5F8 *cell;
    UnkStruct_80091304 *kind;
    UnkStruct_800927FC *tk;
    UnkStruct_80091304 *vk;
    UnkStruct_8003F498 *th;
    UnkStruct_80030C94 *th5;
    SVECTOR u;
    SVECTOR c;
    SVECTOR h;
    s32 hit;
    s32 k;
    s32 nk;

    unit = D_800B77AC;
    while (1) {
        if (unit == NULL) {
            break;
        }
        cell = &map->unk5F8[unit->unk6C.unkBC.vx >> 8][unit->unk6C.unkBC.vz >> 8];
        next = unit->next;
        if ((cell->unk0 & 0x7000) == 0x4000) {
            kind = &D_80091304[unit->unk8];
            u.vx = unit->unk6C.unkBC.vx + kind->unk14.vx;
            u.vy = unit->unk6C.unkBC.vy + kind->unk14.vy;
            u.vz = unit->unk6C.unkBC.vz + kind->unk14.vz;
            tk = &D_800927FC[cell->unk10.unk4000->unk8];
            th = cell->unk10.unk4000;
            c.vx = th->unk0.vx + tk->unk8;
            c.vy = th->unk0.vy + tk->unkA;
            c.vz = th->unk0.vz + tk->unkC;
            h.vx = kind->unkC.vx + tk->unk18;
            h.vy = (u16) kind->unkC.vy + tk->unk1A;
            h.vz = kind->unkC.vz + tk->unk1C;
            hit = WITHIN(c.vx, h.vx, u.vx) && WITHIN(c.vz, h.vz, u.vz) && WITHIN(c.vy, h.vy, u.vy);
            if (hit) {
                th = cell->unk10.unk4000;
                k = th->unk8;
                nk = D_800D2D18.unk0[k].unk0;
                if (D_800D2D18.unk0[k].unk4) {
                    th->unk8 = nk;
                    func_8005A1CC(&D_8008EBD0, tk->unk4, 0xFF, 0xFF);
                } else if (D_800D2D18.unk0[k].unk5) {
                    hit = WITHIN(c.vx, tk->unk18, unit->unk5C0[0].unk10.vx) &&
                          WITHIN(c.vz, tk->unk1C, unit->unk5C0[0].unk10.vz) &&
                          WITHIN(c.vy, tk->unk1A, unit->unk5C0[0].unk10.vy);
                    if (hit) {
                        unit->unk5C0[0].unk2C = tk->unk1A * 2;
                    }
                    hit = WITHIN(c.vx, tk->unk18, unit->unk5C0[1].unk10.vx) &&
                          WITHIN(c.vz, tk->unk1C, unit->unk5C0[1].unk10.vz) &&
                          WITHIN(c.vy, tk->unk1A, unit->unk5C0[1].unk10.vy);
                    if (hit) {
                        unit->unk5C0[1].unk2C = tk->unk1A * 2;
                    }
                    hit = WITHIN(c.vx, tk->unk18, unit->unk5C0[2].unk10.vx) &&
                          WITHIN(c.vz, tk->unk1C, unit->unk5C0[2].unk10.vz) &&
                          WITHIN(c.vy, tk->unk1A, unit->unk5C0[2].unk10.vy);
                    if (hit) {
                        unit->unk5C0[2].unk2C = tk->unk1A * 2;
                    }
                    hit = WITHIN(c.vx, tk->unk18, unit->unk5C0[3].unk10.vx) &&
                          WITHIN(c.vz, tk->unk1C, unit->unk5C0[3].unk10.vz) &&
                          WITHIN(c.vy, tk->unk1A, unit->unk5C0[3].unk10.vy);
                    if (hit) {
                        unit->unk5C0[3].unk2C = tk->unk1A * 2;
                    }
                }
                func_80023348(unit, D_800D2D18.unk0[cell->unk10.unk4000->unk8].unk6);
            }
        } else if ((cell->unk0 & 0x7000) == 0x5000) {
            kind = &D_80091304[unit->unk8];
            u.vx = unit->unk6C.unkBC.vx + kind->unk14.vx;
            u.vy = unit->unk6C.unkBC.vy + kind->unk14.vy;
            u.vz = unit->unk6C.unkBC.vz + kind->unk14.vz;
            vk = &D_80091304[cell->unk10.unk5000->unk10];
            th5 = cell->unk10.unk5000;
            c.vx = th5->unk0.pos.vx + vk->unk24.vx;
            c.vy = th5->unk0.pos.vy + vk->unk24.vy;
            c.vz = th5->unk0.pos.vz + vk->unk24.vz;
            h.vx = kind->unkC.vx + vk->unk1C.vx;
            h.vy = (u16) kind->unkC.vy + vk->unk1C.vy;
            h.vz = kind->unkC.vz + vk->unk1C.vz;
            hit = WITHIN(c.vx, h.vx, u.vx) && WITHIN(c.vz, h.vz, u.vz) && WITHIN(c.vy, h.vy, u.vy);
            if (hit) {
                k = cell->unk10.unk5000->unk10;
                if (D_800D2190.unk0[k].unkE && D_800D2190.unk0[k].unk4 != k) {
                    cell->unk10.unk5000->unk10 = D_800D2190.unk0[k].unk4;
                    func_8005A1CC(&D_8008EBD0, 8, 0xFF, 0xFF);
                }
                if (D_800D2190.unk0[k].unk10) {
                    hit = WITHIN(c.vx, vk->unk1C.vx, unit->unk5C0[0].unk10.vx) &&
                          WITHIN(c.vz, vk->unk1C.vz, unit->unk5C0[0].unk10.vz) &&
                          WITHIN(c.vy, vk->unk1C.vy, unit->unk5C0[0].unk10.vy);
                    if (hit) {
                        func_80026A58(unit);
                    }
                    hit = WITHIN(c.vx, vk->unk1C.vx, unit->unk5C0[1].unk10.vx) &&
                          WITHIN(c.vz, vk->unk1C.vz, unit->unk5C0[1].unk10.vz) &&
                          WITHIN(c.vy, vk->unk1C.vy, unit->unk5C0[1].unk10.vy);
                    if (hit) {
                        func_800272DC(unit);
                    }
                    hit = WITHIN(c.vx, vk->unk1C.vx, unit->unk5C0[2].unk10.vx) &&
                          WITHIN(c.vz, vk->unk1C.vz, unit->unk5C0[2].unk10.vz) &&
                          WITHIN(c.vy, vk->unk1C.vy, unit->unk5C0[2].unk10.vy);
                    if (hit) {
                        func_8002837C(unit);
                    }
                    hit = WITHIN(c.vx, vk->unk1C.vx, unit->unk5C0[3].unk10.vx) &&
                          WITHIN(c.vz, vk->unk1C.vz, unit->unk5C0[3].unk10.vz) &&
                          WITHIN(c.vy, vk->unk1C.vy, unit->unk5C0[3].unk10.vy);
                    if (hit) {
                        func_80027B24(unit);
                    }
                }
                func_80023348(unit, D_800D2190.unk0[k].unk16);
            }
        }
        unit = next;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/2E710", func_80041AA8);
#endif

/* The units (flag 0x10): those with wheels against something (unk2E 1)
   bounce off it by which (D924's func_80025470 and the rest); the others
   meet what stands on the cells under their corners (func_8003F17C). */
void func_800423D8(UnkStruct_800D8DE8 *map) {
    UnkStruct_800219C4 *unit;
    s32 hit;

    unit = D_800B77AC;
    while (1) {
        if (unit == NULL) {
            break;
        }
        if (unit->unk540 & 0x10) {
            hit = 0;
            if (unit->unk5C0[0].unk2E == 1 && unit->unk5C0[1].unk2E == 1) {
                if (unit->unk5C0[2].unk2E == 1 && unit->unk5C0[3].unk2E == 1) {
                    func_80025470(unit);
                } else {
                    func_800259C8(unit);
                    if (unit->unk5C0[3].unk2E == 1) {
                        func_80026210(unit);
                    }
                    if (unit->unk5C0[2].unk2E == 1) {
                        func_80026634(unit);
                    }
                }
                hit = 1;
            } else if (unit->unk5C0[1].unk2E == 1 && unit->unk5C0[3].unk2E == 1) {
                func_80026210(unit);
                if (unit->unk5C0[0].unk2E == 1) {
                    func_800259C8(unit);
                } else if (unit->unk5C0[2].unk2E == 1) {
                    func_80025DEC(unit);
                }
                hit = 1;
            } else if (unit->unk5C0[2].unk2E == 1 && unit->unk5C0[3].unk2E == 1) {
                func_80025DEC(unit);
                if (unit->unk5C0[1].unk2E == 1) {
                    func_80026210(unit);
                } else if (unit->unk5C0[0].unk2E == 1) {
                    func_80026634(unit);
                }
                hit = 1;
            } else if (unit->unk5C0[2].unk2E == 1 && unit->unk5C0[0].unk2E == 1) {
                func_80026634(unit);
                if (unit->unk5C0[1].unk2E == 1) {
                    func_800259C8(unit);
                } else if (unit->unk5C0[3].unk2E == 1) {
                    func_80025DEC(unit);
                }
                hit = 1;
            } else if (unit->unk5C0[0].unk2E == 1) {
                func_80026A58(unit);
                hit = 1;
            } else if (unit->unk5C0[1].unk2E == 1) {
                func_800272DC(unit);
                hit = 1;
            } else if (unit->unk5C0[2].unk2E == 1) {
                func_8002837C(unit);
                hit = 1;
            } else if (unit->unk5C0[3].unk2E == 1) {
                func_80027B24(unit);
                hit = 1;
            }
            if (hit) {
                if (unit->unk568 > 0 && (unit->unk6C.unk8.unk24 != 0 || unit->unk6C.unk34.unk24 != 0)) {
                    func_8005A14C(&D_8008EBD0, 0xF, 0xF);
                }
            } else {
                func_8003F17C(map, unit);
                if (unit->unk6C.unk60.unk0.unk0.unk2A != 0) {
                    unit->unk6C.unk8.unk2A = 0;
                    unit->unk6C.unk34.unk2A = 0;
                    unit->unk6C.unk60.unk0.unk0.unk2A = 0;
                }
            }
        }
        unit = unit->next;
    }
}

/* D_800B803C's objects in use: each that hits a unit or the ground goes
   (unkC 0x12), in unkAC's time; one a unit is in, at once. */
void func_800426F0(UnkStruct_800D8DE8 *map) {
    UnkStruct_8001FADC *p;
    UnkStruct_8001FADC *next;
    UnkStruct_800219C4 *hit;
    s32 r;

    p = D_800B803C.unkC00;
    while (1) {
        if (p == NULL) {
            break;
        }
        next = p->next;
        if (p->unkC != 0x12) {
            hit = func_8002092C(p);
            if (hit != NULL) {
                func_80029944(hit, p->unkB0, p->unkC, p->unk10.unk44);
                if (p->unkB0->unk568 != 0 && p->unkB0->unk580 == p) {
                    p->unkC = 0x12;
                    p->unk8 = 0x7A;
                    p->unk10.unk42 = 0;
                    p->unkAC = D_801F8538 + 0x2D;
                } else {
                    p->unkAC = D_801F8538 - 1;
                }
            } else {
                r = func_8003FCDC(map, p->unkC, &p->unk10, p->unkB0);
                if (r != 0) {
                    if (p->unkB0->unk568 != 0 && p->unkB0->unk580 == p) {
                        if (r == 2) {
                            p->unkAC = D_801F8538 - 1;
                        } else {
                            p->unkAC = D_801F8538 + 0x2D;
                        }
                        p->unkC = 0x12;
                        p->unk8 = 0x7A;
                        p->unk10.unk42 = 0;
                    } else {
                        p->unkAC = D_801F8538 - 1;
                    }
                }
            }
        }
        p = next;
    }
}
