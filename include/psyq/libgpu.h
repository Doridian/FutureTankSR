/* Psy-Q's graphics library (LIBGPU), as the game uses it: our own
   declarations, from the library's documented interface.  The primitives
   are the GPU's packets: a tag word (the next primitive's address, 24
   bits, and this one's length in words, 8 bits), then the command words. */
#ifndef PSYQ_LIBGPU_H
#define PSYQ_LIBGPU_H

#include "common.h"

typedef struct RECT {
    s16 x, y;
    s16 w, h;
} RECT;

/* An ordering table's entry, and every primitive's first word: the next
   primitive's address and the primitive's length in words.

   TARGET_PC (the port, port/gpu/README.md): a host pointer can't fit 24
   bits, so the tag is two host words, the next primitive's address (NULL
   ends a list, where the PlayStation has 0xFFFFFF) and the length; the
   primitive's GPU words follow the tag as they do on the PlayStation, so
   its fields keep their order and libgpu's DrawOTag sends the `len` words
   after the tag. */
#ifdef TARGET_PC
#include <stdint.h>
typedef struct OTTag {
    void *addr;
    uintptr_t len;
} OTTag;
#else
typedef u32 OTTag;
#endif

/* a primitive's tag, then its first colour and its GPU code */
#ifdef TARGET_PC
typedef struct P_TAG {
    void *addr;
    uintptr_t len;
    u8 r0, g0, b0, code;
} P_TAG;
#else
typedef struct P_TAG {
    u32 addr : 24;
    u32 len : 8;
    u8 r0, g0, b0, code;
} P_TAG;
#endif

typedef struct DR_ENV {
    OTTag tag;
    u32 code[15];
} DR_ENV;

typedef struct DRAWENV {
    RECT clip;
    s16 ofs[2];
    RECT tw;
    u16 tpage;
    u8 dtd;
    u8 dfe;
    u8 isbg;
    u8 r0, g0, b0;
    DR_ENV dr_env;
} DRAWENV;

typedef struct DISPENV {
    RECT disp;
    RECT screen;
    u8 isinter;
    u8 isrgb24;
    u8 pad0, pad1;
} DISPENV;

typedef struct POLY_F3 {
    OTTag tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 x1, y1;
    s16 x2, y2;
} POLY_F3;

typedef struct POLY_F4 {
    OTTag tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 x1, y1;
    s16 x2, y2;
    s16 x3, y3;
} POLY_F4;

typedef struct POLY_FT3 {
    OTTag tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1;
} POLY_FT3;

typedef struct POLY_FT4 {
    OTTag tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad2;
} POLY_FT4;

typedef struct POLY_G3 {
    OTTag tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 r1, g1, b1, pad1;
    s16 x1, y1;
    u8 r2, g2, b2, pad2;
    s16 x2, y2;
} POLY_G3;

typedef struct POLY_G4 {
    OTTag tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 r1, g1, b1, pad1;
    s16 x1, y1;
    u8 r2, g2, b2, pad2;
    s16 x2, y2;
    u8 r3, g3, b3, pad3;
    s16 x3, y3;
} POLY_G4;

typedef struct POLY_GT3 {
    OTTag tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    u8 r1, g1, b1, p1;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    u8 r2, g2, b2, p2;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad2;
} POLY_GT3;

typedef struct POLY_GT4 {
    OTTag tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    u8 r1, g1, b1, p1;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    u8 r2, g2, b2, p2;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad2;
    u8 r3, g3, b3, p3;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad3;
} POLY_GT4;

typedef struct LINE_F2 {
    OTTag tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 x1, y1;
} LINE_F2;

typedef struct LINE_G2 {
    OTTag tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 r1, g1, b1, p1;
    s16 x1, y1;
} LINE_G2;

typedef struct LINE_F3 {
    OTTag tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 x1, y1;
    s16 x2, y2;
    u32 pad;
} LINE_F3;

typedef struct LINE_F4 {
    OTTag tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 x1, y1;
    s16 x2, y2;
    s16 x3, y3;
    u32 pad;
} LINE_F4;

typedef struct SPRT {
    OTTag tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 w, h;
} SPRT;

