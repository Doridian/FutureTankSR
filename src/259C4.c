/* 259C4 (include/259C4.h). */
#include "common.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "psyq/gte.h"
#include "2E710.h"
#include "game/level.h"
#include "game/stack.h"
#include "game/display.h"
#include "1F950.h"
#include "53F38.h"
#include "34B68.h"
#include "46130.h"
#include "53738.h"
#include "game/trig.h"
#include "game/message.h"
#include "game/globals.h"
#include "5DD08.h"
#include "53BF0.h"
#include "259C4.h"

s32 D_801F8880 = 0;

/* fake: the first of this object's .rodata is "Error Creating OT", which
   nothing refers to (its first jump table follows, aligned to 8): the
   string of code the game doesn't run, which GCC 2.7.2 still emits from
   an unused static inline.  What used it isn't known. */
static inline char *D_80011244_unused(void) {
    return "Error Creating OT";
}

/* Called (8E34) and its result tested, but empty. */
s32 func_800351C4(s32 a, s32 b, s32 c) {
#ifdef TARGET_PC
    /* the PlayStation returns what $v0 held at the call: nonzero at two
       of 8E34's three calls (a comparison that was true, a pointer) */
    return 1;
#endif
}

void func_800351CC(UnkStruct_800D8DE8 *map, DRAWENV *env) {
    env->isbg = 1;
    env->r0 = 0;
    env->g0 = 0;
    env->b0 = 0;
}

/* dist from near (both 0) to far (15 and 127). */
void func_800351E4(s32 unused, s16 dist, UnkStruct_800D8DE8_5F8 *e, s16 near, s16 far) {
    s16 a;
    s16 b;
    s32 d;

    if (far == near || dist < near) {
        a = 0;
        b = 0;
    } else {
        d = dist - near;
        a = (d << 4) / (far - near);
        if (a >= 16) {
            a = 15;
        }
        b = (d << 7) / (far - near);
        if (b >= 128) {
            b = 127;
        }
    }
    e->unkE = a;
    e->unkF = b;
}

/* cell (x, z)'s fog from its distance to the camera; z is taken as zi,
   which may move it on */
#define FOG(x, z, zi)                                                                       \
    {                                                                                       \
        s16 dx = cam->unk8.vx - ((x) << 8) - 0x80;                                          \
        UnkStruct_800D8DE8_5F8 *row = map->unk5F8[(x) & map->unk5F2];                       \
        s16 dz = cam->unk8.vz - ((z) << 8) - 0x80;                                          \
        cell = &row[(zi) & map->unk5F6];                                                    \
        func_80063420(SquareRoot0(dx * dx + dz * dz), cell, near, scale);                  \
    }

/* The fog of the cells in view (the level's unk28698) and of two cells
   around them, from their distance to cam: none nearer than the level's
   unk44 percent of far, all of it at far. */
void func_800352C0(UnkStruct_800D8DE8 *map, UnkStruct_80043310 *cam, s16 far) {
    s16 near;
    s32 scale;
    s32 i;
    s32 x;
    s32 z;
    s16 dx;
    s16 dz;
    s16 d;
    UnkStruct_800D8DE8_5F8 *row;
    UnkStruct_800D8DE8_5F8 *cell;

    near = map->unk44 * far / 100;
    scale = 0x10000 / (far - near);
    i = 0;
    while (1) {
        if (i >= map->unk28698->unk0) {
            break;
        }
        x = map->unk28698->unk1 + i;
        if (x == map->unk28698->unk1) {
            x -= 2;
            z = map->unk28698->unk4[i][0] - 2;
            while (1) {
                if (map->unk28698->unk4[i][1] + 2 < z) {
                    break;
                }
                FOG(x, z, z++);
            }
            x = map->unk28698->unk1 - 1;
            z = map->unk28698->unk4[i][0] - 2;
            while (1) {
                if (map->unk28698->unk4[i][1] + 2 < z) {
                    break;
                }
                FOG(x, z, z++);
            }
        } else if (map->unk28698->unk1 + i == map->unk28698->unk2) {
            x = map->unk28698->unk1 + i + 1;
            z = map->unk28698->unk4[i][0] - 2;
            while (1) {
                if (map->unk28698->unk4[i][1] + 2 < z) {
                    break;
                }
                FOG(x, z, z++);
            }
            x = map->unk28698->unk2 + 2;
            z = map->unk28698->unk4[i][0] - 2;
            while (1) {
                if (map->unk28698->unk4[i][1] + 2 < z) {
                    break;
                }
                FOG(x, z, z++);
            }
        }
        x = map->unk28698->unk1 + i;
        z = map->unk28698->unk4[i][0] - 2;
        FOG(x, z, z);
        z = map->unk28698->unk4[i][0] - 1;
        FOG(x, z, z);
        z = map->unk28698->unk4[i][1] + 1;
        FOG(x, z, z);
        z = map->unk28698->unk4[i][1] + 2;
        FOG(x, z, z);
        i++;
    }
    i = 0;
    while (1) {
        if (i >= map->unk28698->unk0) {
            break;
        }
        z = map->unk28698->unk4[i][0];
        while (1) {
            if (map->unk28698->unk4[i][1] < z) {
                break;
            }
            x = map->unk28698->unk1 + i;
            dx = cam->unk8.vx - (x << 8) - 0x80;
            row = map->unk5F8[x & map->unk5F2];
            dz = cam->unk8.vz - (z << 8) - 0x80;
            cell = &row[z & map->unk5F6];
            d = SquareRoot0(dx * dx + dz * dz);
            cell->unkB = (d >> 6) & 0x3FF;
            func_80063420(d, cell, near, scale);
            z++;
        }
        i++;
    }
}

