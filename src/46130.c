/* 46130: a doubly-linked list and a tree on it (include/46130.h), ADPCM
   streaming from the CD, run-length packed images and the animations
   made of them, and the lists of things stepped every frame (speeds,
   values, positions, springs, animations: func_80056914, func_80057180). */
#include "common.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "psyq/libsnd.h"
#include "46130.h"
#include "game/globals.h"
#include "game/trig.h"

s32 D_801F88B4 = 0;
s32 D_801F88B8 = 0;
s32 D_801F88BC = 0;
CdlCB D_801F88C0 = NULL;
UnkStruct_80055930 *D_801F88C4 = NULL;
UnkStruct_80055930 *D_801F88C8 = NULL;
UnkStruct_80055930 *D_801F88CC = NULL;
UnkStruct_80055930 *D_801F88D0 = NULL;
UnkStruct_80055930 *D_801F88D4 = NULL;
UnkStruct_80055930 *D_801F88D8 = NULL;
UnkStruct_80055930 *D_801F88DC = NULL;
UnkStruct_80055930 *D_801F88E0 = NULL;
UnkStruct_80055930 *D_801F88E4 = NULL;
s32 D_801F88E8 = 0;
u32 *D_801F88EC = NULL;

static UnkStruct_80056360 *D_801F8A90; /* the queue's next to play */
static UnkStruct_80056360 *D_801F8A94; /* the queue's next free */
static s32 D_801F8A98;                 /* the playing file's first sector */
static u32 D_801F8A9C;                 /* its channel's length (from the header) */
static u32 D_801F8AA0;                 /* how far it played */
static s32 D_801F8AA4;                 /* its channel */

static UnkStruct_80056360 D_801F8B68[16]; /* the queue of ADPCM files */
static s16 D_801F8BE8[0x20];              /* the first sector's header (CdGetSector) */

void func_80055930(UnkStruct_80055930 *l) {
    l->unk0 = NULL;
    l->unk4 = NULL;
}

void func_8005593C(UnkStruct_80055930 *l) {
    func_80055AF8(l);
}

/* Links b in after the last of a's list. */
void func_8005595C(UnkStruct_80055930 *a, UnkStruct_80055930 *b) {
    func_80055990(func_80055BB0(a), b);
}

/* Links b in after a. */
void func_80055990(UnkStruct_80055930 *a, UnkStruct_80055930 *b) {
    if (a != NULL && b != NULL) {
        b->unk4 = a;
        b->unk0 = a->unk0;
        if (a->unk0 != NULL) {
            a->unk0->unk4 = b;
        }
        a->unk0 = b;
    }
}

/* Links b in before a. */
void func_800559D0(UnkStruct_80055930 *a, UnkStruct_80055930 *b) {
    if (a != NULL && b != NULL) {
        b->unk4 = a->unk4;
        b->unk0 = a;
        if (a->unk4 != NULL) {
            a->unk4->unk0 = b;
        }
        a->unk4 = b;
    }
}

/* Swaps a and b in their lists. */
void func_80055A0C(UnkStruct_80055930 *a, UnkStruct_80055930 *b) {
    UnkStruct_80055930 *t;

    if (a->unk0 != NULL && a->unk0 != b) {
        a->unk0->unk4 = b;
    }
    if (a->unk4 != NULL && a->unk4 != b) {
        a->unk4->unk0 = b;
    }
    if (b->unk0 != NULL && b->unk0 != a) {
        b->unk0->unk4 = a;
    }
    if (b->unk4 != NULL && b->unk4 != a) {
        b->unk4->unk0 = a;
    }
    if (a->unk0 == b) {
        a->unk0 = b->unk0;
        b->unk4 = a->unk4;
        a->unk4 = b;
        b->unk0 = a;
    } else if (a->unk4 == b) {
        b->unk0 = a->unk0;
        a->unk4 = b->unk4;
        b->unk4 = a;
        a->unk0 = b;
    } else {
        t = a->unk4;
        a->unk4 = b->unk4;
        b->unk4 = t;
        t = b->unk0;
        b->unk0 = a->unk0;
        a->unk0 = t;
    }
}

/* Unlinks l. */
void func_80055AF8(UnkStruct_80055930 *l) {
    if (l != NULL) {
        if (l->unk0 != NULL) {
            l->unk0->unk4 = l->unk4;
        }
        if (l->unk4 != NULL) {
            l->unk4->unk0 = l->unk0;
        }
        l->unk0 = NULL;
        l->unk4 = NULL;
    }
}

/* Whether l is its list's first. */
s32 func_80055B48(UnkStruct_80055930 *l) {
    s32 first = 0;

    if (l != NULL) {
        first = l->unk4 == NULL;
    }
    return first;
}

/* Whether l is its list's last. */
s32 func_80055B64(UnkStruct_80055930 *l) {
    s32 last = 0;

    if (l != NULL) {
        last = l->unk0 == NULL;
    }
    return last;
}

/* l's list's first. */
UnkStruct_80055930 *func_80055B80(UnkStruct_80055930 *l) {
    while (l->unk4 != NULL) {
        l = l->unk4;
    }
    return l;
}

/* l's list's last. */
UnkStruct_80055930 *func_80055BB0(UnkStruct_80055930 *l) {
    UnkStruct_80055930 *last;

    if (l == NULL) {
        return NULL;
    }
    for (last = l; last->unk0 != NULL; last = last->unk0) {
    }
    return last;
}