typedef struct SPRT_16 {
    OTTag tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
} SPRT_16;

typedef SPRT_16 SPRT_8;

typedef struct TILE {
    OTTag tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 w, h;
} TILE;

typedef struct TILE_16 {
    OTTag tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
} TILE_16;

typedef TILE_16 TILE_8;
typedef TILE_16 TILE_1;

typedef struct DR_MODE {
    OTTag tag;
    u32 code[2];
} DR_MODE;

typedef struct DR_TPAGE {
    OTTag tag;
    u32 code[1];
} DR_TPAGE;

typedef struct DR_AREA {
    OTTag tag;
    u32 code[2];
} DR_AREA;

typedef struct DR_OFFSET {
    OTTag tag;
    u32 code[2];
} DR_OFFSET;

typedef struct DR_MOVE {
    OTTag tag;
    u32 code[5];
} DR_MOVE;

typedef struct DR_LOAD {
    OTTag tag;
    u32 code[3];
    u32 p[13];
} DR_LOAD;

/* a TIM image, as OpenTIM()/ReadTIM() describe it */
typedef struct TIM_IMAGE {
    u32 mode;
    RECT *crect;
    u32 *caddr;
    RECT *prect;
    u32 *paddr;
} TIM_IMAGE;

s32 SetVideoMode(s32 mode);
s32 GetVideoMode(void);
s32 ResetGraph(s32 mode);
s32 SetGraphDebug(s32 level);
s32 SetGraphQueue(s32 mode);
s32 GetGraphType(void);
s32 GetGraphDebug(void);
u32 DrawSyncCallback(void (*func)(void));
void SetDispMask(s32 mask);
s32 DrawSync(s32 mode);
s32 ClearImage(RECT *rect, u8 r, u8 g, u8 b);
s32 ClearImage2(RECT *rect, u8 r, u8 g, u8 b);
s32 LoadImage(RECT *rect, u32 *p);
s32 StoreImage(RECT *rect, u32 *p);
s32 MoveImage(RECT *rect, s32 x, s32 y);
OTTag *ClearOTag(OTTag *ot, s32 n);
OTTag *ClearOTagR(OTTag *ot, s32 n);
void DrawPrim(void *p);
void DrawOTag(OTTag *p);
DRAWENV *PutDrawEnv(DRAWENV *env);
void DrawOTagEnv(OTTag *p, DRAWENV *env);
DRAWENV *GetDrawEnv(DRAWENV *env);
DISPENV *PutDispEnv(DISPENV *env);
DISPENV *GetDispEnv(DISPENV *env);
u16 LoadTPage(u32 *pix, s32 tp, s32 abr, s32 x, s32 y, s32 w, s32 h);
u16 LoadClut(u32 *clut, s32 x, s32 y);
u16 LoadClut2(u32 *clut, s32 x, s32 y);
DRAWENV *SetDefDrawEnv(DRAWENV *env, s32 x, s32 y, s32 w, s32 h);
DISPENV *SetDefDispEnv(DISPENV *env, s32 x, s32 y, s32 w, s32 h);
u16 GetTPage(s32 tp, s32 abr, s32 x, s32 y);
u16 GetClut(s32 x, s32 y);
void *NextPrim(void *p);
s32 IsEndPrim(void *p);
void AddPrim(void *ot, void *p);
void AddPrims(void *ot, void *p0, void *p1);
void CatPrim(void *p0, void *p1);
void TermPrim(void *p);
void SetSemiTrans(void *p, s32 abe);
void SetShadeTex(void *p, s32 tge);
void SetPolyF3(POLY_F3 *p);
void SetPolyFT3(POLY_FT3 *p);
void SetPolyG3(POLY_G3 *p);
void SetPolyGT3(POLY_GT3 *p);
void SetPolyF4(POLY_F4 *p);
void SetPolyFT4(POLY_FT4 *p);
void SetPolyG4(POLY_G4 *p);
void SetPolyGT4(POLY_GT4 *p);
void SetSprt8(SPRT_8 *p);
void SetSprt16(SPRT_16 *p);
void SetSprt(SPRT *p);
void SetTile1(TILE_1 *p);
void SetTile8(TILE_8 *p);
void SetTile16(TILE_16 *p);
void SetTile(TILE *p);
void SetLineF2(LINE_F2 *p);
void SetLineG2(LINE_G2 *p);
void SetLineF3(LINE_F3 *p);
void SetLineF4(LINE_F4 *p);
void SetDrawTPage(DR_TPAGE *p, s32 dfe, s32 dtd, s32 tpage);
void SetDrawMove(DR_MOVE *p, RECT *rect, s32 x, s32 y);
void SetDrawLoad(DR_LOAD *p, RECT *rect);
void SetDrawMode(DR_MODE *p, s32 dfe, s32 dtd, s32 tpage, RECT *tw);
void SetDrawArea(DR_AREA *p, RECT *r);
void SetDrawOffset(DR_OFFSET *p, u16 *ofs);
s32 MargePrim(void *p0, void *p1);
s32 OpenTIM(u32 *addr);
TIM_IMAGE *ReadTIM(TIM_IMAGE *timimg);

