/* 5DD08 (include/5DD08.h). */
#include "common.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "psyq/gte.h"
#include "game/unit.h"
#include "game/message.h"
#include "game/display.h"
#include "game/camera.h"
#include "psyq/libgpu.h"
#include "D924.h"
#include "1C4B8.h"
#include "1F950.h"
#include "2E710.h"
#include "33060.h"
#include "49BA0.h"
#include "5DD08.h"
#include "53BF0.h"

static s32 D_801F8AAC; /* func_8006D75C's D_8008EBC8.unk4 while its lists stand */

void func_8006D508(UnkStruct_8006D75C *lists) {
    func_80063670(lists->unk0, lists->unk4);
}

#ifdef TARGET_PC
/* func_800633F0 calls a function of a void * (UBSan's -fsanitize=function) */
static void func_8006D508_thunk(void *lists) {
    func_8006D508(lists);
}
#endif

/* Sorts entries (func_8006D508), with $sp on D_8008EBC4's stack
   (func_800633F0) when it has room. */
void func_8006D534(UnkStruct_8006D75C *lists, UnkStruct_8006D534_Entry *entries, s32 n) {
    s32 saved;
    s32 new;
    u32 words;

    if ((D_8008EBC8.unk0 - D_8008EBC8.unk4) * 4 >= n * 8 + 0x50) {
        saved = D_8008EBC8.unk4;
        words = (u32) (n * 4 + 0x53) >> 2;
        new = saved + words;
        D_8008EBC8.unk4 = new;
        lists->unk0 = entries;
        lists->unk4 = entries + n;
#ifdef TARGET_PC
        func_800633F0(D_8008EBC4 + new - words + n + 0x13, func_8006D508_thunk, lists);
#else
        func_800633F0(D_8008EBC4 + new - words + n + 0x13, (void (*)(void *)) func_8006D508, lists);
#endif
        D_8008EBC8.unk4 = saved;
    } else {
        lists->unk0 = entries;
        lists->unk4 = entries + n;
        func_8006D508(lists);
    }
}

void func_8006D5FC(UnkStruct_8006D75C *lists) {
    s32 saved;
    s32 n;
    UnkStruct_8006D534_Entry *entries;
    UnkStruct_8006D534_Entry *e;
    UnkStruct_800219C4 *unit;

    saved = D_8008EBC8.unk4;
    D_8008EBC8.unk4 = saved + 0x80;
    n = 0;
    unit = D_800B77AC;
    entries = (UnkStruct_8006D534_Entry *) &D_8008EBC4[D_8008EBC8.unk4] - 0x40;
    e = entries;
    while (unit != NULL) {
        e->unk0.unit = unit;
        e->unk4 = unit->unk6C.unkBC.vz;
        e->unk6 = unit->unk6C.unkBC.vx;
        n++;
        e++;
        unit = unit->next;
    }
    D_8008EBC8.unk4 = saved + n * 2;
    lists->unk8 = n;
    lists->unkC = entries;
    func_8006D534(lists, entries, lists->unk8);
}

void func_8006D6AC(UnkStruct_8006D75C *lists) {
    s32 saved;
    s32 n;
    UnkStruct_8006D534_Entry *entries;
    UnkStruct_8006D534_Entry *e;
    struct UnkStruct_8002A88C *obj;

    saved = D_8008EBC8.unk4;
    D_8008EBC8.unk4 = saved + 0x40;
    n = 0;
    obj = D_800B77B4.unk880;
    entries = (UnkStruct_8006D534_Entry *) &D_8008EBC4[D_8008EBC8.unk4] - 0x20;
    e = entries;
    while (obj != NULL) {
        e->unk0.obj = obj;
        e->unk4 = obj->unk28.vz;
        e->unk6 = obj->unk28.vx;
        n++;
        e++;
        obj = obj->next;
    }
    D_8008EBC8.unk4 = saved + n * 2;
    lists->unk14 = n;
    lists->unk10 = entries;
    func_8006D534(lists, entries, lists->unk14);
}

void func_8006D75C(void) {
    UnkStruct_8006D75C *lists;

    D_801F8AAC = D_8008EBC8.unk4;
    D_8008EBC8.unk4 += 6;
    lists = (UnkStruct_8006D75C *) &D_8008EBC4[D_8008EBC8.unk4] - 1;
    func_8006D5FC(lists);
    func_8006D6AC(lists);
    func_8006D814(lists);
    func_8006E590(lists);
    func_80041AA8(&D_800D8DE8);
    func_8006FDB4(&D_800D8DE8);
    func_8006EAD8(lists);
    func_800705E4(&D_800D8DE8);
    func_800706B0(&D_800D8DE8);
    func_8006FE2C(lists);
    D_8008EBC8.unk4 = D_801F8AAC;
}

/* The units against each other: each pair within 0x100 in x and z of the
   list sorted by z, both ways round (func_8006D938). */
void func_8006D814(UnkStruct_8006D75C *lists) {
    s32 i;
    s32 j;
    UnkStruct_8006D534_Entry *a;
    UnkStruct_8006D534_Entry *b;

    a = lists->unkC;
    i = 0;
    while (1) {
        if (i >= lists->unk8) {
            break;
        }
        for (j = i + 1, b = a + 1; j < lists->unk8; j++, b++) {
            if (b->unk4 - a->unk4 > 0x100) {
                break;
            }
            if (b->unk6 - a->unk6 <= 0x100 && a->unk6 - b->unk6 <= 0x100) {
                func_8006D938(&D_800D8DE8, a->unk0.unit, b->unk0.unit);
                func_8006D938(&D_800D8DE8, b->unk0.unit, a->unk0.unit);
            }
        }
        i++;
        a++;
    }
}

/* Whether p is inside the box of half sizes *half about c moved by *off
   (a vehicle kind's box, D_80091304's unkC and unk14 or unk1C and unk24, about
   the unit's position). */
static inline s32 in_box(SVECTOR *half, SVECTOR c, SVECTOR *off, SVECTOR *p) {
    c.vx += off->vx;
    c.vy += off->vy;
    c.vz += off->vz;
    return p->vx > c.vx - half->vx && p->vx < c.vx + half->vx
        && p->vz > c.vz - half->vz && p->vz < c.vz + half->vz
        && p->vy > c.vy - half->vy && p->vy < c.vy + half->vy;
}

#ifdef TARGET_PC
/* What in_box leaves in $v0 on the PlayStation when p isn't inside (GCC's
   code for it, where func_8006EE34 and func_800700F0 fall off their end
   after it): the value in the delay slot of the test that failed, the
   next test's operand. */
static s32 in_box_v0(SVECTOR *half, SVECTOR c, SVECTOR *off, SVECTOR *p) {
    c.vx += off->vx;
    c.vy += off->vy;
    c.vz += off->vz;
    if (!(p->vx > c.vx - half->vx)) {
        return 0;
    }
    if (!(p->vx < c.vx + half->vx)) {
        return (s32) ((u32) (u16) c.vz << 16);
    }
    if (!(p->vz > c.vz - half->vz)) {
        return c.vz + half->vz;
    }
    if (!(p->vz < c.vz + half->vz)) {
        return (s32) ((u32) (u16) c.vy << 16);
    }
    return c.vy + half->vy; /* the last two tests: the same */
}
#endif