/* the point d away from (x, z) at angle a, on the ground, into *px and
   *pz */
static inline void func_80035BA8_at(s16 *px, s16 *pz, s16 x, s16 z, s16 a, s16 d) {
    *px = x - ((d * trig_sin(a)) >> 12);
    *pz = z + ((d * trig_cos(a)) >> 12);
}

/* The rows of cells the camera sees: a fan of five points out to f->unk8
   from a little behind it (r is first how far behind), in cells of 128
   (two to a row). */
void func_80035BA8(UnkStruct_80036720 *f) {
    DVECTOR eye;
    DVECTOR fan[5];
    UnkStruct_80043310 *cam;
    s16 a;
    s16 r;
    s16 half;
    s16 step;
    s32 shift;
    s32 i;
    s32 lo;
    s32 hi;

    r = 0x40;
    func_80035BA8_at(&eye.vx, &eye.vy, f->unk0->unk8.vx, f->unk0->unk8.vz, f->unk0->unk0.vy + 0x800, r);
    cam = f->unk0;
    half = 0x200;
    r = f->unk8;
    if (cam->unk0.vx >= 0x156) {
        half = 0x355;
        r = (r * 3) >> 2;
    }
    shift = 7;
    step = -half / 2;
    a = cam->unk0.vy + half;
    i = 0;
    while (1) {
        if (i >= 5) {
            break;
        }
        fan[i].vx = (eye.vx - ((r * trig_sin(a)) >> 12)) >> shift;
        fan[i].vy = (eye.vy + ((r * trig_cos(a)) >> 12)) >> shift;
        a += step;
        i++;
    }
    eye.vx >>= shift;
    eye.vy >>= shift;
    lo = hi = eye.vx;
    for (i = 0; i < 5; i++) {
        if (fan[i].vx < lo) {
            lo = fan[i].vx;
        }
        if (hi < fan[i].vx) {
            hi = fan[i].vx;
        }
    }
    lo >>= 1;
    hi >>= 1;
    if (lo < 0) {
        lo = 0;
    }
    if (hi >= 63) {
        hi = 62;
    }
    f->unkC->unk2 = lo;
    f->unkC->unk4 = hi;
    func_800363B4(f->unkC);
    func_80035F34(f->unkC, eye, fan[0]);
    for (i = 0; i < 4; i++) {
        func_80035F34(f->unkC, fan[i], fan[i + 1]);
    }
    func_80035F34(f->unkC, eye, fan[4]);
    func_8003643C(f->unkC, f->unk4->unk5F0 - 2, f->unk4->unk5F4 - 2);
    func_80036344(f->unk10, f->unkC);
}

/* Widens rows' rows along the line from a to b (Bresenham's: err
   starts at the minor axis's step less half the major's, each step's
   doubled). */
