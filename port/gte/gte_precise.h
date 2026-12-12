/* The GTE's precise path for rendering, beside the bit-exact one
   (port/gte/README.md, "The precise path").

   The game's GTE (gte_macros.c, libgte.c) stays bit-exact: what RTPS and
   RTPT give is what the game keeps and its simulation uses.  Beside it,
   each RTPS/RTPT also tells observers what it projected, its inputs (the
   vectors; the matrices and offsets are the GTE's registers, which the
   commands don't change) and each vertex's projection in floating point:
   the screen position before the integer cut, and the depth.  And each
   store of a screen position (gte_stsxy*, RotAverageNclip's) tells
   observers the address it was stored at and which projection it is.

   Nothing here changes the GTE or what the game sees: with no observer the
   hooks return at once.  The port's host uses it for sub-pixel vertices
   (port/host/precise.c); the interpolation can use the same calls for the
   GTE's inputs. */
#ifndef PORT_GTE_PRECISE_H
#define PORT_GTE_PRECISE_H

#include <stdint.h>

#include "gte.h"

#ifdef __cplusplus
extern "C" {
#endif

/* one vertex's projection */
typedef struct PsxGteProj {
    float sx, sy;      /* the screen position before the integer cut (OFX/OFY included):
                          SX is floor(sx) but for the divider's rounding */
    float z;           /* the depth (MAC3 before the shift, / 4096): what SZ3 is the floor of */
    int16_t isx, isy;  /* the GTE's own SX, SY */
    uint8_t ok;        /* 1: no saturation, clamp or divide overflow for this vertex, and
                          sx, sy within a pixel of SX, SY; 0: use the integer one */
} PsxGteProj;

/* one RTPS (n 1) or RTPT (n 3), after the command */
typedef struct PsxGteRtp {
    const PsxGte *gte;   /* the registers after it (rotation, translation, H, OFX, OFY unchanged by it) */
    int n;
    int16_t v[3][3];     /* the vectors projected (V0, or V0-V2) */
    PsxGteProj p[3];
} PsxGteRtp;

typedef void (*PsxGteRtpObserver)(const PsxGteRtp *r, void *ctx);
/* a screen position stored at addr (two halfwords, x first), and the
   projection it is (NULL when it is none the precise path knows: an SXY
   register written by other means) */
typedef void (*PsxGteStoreObserver)(const void *addr, const PsxGteProj *p, void *ctx);

/* adds an observer (up to 4 of each); 0 when there is no room */
int psx_gte_observe_rtp(PsxGteRtpObserver fn, void *ctx);
int psx_gte_observe_store(PsxGteStoreObserver fn, void *ctx);

/* the hooks, called by the port's GTE users only (gte_macros.c, libgte.c) */
extern int psx_gte_precise_on;   /* any observer: the hooks below have work */
void psx_gte_precise_rtp_(const PsxGte *g, int n);
void psx_gte_precise_store_(const PsxGte *g, const void *addr, unsigned reg);
/* after a command g ran: n 1 RTPS, 3 RTPT */
static inline void psx_gte_precise_rtp(const PsxGte *g, int n) {
    if (psx_gte_precise_on)
        psx_gte_precise_rtp_(g, n);
}
/* after the data register reg (12-15: SXY0, SXY1, SXY2, SXYP) was stored at addr */
static inline void psx_gte_precise_store(const PsxGte *g, const void *addr, unsigned reg) {
    if (psx_gte_precise_on)
        psx_gte_precise_store_(g, addr, reg);
}

/* the projection of v by g's rotation, translation, H and offsets, as
   RTPS's (no FIFO or register changes); isx, isy set from SX, SY's formula
   where the vertex is ok */
void psx_gte_project(const PsxGte *g, const int16_t v[3], PsxGteProj *out);

#ifdef __cplusplus
}
#endif

#endif /* PORT_GTE_PRECISE_H */