/* Whether p is inside the box of half sizes *half about c, seen from above. */
static inline s32 in_box_xz(SVECTOR *c, SVECTOR *half, SVECTOR *p) {
    return p->vx > c->vx - half->vx && p->vx < c->vx + half->vx
        && p->vz > c->vz - half->vz && p->vz < c->vz + half->vz;
}

/* Unit a's wheels against unit b's boxes (or b's wheels against a's, by
   D_800D2190's unk13 of their kinds), seen from above.  A wheel inside
   lifts it (a's unk568 set and b's unk540 bit 0x20), or turns a about
   it (D924's func_800259C8 and the like); then b is told (func_80029944)
   or a sound is played. */
void func_8006D938(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *a, UnkStruct_800219C4 *b) {
    UnkStruct_80091304 *kind;
    UnkStruct_80091304 *bkind;
    SVECTOR half;
    SVECTOR c;
    s32 w0;
    s32 w1;
    s32 w2;
    s32 w3;
    s32 any;
    s32 both;
    s32 k;

    if (!(a->unk540 & 0x10)) {
        return;
    }
    if (b->unk540 & 1) {
        return;
    }
    if (b == a) {
        return;
    }
    if (((b->unk5C0[0].unk36 + b->unk5C0[1].unk36 + b->unk5C0[2].unk36 + b->unk5C0[3].unk36)
         ^ (a->unk5C0[0].unk36 + a->unk5C0[1].unk36 + a->unk5C0[2].unk36 + a->unk5C0[3].unk36))
        & 0x10000000) {
        return;
    }
    any = 0;
    if (a->unk6C.unk8.unk24 == 0 && a->unk6C.unk34.unk24 == 0 && a->unk568 == 0) {
        return;
    }
    k = a->unk8;
    kind = &D_80091304[k];
    bkind = &D_80091304[b->unk8];
    if (bkind->unk24.vy > 0x200) {
        return;
    }
    if (D_800D2190.unk0[k].unk13 != 0) {
        if (D_800D2190.unk0[b->unk8].unk13 == 0) {
            half = kind->unk1C;
            c.vx = a->unk6C.unkBC.vx + kind->unk24.vx;
            c.vy = a->unk6C.unkBC.vy + kind->unk24.vy;
            c.vz = a->unk6C.unkBC.vz + kind->unk24.vz;
            w0 = in_box_xz(&c, &half, &b->unk5C0[0].unk10);
            w1 = in_box_xz(&c, &half, &b->unk5C0[1].unk10);
            w3 = in_box_xz(&c, &half, &b->unk5C0[3].unk10);
            w2 = in_box_xz(&c, &half, &b->unk5C0[2].unk10);
            half = kind->unkC;
            c.vx = a->unk6C.unkBC.vx + kind->unk14.vx;
            c.vy = a->unk6C.unkBC.vy + kind->unk14.vy;
            c.vz = a->unk6C.unkBC.vz + kind->unk14.vz;
            w0 |= in_box_xz(&c, &half, &b->unk5C0[0].unk10);
            w1 |= in_box_xz(&c, &half, &b->unk5C0[1].unk10);
            w3 |= in_box_xz(&c, &half, &b->unk5C0[3].unk10);
            w2 |= in_box_xz(&c, &half, &b->unk5C0[2].unk10);
        }
    } else if (D_800D2190.unk0[b->unk8].unk13 != 0) {
        half = bkind->unk1C;
        c.vx = b->unk6C.unkBC.vx + bkind->unk24.vx;
        c.vy = b->unk6C.unkBC.vy + bkind->unk24.vy;
        c.vz = b->unk6C.unkBC.vz + bkind->unk24.vz;
        w0 = in_box_xz(&c, &half, &a->unk5C0[0].unk10);
        w1 = in_box_xz(&c, &half, &a->unk5C0[1].unk10);
        w3 = in_box_xz(&c, &half, &a->unk5C0[3].unk10);
        w2 = in_box_xz(&c, &half, &a->unk5C0[2].unk10);
        half = bkind->unkC;
        c.vx = b->unk6C.unkBC.vx + bkind->unk14.vx;
        c.vy = b->unk6C.unkBC.vy + bkind->unk14.vy;
        c.vz = b->unk6C.unkBC.vz + bkind->unk14.vz;
        w0 |= in_box_xz(&c, &half, &a->unk5C0[0].unk10);
        w1 |= in_box_xz(&c, &half, &a->unk5C0[1].unk10);
        w3 |= in_box_xz(&c, &half, &a->unk5C0[3].unk10);
        w2 |= in_box_xz(&c, &half, &a->unk5C0[2].unk10);
    } else {
        if (b->unk540 & 0x10) {
            half = bkind->unkC;
            c.vx = b->unk6C.unkBC.vx + bkind->unk14.vx;
            c.vy = b->unk6C.unkBC.vy + bkind->unk14.vy;
            c.vz = b->unk6C.unkBC.vz + bkind->unk14.vz;
        } else {
            half = bkind->unk1C;
            c.vx = b->unk6C.unkBC.vx + bkind->unk24.vx;
            c.vy = b->unk6C.unkBC.vy + bkind->unk24.vy;
            c.vz = b->unk6C.unkBC.vz + bkind->unk24.vz;
        }
        w0 = in_box_xz(&c, &half, &a->unk5C0[0].unk10);
        w1 = in_box_xz(&c, &half, &a->unk5C0[1].unk10);
        w3 = in_box_xz(&c, &half, &a->unk5C0[3].unk10);
        w2 = in_box_xz(&c, &half, &a->unk5C0[2].unk10);
        if (!w0 && !w1 && !w3 && !w2) {
            if (in_box_xz(&a->unk6C.unkBC, &kind->unkC, &c)) {
                w1 = 1;
                w0 = 1;
            }
        }
    }
    both = a->unk568 != 0 && (b->unk540 & 0x20);
    if (both) {
        if (w0) {
            any = 1;
            a->unk5C0[0].unk2C = (u16) half.vy * 2;
        }
        if (w1) {
            any = 1;
            a->unk5C0[1].unk2C = (u16) half.vy * 2;
        }
        if (w2) {
            any = 1;
            a->unk5C0[2].unk2C = (u16) half.vy * 2;
        }
        if (w3) {
            any = 1;
            a->unk5C0[3].unk2C = (u16) half.vy * 2;
        }
    } else if (b->unk2B6 == 0) {
        if (w0) {
            if (w1) {
                func_800259C8(a);
            } else if (w2) {
                func_80026634(a);
            } else {
                func_80026A58(a);
            }
            any = 1;
        } else if (w1) {
            if (w3) {
                func_80026210(a);
            } else {
                func_800272DC(a);
            }
            any = 1;
        } else if (w3) {
            if (w2) {
                func_80025DEC(a);
            } else {
                func_80027B24(a);
            }
            any = 1;
        } else if (w2) {
            func_8002837C(a);
            any = 1;
        }
    }
    if (any) {
        a->unk5AC++;
        if (b->unk2B6 == 0) {
            if (D_800D2190.unk0[k].unk12 != 0) {
                func_80029944(b, NULL, 0x10, 0);
            } else if (both) {
                func_80029944(b, NULL, 0xC, 0);
            } else if (a->unk568 != 0 && (a->unk6C.unk8.unk24 != 0 || a->unk6C.unk34.unk24 != 0)) {
                func_8005A14C(&D_8008EBD0, 0x10, 0xF);
            }
        }
    }
}