void func_80035F34(UnkStruct_800363B4 *rows, DVECTOR a, DVECTOR b) {
    DVECTOR t;
    s16 dx;
    s16 dy;
    s16 ady;
    s16 ax;
    s16 ay;
    s16 err;
    s16 n;

    if (b.vx < a.vx) {
        t = a;
        a = b;
        b = t;
    }
    dx = b.vx - a.vx;
    dy = b.vy - a.vy;
    ady = dy < 0 ? -dy : dy;
    if (dx > ady) {
        if (dy >= 0) {
            ay = dy << 1;
            err = ay - ((s16) (dx << 1) >> 1);
            func_800362AC(rows, &a);
            n = dx;
            ax = dx << 1;
            while (--n != -1) {
                if (err >= 0) {
                    a.vy++;
                    err += ay - ax;
                } else {
                    err += ay;
                }
                a.vx++;
                func_800362AC(rows, &a);
            }
        } else {
            ay = -dy * 2;
            err = ay - ((s16) (dx << 1) >> 1);
            func_800362AC(rows, &a);
            n = dx;
            ax = dx << 1;
            while (--n != -1) {
                if (err >= 0) {
                    a.vy--;
                    err += ay - ax;
                } else {
                    err += ay;
                }
                a.vx++;
                func_800362AC(rows, &a);
            }
        }
    } else if (dy >= 0) {
        ax = dx << 1;
        err = ax - ((s16) (dy << 1) >> 1);
        func_800362AC(rows, &a);
        n = dy;
        ay = dy << 1;
        while (--n != -1) {
            if (err >= 0) {
                a.vx++;
                err += ax - ay;
            } else {
                err += ax;
            }
            a.vy++;
            func_800362AC(rows, &a);
        }
    } else {
        ax = dx << 1;
        dy *= -1;
        err = ax - ((s16) (dy << 1) >> 1);
        func_800362AC(rows, &a);
        n = dy;
        ay = dy << 1;
        while (--n != -1) {
            if (err >= 0) {
                a.vx++;
                err += ax - ay;
            } else {
                err += ax;
            }
            a.vy--;
            func_800362AC(rows, &a);
        }
    }
}

static inline s16 func_800362AC_min(s16 a, s16 b) {
    return (a < b) ? a : b;
}

static inline s16 func_800362AC_max(s16 a, s16 b) {
    return (a > b) ? a : b;
}

void func_800362AC(UnkStruct_800363B4 *rows, DVECTOR *p) {
    s16 row;
    s16 v;
    u32 i;

    row = p->vx >> 1;
    v = p->vy >> 1;
    i = row - rows->unk2;
    if (i < 25 && rows->unk6[i].unk0 == row) {
        rows->unk6[i].unk2 = func_800362AC_min(rows->unk6[i].unk2, v);
        rows->unk6[i].unk4 = func_800362AC_max(rows->unk6[i].unk4, v);
    }
}

void func_80036344(UnkStruct_80036344 *dst, UnkStruct_800363B4 *rows) {
    s32 i;

    dst->unk0 = rows->unk0;
    dst->unk1 = rows->unk2;
    dst->unk2 = rows->unk4;
    for (i = 0; i + dst->unk1 <= dst->unk2; i++) {
        dst->unk4[i][0] = rows->unk6[i].unk2;
        dst->unk4[i][1] = rows->unk6[i].unk4;
    }
}

void func_800363B4(UnkStruct_800363B4 *rows) {
    s32 i;

    rows->unk0 = rows->unk4 - rows->unk2 + 1;
    if (rows->unk0 > 64) {
        rows->unk0 = 64;
    }
    for (i = 0; i < rows->unk0; i++) {
        rows->unk6[i].unk2 = 10000;
        rows->unk6[i].unk4 = -10000;
        rows->unk6[i].unk0 = rows->unk2 + i;
    }
}

/* f, no more than m (the limit taken first, f only if below it) */
#define func_8003643C_limit(f, m) \
    {                             \
        s32 v = (m);              \
                                  \
        if ((f) < v) {            \
            v = (f);              \
        }                         \
        (f) = v;                  \
    }

/* Keeps rows' rows inside the level (up to row maxx, values up to maxz):
   a row past maxx goes into the next, a row the same as the one before
   goes into it. */
void func_8003643C(UnkStruct_800363B4 *rows, u16 maxx, u16 maxz) {
    s32 i;
    s32 j;

    for (i = 0; i < rows->unk0; i++) {
        func_8003643C_limit(rows->unk6[i].unk2, maxz);
        func_8003643C_limit(rows->unk6[i].unk4, maxz);
        func_8003643C_limit(rows->unk6[i].unk0, maxx);
        rows->unk6[i].unk2 = rows->unk6[i].unk2 < 0 ? 0 : rows->unk6[i].unk2;
        rows->unk6[i].unk4 = rows->unk6[i].unk4 < 0 ? 0 : rows->unk6[i].unk4;
        rows->unk6[i].unk0 = rows->unk6[i].unk0 < 0 ? 0 : rows->unk6[i].unk0;
    }
    for (i = 0; i < rows->unk0; i++) {
        while (1) {
            if (rows->unk6[i].unk0 <= maxx) {
                break;
            }
            rows->unk6[i].unk2 = rows->unk6[i + 1].unk2 > rows->unk6[i].unk2 ? rows->unk6[i].unk2 : rows->unk6[i + 1].unk2;
            rows->unk6[i].unk4 = rows->unk6[i + 1].unk4 < rows->unk6[i].unk4 ? rows->unk6[i].unk4 : rows->unk6[i + 1].unk4;
            for (j = i; j < rows->unk0 - 1; j++) {
                rows->unk6[j] = rows->unk6[j + 1];
            }
            if (i >= --rows->unk0) {
                break;
            }
        }
    }
    for (i = 1; i < rows->unk0; i++) {
        while (1) {
            if (rows->unk6[i].unk0 != rows->unk6[i - 1].unk0) {
                break;
            }
            rows->unk6[i - 1].unk2 = rows->unk6[i - 1].unk2 > rows->unk6[i].unk2 ? rows->unk6[i].unk2 : rows->unk6[i - 1].unk2;
            rows->unk6[i - 1].unk4 = rows->unk6[i - 1].unk4 < rows->unk6[i].unk4 ? rows->unk6[i].unk4 : rows->unk6[i - 1].unk4;
            for (j = i + 1; j < rows->unk0; j++) {
                rows->unk6[j - 1] = rows->unk6[j];
            }
            if (i >= --rows->unk0) {
                break;
            }
        }
    }
}