/* The documented primitive macros.  addPrim links p in at the head of the
   ordering table entry ot (the library's AddPrim() as a macro). */
#ifdef TARGET_PC
/* through OTTag: an ordering table's entries are no more than that */
#define setaddr(p, _addr) (((OTTag *) (p))->addr = (void *) (_addr))
#define getaddr(p) (((OTTag *) (p))->addr)
#define nextPrim(p) (((OTTag *) (p))->addr)
#define isendprim(p) (((OTTag *) (p))->addr == NULL)
#define getlen(p) (u8) (((OTTag *) (p))->len)
#else
#define setaddr(p, _addr) (((P_TAG *) (p))->addr = (u32) (_addr))
#define getaddr(p) (u32) (((P_TAG *) (p))->addr)
#define nextPrim(p) (void *) ((*(u32 *) (p) & 0x00FFFFFF) | 0x80000000)
#define isendprim(p) ((*(u32 *) (p) & 0x00FFFFFF) == 0x00FFFFFF)
#define getlen(p) (u8) (((P_TAG *) (p))->len)
#endif
#define getcode(p) (u8) (((P_TAG *) (p))->code)
#define addPrim(ot, p) setaddr(p, getaddr(ot)), setaddr(ot, p)
#define setRGB0(p, r, g, b) ((p)->r0 = (r), (p)->g0 = (g), (p)->b0 = (b))
#define setRGB1(p, r, g, b) ((p)->r1 = (r), (p)->g1 = (g), (p)->b1 = (b))
#define setRGB2(p, r, g, b) ((p)->r2 = (r), (p)->g2 = (g), (p)->b2 = (b))
#define setRGB3(p, r, g, b) ((p)->r3 = (r), (p)->g3 = (g), (p)->b3 = (b))
#define setXY4(p, _x0, _y0, _x1, _y1, _x2, _y2, _x3, _y3) \
    ((p)->x0 = (_x0), (p)->y0 = (_y0), (p)->x1 = (_x1), (p)->y1 = (_y1), \
     (p)->x2 = (_x2), (p)->y2 = (_y2), (p)->x3 = (_x3), (p)->y3 = (_y3))
#define setXYWH(p, _x0, _y0, _w, _h) \
    setXY4(p, _x0, _y0, (_x0) + (_w), _y0, _x0, (_y0) + (_h), (_x0) + (_w), (_y0) + (_h))

/* A rectangle filled with one colour, ignoring the drawing area (GPU
   command 0x02). */
typedef struct BLK_FILL {
    OTTag tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 w, h;
} BLK_FILL;

void SetDrawEnv(DR_ENV *dr_env, DRAWENV *env);

#ifdef TARGET_PC
#define setlen(p, _len) (((OTTag *) (p))->len = (u8) (_len))
#else
#define setlen(p, _len) (((P_TAG *) (p))->len = (u8) (_len))
#endif
#define setcode(p, _code) ((p)->code = (_code))
#define setBlockFill(p) setlen(p, 3), setcode(p, 0x02)

#endif /* PSYQ_LIBGPU_H */
