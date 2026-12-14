/* The GTE's precise path for rendering, beside the bit-exact one
   (port/gte/README.md, "The precise path").

   The game's GTE (gte_macros.c, libgte.c) stays bit-exact: what RTPS and
   RTPT give is what the game keeps and its simulation uses.  Beside it, a
   watcher (gte_watch.h) can have each vertex's projection in floating
   point: the screen position before the integer cut, and the depth.  A
   PsxGtePreciseFifo follows the GTE's screen FIFO (SXY0-SXY2) with those,
   so that a store of a screen position knows which projection it is.
   Nothing here changes the GTE or what the game sees. */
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
                          the projection itself, by the depth unrounded */
    float z;           /* the depth (MAC3 before the shift, / 4096): what SZ3 is the floor of */
    float hx, hy;      /* the same with SZ3 (the depth's floor) as the divisor, as the GTE has it:
                          what tells a store which projection it is */
    uint8_t ok;        /* 1: no saturation, clamp or divide overflow for this vertex */
} PsxGteProj;

/* the projection of v by g's rotation, translation, H and offsets, as
   RTPS's (no register changes) */
void psx_gte_project(const PsxGte *g, const int16_t v[3], PsxGteProj *out);
/* the same from the camera-space position (x, y, z) = TR + R V / 4096, as
   psx_gte_project has it (port/host/interp.c's, computed once for both) */
void psx_gte_project_c(const PsxGte *g, double x, double y, double z, PsxGteProj *out);

/* the screen FIFO's projections */
typedef struct PsxGtePreciseFifo {
    PsxGteProj p[3];
} PsxGtePreciseFifo;

/* an RTPS (n 1) or RTPT (n 3) about to run on g (gte_watch.h's rtp): its
   vertices' projections into the FIFO, as the command will push them */
void psx_gte_precise_rtp(PsxGtePreciseFifo *f, const PsxGte *g, int n);
/* the projection whose screen position data register reg (12-14) holds,
   or NULL: none known (the register was written by other means), or not
   within a pixel of the integer one (the GTE's clamps) */
const PsxGteProj *psx_gte_precise_sxy(const PsxGtePreciseFifo *f, const PsxGte *g, unsigned reg);

#ifdef __cplusplus
}
#endif

#endif /* PORT_GTE_PRECISE_H */