#ifdef TARGET_PC
/* func_800633F0 calls a function of a void * (the port checks the type of
   a call through a pointer, UBSan's -fsanitize=function) */
static void func_80035BA8_thunk(void *f) {
    func_80035BA8(f);
}

static void func_80038014_thunk(void *f) {
    func_80038014(f);
}
#endif

/* The rows of cells the camera sees out to r, into the level's unk28698
   (func_80035BA8, on D_8008EBC4's stack). */
/* the top of the stack that starts at word i of D_8008EBC4's (a frame's
   unk1C: its seven words of arguments come first) */
static inline s32 *func_80036720_top(s32 i) {
    return (s32 *) ((UnkStruct_80036720_1C *) &D_8008EBC4[i] + 1);
}

void func_80036720(UnkStruct_800D8DE8 *map, UnkStruct_80043310 *cam, s16 r) {
    s32 top;
    UnkStruct_800363B4 *rows;
    UnkStruct_80036720 *f;
    s32 *sp;

    top = D_8008EBC8.unk0;
    rows = (UnkStruct_800363B4 *) &D_8008EBC4[D_8008EBC8.unk0 = top - 0x62];
    f = (UnkStruct_80036720 *) &D_8008EBC4[D_8008EBC8.unk0 = top - 0x9B];
    sp = func_80036720_top(top - 0x9B + 7);
    f->unk0 = cam;
    f->unk4 = map;
    f->unk8 = r;
    f->unkC = rows;
    f->unk10 = map->unk28698;
#ifdef TARGET_PC
    func_800633F0(sp, func_80035BA8_thunk, f);
#else
    func_800633F0(sp, (void (*)(void *)) func_80035BA8, f);
#endif
    D_8008EBC8.unk0 = top;
}

/* turns the GTE's rotation and translation by m: its rotation times m's,
   the translation moved with it */
#define func_800367C0_turn(q)            \
    gte_ldclmv(&(q)->m[0][0]);           \
    gte_rtir();                          \
    gte_stclmv(&(q)->m[0][0]);           \
    gte_ldclmv(&(q)->m[0][1]);           \
    gte_rtir();                          \
    gte_stclmv(&(q)->m[0][1]);           \
    gte_ldclmv(&(q)->m[0][2]);           \
    gte_rtir();                          \
    gte_stclmv(&(q)->m[0][2]);           \
    gte_SetRotMatrix(q);                 \
    gte_ldlv0((q)->t);                   \
    gte_rtv0tr();                        \
    gte_stlvl((q)->t);                   \
    gte_SetTransMatrix(q)

/* m: a turn by a about x, then the GTE's turned by it */
static inline void func_800367C0_x(MATRIX *m, s16 a) {
    m->m[1][1] = m->m[2][2] = trig_cos(a);
    m->m[2][1] = trig_sin(a);
    m->m[1][2] = -m->m[2][1];
    m->m[0][1] = m->m[0][2] = m->m[1][0] = m->m[2][0] = 0;
    m->m[0][0] = 0x1000;
    m->t[0] = m->t[1] = m->t[2] = 0;
    func_800367C0_turn(m);
}

/* about z */
static inline void func_800367C0_z(s16 *a, MATRIX *m) {
    m->m[0][0] = m->m[1][1] = trig_cos(*a);
    m->m[1][0] = trig_sin(*a);
    m->m[0][1] = -m->m[1][0];
    m->m[0][2] = m->m[1][2] = m->m[2][0] = m->m[2][1] = 0;
    m->m[2][2] = 0x1000;
    m->t[0] = m->t[1] = m->t[2] = 0;
    func_800367C0_turn(m);
}

