/* FutureTankSR: --hd-hud's side in the host (docs/PORT.md, "The HUD's line
 * art").  Which of the primitives libgpu sends are the HUD's, read from the
 * game's own tables; port/gpu/gl_hud.c and gpu_gl.c's aa_shape draw them
 * as vectors.
 *
 * The HUD's art is images of the level (game/level.h's D_800D8DE8): the
 * radar's shields' quad, frame (the compass's N, E, S, W and their marks:
 * mission1's image 303, 64x64 texels of tpage (960, 0)), arrow and ring
 * (unkBE..unkC4, 34B68's func_80054820), the sight in the middle of the screen (unkC6,
 * func_80053DE0), the lock-on box (unkC8, func_80053B2C), the weapons'
 * and the tank's outlines (unkDA's, func_80052024) and the radar's arrows
 * (unk146's, func_800524CC).  The game draws each as one POLY_FT4 or
 * POLY_GT4 whose clut, tpage and four u, v are the image's own (D_801F85A4
 * [i]: unk0[0..2], unk20, unk24[]), however its corners are turned on the
 * screen; so a quad whose texture is exactly one of those is that image,
 * and its hint (a static table's, one per image) names its texels.  The
 * map's picture under the radar (unkBC, sampled turned) and the font's
 * image (--hd-text's) aren't in the list.  The flat polygons and lines
 * among the primitives the HUD's code takes from the pools (wide.c's
 * ranges: the gauges, the radar's box, marks and dots) get the shape hint.
 * Nothing in src/ changes; the game's variables are only read.
 */
#include <stddef.h>

#include "common.h"
#include "game/globals.h"
#include "game/level.h"
#include "28D28.h"
#include "psyq/libgpu.h"

#include "hdhud.h"
#include "gpu_gl.h"

int hdhud_on = -1;

#define MAX_IMAGES 4096
static PsxGlHud images[MAX_IMAGES];
static const PsxGlHud shape = {{PSXGL_HUD_MAGIC, NULL}, PSXGL_HUD_SHAPE, 0, 0, 0, 0};

/* the image's hint if the quad (its clut, tpage, u, v) shows image i whole */
static const void *match(int i, uint16_t clut, uint16_t tpage, const uint8_t *uv) {
    const UnkStruct_801F85A4 *img;

    if (i < 0 || i >= D_801F85B0 || i >= MAX_IMAGES)
        return NULL;
    img = &D_801F85A4[i];
    if (img->unk20 != tpage || (clut != img->unk0[0] && clut != img->unk0[1] && clut != img->unk0[2]))
        return NULL;
    for (int k = 0; k < 8; k++)
        if (uv[k] != img->unk24[k])
            return NULL;
    /* its texels: the corners' range (the last column and row are the
       image's when its size says so) */
    int u0 = uv[0], u1 = uv[0], v0 = uv[1], v1 = uv[1];
    for (int k = 2; k < 8; k += 2) {
        if (uv[k] < u0) u0 = uv[k];
        if (uv[k] > u1) u1 = uv[k];
        if (uv[k + 1] < v0) v0 = uv[k + 1];
        if (uv[k + 1] > v1) v1 = uv[k + 1];
    }
    int tw = u1 - u0 < img->unk2C ? u1 - u0 + 1 : u1 - u0, th = v1 - v0 < img->unk32 ? v1 - v0 + 1 : v1 - v0;
    if (tw < 1 || th < 1)
        return NULL;
    PsxGlHud *h = &images[i];
    h->h.magic = PSXGL_HUD_MAGIC;
    h->kind = PSXGL_HUD_IMAGE;
    h->u0 = (uint8_t)u0, h->v0 = (uint8_t)v0;
    h->tw = (uint16_t)tw, h->th = (uint16_t)th;
    return h;
}

const void *hdhud_hint(const void *prim, int in_hud) {
    const P_TAG *t = prim;
    int code = t->code;
    uint16_t clut, tpage;
    uint8_t uv[8];
    const void *h;

    if (in_hud && ((code >= 0x20 && code < 0x40 && !(code & 0x04)) || (code >= 0x40 && code < 0x60)))
        return &shape;
    if ((code & 0xFC) == 0x2C && t->len == 9) {
        const POLY_FT4 *p = prim;
        clut = p->clut, tpage = p->tpage;
        uv[0] = p->u0, uv[1] = p->v0, uv[2] = p->u1, uv[3] = p->v1;
        uv[4] = p->u2, uv[5] = p->v2, uv[6] = p->u3, uv[7] = p->v3;
    } else if ((code & 0xFC) == 0x3C && t->len == 12) {
        const POLY_GT4 *p = prim;
        clut = p->clut, tpage = p->tpage;
        uv[0] = p->u0, uv[1] = p->v0, uv[2] = p->u1, uv[3] = p->v1;
        uv[4] = p->u2, uv[5] = p->v2, uv[6] = p->u3, uv[7] = p->v3;
    } else {
        return NULL;
    }
    if (D_801F85A4 == NULL)
        return NULL;
    const UnkStruct_800D8DE8 *l = &D_800D8DE8;
    const int16_t one[6] = {l->unkBE, l->unkC0, l->unkC2, l->unkC4, l->unkC6, l->unkC8};
    for (int i = 0; i < 6; i++)
        if ((h = match(one[i], clut, tpage, uv)) != NULL)
            return h;
    for (int i = 0; i < 8; i++)
        if ((h = match(l->unk146[i], clut, tpage, uv)) != NULL)
            return h;
    for (int i = 0; i < 18; i++)
        for (int j = 0; j < 3; j++)
            if ((h = match(l->unkDA[i][j], clut, tpage, uv)) != NULL)
                return h;
    return NULL;
}