void func_8006E590(UnkStruct_8006D75C *lists) {
    s32 n;
    s32 i;
    s32 j;
    s32 k;
    s32 d;
    UnkStruct_8006D534_Entry *u;
    UnkStruct_8006D534_Entry *o;
    UnkStruct_8006D534_Entry *e;

    n = lists->unk14;
    if (n == 0) {
        return;
    }
    i = 0;
    k = 0;
    o = lists->unk10;
    u = lists->unkC;
    while (1) {
        if (k >= n) {
            break;
        }
        for (; i < lists->unk8; i++, u++) {
            if (o->unk4 - u->unk4 < 0x100) {
                break;
            }
        }
        e = u;
        j = i;
        while (1) {
            if (j >= lists->unk8) {
                break;
            }
            if (e->unk4 - o->unk4 >= 0x100) {
                break;
            }
            d = e->unk6 - o->unk6;
            if (d < 0) {
                d = -d;
            }
            if (d < 0x100) {
                func_8006E708(&D_800D8DE8, e->unk0.unit, o->unk0.obj);
            }
            e++;
            j++;
        }
        o++;
        k++;
    }
}

void func_8006E708(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *unit, UnkStruct_8002A88C *obj) {
    UnkStruct_80091304 *kind;
    UnkStruct_80091304 *okind;
    SVECTOR half;
    SVECTOR c;
    s32 w0;
    s32 w1;
    s32 w2;
    s32 w3;
    s32 any;

    if (unit->unk540 & 0x10) {
        any = 0;
        if (unit->unk6C.unk8.unk24 != 0 || unit->unk6C.unk34.unk24 != 0 || unit->unk568 != 0) {
            kind = &D_80091304[unit->unk8];
            okind = &D_80091304[obj->unk8];
            if (obj->unk3C != 0) {
                half = okind->unkC;
                c = obj->unk28;
                c.vx += okind->unk14.vx;
                c.vy += okind->unk14.vy;
                c.vz += okind->unk14.vz;
            } else {
                half = okind->unk1C;
                c = obj->unk28;
                c.vx += okind->unk24.vx;
                c.vy += okind->unk24.vy;
                c.vz += okind->unk24.vz;
            }
            w0 = in_box_xz(&c, &half, &unit->unk5C0[0].unk10);
            w1 = in_box_xz(&c, &half, &unit->unk5C0[1].unk10);
            w3 = in_box_xz(&c, &half, &unit->unk5C0[3].unk10);
            w2 = in_box_xz(&c, &half, &unit->unk5C0[2].unk10);
            if (!w0 && !w1 && !w3 && !w2) {
                if (in_box_xz(&unit->unk6C.unkBC, &kind->unk1C, &c)) {
                    w1 = 1;
                    w0 = 1;
                }
            }
            if (w0) {
                any = 1;
                unit->unk5C0[0].unk2C = half.vy;
            }
            if (w1) {
                any = 1;
                unit->unk5C0[1].unk2C = half.vy;
            }
            if (w2) {
                any = 1;
                unit->unk5C0[2].unk2C = half.vy;
            }
            if (w3) {
                any = 1;
                unit->unk5C0[3].unk2C = half.vy;
            }
            if (any && obj->unk8 == 0x79) {
                func_8005A14C(&D_8008EBD0, 0xE, 0xF0);
            }
        }
    }
}

/* D_800B8C44's objects against the units: listed with their places on
   D_8008EBC4's stack (D_80085C48's when the first is short of room),
   sorted by z, swept against the units' list.  An object listed twice
   makes it give up and call func_8002ABEC. */
void func_8006EAD8(UnkStruct_8006D75C *lists) {
    s32 main;
    s32 saved;
    s32 n;
    s32 i;
    s32 j;
    s32 k;
    s32 d;
    s32 a;
    s32 b;
    UnkStruct_8001E154 *p;
    UnkStruct_8001E154 *obj;
    UnkStruct_8006D534_Entry *entries;
    UnkStruct_8006D534_Entry *e;
    UnkStruct_8006D534_Entry *u;
    UnkStruct_8006D534_Entry *f;

    saved = D_8008EBC8.unk0 - D_8008EBC8.unk4;
    if (saved >= 0x40) {
        main = 1;
    } else {
        p = D_800B8C44.unk1C00;
        main = 1;
        while (p != NULL) {
            saved -= 2;
            if (saved <= 0) {
                main = 0;
                break;
            }
            p = p->next;
        }
    }
    if (main) {
        saved = D_8008EBC8.unk4;
        D_8008EBC8.unk4 = saved + 0x40;
        entries = (UnkStruct_8006D534_Entry *) &D_8008EBC4[D_8008EBC8.unk4] - 0x20;
    } else {
        saved = D_80085C4C;
        D_80085C4C = saved + 0x40;
        entries = (UnkStruct_8006D534_Entry *) &D_80085C50[D_80085C4C] - 0x20;
    }
    e = entries;
    obj = D_800B8C44.unk1C00;
    n = 0;
    while (obj != NULL) {
        e->unk0.obj1E154 = obj;
        n++;
        e->unk4 = obj->unk8.unk48.vz;
        e->unk6 = obj->unk8.unk48.vx;
        e++;
        obj = obj->next;
    }
    if (n != 0) {
        func_8006D534(lists, entries, n);
        a = 0;
        while (1) {
            if (a >= n) {
                break;
            }
            e = &entries[a];
            b = 0;
            while (1) {
                if (b >= n) {
                    break;
                }
                if (e->unk0.obj1E154 == entries[b].unk0.obj1E154 && a != b) {
                    if (main) {
                        D_8008EBC8.unk4 = saved;
                    } else {
                        D_80085C4C = saved;
                    }
                    func_8002ABEC(&D_800B8C44);
                    return;
                }
                b++;
            }
            a++;
        }
        e = entries;
        k = 0;
        i = 0;
        u = lists->unkC;
        while (1) {
            if (i >= n) {
                break;
            }
            for (; k < lists->unk8; k++, u++) {
                if (e->unk4 - u->unk4 < 0x100) {
                    break;
                }
            }
            f = u;
            j = k;
            while (1) {
                if (j >= lists->unk8) {
                    break;
                }
                if (f->unk4 - e->unk4 >= 0x100) {
                    break;
                }
                d = f->unk6 - e->unk6;
                if (d < 0) {
                    d = -d;
                }
                if (d < 0x100 && func_8006EE34(e->unk0.obj1E154, f->unk0.unit)) {
                    break;
                }
                j++;
                f++;
            }
            e++;
            i++;
        }
    }
    if (main) {
        D_8008EBC8.unk4 = saved;
    } else {
        D_80085C4C = saved;
    }
}