/* l's index in its list (-1 for none). */
s16 func_80055BF4(UnkStruct_80055930 *l) {
    s16 index = -1;
    s16 i;

    if (l != NULL) {
        i = 0;
        while (l->unk4 != NULL) {
            l = l->unk4;
            i++;
        }
        index = i;
    }
    return index;
}

/* The length of l's list. */
s16 func_80055C34(UnkStruct_80055930 *l) {
    s16 n;

    l = func_80055B80(l);
    n = 0;
    while (l != NULL) {
        l = l->unk0;
        n++;
    }
    return n;
}

void func_80055C70(UnkStruct_80055C70 *t) {
    func_80055930(&t->unk0);
    t->unk8 = NULL;
}

/* Takes t and everything below it apart. */
void func_80055C9C(UnkStruct_80055C70 *t) {
    UnkStruct_80055C70 *child;
    UnkStruct_80055C70 *c;

    child = t->unk8;
    for (;;) {
        if (child == NULL) {
            goto done;
        }
        c = child;
        child = (UnkStruct_80055C70 *) child->unk0.unk0;
        func_80055C9C(c);
    }
done:
    t->unk8 = NULL;
    func_8005593C(&t->unk0);
}

void func_80055CF8(UnkStruct_80055C70 *a, UnkStruct_80055C70 *b) {
    func_8005595C(&a->unk0, &b->unk0);
}

void func_80055D18(UnkStruct_80055C70 *t) {
    func_80055C70(t);
    t->unkC = NULL;
}

/* Takes t out of its parent, and apart. */
void func_80055D44(UnkStruct_80055C70 *t) {
    UnkStruct_80055C70 *parent = t->unkC;

    if (parent != NULL && parent->unk8 == t) {
        parent->unk8 = (UnkStruct_80055C70 *) t->unk0.unk0;
    }
    t->unkC = NULL;
    func_80055C9C(t);
}

/* The next leaf after t, in depth-first order. */
UnkStruct_80055C70 *func_80055D90(UnkStruct_80055C70 *t) {
    for (t = func_80055E58(t); t != NULL; t = func_80055E58(t)) {
        if (t->unk8 == NULL) {
            return t;
        }
    }
    return NULL;
}

/* n steps on from t in depth-first order; past the end, the last if
   clamp, else NULL. */
UnkStruct_80055C70 *func_80055DD0(UnkStruct_80055C70 *t, s16 n, s32 clamp) {
    UnkStruct_80055C70 *p = t;
    UnkStruct_80055C70 *next;

    for (;;) {
        if (--n == -1) {
            return p;
        }
        next = func_80055E58(p);
        if (next == NULL) {
            break;
        }
        p = next;
    }
    if (clamp == 0) {
        p = NULL;
    }
    return p;
}

/* The next node after t, in depth-first order. */
UnkStruct_80055C70 *func_80055E58(UnkStruct_80055C70 *t) {
    UnkStruct_80055C70 *p;

    if (t->unk8 != NULL) {
        return t->unk8;
    }
    if (t->unk0.unk0 != NULL) {
        return (UnkStruct_80055C70 *) t->unk0.unk0;
    }
    p = t->unkC;
    while (p != NULL) {
        if (p->unk0.unk0 != NULL) {
            return (UnkStruct_80055C70 *) p->unk0.unk0;
        }
        if (p == p->unkC) {
            p = NULL;
        } else {
            p = p->unkC;
        }
    }
    return NULL;
}

/* The node before t, in depth-first order. */
UnkStruct_80055C70 *func_80055EBC(UnkStruct_80055C70 *t) {
    UnkStruct_80055C70 *p;

    if (t != NULL) {
        if (t->unk8 != NULL) {
            return (UnkStruct_80055C70 *) func_80055BB0(&t->unk8->unk0);
        }
        if (t->unk0.unk4 != NULL) {
            return (UnkStruct_80055C70 *) t->unk0.unk4;
        }
        p = t->unkC;
        while (p != NULL) {
            if (p->unk0.unk4 != NULL) {
                return (UnkStruct_80055C70 *) p->unk0.unk4;
            }
            if (p == p->unkC) {
                p = NULL;
            } else {
                p = p->unkC;
            }
        }
    }
    return NULL;
}

/* t's index in its tree, in depth-first order (-1 for none). */
s16 func_80055F48(UnkStruct_80055C70 *t) {
    UnkStruct_80055C70 *p;
    s16 index;
    s16 i;

    if (t == NULL) {
        index = -1;
    } else if (func_8005604C(t) == NULL) {
        index = -1;
    } else {
        p = func_8005604C(t);
        i = 0;
        while (p != t) {
            p = func_80055E58(p);
            if (p == NULL) {
                return -1;
            }
            i++;
        }
        index = i;
    }
    return index;
}

/* t's depth. */
s16 func_80055FCC(UnkStruct_80055C70 *t) {
    UnkStruct_80055C70 *p;
    s16 n = 0;

    while (t->unkC != NULL) {
        p = t->unkC;
        if (p == t) {
            break;
        }
        t = p;
        n++;
    }
    return n;
}

s16 func_8005600C(UnkStruct_80055C70 *t) {
    UnkStruct_80055C70 *p;
    s16 n = 0;

    while (t->unk8 != NULL) {
        p = t->unk8;
        if (p == t) {
            break;
        }
        t = p;
        n++;
    }
    return n;
}

/* t's tree's root. */
UnkStruct_80055C70 *func_8005604C(UnkStruct_80055C70 *t) {
    while (t->unkC != NULL) {
        t = t->unkC;
    }
    return t;
}

/* Whether t is its tree's first, in depth-first order. */
s32 func_8005607C(UnkStruct_80055C70 *t) {
    return func_80055EBC(t) == NULL;
}

