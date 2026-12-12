/* FutureTankSR: stubs for LIBGPU (include/psyq/libgpu.h) and the host's
   view of the GPU (port/include/psx_gpu_host.h), for a build without
   port/gpu (P3's library psx_gpu, which replaces this file:
   port/CMakeLists.txt leaves it out when port/gpu exists).  VRAM transfers
   (LoadImage, StoreImage, ClearImage, MoveImage) and the primitives'
   set-up are done, from the documented interface; nothing is drawn
   (DrawOTag and DrawPrim do nothing), so the picture is what the
   transfers put in VRAM. */
#include <string.h>

#include "common.h"
#include "psyq/libgpu.h"
#include "psx_gpu_host.h"
#include "port.h"

static u16 vram[512][1024];
static DISPENV disp;
static DRAWENV draw;
static s32 disp_on;
static void (*drawsync_cb)(void);

void port_gpu_init(void) {
    memset(vram, 0, sizeof(vram));
}

const uint16_t *port_gpu_vram(void) {
    return &vram[0][0];
}

void port_gpu_display(PortGpuDisplay *d) {
    d->x = disp.disp.x;
    d->y = disp.disp.y;
    d->w = disp.disp.w;
    d->h = disp.disp.h;
    d->rgb24 = disp.isrgb24;
    d->enabled = disp_on;
}

s32 ResetGraph(s32 mode) {
    (void) mode;
    return 0;
}

s32 SetGraphDebug(s32 level) {
    (void) level;
    return 0;
}

s32 SetGraphQueue(s32 mode) {
    (void) mode;
    return 0;
}

s32 GetGraphType(void) {
    return 0;
}

s32 GetGraphDebug(void) {
    return 0;
}

u32 DrawSyncCallback(void (*func)(void)) {
    drawsync_cb = func;
    return 0;
}

void SetDispMask(s32 mask) {
    disp_on = mask != 0;
}

/* nothing is ever queued: drawing is done (or, here, not) at once */
s32 DrawSync(s32 mode) {
    (void) mode;
    return 0;
}

/* a rectangle of VRAM, wrapped at its edges as the GPU's transfers are */
#define VRAM_AT(x, y) vram[(y) & 511][(x) & 1023]

s32 ClearImage(RECT *rect, u8 r, u8 g, u8 b) {
    u16 c = (u16) ((r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10));
    s32 x;
    s32 y;

    for (y = 0; y < rect->h; y++) {
        for (x = 0; x < rect->w; x++) {
            VRAM_AT(rect->x + x, rect->y + y) = c;
        }
    }
    return 0;
}

s32 ClearImage2(RECT *rect, u8 r, u8 g, u8 b) {
    return ClearImage(rect, r, g, b);
}

s32 LoadImage(RECT *rect, u32 *p) {
    const u8 *src = (const u8 *) p;
    s32 x;
    s32 y;

    for (y = 0; y < rect->h; y++) {
        for (x = 0; x < rect->w; x++) {
            VRAM_AT(rect->x + x, rect->y + y) = (u16) (src[0] | (src[1] << 8));
            src += 2;
        }
    }
    return 0;
}

s32 StoreImage(RECT *rect, u32 *p) {
    u8 *dst = (u8 *) p;
    s32 x;
    s32 y;

    for (y = 0; y < rect->h; y++) {
        for (x = 0; x < rect->w; x++) {
            u16 c = VRAM_AT(rect->x + x, rect->y + y);

            dst[0] = (u8) c;
            dst[1] = (u8) (c >> 8);
            dst += 2;
        }
    }
    return 0;
}

s32 MoveImage(RECT *rect, s32 x, s32 y) {
    s32 i;
    s32 j;

    for (j = 0; j < rect->h; j++) {
        for (i = 0; i < rect->w; i++) {
            VRAM_AT(x + i, y + j) = VRAM_AT(rect->x + i, rect->y + j);
        }
    }
    return 0;
}

OT_TAG *ClearOTag(OT_TAG *ot, s32 n) {
    s32 i;

    for (i = 0; i < n - 1; i++) {
        ot[i].addr = &ot[i + 1];
        ot[i].len = 0;
    }
    ot[n - 1].addr = NULL;
    ot[n - 1].len = 0;
    return ot;
}