/* Whether one of D_800B8C44's objects hit the unit (not its owner): kind
   4 is tested at both its bodies' places (unk8, unk60), the others at
   five points along their move (unk8's unk48 to unk50), against both of
   the unit's kind's boxes.  A hit goes to func_80029944 and becomes a
   message; the object goes. */
s32 func_8006EE34(UnkStruct_8001E154 *obj, UnkStruct_800219C4 *unit) {
    UnkStruct_80091304 *kind;
    s32 hit;
    s32 hit2;
    UnkStruct_8002BB90 *e;

#ifdef TARGET_PC
    /* Where the C falls off the end, the PlayStation returns what $v0
       holds, which the caller tests (a hit ends its loop): here the
       object's unkB8, so its own unit counts as a hit.  Past the tests below
       it is what the last box test left (in_box_v0), which ends the loop
       just as a hit does. */
    if (unit == obj->unkB8 || obj->unkB8 == NULL) {
        return obj->unkB8 != NULL;
    }
#endif
    if (unit != obj->unkB8 && obj->unkB8 != NULL) {
        kind = &D_80091304[unit->unk8];
        hit = 0;
        if (obj->unkBC == 4) {
            if (in_box(&kind->unkC, unit->unk6C.unkBC, &kind->unk14, &obj->unk8.unk48)
                || in_box(&kind->unk1C, unit->unk6C.unkBC, &kind->unk24, &obj->unk8.unk48)) {
                hit = 1;
            }
            if (hit) {
                unit->unk574 = obj->unk8.unk48;
                func_80029944(unit, obj->unkB8, obj->unkBC, obj->unk8.unk44);
                func_8002AD20(&D_800B8C44, obj);
                e = func_8002BB90_new();
                if (e != NULL) {
                    e->unk4 = 1;
                    e->unk14 = obj->unk8.unk48;
                    e->unk1C.vx = 0;
                    e->unk1C.vy = obj->unk8.unk44;
                    e->unk1C.vz = 0;
                    e->unk6 = obj->unkBC;
                    e->unk5 = 5;
                    e->unk8.value = unit->unk568;
                    e->unkC = (unit->unk584 & 0x40) != 0;
                }
                return 1;
            }
            hit2 = 0;
            if (in_box(&kind->unkC, unit->unk6C.unkBC, &kind->unk14, &obj->unk60.unk48)
                || in_box(&kind->unk1C, unit->unk6C.unkBC, &kind->unk24, &obj->unk60.unk48)) {
                hit2 = 1;
            }
            if (hit2) {
                unit->unk574 = obj->unk60.unk48;
                func_80029944(unit, obj->unkB8, obj->unkBC, obj->unk8.unk44);
                func_8002AD20(&D_800B8C44, obj);
                e = func_8002BB90_new();
                if (e != NULL) {
                    e->unk4 = 1;
                    e->unk14 = obj->unk60.unk48;
                    e->unk1C.vx = 0;
                    e->unk1C.vy = obj->unk60.unk44;
                    e->unk1C.vz = 0;
                    e->unk6 = obj->unkBC;
                    e->unk5 = 5;
                    e->unk8.value = unit->unk568;
                    e->unkC = (unit->unk584 & 0x40) != 0;
                }
                return 1;
            }
#ifdef TARGET_PC
            return in_box_v0(&kind->unk1C, unit->unk6C.unkBC, &kind->unk24, &obj->unk60.unk48);
#endif
        } else {
            SVECTOR q1;
            SVECTOR mid;
            SVECTOR q3;

            mid.vx = (obj->unk8.unk48.vx + obj->unk8.unk50.vx) >> 1;
            mid.vy = (obj->unk8.unk48.vy + obj->unk8.unk50.vy) >> 1;
            mid.vz = (obj->unk8.unk48.vz + obj->unk8.unk50.vz) >> 1;
            q1.vx = (obj->unk8.unk48.vx + mid.vx) >> 1;
            q1.vy = (obj->unk8.unk48.vy + mid.vy) >> 1;
            q1.vz = (obj->unk8.unk48.vz + mid.vz) >> 1;
            q3.vx = (mid.vx + obj->unk8.unk50.vx) >> 1;
            q3.vy = (mid.vy + obj->unk8.unk50.vy) >> 1;
            q3.vz = (mid.vz + obj->unk8.unk50.vz) >> 1;
            if (in_box(&kind->unk1C, unit->unk6C.unkBC, &kind->unk24, &obj->unk8.unk48)
                || in_box(&kind->unk1C, unit->unk6C.unkBC, &kind->unk24, &obj->unk8.unk50)
                || in_box(&kind->unk1C, unit->unk6C.unkBC, &kind->unk24, &q1)
                || in_box(&kind->unk1C, unit->unk6C.unkBC, &kind->unk24, &mid)
                || in_box(&kind->unk1C, unit->unk6C.unkBC, &kind->unk24, &q3)
                || in_box(&kind->unkC, unit->unk6C.unkBC, &kind->unk14, &obj->unk8.unk48)
                || in_box(&kind->unkC, unit->unk6C.unkBC, &kind->unk14, &obj->unk8.unk50)
                || in_box(&kind->unkC, unit->unk6C.unkBC, &kind->unk14, &q1)
                || in_box(&kind->unkC, unit->unk6C.unkBC, &kind->unk14, &mid)
                || in_box(&kind->unkC, unit->unk6C.unkBC, &kind->unk14, &q3)) {
                hit = 1;
            }
            if (hit) {
                unit->unk574 = obj->unk8.unk48;
                func_80029944(unit, obj->unkB8, obj->unkBC, obj->unk8.unk44);
                func_8002AD20(&D_800B8C44, obj);
                e = func_8002BB90_new();
                if (e != NULL) {
                    e->unk4 = 1;
                    e->unk14 = obj->unk8.unk48;
                    e->unk1C.vx = 0;
                    e->unk1C.vy = obj->unk8.unk44;
                    e->unk1C.vz = 0;
                    e->unk6 = obj->unkBC;
                    e->unk5 = 5;
                    e->unk8.value = unit->unk568;
                    e->unkC = (unit->unk584 & 0x40) != 0;
                }
                return 1;
            }
#ifdef TARGET_PC
            return in_box_v0(&kind->unkC, unit->unk6C.unkBC, &kind->unk14, &q3);
#endif
        }
    }
}

void func_8006FDB4(UnkStruct_800D8DE8 *map) {
    UnkStruct_8001E154 *obj;
    UnkStruct_8001E154 *next;

    obj = D_800B8C44.unk1C00;
    while (1) {
        if (obj == NULL) {
            break;
        }
        next = obj->next;
        if (func_8003FCDC(map, obj->unkBC, &obj->unk8, obj->unkB8)) {
            func_8002AD20(&D_800B8C44, obj);
        }
        obj = next;
    }
}