/* Whether t is its tree's last, in depth-first order. */
s32 func_8005609C(UnkStruct_80055C70 *t) {
    return func_80055E58(t) == NULL;
}

/* Puts b before a, under a's parent. */
void func_800560BC(UnkStruct_80055C70 *a, UnkStruct_80055C70 *b) {
    UnkStruct_80055C70 *parent = a->unkC;

    if (parent != NULL && parent->unk8 == a) {
        parent->unk8 = b;
    }
    func_800559D0(&a->unk0, &b->unk0);
    b->unkC = a->unkC;
}

/* Takes t out of its parent. */
void func_80056124(UnkStruct_80055C70 *t) {
    UnkStruct_80055C70 *parent = t->unkC;

    if (parent != NULL && parent->unk8 == t) {
        parent->unk8 = (UnkStruct_80055C70 *) t->unk0.unk0;
    }
    func_80055AF8(&t->unk0);
    t->unkC = NULL;
}

/* Swaps a and b. */
void func_80056180(UnkStruct_80055C70 *a, UnkStruct_80055C70 *b) {
    UnkStruct_80055C70 *parent = a->unkC;

    if (parent != NULL) {
        if (parent->unk8 == a) {
            parent->unk8 = b;
        } else if (parent->unk8 == b) {
            parent->unk8 = a;
        }
    }
    func_80055A0C(&a->unk0, &b->unk0);
}

/* Puts b after a, under a's parent. */
void func_800561D4(UnkStruct_80055C70 *a, UnkStruct_80055C70 *b) {
    func_80055990(&a->unk0, &b->unk0);
    b->unkC = a->unkC;
}

/* Gives t the children list starting at child. */
void func_80056214(UnkStruct_80055C70 *t, UnkStruct_80055C70 *child) {
    t->unk8 = child;
    for (;;) {
        if (child == NULL) {
            return;
        }
        child->unkC = t;
        child = (UnkStruct_80055C70 *) child->unk0.unk0;
    }
}

/* Puts b after the last of a's siblings, under a's parent. */
void func_80056238(UnkStruct_80055C70 *a, UnkStruct_80055C70 *b) {
    func_80055CF8(a, b);
    b->unkC = a->unkC;
}

#ifdef TARGET_PC
/* the callback through CdlCB's own type: a host calls a function only
   through its type */
static void port_func_8005666C(u8 intr, u8 *result) {
    func_8005666C(intr, result);
}
#endif

/* Starts the ADPCM player: its CdReadyCallback, double speed, real-time
   ADPCM. */
void func_80056278(void) {
    u8 mode;

#ifdef TARGET_PC
    D_801F88C0 = CdReadyCallback(port_func_8005666C);
#else
    D_801F88C0 = CdReadyCallback((CdlCB) func_8005666C);
#endif
    mode = CdlModeSpeed | CdlModeRT | CdlModeSF;
    CdControlB(CdlSetmode, &mode, NULL);
    VSync(0);
    VSync(0);
    VSync(0);
    CdControlF(CdlPause, NULL);
    func_80056638();
    D_801F88B4 = 0;
    SsSetSerialAttr(0, 0, 1);
}

/* Stops it: the CdReadyCallback it replaced, double speed. */
void func_800562FC(void) {
    u8 mode;

    if (D_801F88B4 != 0) {
        func_8005649C();
    }
    CdReadyCallback(D_801F88C0);
    mode = CdlModeSpeed;
    CdControlB(CdlSetmode, &mode, NULL);
    VSync(0);
    VSync(0);
    VSync(0);
}

/* Plays channel chan of the ADPCM file at sector pos now, or queues it
   while one plays (unless now). */
void func_80056360(s32 pos, s32 unused, s32 chan, s32 now) {
    CdlFILTER filter;
    u8 mode;

    if (D_801F88B4 == 0 || now != 0) {
        mode = CdlModeSpeed | CdlModeRT | CdlModeSF;
        CdControlF(CdlSetmode, &mode);
        if (D_801F88B4 == 0) {
            D_801F8A9C = 0x40;
            filter.file = 1;
            D_801F8A98 = pos;
            D_801F8AA0 = 0;
            D_801F8AA4 = filter.chan = chan;
            D_801F88BC = 0;
            CdControlF(CdlSetfilter, (u8 *) &filter);
            func_80056798(CdlReadN, D_801F8A98);
        } else {
            D_801F8A94->unk0 = pos;
            D_801F8A94->unk4 = chan;
            D_801F8A94++;
            if (D_801F8A94 > &D_801F8B68[15]) {
                D_801F8A94 = D_801F8B68;
            }
        }
    }
}

/* Pauses the playing. */
void func_80056438(void) {
    if (D_801F88B4 != 0) {
        CdControlF(CdlPause, NULL);
        D_801F88B8 = 1;
        D_801F88B4 = 0;
    }
}

/* Goes on after func_80056438. */
void func_80056470(void) {
    if (D_801F88B8 != 0) {
        func_80056798(CdlReadN, D_801F8AA0);
    }
}

/* Stops the playing. */
void func_8005649C(void) {
    D_801F88B8 = 0;
    D_801F88B4 = 0;
    CdControlF(CdlPause, NULL);
}

/* Whether it plays. */
s32 func_800564C8(void) {
    return D_801F88B4;
}

u32 func_800564D4(void) {
    return D_801F8AA0;
}

/* A position as a sector number (CdPosToInt's). */
s32 func_800564E0(CdlLOC *loc) {
    return (btoi(loc->minute) * 60 + btoi(loc->second)) * 75 + btoi(loc->sector) - 150;
}

