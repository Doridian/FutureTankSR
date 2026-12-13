/* FutureTankSR: resource packs' textures by content, for any renderer
 * (docs/PORT.md "Resource packs"; gl_pack.c draws them in the GL renderer,
 * gpu_soft.c in the software renderer through PsxSoftPack).  Nothing here
 * depends on GL.
 *
 * Every upload into VRAM is a record: its rectangle and a hash of its
 * halfwords (FNV-1a 64, row by row, seeded with its size), kept until VRAM
 * under it changes (a part changed is a box of the record's, up to
 * PSXPACK_REC_DIRTY of them).  A textured polygon whose texels lie in one
 * record, outside its changed boxes, samples that record's image, through
 * its CLUT (hashed too), so a texture is named by the record's hash, its
 * depth and its CLUT's hash ("t4-<texels>-<clut>", then "t4-<texels>",
 * "t15-<texels>"), whatever VRAM address the level put it at.  The host's
 * replacement for a name (PsxPackHost's find) is an entry: its picture at
 * k pixels a texel, premultiplied, and, for an any-CLUT one, its reference
 * image and the gain that maps it to the colours a CLUT gives the texels
 * (the fog's, the lighting's: psxpack_find's slot).  --dump-textures keeps
 * every texture seen, for the host's dump().
 */
#ifndef PORT_GPU_TEXPACK_H
#define PORT_GPU_TEXPACK_H

#include <stdint.h>

#include "gpu.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct PsxPackHost {
    void *ctx;
    /* the replacement named `name` for a texture w x h texels: straight
       RGBA8, (w k) x (h k) (*k, whole, >= 1), rows top first; NULL if none.
       It must stay valid while the pack exists. */
    const uint8_t *(*find)(void *ctx, const char *name, int w, int h, int *k);
    /* --dump-textures: the texture named `name`, w x h straight RGBA8 (the
       texels the game's polygons sampled, the rest transparent) */
    void (*dump)(void *ctx, const char *name, int w, int h, const uint8_t *rgba);
    /* an any-CLUT replacement's reference image (`name` t4-<texels> or
       t8-<texels>): the texture as the replacement was painted against,
       straight RGBA8, w x h (the original's size), NULL if the pack has
       none; the replacement is then drawn relative to the colours the
       polygon's CLUT gives its texels (the fog's, the lighting's, an
       animation's steps).  It must stay valid while the pack exists. */
    const uint8_t *(*find_ref)(void *ctx, const char *name, int w, int h);
} PsxPackHost;

#define PSXPACK_NAME_LEN 48

/* a replacement (or a reference image) */
typedef struct PsxPackEnt {
    char name[PSXPACK_NAME_LEN];
    int w, h, k;                   /* texels, and the pixels a texel (after any shrinking) */
    uint8_t *px;                   /* premultiplied RGBA8, (w k) x (h k) */
    uint32_t *sat;                 /* (w + 1) x (h + 1): the texels with a pixel part-transparent (alpha
                                      neither 0 nor 255), summed */
    int refent;                    /* an any-CLUT replacement's reference image: its entry (k 1), or -1 */
    const uint8_t *refpx;          /* the image, straight RGBA8, w x h (the host's) */
    int avg;                       /* its texels' averages (k 1: psxpack_avg), or -1 not made yet */
    /* the GL renderer's: its place in the atlas */
    int placed, layer, ax, ay;
} PsxPackEnt;

/* a record seen at a depth through a CLUT: its replacement and how it is drawn */
typedef struct PsxPackSlot {
    uint64_t key;                  /* 0: free */
    int ent;                       /* -1: no replacement */
    uint8_t stp;                   /* 0 the texel's bit, 1 all set, 2 all clear */
    uint8_t rel;                   /* an any-CLUT replacement under another CLUT than its reference's */
    float gain;                    /* rel: cur + gain (hd - ref) */
    uint16_t rel_row;              /* the GL renderer's row for the relation + 1 (0: none yet) */
    uint8_t rel_scale1;            /* (the row's entry is the averages': scale 1) */
} PsxPackSlot;

/* a polygon's replacement (psxpack_find) */
typedef struct PsxPackHit {
    PsxPackSlot *slot;             /* slot->ent >= 0 */
    int ox, oy;                    /* the record's texel at the texture page's (0, 0) */
    int d;                         /* depth: 0 4-bit, 1 8-bit, 2 15-bit */
} PsxPackHit;

typedef struct PsxPack PsxPack;

PsxPack *psxpack_new(void);
void psxpack_free(PsxPack *k);
/* replace: look up the host's replacements; dump: record what is
   sampled; vram: VRAM as it is now (1024 x 512 halfwords); max_px: the
   largest picture side an entry may have (larger ones are shrunk) */
void psxpack_set(PsxPack *k, const PsxPackHost *host, int replace, int dump, const uint16_t *vram, int max_px);
int psxpack_on(const PsxPack *k);
int psxpack_replacing(const PsxPack *k);
int psxpack_dumping(const PsxPack *k);

/* VRAM's x, y, w, h (wrapping) written by an upload of data (disp: the
   display as it is, for --dump-textures' pictures); a t15 replacement for
   it (an upload of 16x16 or more) into *ent (else -1) */
void psxpack_upload(PsxPack *k, int x, int y, int w, int h, const uint16_t *data, const PsxDisplay *disp, int *ent);
/* written otherwise (a fill, a copy's destination) */
void psxpack_vram(PsxPack *k, int x, int y, int w, int h);
/* drawn into by a primitive (inside VRAM, inclusive) */
void psxpack_drawn(PsxPack *k, int x0, int y0, int x1, int y1);

/* the polygon whose state is st, its texels u umin..umax, v vmin..vmax of
   its texture page: dumped (--dump-textures), and its replacement into hit
   (1) or none (0); a polygon no record names counted in unnamed[5] (by
   cause, --dump-textures: PsxGlStats' pack_unnamed) */
int psxpack_find(PsxPack *k, const PsxDrawState *st, int umin, int umax, int vmin, int vmax, PsxPackHit *hit,
                 uint64_t *unnamed);

PsxPackEnt *psxpack_ent(PsxPack *k, int i);
/* entry i's texels' averages (each k x k box of its pixels, premultiplied:
   the replacement at one pixel a texel, scale 1's): their entry, or -1 */
int psxpack_avg(PsxPack *k, int i);
/* every slot's relation row forgotten (the GL renderer's rows reused) */
void psxpack_rel_rows_reset(PsxPack *k);
/* replacements loaded (not reference images) */
uint64_t psxpack_loaded(const PsxPack *k);

/* every texture seen so far (with new texels since the last call) to the
   host's dump() */
void psxpack_dump(PsxPack *k);

/* the software renderer's hooks for k (gpu_soft.h's PsxSoftPack): its
   polygons drawn from the texels' averages (psxpack_avg) as the GL
   renderer draws them at scale 1, an upload's t15 replacement written over
   it into the software renderer's VRAM */
struct PsxSoftPack;
const struct PsxSoftPack *psxpack_soft(PsxPack *k);
/* the software renderer's: polygons no record names, by cause
   (psxpack_find's unnamed), and uploads drawn from a replacement */
const uint64_t *psxpack_soft_unnamed(const PsxPack *k);
uint64_t psxpack_soft_uploads(const PsxPack *k);

#ifdef __cplusplus
}
#endif

#endif /* PORT_GPU_TEXPACK_H */