/* The same for D_800BA84C's objects, without the check. */
void func_8006FE2C(UnkStruct_8006D75C *lists) {
    s32 main;
    s32 saved;
    s32 n;
    s32 i;
    s32 j;
    s32 k;
    s32 d;
    UnkStruct_8001E62C *p;
    UnkStruct_8001E62C *obj;
    UnkStruct_8006D534_Entry *entries;
    UnkStruct_8006D534_Entry *e;
    UnkStruct_8006D534_Entry *u;
    UnkStruct_8006D534_Entry *f;

    saved = D_8008EBC8.unk0 - D_8008EBC8.unk4;
    if (saved >= 0x80) {
        main = 1;
    } else {
        p = D_800BA84C.unk2200;
        main = 1;
        while (p != NULL) {
            saved -= 2;
            if (saved <= 0) {
                main = 0;
                break;
            }
            p = p->next;
        }
    }
    if (main) {
        saved = D_8008EBC8.unk4;
        D_8008EBC8.unk4 = saved + 0x80;
        entries = (UnkStruct_8006D534_Entry *) &D_8008EBC4[D_8008EBC8.unk4] - 0x40;
    } else {
        saved = D_80085C4C;
        D_80085C4C = saved + 0x80;
        entries = (UnkStruct_8006D534_Entry *) &D_80085C50[D_80085C4C] - 0x40;
    }
    e = entries;
    obj = D_800BA84C.unk2200;
    n = 0;
    while (obj != NULL) {
        e->unk0.obj1E62C = obj;
        n++;
        e->unk4 = obj->unk8.unk48.vz;
        e->unk6 = obj->unk8.unk48.vx;
        e++;
        obj = obj->next;
    }
    if (n != 0) {
        func_8006D534(lists, entries, n);
        e = entries;
        k = 0;
        i = 0;
        u = lists->unkC;
        while (1) {
            if (i >= n) {
                break;
            }
            for (; k < lists->unk8; k++, u++) {
                if (e->unk4 - u->unk4 < 0x100) {
                    break;
                }
            }
            f = u;
            j = k;
            while (1) {
                if (j >= lists->unk8) {
                    break;
                }
                if (f->unk4 - e->unk4 >= 0x100) {
                    break;
                }
                d = f->unk6 - e->unk6;
                if (d < 0) {
                    d = -d;
                }
                if (d < 0x100 && func_800700F0(e->unk0.obj1E62C, f->unk0.unit)) {
                    break;
                }
                j++;
                f++;
            }
            e++;
            i++;
        }
    }
    if (main) {
        D_8008EBC8.unk4 = saved;
    } else {
        D_80085C4C = saved;
    }
}

/* The same for D_800BA84C's objects, at their place and the middle of
   their move. */
s32 func_800700F0(UnkStruct_8001E62C *obj, UnkStruct_800219C4 *unit) {
    SVECTOR mid;
    UnkStruct_80091304 *kind;
    s32 hit;
    UnkStruct_8002BB90 *e;

#ifdef TARGET_PC
    /* Where the C falls off the end, the PlayStation returns what $v0
       holds, which the caller tests (a hit ends its loop): here the
       object's unk80, so its own unit counts as a hit.  Past the tests below
       it is what the last box test left (in_box_v0). */
    if (unit == obj->unk80 || obj->unk80 == NULL) {
        return obj->unk80 != NULL;
    }
#endif
    if (unit != obj->unk80 && obj->unk80 != NULL) {
        hit = 0;
        mid.vx = (obj->unk8.unk48.vx + obj->unk8.unk50.vx) >> 1;
        mid.vy = (obj->unk8.unk48.vy + obj->unk8.unk50.vy) >> 1;
        mid.vz = (obj->unk8.unk48.vz + obj->unk8.unk50.vz) >> 1;
        kind = &D_80091304[unit->unk8];
        if (in_box(&kind->unkC, unit->unk6C.unkBC, &kind->unk14, &obj->unk8.unk48)) {
            hit = 1;
        } else {
            if (in_box(&kind->unk1C, unit->unk6C.unkBC, &kind->unk24, &obj->unk8.unk48)) {
                hit = 1;
            } else {
                if (in_box(&kind->unkC, unit->unk6C.unkBC, &kind->unk14, &mid)) {
                    hit = 1;
                } else {
                    if (in_box(&kind->unk1C, unit->unk6C.unkBC, &kind->unk24, &mid)) {
                        hit = 1;
                    }
                }
            }
        }
        if (hit) {
            unit->unk574 = obj->unk8.unk48;
            func_80029944(unit, obj->unk80, obj->unk74, obj->unk8.unk44);
            func_8002AF48(&D_800BA84C, obj);
            e = func_8002BB90_new();
            if (e != NULL) {
                e->unk4 = 1;
                e->unk14 = obj->unk8.unk48;
                e->unk1C.vx = 0;
                e->unk1C.vy = obj->unk8.unk44;
                e->unk1C.vz = 0;
                e->unk6 = obj->unk74;
                e->unk5 = 5;
                e->unk8.value = unit->unk568;
                e->unkC = (unit->unk584 & 0x40) != 0;
            }
            return 1;
        }
#ifdef TARGET_PC
        return in_box_v0(&kind->unk1C, unit->unk6C.unkBC, &kind->unk24, &mid);
#endif
    }
}

void func_800705E4(UnkStruct_800D8DE8 *map) {
    UnkStruct_8001E62C *obj;
    UnkStruct_8001E62C *next;

    obj = D_800BA84C.unk2200;
    while (1) {
        if (obj == NULL) {
            break;
        }
        next = obj->next;
        if (func_8003FCDC(map, obj->unk74, &obj->unk8, obj->unk80)) {
            if (obj->unk80 != NULL && obj->unk80->unk568 == 1) {
                D_801F864C = obj->unk8.unk48;
            }
            func_8002AF48(&D_800BA84C, obj);
        }
        obj = next;
    }
}

void func_800706B0(UnkStruct_800D8DE8 *map) {
    s32 saved;
    s32 state;
    SVECTOR *pos;
    UnkStruct_8001EFC4 *obj;
    UnkStruct_8002BB90 *e;

    saved = D_8008EBC8.unk4;
    obj = D_800C3D5C.unk3E00;
    D_8008EBC8.unk4 = saved + 2;
    pos = (SVECTOR *) &D_8008EBC4[D_8008EBC8.unk4] - 1;
    while (1) {
        if (obj == NULL) {
            break;
        }
        state = obj->unkE8;
        if (state >= 0) {
            *pos = obj->unk8.unk48;
            if (pos->vx < 0 || map->unk1C < pos->vx || pos->vz < 0 || map->unk1E < pos->vz) {
                obj->unk6C = 0;
            } else if (pos->vy > func_8003DF10(map, pos->vx, pos->vz) && state == 1) {
                obj->unk8.unk8.unk0.unk20 = 0;
                obj->unk8.unk42 = 0;
                obj->unk8.unk8.unk2C = 0;
                obj->unk70.unk0.unk0.unk24 = 0;
                obj->unk70.unk0.unk0.unk20 = 0;
                obj->unkAC.unk0.unk0.unk24 = 0;
                obj->unkAC.unk0.unk0.unk20 = 0;
                obj->unk6C = D_801F8538;
                e = func_8002BB90_new();
                if (e != NULL) {
                    e->unk4 = 5;
                    e->unk1C.vx = obj->unk70.unk0.unk2C >> 12;
                    e->unk1C.vy = obj->unkAC.unk0.unk2C >> 12;
                    e->unk14 = obj->unk8.unk48;
                    e->unk6 = obj->unk60->unk0;
                    e->unk5 = obj->unk68;
                    e->unk8.value = 0;
                    e->unkC = 0;
                }
            }
        }
        obj = obj->next;
    }
    D_8008EBC8.unk4 = saved;
}