/* A sector number as a position (CdIntToPos's). */
CdlLOC *func_80056560(u32 pos, CdlLOC *loc) {
    u32 sector;
    u32 second;
    u32 minute;

    pos += 150;
    second = pos / 75;
    minute = second / 60;
    sector = pos % 75;
    second %= 60;
    loc->sector = itob(sector);
    loc->second = itob(second);
    loc->minute = itob(minute);
    return loc;
}

/* Empties the queue. */
void func_80056638(void) {
    s32 i;

    for (i = 9; i >= 0; i--) {
        D_801F8B68[i].unk0 = 0;
    }
    D_801F8A90 = D_801F8B68;
    D_801F8A94 = D_801F8B68;
}

/* The CdReadyCallback: at each sector, counts it; past the ADPCM file's
   end, starts the next queued one or pauses; reads the first sector's
   header for the channel's length. */
void func_8005666C(s32 intr, u8 *result) {
    CdlFILTER filter;

    if (intr == CdlDataReady) {
        D_801F8AA0 += 0x20;
        if (D_801F8A9C < D_801F8AA0) {
            if (D_801F8A90->unk0 != 0) {
                D_801F8A98 = D_801F8A90->unk0;
                D_801F8A9C = 0x40;
                D_801F8AA0 = 0;
                D_801F88BC = 0;
                filter.file = 1;
                D_801F8AA4 = filter.chan = D_801F8A90->unk4;
                CdControlF(CdlSetfilter, (u8 *) &filter);
                func_80056798(CdlReadN, D_801F8A98);
                D_801F8A90->unk0 = 0;
                D_801F8A90++;
                if (D_801F8A90 > &D_801F8B68[15]) {
                    D_801F8A90 = D_801F8B68;
                }
            } else {
                CdControlF(CdlPause, NULL);
                D_801F88B4 = 0;
            }
        } else if (D_801F88BC == 0) {
            D_801F88BC = intr;
            CdGetSector(D_801F8BE8, 0x10);
#ifdef TARGET_PC
            port_le16(D_801F8BE8, 0x20);
#endif
            D_801F8A9C = D_801F8BE8[D_801F8AA4];
        }
    }
}

/* Sends com with the position of sector pos. */
void func_80056798(s32 com, u32 pos) {
    CdlLOC loc;

    func_80056560(pos, &loc);
    D_801F8AA0 = 0;
    D_801F88B8 = 0;
    D_801F88B4 = 1;
    CdControlF(com, (u8 *) &loc);
}

/* Unpacks run-length data into dst (at most D_801F88E8 bytes): a byte
   with bit 7 set is that many zeroes (bits 0-6), any other is that many
   bytes copied. */
void func_800567E4(u8 *dst, u8 *src, s32 size) {
    u8 *end = src + size;
    u8 *limit = dst + D_801F88E8;
    u8 *stop;
    u8 *words;
    u32 *w;
    s32 c;

    while (src < end) {
        c = *src++;
        if (c & 0x80) {
            stop = dst + (c & 0x7F);
            if (stop > limit) {
                return;
            }
            while (dst < stop && ((uintptr_t) dst & 3)) {
                *dst++ = 0;
            }
            words = (u8 *) ((uintptr_t) stop & ~3);
            if (dst < words) {
                w = (u32 *) dst;
                do {
                    w++; /* stepped before the store, as the original is */
                    dst += 4;
                    w[-1] = 0;
                } while (dst < words);
            }
            while (dst < stop) {
                *dst++ = 0;
            }
        } else {
            stop = dst + c;
            if (stop > limit) {
                return;
            }
            while (dst < stop) {
                *dst++ = *src++;
            }
        }
    }
}

/* Empties the nine lists. */
void func_800568E8(void) {
    D_801F88C4 = NULL;
    D_801F88C8 = NULL;
    D_801F88CC = NULL;
    D_801F88D0 = NULL;
    D_801F88D4 = NULL;
    D_801F88D8 = NULL;
    D_801F88DC = NULL;
    D_801F88E0 = NULL;
    D_801F88E4 = NULL;
}

/* *d = x as a signed 24-bit number. */
static inline void wrap24(s32 *d, s32 x) {
    *d = x & 0xFFFFFF;
    if (*d > 0x800000) {
        *d += 0xFF000000;
    }
}

/* Steps p's speed (unk24) D_801F8540 frames on: pushed by unk20, dragged
   by unk8 (4096ths); held within unk1C..unk18 unless unk28 is set, else
   stopped, its push too, when the two go the same way.  unk2A counts down
   to 0. */
static inline void func_80056914_step(UnkStruct_80057B58 *p) {
    p->unk2A -= D_801F8540;
    if (p->unk2A < 0) {
        p->unk2A = 0;
    }
    p->unk24 += D_801F8540 * (p->unk20 - ((p->unk24 * p->unk8) >> 12));
    if (p->unk28 == 0) {
        if (p->unk24 < p->unk1C) {
            p->unk24 = p->unk1C;
        } else if (p->unk18 < p->unk24) {
            p->unk24 = p->unk18;
        }
    } else if ((p->unk24 < 0 && p->unk20 < 0) || (p->unk24 > 0 && p->unk20 > 0)) {
        p->unk24 = 0;
        p->unk20 = 0;
    }
}

/* Steps everything on the lists D_801F8540 frames on: D_801F88D4's speeds;
   D_801F88D8's and D_801F88DC's values by their speeds (within their
   limits; the second's 24 bits, wrapping, its signed value in unk38);
   D_801F88E0's positions along their headings, D_801F88E4's by their two
   speeds (forwards and sideways, turned by unkB4), within their bounds;
   D_801F88CC's animations' frames (from D_801F8538), restarting at the
   end with unkE set. */