/* each entry linked to the one before it, the first the end */
OT_TAG *ClearOTagR(OT_TAG *ot, s32 n) {
    s32 i;

    for (i = n - 1; i > 0; i--) {
        ot[i].addr = &ot[i - 1];
        ot[i].len = 0;
    }
    ot[0].addr = NULL;
    ot[0].len = 0;
    return ot;
}

void DrawPrim(void *p) {
    (void) p;
    PORT_STUB();
}

void DrawOTag(OT_TAG *p) {
    (void) p;
    PORT_STUB();
    if (drawsync_cb != NULL) {
        drawsync_cb();
    }
}

void DrawOTagEnv(OT_TAG *p, DRAWENV *env) {
    PutDrawEnv(env);
    DrawOTag(p);
}

DRAWENV *PutDrawEnv(DRAWENV *env) {
    draw = *env;
    if (env->isbg) {
        ClearImage(&env->clip, env->r0, env->g0, env->b0);
    }
    return env;
}

DRAWENV *GetDrawEnv(DRAWENV *env) {
    *env = draw;
    return env;
}

DISPENV *PutDispEnv(DISPENV *env) {
    disp = *env;
    return env;
}

DISPENV *GetDispEnv(DISPENV *env) {
    *env = disp;
    return env;
}

u16 GetTPage(s32 tp, s32 abr, s32 x, s32 y) {
    return (u16) (((tp & 3) << 7) | ((abr & 3) << 5) | ((y & 0x100) >> 4) | ((x & 0x3FF) >> 6) | ((y & 0x200) << 2));
}

u16 GetClut(s32 x, s32 y) {
    return (u16) ((y << 6) | ((x >> 4) & 0x3F));
}

u16 LoadTPage(u32 *pix, s32 tp, s32 abr, s32 x, s32 y, s32 w, s32 h) {
    RECT r;

    r.x = (s16) x;
    r.y = (s16) y;
    r.w = (s16) (tp == 0 ? w / 4 : tp == 1 ? w / 2 : w);
    r.h = (s16) h;
    LoadImage(&r, pix);
    return GetTPage(tp, abr, x, y);
}

u16 LoadClut(u32 *clut, s32 x, s32 y) {
    RECT r;

    r.x = (s16) x;
    r.y = (s16) y;
    r.w = 256;
    r.h = 1;
    LoadImage(&r, clut);
    return GetClut(x, y);
}

u16 LoadClut2(u32 *clut, s32 x, s32 y) {
    RECT r;

    r.x = (s16) x;
    r.y = (s16) y;
    r.w = 16;
    r.h = 1;
    LoadImage(&r, clut);
    return GetClut(x, y);
}

DRAWENV *SetDefDrawEnv(DRAWENV *env, s32 x, s32 y, s32 w, s32 h) {
    memset(env, 0, sizeof(*env));
    env->clip.x = (s16) x;
    env->clip.y = (s16) y;
    env->clip.w = (s16) w;
    env->clip.h = (s16) h;
    env->ofs[0] = (s16) x;
    env->ofs[1] = (s16) y;
    env->tpage = 10;
    env->dtd = 1;
    env->dfe = 1;
    return env;
}

DISPENV *SetDefDispEnv(DISPENV *env, s32 x, s32 y, s32 w, s32 h) {
    memset(env, 0, sizeof(*env));
    env->disp.x = (s16) x;
    env->disp.y = (s16) y;
    env->disp.w = (s16) w;
    env->disp.h = (s16) h;
    return env;
}

void SetDrawEnv(DR_ENV *dr_env, DRAWENV *env) {
    (void) env;
    setlen(dr_env, 0);
    PORT_STUB();
}

void AddPrim(OT_TAG *ot, void *p) {
    addPrim(ot, p);
}

void AddPrims(OT_TAG *ot, void *p0, void *p1) {
    setaddr(p1, getaddr(ot));
    setaddr(ot, p0);
}

void CatPrim(void *p0, void *p1) {
    setaddr(p0, p1);
}

void TermPrim(void *p) {
    setaddr(p, NULL);
}

void *NextPrim(void *p) {
    return nextPrim(p);
}

s32 IsEndPrim(void *p) {
    return isendprim(p);
}

void SetSemiTrans(void *p, s32 abe) {
    if (abe) {
        ((P_TAG *) p)->code |= 2;
    } else {
        ((P_TAG *) p)->code &= ~2;
    }
}