void func_800708BC(UnkStruct_801DFA34 *line) {
}

/* A straight line: the points 256 apart along z. */
void func_800708C4(UnkStruct_801DFA34 *line) {
    s32 i;
    s32 z;
    s32 step;

    z = 0;
    step = 0x100000;
    for (i = 0; i < 16; i++) {
        line->unk8[i].vx = 0;
        line->unk8[i].vy = 0;
        line->unk8[i].vz = z >> 12;
        z += step;
    }
}

/* Midpoint displacement: the point halfway between `from` and `to` (in
   the array) is their average moved by up to `size` in x and y, then
   both halves the same with half the size. */
void func_800708FC(SVECTOR *from, SVECTOR *to, s32 size) {
    SVECTOR *mid;
    s32 x;
    s32 y;

    mid = &from[(to - from) >> 1];
    if (mid != from) {
        x = (from->vx + to->vx) >> 1;
        y = (from->vy + to->vy) >> 1;
        x += ((rand() * (size << 2)) >> 15) - size;
        y += ((rand() * (size << 1)) >> 15) + size - (size >> 2);
        mid->vx = x;
        mid->vy = y;
        mid->vz = (from->vz + to->vz) >> 1;
        func_800708FC(from, mid, size >> 1);
        func_800708FC(mid, to, size >> 1);
    }
}

void func_80070A04(UnkStruct_801DFA34 *line) {
    s32 saved;
    s32 top;
    UnkStruct_80070A04 *tmp;
    SVECTOR *from;
    SVECTOR *to;
    s32 step;
    s16 z;
    s32 i;
    SVECTOR *p;

    saved = D_8008EBC8.unk0;
    top = saved - 8;
    D_8008EBC8.unk0 = top;
    tmp = (UnkStruct_80070A04 *) &D_8008EBC4[top];
    step = line->unk1DA + 1;
    if (step >= line->unk1DC) {
        step = 0;
        from = line->unk1D0;
        line->unk1D0 = line->unk1D4;
        line->unk1D4 = from;
        func_800708FC(from, &from[16], line->unk1D8 >> 1);
    }
    line->unk1DA = step;
    gte_lddp((step << 12) / line->unk1DC);
    line->unk8[16].vz = 0x1000;
    from = line->unk1D0 + 1;
    to = line->unk1D4 + 1;
    line->unk8[0].vx = 0;
    line->unk8[0].vy = 0;
    line->unk8[0].vz = 0;
    line->unk8[16].vx = 0;
    line->unk8[16].vy = 0;
    p = line->unk8;
    z = 0x100;
    for (i = 1; i < 16; i++) {
        tmp->unk10.vx = from->vx;
        tmp->unk10.vy = from->vy;
        tmp->unk18.vx = to->vx;
        tmp->unk18.vy = to->vy;
        gte_ldfc_sv(&tmp->unk18);
        gte_ldsv_s(&tmp->unk10);
        gte_intpl();
        from++;
        to++;
        p++;
        gte_stlvnl(&tmp->unk0);
        p->vx = tmp->unk0.vx;
        p->vy = tmp->unk0.vy;
        p->vz = z;
        z += 0x100;
    }
    D_8008EBC8.unk0 = saved;
}

void func_80070BE0(UnkStruct_801DFA34 *line) {
    s16 z;
    s32 i;
    s16 step;

    step = 0x100;
    z = 0;
    line->unk1D0 = line->unkC0;
    line->unk1D4 = line->unk148;
    for (i = 0; i < 17; i++) {
        line->unkC0[i].vz = z;
        z += step;
        line->unkC0[i].vx = 0;
        line->unkC0[i].vy = 0;
    }
    line->unk148[0].vx = 0;
    line->unk148[0].vy = 0;
    line->unk148[0].vz = 0;
    line->unk148[16].vx = 0;
    line->unk148[16].vy = 0;
    line->unk148[16].vz = 0x1000;
    func_800708FC(line->unk148, &line->unk148[16], line->unk1D8 >> 1);
    line->unk1D0 = line->unkC0;
    line->unk1D4 = line->unk148;
    line->unk1DA = 0;
}

/* Draws a line: its seventeen points, from 0 to 4096 along y, turned and
   scaled onto unkB0 to unkB8 (a matrix of three axes the length of the
   line, unkB0 its translation), projected and drawn as a strip of
   semi-transparent textured quads, wider nearer the eye, narrowing to
   nothing at both ends.  tmp->unk64 keeps the GTE's translation. */