void func_80056914(void) {
    UnkStruct_80057B58 *b;
    UnkStruct_80057C00 *c;
    UnkStruct_80057DE8 *d;
    UnkStruct_80057E58 *e;
    UnkStruct_80058058 *f;
    UnkStruct_8005779C *g;
    s16 angle;
    s16 *pa;
    s32 v;

    b = (UnkStruct_80057B58 *)D_801F88D4;
    while (1) {
        if (b == NULL) {
            break;
        }
        func_80056914_step(b);
        b = (UnkStruct_80057B58 *)b->unk0.unk0;
    }
    c = (UnkStruct_80057C00 *)D_801F88D8;
    while (1) {
        if (c == NULL) {
            break;
        }
        func_80056914_step(&c->unk0);
        c->unk2C += D_801F8540 * c->unk0.unk24;
        if (c->unk30 != c->unk34) {
            if (c->unk2C < c->unk30) {
                c->unk2C = c->unk30;
            } else if (c->unk34 < c->unk2C) {
                c->unk2C = c->unk34;
            }
        }
        c = (UnkStruct_80057C00 *)c->unk0.unk0.unk0;
    }
    d = (UnkStruct_80057DE8 *)D_801F88DC;
    while (1) {
        if (d == NULL) {
            break;
        }
        func_80056914_step(&d->unk0.unk0);
        d->unk0.unk2C += D_801F8540 * d->unk0.unk0.unk24;
        if (d->unk0.unk30 == d->unk0.unk34) {
            d->unk0.unk2C &= 0xFFFFFF;
            wrap24(&d->unk38, d->unk0.unk2C);
        } else {
            wrap24(&d->unk0.unk2C, d->unk0.unk2C);
            if (d->unk0.unk2C < d->unk0.unk30) {
                d->unk0.unk2C = d->unk0.unk30;
            } else if (d->unk0.unk34 < d->unk0.unk2C) {
                d->unk0.unk2C = d->unk0.unk34;
            }
            d->unk38 = d->unk0.unk2C;
            d->unk0.unk2C &= 0xFFFFFF;
        }
        d = (UnkStruct_80057DE8 *)d->unk0.unk0.unk0.unk0;
    }
    e = (UnkStruct_80057E58 *)D_801F88E0;
    while (1) {
        if (e == NULL) {
            break;
        }
        e->unk50 = e->unk48;
        e->unk48.vy = e->unk8.unk2C >> 12;
        e->unk48.vx -= (D_801F8540 * e->unk42 * trig_sin(e->unk44)) >> 12;
        e->unk48.vz += (D_801F8540 * e->unk42 * trig_cos(e->unk44)) >> 12;
        e = (UnkStruct_80057E58 *)e->unk0.unk0;
    }
    f = (UnkStruct_80058058 *)D_801F88E4;
    while (1) {
        if (f == NULL) {
            break;
        }
        f->unkC4 = f->unkBC;
        v = (f->unkCC * f->unk8.unk24 * trig_cos(f->unkB4.vx)) >> 12;
        if (v != 0) {
            s32 sn = trig_sin(f->unkB4.vy);
            s32 cs = trig_cos(f->unkB4.vy);

            f->unk9C -= D_801F8540 * ((v * sn) >> 12);
            f->unkA0 += D_801F8540 * ((v * cs) >> 12);
        }
        pa = &angle; /* angle lives on the stack in the original */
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
        f = (UnkStruct_80058058 *)f->unk0.unk0;
    }
    g = (UnkStruct_8005779C *)D_801F88CC;
    while (1) {
        if (g == NULL) {
            break;
        }
        if (g->unkC < (D_801F8538 - g->unk10) >> g->unk8->unk2) {
            g->unkC++;
        }
        if (g->unkC >= g->unk8->unk0) {
            g->unkC = 0;
            g->unkE = 1;
            g->unk10 = D_801F8538;
        }
        g = (UnkStruct_8005779C *)g->unk0.unk0;
    }
}

/* Steps a spring's speed (unk28) and d, its distance from its target,
   D_801F8540 times: the speed damped by unk10 and pulled by d * unk14
   (4096ths); both 0 once nothing is left of either. */
static inline s32 func_80057180_spring(UnkStruct_80057A54 *p, s32 d) {
    s32 i;
    s32 f;

    for (i = 0; i < D_801F8540; i++) {
        p->unk28 = (p->unk28 * p->unk10) >> 12;
        f = (d * p->unk14) >> 12;
        if (f == 0 && p->unk28 == 0) {
            d = 0;
        } else {
            p->unk28 -= f;
            d += p->unk28;
        }
    }
    return d;
}

/* The same, n times (n a u16, D_801F8540 passed in: GCC makes other code
   of it). */
static inline s32 func_80057180_spring_n(UnkStruct_80057A54 *p, s32 d, u16 n) {
    s32 i;
    s32 f;

    for (i = 0; i < n; i++) {
        p->unk28 = (p->unk28 * p->unk10) >> 12;
        f = (d * p->unk14) >> 12;
        if (f == 0 && p->unk28 == 0) {
            d = 0;
        } else {
            p->unk28 -= f;
            d += p->unk28;
        }
    }
    return d;
}