/* about y */
static inline void func_800367C0_y(s16 *a, MATRIX *m) {
    m->m[0][0] = m->m[2][2] = trig_cos(*a);
    m->m[2][0] = trig_sin(*a);
    m->m[0][2] = -m->m[2][0];
    m->m[1][0] = m->m[1][2] = m->m[0][1] = m->m[2][1] = 0;
    m->m[1][1] = 0x1000;
    m->t[0] = m->t[1] = m->t[2] = 0;
    func_800367C0_turn(m);
}

/* Draws what unit sees from cam (34B68's func_80049128), with the view
   turned about x, z and y by the camera's angles, from the camera's
   position; the unit's angles and position are cleared. */
void func_800367C0(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *unit, UnkStruct_80043310 *cam) {
    MATRIX m;

    gte_SetRotMatrix(&D_8008EE2C);
    m.t[0] = cam->unk8.vx;
    m.t[1] = cam->unk8.vy;
    m.t[2] = cam->unk8.vz;
    gte_SetTransMatrix(&m);
    func_800367C0_x(&m, cam->unk0.vx);
    func_800367C0_z(&cam->unk0.vz, &m);
    func_800367C0_y(&cam->unk0.vy, &m);
    unit->unk6C.unkBC.vx = unit->unk6C.unkBC.vy = unit->unk6C.unkBC.vz = 0;
    unit->unk6C.unkB4.vx = unit->unk6C.unkB4.vy = unit->unk6C.unkB4.vz = 0;
    func_80049128(map, unit, cam, &m);
}

/* takes the level's list field[i] and gives its blocks back to the pools */
#define GIVE_ALL(field, type, give)                 \
    {                                               \
        type *p = map->field[i];                    \
        type *q;                                    \
                                                    \
        while (1) {                                 \
            if (p == NULL) {                        \
                break;                              \
            }                                       \
            q = p;                                  \
            p = p->unk0;                            \
            give(&map->unk285F8, q);                \
        }                                           \
        map->field[i] = NULL;                       \
    }

/* Starts a level's frame: D_8008EBC4's stack on the scratchpad, the rows of
   cells in view at its bottom (none yet), every patch given back.  The
   stack's top and base are written through volatile pointers: the original
   stores them in order and reads the base back. */
void func_80036E20(UnkStruct_800D8DE8 *map) {
    volatile UnkStruct_8008EBC8 *ends;
    StackWord *volatile *base;
    s32 i;
    UnkStruct_80036344 *rows;

    ends = &D_8008EBC8;
    base = &D_8008EBC4;
    map->unk10 = D_80103050;
    ends->unk0 = 0x100;
    *base = SCRATCHPAD;
    D_8008EBC8.unk4 = 0;
    rows = (UnkStruct_80036344 *) &(*base)[D_8008EBC8.unk4];
    D_8008EBC8.unk4 += 0xE;
    map->unk28698 = rows;
    map->unk28698->unk0 = 0;
    map->unk28698->unk1 = 0x80;
    map->unk28698->unk2 = 0;
    i = 0;
    while (1) {
        if (i >= 2) {
            break;
        }
        GIVE_ALL(unk2863C, UnkStruct_80063D24, func_800640D8);
        GIVE_ALL(unk28644, UnkStruct_80063E60, func_80064160);
        GIVE_ALL(unk2864C, UnkStruct_80063F9C, func_800641E8);
        GIVE_ALL(unk28654, UnkStruct_80063D24, func_800640D8);
        GIVE_ALL(unk2865C, UnkStruct_80063E60, func_80064160);
        GIVE_ALL(unk28664, UnkStruct_80063F9C, func_800641E8);
        GIVE_ALL(unk28674, UnkStruct_800639DC, func_8006431C);
        GIVE_ALL(unk2866C, UnkStruct_80063938, func_80065804);
        i++;
    }
    func_8006433C(&map->unk285F8);
}

/* Walks this frame's ordering table: 0 when it ends well, -1 on a
   primitive the GPU wouldn't know or after 20000 of them. */