void func_80070C94(UnkStruct_80070C94 *tmp, UnkStruct_801DFA34 *line, UnkStruct_80043310 *view) {
    s32 i;
    s32 len;
    s32 w;
    s32 width;
    POLY_FT4 *p;
    OTTag *ot;
    UnkStruct_801F85A4 *img;

    gte_sttr(tmp->unk64.t);
    tmp->unk24.vx = line->unkB8.vx - line->unkB0.vx;
    tmp->unk24.vy = line->unkB8.vy - line->unkB0.vy;
    tmp->unk24.vz = line->unkB8.vz - line->unkB0.vz;
    len = func_800634E4(tmp->unk24.vx * tmp->unk24.vx + tmp->unk24.vy * tmp->unk24.vy
                        + tmp->unk24.vz * tmp->unk24.vz);
    tmp->unk1C.vx = 0;
    tmp->unk1C.vy = -len;
    tmp->unk1C.vz = 0;
    tmp->unk14.vx = tmp->unk24.vz;
    tmp->unk14.vy = tmp->unk24.vy;
    tmp->unk14.vz = -tmp->unk24.vx;
    tmp->unk44.m[0][0] = tmp->unk14.vx;
    tmp->unk44.m[1][0] = tmp->unk14.vy;
    tmp->unk44.m[2][0] = tmp->unk14.vz;
    tmp->unk44.m[0][1] = tmp->unk1C.vx;
    tmp->unk44.m[1][1] = tmp->unk1C.vy;
    tmp->unk44.m[2][1] = tmp->unk1C.vz;
    tmp->unk44.m[0][2] = tmp->unk24.vx;
    tmp->unk44.m[1][2] = tmp->unk24.vy;
    tmp->unk44.m[2][2] = tmp->unk24.vz;
    tmp->unk44.t[0] = line->unkB0.vx;
    tmp->unk44.t[1] = line->unkB0.vy;
    tmp->unk44.t[2] = line->unkB0.vz;
    gte_SetLightMatrix(&tmp->unk44);
    gte_SetTransMatrix(&tmp->unk44);
    for (i = 0; i < 17; i++) {
        gte_ldv0(&line->unk8[i]);
        gte_llv0tr();
        gte_stsv(&tmp->unk88[i]);
    }
    gte_SetTransMatrix(&tmp->unk64);
    width = view->unk3C * 20;
    i = 0;
    while (1) {
        if (i >= 17) {
            break;
        }
        gte_ldv0(&tmp->unk88[i]);
        gte_rtps();
        gte_stsxy(&tmp->unk2C);
        gte_stsz(&tmp->unk40);
        if (i == 0 || i == 16) {
            w = 0;
        } else {
            if (tmp->unk40 >= 2) {
                w = (s16) (width / tmp->unk40);
            } else {
                w = width;
            }
        }
        tmp->unk30.vx = tmp->unk2C.vx - w;
        tmp->unk34.vx = tmp->unk2C.vx + w;
        tmp->unk30.vy = tmp->unk2C.vy;
        tmp->unk34.vy = tmp->unk2C.vy;
        if (i != 0 && tmp->unk40 >= 2) {
            p = D_8008E5C0.unkA4.unkC;
            if (p >= D_8008E5C0.unkC8.unkC) {
                break;
            }
            *(s32 *) &p->x0 = *(s32 *) &tmp->unk30;
            *(s32 *) &p->x1 = *(s32 *) &tmp->unk34;
            *(s32 *) &p->x2 = *(s32 *) &tmp->unk38;
            *(s32 *) &p->x3 = *(s32 *) &tmp->unk3C;
            SetSemiTrans(p, 1);
            img = &D_801F85A4[line->unk98.unk8->unkC[line->unk98.unkC]];
            p->clut = img->unk0[0];
            p->tpage = img->unk20;
            p->u0 = img->unk24[0];
            p->u1 = img->unk24[2];
            p->u2 = img->unk24[4];
            p->u3 = img->unk24[6];
            p->v0 = img->unk24[1];
            p->v1 = img->unk24[3];
            p->v2 = img->unk24[5];
            p->v3 = img->unk24[7];
            p->r0 = 0x80;
            p->g0 = 0x80;
            p->b0 = 0x80;
            ot = D_8008E5C0.unk0 + (tmp->unk40 >> 2);
            addPrim(ot, p);
            D_8008E5C0.unkA4.unkC++;
        }
        i++;
        *(s32 *) &tmp->unk38 = *(s32 *) &tmp->unk30;
        *(s32 *) &tmp->unk3C = *(s32 *) &tmp->unk34;
    }
}

/* Each frame: the lines the units carry (unk584's bits; taken from the
   pool when first needed, given back when the bit is clear): bit 1 from
   one of its points (D924's func_80021380) to unk558, bit 2 another, bit
   0x20 four about its kind's first box, corner to corner, bit 4 one to
   each of D_8009344C's units of its unk568.  Each is reshaped
   (func_800708BC or func_80070A04) and drawn (func_80070C94, its scratch
   space on D_8008EBC4's stack). */