/* p's unk24 = d, held within unkC..unk8 (its speed stopped at a limit). */
static inline void func_80057180_clamp(UnkStruct_80057A54 *p, s32 d) {
    p->unk24 = d;
    if (p->unk8 < d) {
        p->unk24 = p->unk8;
        p->unk28 = 0;
    } else if (d < p->unkC) {
        p->unk24 = p->unkC;
        p->unk28 = 0;
    }
}

/* Steps the values on D_801F88C4's and D_801F88C8's lists (the second's
   24 bits, wrapping: angles) towards their values' (unk18's) on springs. */
void func_80057180(void) {
    UnkStruct_80057A54 *p;
    UnkStruct_80057A54 *q;
    s32 d;
    s32 e;
    s32 v;

    p = (UnkStruct_80057A54 *)D_801F88C4;
    while (1) {
        if (p == NULL) {
            break;
        }
        p->unk1C = *p->unk18 << 12;
        d = func_80057180_spring(p, p->unk20 - p->unk1C);
        func_80057180_clamp(p, d);
        p->unk20 = p->unk1C + p->unk24;
        p = (UnkStruct_80057A54 *)p->unk0.unk0;
    }
    q = (UnkStruct_80057A54 *)D_801F88C8;
    while (1) {
        if (q == NULL) {
            break;
        }
        q->unk1C = *q->unk18 << 12;
        wrap24(&v, q->unk20 - q->unk1C);
        e = func_80057180_spring_n(q, v, D_801F8540);
        func_80057180_clamp(q, e);
        q->unk20 = (q->unk1C + q->unk24) & 0xFFFFFF;
        q = (UnkStruct_80057A54 *)q->unk0.unk0;
    }
}

/* Empties a queue of images to load. */
void func_800573B0(UnkStruct_80102C30 *q) {
    s32 i;

    func_80057404();
    q->unk68 = 0;
    q->unk64 = 0;
    q->unk0 = 0;
    for (i = 0; i < 8; i++) {
        q->unk4[i].unk0 = NULL;
        q->unk4[i].unk4 = 0;
        q->unk4[i].unk8 = NULL;
    }
}

void func_80057404(void) {
}

/* Unpacks src (size bytes, func_800567E4) and loads it into rect now if
   the GPU is idle, else queues it (unless the queue is full). */
void func_8005740C(UnkStruct_80102C30 *q, u8 *src, s32 size, RECT *rect) {
    func_80057404();
    if (DrawSync(1) == 0) {
        func_800567E4((u8 *) D_801F88EC, src, size);
#ifdef TARGET_PC
        port_le16(D_801F88EC, (uintptr_t) rect->w * rect->h);
#endif
        LoadImage(rect, D_801F88EC);
        return;
    }
    if (q->unk68 != q->unk64 - 1 && (q->unk64 != 0 || q->unk68 != 8)) {
        if (q->unk68 == 8) {
            q->unk68 = 0;
        }
        q->unk4[q->unk68].unk0 = src;
        q->unk4[q->unk68].unk4 = size;
        q->unk4[q->unk68].unk8 = rect;
        q->unk68++;
    }
}

/* Loads the queue's next image. */
void func_8005751C(UnkStruct_80102C30 *q) {
    func_80057404();
    if (q->unk64 != q->unk68) {
        if (q->unk64 == 8) {
            q->unk64 = 0;
        }
        func_800567E4((u8 *) D_801F88EC, q->unk4[q->unk64].unk0, q->unk4[q->unk64].unk4);
#ifdef TARGET_PC
        port_le16(D_801F88EC, (uintptr_t) q->unk4[q->unk64].unk8->w * q->unk4[q->unk64].unk8->h);
#endif
        LoadImage(q->unk4[q->unk64].unk8, D_801F88EC);
        q->unk64++;
    }
}

/* Forgets what every animation in use has loaded. */
void func_800575C0(void) {
    s32 i;

    for (i = 0; i < 0x16; i++) {
        if (D_80102C9C[i].unk4 != 0) {
            func_80057634(&D_80102C9C[i]);
        }
    }
}

/* Forgets what an animation has loaded: its slots hold no frame. */
void func_80057634(UnkStruct_80102C9C *anim) {
    s32 i;

    for (i = 0; i < anim->unk0; i++) {
        anim->unk10[i].unk8 = -1;
    }
}

/* The slot holding an animation's direction dir: loads frame into a free
   one if none does; with none free, the one nearest. */
s32 func_80057680(UnkStruct_80102C9C *anim, s16 dir, s16 frame) {
    s32 nearest = 4;
    s32 i;
    s32 best = 0;
    s32 d;

    for (i = 0; i < anim->unk0; i++) {
        if (anim->unk10[i].unk8 < 0) {
            break;
        }
        if (anim->unk10[i].unk8 == dir) {
            return i;
        }
        d = (anim->unk10[i].unk8 - dir) & 3;
        if (d < nearest) {
            nearest = d;
            best = i;
        }
    }
    if (i < anim->unk0) {
        anim->unk10[i].unk8 = dir;
        anim->unk10[i].unkA = frame;
        if (anim->unk14[dir][frame].unk4 != NULL) {
            func_8005740C(&D_80102C30, anim->unk14[dir][frame].unk4, anim->unk14[dir][frame].unk2,
                          &anim->unk10[i].unk0);
        }
        return i;
    }
    return best;
}

void func_8005779C(UnkStruct_8005779C *n) {
    func_80055930(&n->unk0);
    n->unk8 = 0;
    n->unkC = 0;
    n->unkE = 0;
    n->unk10 = D_801F8538;
}

/* Puts n at the head of D_801F88CC's list, if it has an unk8. */
void func_800577DC(UnkStruct_8005779C *n) {
    if (n->unk8 != 0) {
        if (D_801F88CC != NULL) {
            func_800559D0(D_801F88CC, &n->unk0);
        }
        D_801F88CC = &n->unk0;
    }
}