s32 func_800370A4(void) {
#ifdef TARGET_PC
    /* the same walk over the port's tags (include/psyq/libgpu.h): p is the
       tag that links to the next primitive; the end of the list with
       another length than 4 is a primitive at 0x80FFFFFF on the
       PlayStation, which isn't memory, and here -1 */
    OTTag tag;
    P_TAG *p;
    s32 n;

    n = 0;
    tag = D_8008E5C0.unk0[0x7FF];
    while (1) {
        if (tag.addr == NULL && tag.len == 4) {
            break;
        }
        if (n++ > 20000 || tag.addr == NULL) {
            return -1;
        }
        p = tag.addr;
#else
    u32 p;
    s32 n;

    n = 0;
    p = D_8008E5C0.unk0[0x7FF];
    while (1) {
        if (p == 0x04FFFFFF) {
            break;
        }
        if (n++ > 20000) {
            return -1;
        }
        p &= 0xFFFFFF;
        p |= 0x80000000;
#endif
        if (getlen(p) != 0) {
            if (isendprim(p)) {
                return 0;
            }
            switch (getcode(p) & 0xFC) {
                case 0x20:
                case 0x24:
                case 0x28:
                case 0x2C:
                case 0x30:
                case 0x34:
                case 0x38:
                case 0x3C:
                case 0x40:
                case 0x48:
                case 0x4C:
                case 0x50:
                case 0x58:
                case 0x5C:
                case 0x60:
                case 0x64:
                case 0x68:
                case 0x70:
                case 0x74:
                case 0x78:
                case 0x7C:
                    break;
                default:
                    return -1;
            }
        }
#ifdef TARGET_PC
        tag = *(OTTag *) p;
#else
        p = *(u32 *) p;
#endif
    }
    return 0;
}

/* the images queued to load, loaded if the GPU is idle */
#define func_80037164_load()                                                    \
    if (DrawSync(1) == 0 && D_80102C94 != D_80102C98) {                        \
        func_8005751C(&D_80102C30);                                             \
    }

#if VERSION_EU
#define SCREEN_H 0x100
#else
#define SCREEN_H 0xF0
#endif

/* A frame of player's view, from cam: the view's matrix, the cells in view
   and their fog, the ground, the units, the things, the sky (its horizon
   from how far the camera looks up or down), each of 53738's spans timed;
   then the ordering table, cleared if its walk fails (D_801F8880). */
void func_80037164(UnkStruct_800D8DE8 *map, s32 player, UnkStruct_80043310 *cam) {
    MATRIX m;
    SVECTOR t;
    SVECTOR a;
    UnkStruct_800219C4 *me;
    UnkStruct_800219C4 *unit;
    UnkStruct_8001FADC *p;
    s32 x;
    s32 z;
    s16 r;
    s16 h;

#ifdef TARGET_PC
    if (port_far_view(map, player, cam)) { /* --draw-distance: drawn by the host, this run inside it */
        return;
    }
    port_wide_world();
#endif
    func_800632F8(4);
    D_801F857C = player;
    me = map->unk2869C.unk0[player];
    RotMatrix(&cam->unk0, &m);
    t.vx = -cam->unk8.vx;
    t.vy = -cam->unk8.vy;
    t.vz = -cam->unk8.vz;
    gte_SetRotMatrix(&D_8008EE2C);
    gte_ldclmv(&m.m[0][0]);
    gte_rtir();
    gte_stclmv(&cam->unk18.m[0][0]);
    gte_ldclmv(&m.m[0][1]);
    gte_rtir();
    gte_stclmv(&cam->unk18.m[0][1]);
    gte_ldclmv(&m.m[0][2]);
    gte_rtir();
    gte_stclmv(&cam->unk18.m[0][2]);
    gte_SetRotMatrix(&cam->unk18);
    gte_ldv0(&t);
    gte_rtv0();
    gte_stlvnl(cam->unk18.t);
    gte_SetTransMatrix(&cam->unk18);
#ifdef TARGET_PC
    port_view(&cam->unk18);
#endif

    r = 0xC00;
    x = cam->unk8.vx >> 8;
    z = cam->unk8.vz >> 8;
    if (D_801F8578 >= 2) {
        r = 0x733;
    }
    func_80036720(map, cam, r);
    func_800352C0(map, cam, r);
    func_80037164_load();
    func_80063344(4);

    func_800632F8(3);
    func_800645F0(map, x, z, cam->unk8.vy);
    func_80037164_load();
    func_80066134(map, cam->unk8.vy);
    func_800662BC(map, cam->unk8.vy);
    func_80065FA0(map, cam->unk8.vy);
    func_80037164_load();
    func_80066444(map, cam->unk8.vy);
    func_800665E8(map, cam->unk8.vy);
    func_8006678C(map, cam->unk8.vy);
    func_80037164_load();
    func_80064D30(map);
    func_80037164_load();
    func_80064924(map);
    func_80037164_load();
    func_800649EC(map);
    func_80037164_load();
    func_8006691C(map);
    func_80037164_load();
    func_80066D30(map, cam->unk8.vy);
    func_80037164_load();
    func_80067708(map, cam->unk8.vy);
    func_80037164_load();
    func_80067C84(map, cam->unk8.vy);
    func_80037164_load();
    func_80067F48(map);
    func_80037164_load();
    func_800688C8(map);
    func_80037164_load();
    func_80069248(map);
    func_80037164_load();
    func_80064BF4(map);
    func_80037164_load();
    func_80069730(map);
    func_80037164_load();
    func_80064558(map, map->unk28698);
    func_80037164_load();
    for (unit = D_800B77AC; unit != NULL; unit = unit->next) {
        if (me == unit && unit->unkC == 0) {
            func_80047FA0(map, unit, &cam->unk18);
            func_8004B3CC(map, unit, &cam->unk18);
        } else {
            func_80049128(map, unit, cam, &cam->unk18);
        }
    }
    func_80037164_load();
    func_800470DC(map, &cam->unk18, cam);
    func_80037164_load();
    func_8004F540(map, cam, &cam->unk18);
    func_80037164_load();
    func_8004EAAC(map, cam, &cam->unk18);
    func_80037164_load();
    for (p = D_800B8C3C; p != NULL; p = p->next) {
        func_8004CD4C(map, p, cam, &cam->unk18);
    }
    func_80071150(map, cam);
    func_8004D5AC(map, cam, &cam->unk18);
    func_80044F7C(map, x, z, cam->unk8.vy);
    func_80037164_load();
    func_80063344(3);

    func_800632F8(2);
    func_80050B00(map, cam);
    func_80037164_load();
    func_80063344(2);

    func_800632F8(1);
    func_8005120C(map, cam, &cam->unk18);
    func_8004E47C(map);
    func_80037164_load();
    h = SCREEN_H;
    if ((u16) cam->unk0.vx > 0x200 && (u16) cam->unk0.vx < 0xE00) {
    } else {
        a.vx = cam->unk0.vx & 0xFFF;
        if (a.vx > 0x800) {
            a.vx -= 0x1000;
        }
        a.vx += 0x155;
        h = SCREEN_H - a.vx * SCREEN_H / 682;
    }
    if (h < 0) {
        h = 0;
    }
    if (h > SCREEN_H) {
        h = SCREEN_H;
    }
    func_80037164_load();
    func_800467B8(map, h, cam);
    func_80037164_load();
    func_80045D74(map, h, cam);
    func_80037164_load();
    func_80063344(1);
    if (D_801F8880 != 0 && func_800370A4() != 0) {
        ClearOTagR(D_8008E5C0.unk0, 0x800);
    }
}

/* gives the blocks of the level's list field[i] back to its pools, one by
   one (the original's loops here aren't rotated: while (1)s) */
#define FREE_ALL(field, type, give)                 \
    while (1) {                                     \
        type *next;                                 \
                                                    \
        if (map->field[i] == NULL) {                \
            break;                                  \
        }                                           \
        next = map->field[i]->unk0;                 \
        give(&map->unk285F8, map->field[i]);        \
        map->field[i] = next;                       \
    }

/* Gives each player's patches being drawn back to the pools. */
void func_80037D5C(UnkStruct_800D8DE8 *map) {
    s32 i;

    i = 0;
    while (1) {
        if (i >= 2) {
            break;
        }
        FREE_ALL(unk2863C, UnkStruct_80063D24, func_800640D8);
        FREE_ALL(unk28644, UnkStruct_80063E60, func_80064160);
        FREE_ALL(unk2864C, UnkStruct_80063F9C, func_800641E8);
        FREE_ALL(unk28654, UnkStruct_80063D24, func_800640D8);
        FREE_ALL(unk2865C, UnkStruct_80063E60, func_80064160);
        FREE_ALL(unk28664, UnkStruct_80063F9C, func_800641E8);
        FREE_ALL(unk2866C, UnkStruct_80063938, func_80065804);
        FREE_ALL(unk28674, UnkStruct_800639DC, func_8006431C);
        i++;
    }
}

/* Starts the level's ground: the heap's bottom from the level, the pools
   cleared, no patches being drawn. */
void func_80037F38(UnkStruct_800D8DE8 *map) {
    s32 i;

    D_80103050 = map->unk10;
    func_80063A18(&map->unk285F8);
    for (i = 0; i < 2; i++) {
        map->unk2863C[i] = NULL;
        map->unk28644[i] = NULL;
        map->unk2864C[i] = NULL;
        map->unk28654[i] = NULL;
        map->unk2865C[i] = NULL;
        map->unk28664[i] = NULL;
        map->unk2866C[i] = NULL;
        map->unk28674[i] = NULL;
    }
}

/* The rows of cells within r of f->unk14: a hexagon, in cells of 128. */
void func_80038014(UnkStruct_80036720 *f) {
    DVECTOR hex[6];
    s16 a;
    s16 r;
    s32 step;
    s32 shift;
    s32 i;
    s32 lo;
    s32 hi;

    shift = 7;
    a = 0;
    step = 0x2AA;
    r = f->unk8;
    i = 0;
    while (1) {
        if (i >= 6) {
            break;
        }
        hex[i].vx = (f->unk14.vx - ((r * trig_sin(a)) >> 12)) >> shift;
        hex[i].vy = (f->unk14.vz + ((r * trig_cos(a)) >> 12)) >> shift;
        a += step;
        i++;
    }
    lo = 0x40;
    hi = 0;
    for (i = 0; i < 6; i++) {
        if (hex[i].vx < lo) {
            lo = hex[i].vx;
        }
        if (hi < hex[i].vx) {
            hi = hex[i].vx;
        }
    }
    lo >>= 1;
    hi >>= 1;
    if (lo < 0) {
        lo = 0;
    }
    if (hi >= 63) {
        hi = 62;
    }
    f->unkC->unk2 = lo;
    f->unkC->unk4 = hi;
    func_800363B4(f->unkC);
    for (i = 0; i < 5; i++) {
        func_80035F34(f->unkC, hex[i], hex[i + 1]);
    }
    func_80035F34(f->unkC, hex[5], hex[0]);
    func_8003643C(f->unkC, f->unk4->unk5F0 - 2, f->unk4->unk5F4 - 2);
    func_80036344(f->unk10, f->unkC);
}

/* The rows of cells within r of centre, into dst (func_80038014, on
   D_8008EBC4's stack). */
void func_80038248(UnkStruct_800D8DE8 *map, UnkStruct_80036344 *dst, SVECTOR centre, s32 r) {
    s32 top;
    UnkStruct_800363B4 *rows;
    UnkStruct_80036720 *f;
    s32 *sp;

    top = D_8008EBC8.unk0;
    rows = (UnkStruct_800363B4 *) &D_8008EBC4[D_8008EBC8.unk0 = top - 0x62];
    f = (UnkStruct_80036720 *) &D_8008EBC4[D_8008EBC8.unk0 = top - 0x9B];
    sp = func_80036720_top(top - 0x9B + 7);
    f->unk14 = centre;
    f->unkC = rows;
    f->unk4 = map;
    f->unk10 = dst;
    f->unk8 = r;
#ifdef TARGET_PC
    func_800633F0(sp, func_80038014_thunk, f);
#else
    func_800633F0(sp, (void (*)(void *)) func_80038014, f);
#endif
    D_8008EBC8.unk0 = top;
}

/* A wave spreading from the level's unk5E4: each cell within its reach
   whose thing has the id unk5E0 gets a message 6, and the reach grows
   until it passes 0x700. */
void func_80038300(UnkStruct_800D8DE8 *map) {
    s32 top;
    UnkStruct_80036344 *rows;
    s32 full;
    s32 i;
    s32 x;
    s32 z;
    UnkStruct_800D8DE8_5F8 *cell;
    UnkStruct_8002BB90 *m;

    top = D_8008EBC8.unk0;
    rows = (UnkStruct_80036344 *) &D_8008EBC4[D_8008EBC8.unk0 = top - 0xE];
    func_80038248(map, rows, map->unk5E4, map->unk5D0);
    full = 0;
    i = 0;
    while (1) {
        if (i >= rows->unk0) {
            break;
        }
        x = rows->unk1 + i;
        z = rows->unk4[i][0];
        while (1) {
            if (rows->unk4[i][1] < z) {
                break;
            }
            cell = &map->unk5F8[x][z];
            if ((cell->unk0 & 0x7000) == 0x1000 && cell->unk10.unk1000->unkA == map->unk5E0) {
                m = func_8002BB90_new();
                if (m == NULL) {
                    full = 1;
                    break;
                }
                m->unk4 = 6;
                m->unk14.vx = (x << 8) + 0x80;
                m->unk14.vz = (z << 8) + 0x80;
                m->unk14.vy = cell->unk10.unk1000->unk0;
                m->unk1C.vx = 0;
                m->unk1C.vy = 0;
                m->unk1C.vz = 0;
                m->unk6 = cell->unk10.unk1000->unkA;
                m->unk5 = 0;
                m->unk8.value = 0;
                m->unkC = 0;
            }
            z++;
        }
        if (full) {
            break;
        }
        i++;
    }
    if (!full) {
        if (map->unk5D0 > 0x700) {
            map->unk5CC = 0;
        } else {
            map->unk5D0 += map->unk5DC;
            map->unk5D8 = D_801F8538 + map->unk5D4;
        }
    }
    D_8008EBC8.unk0 = top;
}