void SetShadeTex(void *p, s32 tge) {
    if (tge) {
        ((P_TAG *) p)->code |= 1;
    } else {
        ((P_TAG *) p)->code &= ~1;
    }
}

/* a primitive's length in words after its tag, and its GPU command */
#define SET_PRIM(type, name, l, c) \
    void name(type *p) { \
        setlen(p, l); \
        setcode(p, c); \
    }
SET_PRIM(POLY_F3, SetPolyF3, 4, 0x20)
SET_PRIM(POLY_FT3, SetPolyFT3, 7, 0x24)
SET_PRIM(POLY_G3, SetPolyG3, 6, 0x30)
SET_PRIM(POLY_GT3, SetPolyGT3, 9, 0x34)
SET_PRIM(POLY_F4, SetPolyF4, 5, 0x28)
SET_PRIM(POLY_FT4, SetPolyFT4, 9, 0x2C)
SET_PRIM(POLY_G4, SetPolyG4, 8, 0x38)
SET_PRIM(POLY_GT4, SetPolyGT4, 12, 0x3C)
SET_PRIM(SPRT_8, SetSprt8, 3, 0x74)
SET_PRIM(SPRT_16, SetSprt16, 3, 0x7C)
SET_PRIM(SPRT, SetSprt, 4, 0x64)
SET_PRIM(TILE_1, SetTile1, 2, 0x68)
SET_PRIM(TILE_8, SetTile8, 2, 0x70)
SET_PRIM(TILE_16, SetTile16, 2, 0x78)
SET_PRIM(TILE, SetTile, 3, 0x60)
SET_PRIM(LINE_F2, SetLineF2, 3, 0x40)
SET_PRIM(LINE_G2, SetLineG2, 4, 0x50)

void SetLineF3(LINE_F3 *p) {
    setlen(p, 5);
    setcode(p, 0x48);
    p->pad = 0x55555555;
}

void SetLineF4(LINE_F4 *p) {
    setlen(p, 6);
    setcode(p, 0x4C);
    p->pad = 0x55555555;
}

void SetDrawTPage(DR_TPAGE *p, s32 dfe, s32 dtd, s32 tpage) {
    setlen(p, 1);
    p->code[0] = 0xE1000000u | (dtd ? 0x200 : 0) | (dfe ? 0x400 : 0) | (tpage & 0x9FF);
}

void SetDrawMove(DR_MOVE *p, RECT *rect, s32 x, s32 y) {
    (void) p;
    (void) rect;
    (void) x;
    (void) y;
    PORT_STUB();
}

void SetDrawLoad(DR_LOAD *p, RECT *rect) {
    (void) p;
    (void) rect;
    PORT_STUB();
}

void SetDrawMode(DR_MODE *p, s32 dfe, s32 dtd, s32 tpage, RECT *tw) {
    (void) tw;
    setlen(p, 2);
    p->code[0] = 0xE1000000u | (dtd ? 0x200 : 0) | (dfe ? 0x400 : 0) | (tpage & 0x9FF);
    p->code[1] = 0xE2000000u;
}

void SetDrawArea(DR_AREA *p, RECT *r) {
    (void) p;
    (void) r;
    PORT_STUB();
}

void SetDrawOffset(DR_OFFSET *p, u16 *ofs) {
    (void) p;
    (void) ofs;
    PORT_STUB();
}

s32 MargePrim(void *p0, void *p1) {
    (void) p0;
    (void) p1;
    PORT_STUB();
    return -1;
}

/* ---- TIM images ---- */
static u32 *tim_at;

s32 OpenTIM(u32 *addr) {
    tim_at = addr;
    return 0;
}

/* the TIM's header word, its flags (bit 3: a CLUT), then a block for the
   CLUT and one for the pixels: the block's length in bytes, x, y, w, h,
   the data */
TIM_IMAGE *ReadTIM(TIM_IMAGE *timimg) {
    u32 *p = tim_at;

    if (p == NULL || (p[0] & 0xFF) != 0x10) {
        return NULL;
    }
    timimg->mode = p[1];
    p += 2;
    if (timimg->mode & 8) {
        timimg->crect = (RECT *) (p + 1);
        timimg->caddr = p + 3;
        p += p[0] / 4;
    } else {
        timimg->crect = NULL;
        timimg->caddr = NULL;
    }
    timimg->prect = (RECT *) (p + 1);
    timimg->paddr = p + 3;
    p += p[0] / 4;
    tim_at = p;
    return timimg;
}