/* Takes l out of D_801F88CC's list. */
void func_8005782C(UnkStruct_8005779C *p) {
    if (D_801F88CC == &p->unk0) {
        D_801F88CC = p->unk0.unk0;
    }
    func_80055AF8(&p->unk0);
}

void func_80057860(UnkStruct_80057860 *n) {
    func_80055930(&n->unk0);
    n->unk8 = NULL;
    n->unkC = 0;
    n->unk10 = 0;
    n->unk18 = 0;
    n->unk14 = 0;
}

void func_8005789C(UnkStruct_80057860 *n, UnkStruct_80102C9C *anim) {
    func_80057860(n);
    n->unk8 = anim;
}

/* The direction (of 8) that the angle a has from the angle b. */
void func_800578D4(UnkStruct_80057860 *n, s16 a, s16 b) {
    n->unk10 = ((b - a + 0x80) >> 9) & 7;
}

/* Steps to the animation's next frame and loads it (func_80057680). */
void func_800578FC(UnkStruct_80057860 *n) {
    if (++n->unkC >= n->unk8->unk8) {
        n->unkC = 0;
    }
    n->unk18 = n->unk8->unk14[n->unk10][n->unkC].unk0;
    n->unk14 = (s16) func_80057680(n->unk8, n->unk10, n->unkC);
}

/* Puts n at the head of D_801F88D0's list, if it has an animation. */
void func_80057990(UnkStruct_80057860 *n) {
    if (n->unk8 != NULL) {
        if (D_801F88D0 != NULL) {
            func_800559D0(D_801F88D0, &n->unk0);
        }
        D_801F88D0 = &n->unk0;
    }
}

/* Takes l out of D_801F88D0's list. */
void func_800579E0(UnkStruct_80055930 *l) {
    if (D_801F88D0 == l) {
        D_801F88D0 = l->unk0;
    }
    func_80055AF8(l);
}

void func_80057A14(UnkStruct_80057A54 *n, s16 *value) {
    func_80055930(&n->unk0);
    func_80057A54(n, value);
}

void func_80057A54(UnkStruct_80057A54 *n, s16 *value) {
    n->unk18 = value;
    n->unk28 = 0;
    n->unk14 = 0;
    n->unk10 = 0;
    n->unkC = 0;
    n->unk8 = 0;
    n->unk24 = 0;
    n->unk20 = 0;
}

/* Puts l at the head of D_801F88C8's list. */
void func_80057A78(UnkStruct_80057A54 *p) {
    if (D_801F88C8 != NULL) {
        func_800559D0(D_801F88C8, &p->unk0);
    }
    D_801F88C8 = &p->unk0;
}

/* Takes l out of D_801F88C8's list. */
void func_80057AB4(UnkStruct_80057A54 *p) {
    if (D_801F88C8 == &p->unk0) {
        D_801F88C8 = p->unk0.unk0;
    }
    func_80055AF8(&p->unk0);
}

/* Puts l at the head of D_801F88C4's list. */
void func_80057AE8(UnkStruct_80057A54 *p) {
    if (D_801F88C4 != NULL) {
        func_800559D0(D_801F88C4, &p->unk0);
    }
    D_801F88C4 = &p->unk0;
}

/* Takes l out of D_801F88C4's list. */
void func_80057B24(UnkStruct_80057A54 *p) {
    if (D_801F88C4 == &p->unk0) {
        D_801F88C4 = p->unk0.unk0;
    }
    func_80055AF8(&p->unk0);
}

void func_80057B58(UnkStruct_80057B58 *n) {
    func_80055930(&n->unk0);
    n->unk2A = 0;
    n->unk28 = 0;
    n->unk24 = 0;
    n->unk20 = 0;
}

/* Puts l at the head of D_801F88D4's list. */
void func_80057B90(UnkStruct_80055930 *l) {
    if (D_801F88D4 != NULL) {
        func_800559D0(D_801F88D4, l);
    }
    D_801F88D4 = l;
}

/* Takes l out of D_801F88D4's list. */
void func_80057BCC(UnkStruct_80055930 *l) {
    if (D_801F88D4 == l) {
        D_801F88D4 = l->unk0;
    }
    func_80055AF8(l);
}

/* Puts l at the head of D_801F88D8's list. */
void func_80057C00(UnkStruct_80057C00 *p) {
    if (D_801F88D8 != NULL) {
        func_800559D0(D_801F88D8, &p->unk0.unk0);
    }
    D_801F88D8 = &p->unk0.unk0;
}

/* Takes l out of D_801F88D8's list. */
void func_80057C3C(UnkStruct_80057C00 *p) {
    if (D_801F88D8 == &p->unk0.unk0) {
        D_801F88D8 = p->unk0.unk0.unk0;
    }
    func_80055AF8(&p->unk0.unk0);
}

/* Sets axis's rate for its target: the rate backwards below the low limit,
   forwards above the high one, none between (and then the value is the
   target when D_801F8570 says so); the difference is 24 bits, signed. */