void func_80071150(UnkStruct_800D8DE8 *map, UnkStruct_80043310 *view) {
    s16 angle[4];
    SVECTOR corners[4];
    s32 saved;
    UnkStruct_80070C94 *tmp;
    UnkStruct_800219C4 *unit;
    UnkStruct_801DFA34 *line;
    UnkStruct_80091304 *kind;
    s32 i;

    unit = D_800B77AC;
    saved = D_8008EBC8.unk0;
    D_8008EBC8.unk0 = saved - sizeof(UnkStruct_80070C94) / 4;
    tmp = (UnkStruct_80070C94 *) &D_8008EBC4[D_8008EBC8.unk0];
    while (1) {
        if (unit == NULL) {
            break;
        }
        if (unit->unk584 & 1) {
            if (unit->unk558 != NULL) {
                line = unit->unk588;
                if (line == NULL) {
                    line = D_801DFA34.unkF04;
                    if (line != NULL) {
                        line->unkAC = 0x80;
                        line->unkAD = 0x80;
                        line->unkAE = 0x80;
                        line->unk1D8 = 0x200;
                        line->unk90 = 1;
                        line->unk94 = 1;
                        line->unk1DC = 8;
                        if (D_80102C9C[9].unkC == NULL) {
                            func_80071A4C(line, 4);
                        } else {
                            func_80071A4C(line, 9);
                        }
                        func_800708C4(line);
                        func_80071B38(&D_801DFA34, line);
                        unit->unk588 = line;
                    }
                }
                if (line != NULL) {
                    func_80021380(unit, &line->unkB0, angle, 0, view);
                    line->unkB8 = unit->unk558->unk6C.unkBC;
                    line->unkB8.vx += unit->unk558->unk530;
                    line->unkB8.vy += unit->unk558->unk532;
                    line->unkB8.vz += unit->unk558->unk534;
                    func_800708BC(line);
                    func_80070C94(tmp, line, view);
                }
            }
        } else if (unit->unk588 != NULL) {
            func_80071BB4(&D_801DFA34, unit->unk588);
            unit->unk588 = NULL;
        }
        if (unit->unk584 & 2) {
            if (unit->unk558 != NULL) {
                line = unit->unk58C;
                if (line == NULL) {
                    line = D_801DFA34.unkF04;
                    if (line != NULL) {
                        line->unkAC = 0x80;
                        line->unkAD = 0x80;
                        line->unkAE = 0x80;
                        line->unk1D8 = 0x200;
                        line->unk90 = 1;
                        line->unk94 = 1;
                        line->unk1DC = 8;
                        if (D_80102C9C[8].unkC == NULL) {
                            func_80071A4C(line, 4);
                        } else {
                            func_80071A4C(line, 8);
                        }
                        func_80070BE0(line);
                        func_80071B38(&D_801DFA34, line);
                        unit->unk58C = line;
                    }
                }
                if (line != NULL) {
                    func_80021380(unit, &line->unkB0, angle, 1, view);
                    line->unkB8 = unit->unk558->unk6C.unkBC;
                    line->unkB8.vx += unit->unk558->unk530;
                    line->unkB8.vy += unit->unk558->unk532;
                    line->unkB8.vz += unit->unk558->unk534;
                    func_80070A04(line);
                    func_80070C94(tmp, line, view);
                }
            }
        } else if (unit->unk58C != NULL) {
            func_80071BB4(&D_801DFA34, unit->unk58C);
            unit->unk58C = NULL;
        }
        if (unit->unk584 & 0x20) {
            kind = &D_80091304[unit->unk8];
            corners[0].vx = unit->unk6C.unkBC.vx + kind->unkC.vx;
            corners[0].vz = unit->unk6C.unkBC.vz + kind->unkC.vz;
            corners[0].vy = unit->unk6C.unkBC.vy + kind->unkC.vy;
            corners[1].vx = unit->unk6C.unkBC.vx - kind->unkC.vx;
            corners[1].vz = unit->unk6C.unkBC.vz + kind->unkC.vz;
            corners[1].vy = unit->unk6C.unkBC.vy + kind->unkC.vy;
            corners[2].vx = unit->unk6C.unkBC.vx - kind->unkC.vx;
            corners[2].vz = unit->unk6C.unkBC.vz - kind->unkC.vz;
            corners[2].vy = unit->unk6C.unkBC.vy + kind->unkC.vy;
            corners[3].vx = unit->unk6C.unkBC.vx + kind->unkC.vx;
            corners[3].vz = unit->unk6C.unkBC.vz - kind->unkC.vz;
            corners[3].vy = unit->unk6C.unkBC.vy + kind->unkC.vy;
            i = 0;
            while (1) {
                if (i >= 4) {
                    break;
                }
                line = unit->unk590[i];
                if (line == NULL) {
                    line = D_801DFA34.unkF04;
                    if (line != NULL) {
                        line->unkAC = 0xFF;
                        line->unk90 = 1;
                        line->unk94 = 1;
                        line->unkAD = 0;
                        line->unkAE = 0xFF;
                        line->unk1D8 = 0x800;
                        line->unk1DC = 8;
                        if (D_80102C9C[8].unkC == NULL) {
                            func_80071A4C(line, 4);
                        } else {
                            func_80071A4C(line, 8);
                        }
                        func_80070BE0(line);
                        func_80071B38(&D_801DFA34, line);
                        unit->unk590[i] = line;
                    }
                }
                if (line != NULL) {
                    line->unkB0 = corners[i];
                    line->unkB8 = corners[(i + 1) & 3];
                    func_80070A04(line);
                    func_80070C94(tmp, line, view);
                }
                i++;
            }
        } else {
            for (i = 0; i < 4; i++) {
                if (unit->unk590[i] != NULL) {
                    func_80071BB4(&D_801DFA34, unit->unk590[i]);
                    unit->unk590[i] = NULL;
                }
            }
        }
        if (unit->unk584 & 4) {
            i = 0;
            while (1) {
                if (i >= 4) {
                    break;
                }
                if (D_8009344C[unit->unk568][i] != NULL) {
                    line = D_8009347C[unit->unk568][i];
                    if (line == NULL) {
                        line = D_801DFA34.unkF04;
                        if (line != NULL) {
                            line->unkAC = 0xFF;
                            line->unk90 = 1;
                            line->unk94 = 1;
                            line->unkAD = 0xFF;
                            line->unkAE = 0xFF;
                            line->unk1D8 = 0x200;
                            line->unk1DC = 8;
                            if (D_80102C9C[8].unkC == NULL) {
                                func_80071A4C(line, 4);
                            } else {
                                func_80071A4C(line, 8);
                            }
                            func_80070BE0(line);
                            func_80071B38(&D_801DFA34, line);
                            D_8009347C[unit->unk568][i] = line;
                        }
                    }
                    if (line != NULL) {
                        func_80021380(unit, &line->unkB0, angle, 1, view);
                        line->unkB8 = D_8009344C[unit->unk568][i]->unk6C.unkBC;
                        line->unkB8.vx += D_8009344C[unit->unk568][i]->unk530;
                        line->unkB8.vy += D_8009344C[unit->unk568][i]->unk532;
                        line->unkB8.vz += D_8009344C[unit->unk568][i]->unk534;
                        func_80070A04(line);
                        func_80070C94(tmp, line, view);
                    }
                }
                i++;
            }
        } else {
            for (i = 0; i < 4; i++) {
                /* looks at one row, gives back the row before's */
                if (D_8009347C[unit->unk568][i] != NULL) {
                    func_80071BB4(&D_801DFA34, D_8009347C[unit->unk568 - 1][i]);
                    D_8009347C[unit->unk568 - 1][i] = NULL;
                }
            }
        }
        unit = unit->next;
    }
    D_8008EBC8.unk0 = saved;
}

void func_80071A0C(UnkStruct_801DFA34 *line) {
    func_80055930(&line->unk0);
    line->unk1D0 = line->unkC0;
    line->unk1D4 = line->unk148;
    func_8005779C(&line->unk98);
}

void func_80071A4C(UnkStruct_801DFA34 *line, s32 anim) {
    UnkStruct_80102C9C *frames;

    frames = &D_80102C9C[anim];
    func_8005779C(&line->unk98);
    line->unk98.unk8 = frames;
    line->unk98.unk10 = D_801F8538;
}

void func_80071AA8(UnkStruct_801DFA34_Pool *pool) {
    s32 i;

    pool->unkF00 = NULL;
    pool->unkF04 = NULL;
    for (i = 0; i < 8; i++) {
        func_80071A0C(&pool->unk0[i]);
    }
    for (i = 0; i < 8; i++) {
        if (pool->unkF04 != NULL) {
            func_800559D0(&pool->unkF04->unk0, &pool->unk0[i].unk0);
        }
        pool->unkF04 = &pool->unk0[i];
    }
}

/* Takes a line off the free list and puts it in the used one. */
void func_80071B38(UnkStruct_801DFA34_Pool *pool, UnkStruct_801DFA34 *line) {
    if (line != NULL) {
        if (pool->unkF04 == line) {
            pool->unkF04 = (UnkStruct_801DFA34 *) line->unk0.unk0;
        }
        func_80055AF8(&line->unk0);
        if (pool->unkF00 != NULL) {
            func_800559D0(&pool->unkF00->unk0, &line->unk0);
        }
        pool->unkF00 = line;
        func_800577DC(&line->unk98);
    }
}

/* Gives a line back to the free list. */
void func_80071BB4(UnkStruct_801DFA34_Pool *pool, UnkStruct_801DFA34 *line) {
    if (line != NULL) {
        if (pool->unkF00 == line) {
            pool->unkF00 = (UnkStruct_801DFA34 *) line->unk0.unk0;
        }
        func_80055AF8(&line->unk0);
        if (pool->unkF04 != NULL) {
            func_800559D0(&pool->unkF04->unk0, &line->unk0);
        }
        pool->unkF04 = line;
        func_8005782C(&line->unk98);
    }
}

/* Counts the lines in both lists (and does nothing with the count). */
void func_80071C30(UnkStruct_801DFA34_Pool *pool) {
    UnkStruct_80055930 *node;
    s32 n;

    n = 0;
    node = &pool->unkF00->unk0;
    while (node != NULL) {
        n++;
        if (n >= 9) {
            break;
        }
        node = node->unk0;
    }
    node = &pool->unkF04->unk0;
    while (node != NULL) {
        n++;
        if (n >= 9) {
            break;
        }
        node = node->unk0;
    }
}

void func_80071CA0(void) {
    func_80071AA8(&D_801DFA34);
}