void func_80057C70(UnkStruct_80057DE8 *axis, s32 target) {
    s32 d;

    wrap24(&d, target - axis->unk38);
    if (d < axis->unk0.unk0.unk1C) {
        if (axis->unk0.unk0.unk2A == 0) {
            axis->unk0.unk0.unk20 = axis->unk0.unk0.unk10;
        }
        if (axis->unk0.unk0.unk24 > 0) {
            axis->unk0.unk0.unk24 = 0;
        }
    } else if (axis->unk0.unk0.unk18 < d) {
        if (axis->unk0.unk0.unk2A == 0) {
            axis->unk0.unk0.unk20 = axis->unk0.unk0.unkC;
        }
        if (axis->unk0.unk0.unk24 < 0) {
            axis->unk0.unk0.unk24 = 0;
        }
    } else {
        if (axis->unk0.unk0.unk2A == 0) {
            axis->unk0.unk0.unk24 = 0;
            axis->unk0.unk0.unk20 = 0;
        }
        if (D_801F8570 != 0) {
            axis->unk0.unk2C = target;
        }
    }
}

/* Wraps *angle to -0x7FF..0x800, holds it within p's limits (unk30..unk34,
   << 12) when they differ, and wraps it back to 0..0xFFF. */
void func_80057D74(UnkStruct_80057C00 *p, s16 *angle) {
    *angle &= 0xFFF;
    if (*angle > 0x800) {
        *angle -= 0x1000;
    }
    if (p->unk30 != p->unk34) {
        if (*angle < (p->unk30 >> 12)) {
            *angle = p->unk30 >> 12;
        } else if ((p->unk34 >> 12) < *angle) {
            *angle = p->unk34 >> 12;
        }
    }
    *angle &= 0xFFF;
}

/* Puts l at the head of D_801F88DC's list. */
void func_80057DE8(UnkStruct_80057DE8 *p) {
    if (D_801F88DC != NULL) {
        func_800559D0(D_801F88DC, &p->unk0.unk0.unk0);
    }
    D_801F88DC = &p->unk0.unk0.unk0;
}

/* Takes l out of D_801F88DC's list. */
void func_80057E24(UnkStruct_80057DE8 *p) {
    if (D_801F88DC == &p->unk0.unk0.unk0) {
        D_801F88DC = p->unk0.unk0.unk0.unk0;
    }
    func_80055AF8(&p->unk0.unk0.unk0);
}

/* Puts n at the head of D_801F88E0's list, and its unk8 in D_801F88D8's. */
void func_80057E58(UnkStruct_80057E58 *n) {
    if (D_801F88E0 != NULL) {
        func_800559D0(D_801F88E0, &n->unk0);
    }
    D_801F88E0 = &n->unk0;
    func_80057C00(&n->unk8);
}

/* Takes n out of D_801F88E0's list, and its unk8 out of D_801F88D8's. */
void func_80057E9C(UnkStruct_80057E58 *n) {
    if (D_801F88E0 == &n->unk0) {
        D_801F88E0 = n->unk0.unk0;
    }
    func_80055AF8(&n->unk0);
    func_80057C3C(&n->unk8);
}

void func_80057EE4(UnkStruct_80057E58 *p, SVECTOR *pos, s16 a, s16 b, s16 c) {
    p->unk48 = *pos;
    p->unk50 = p->unk48;
    p->unk46 = b;
    p->unk8.unk0.unk20 = 0x100;
    p->unk40 = a;
    p->unk8.unk2C = p->unk48.vy << 12;
    p->unk44 = c;
    p->unk8.unk0.unk24 = -a * trig_sin(p->unk46);
    p->unk8.unk0.unk18 = 0x40000000;
    p->unk8.unk0.unk1C = 0xC0000000;
    p->unk42 = (a * trig_cos(p->unk46)) >> 12;
}

void func_80058004(UnkStruct_80057E58 *p, s32 angle) {
    p->unk46 = angle & 0xFFF;
    p->unk8.unk0.unk24 = -p->unk40 * trig_sin(p->unk46);
}

/* Puts n at the head of D_801F88E4's list, its unk8 and unk34 in
   D_801F88D4's and its unk60 in D_801F88DC's. */
void func_80058058(UnkStruct_80058058 *n) {
    if (D_801F88E4 != NULL) {
        func_800559D0(D_801F88E4, &n->unk0);
    }
    D_801F88E4 = &n->unk0;
    func_80057B90(&n->unk8.unk0);
    func_80057B90(&n->unk34.unk0);
    func_80057DE8(&n->unk60);
}

/* Takes n and its parts out of their lists. */
void func_800580AC(UnkStruct_80058058 *n) {
    if (D_801F88E4 == &n->unk0) {
        D_801F88E4 = n->unk0.unk0;
    }
    func_80055AF8(&n->unk0);
    func_80057BCC(&n->unk8.unk0);
    func_80057BCC(&n->unk34.unk0);
    func_80057E24(&n->unk60);
}

void func_80058104(UnkStruct_80058058 *p, SVECTOR pos) {
    p->unkBC = pos;
    p->unk9C = p->unkBC.vx << 12;
    p->unkA0 = p->unkBC.vz << 12;
}

void func_80058148(UnkStruct_80058058 *n) {
    func_80055930(&n->unk0);
    func_80057B58(&n->unk8);
    func_80057B58(&n->unk34);
    func_80057B58(&n->unk60.unk0.unk0);
    n->unk60.unk0.unk2C = 0;
    n->unk60.unk0.unk34 = 0;
    n->unk60.unk0.unk30 = 0;
}

void func_80058194(UnkStruct_80058058 *p, SVECTOR pos, s32 a, s32 b, s32 c, s32 d) {
    p->unkA4 = a << 12;
    p->unkA8 = b << 12;
    p->unkAC = c << 12;
    p->unkB0 = d << 12;
    func_80058104(p, pos);
    p->unkB4.vx = 0;
    p->unkB4.vy = 0;
    p->unkB4.vz = 0;
    p->unkCC = 1;
}
