/* A watcher of the port's GTE (gte_macros.c, libgte.c), for the host's
   rendering enhancements (FutureTankSR's --interpolate: port/host/interp.c).
   It sees where the vectors the perspective transforms take come from,
   each RTPS/RTPT before it runs (its registers: the matrix, the vectors,
   the projection), and where the screen positions they make are stored.
   It only looks: nothing it is told changes what the GTE computes, and
   with no watcher (the default) nothing is called. */
#ifndef PORT_GTE_WATCH_H
#define PORT_GTE_WATCH_H

#include "gte.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct PortGteWatch {
    /* V<slot> (0-2) loaded from an SVECTOR at src (ldv0, ldv3), or from
       something else (src NULL: ldlv0) */
    void (*load)(int slot, const void *src);
    /* an RTPS (n 1: V0 to SXY2) or RTPT (n 3: V0-V2 to SXY0-SXY2) about to
       run on g */
    void (*rtp)(const PsxGte *g, int n);
    /* the screen position in data register reg (12-14: SXY0-SXY2) stored
       at dst (two halfwords, x first) */
    void (*store)(void *dst, unsigned reg);
    /* the RTPS or RTPT rtp() told of has run on g: its screen positions
       are in SXY0-SXY2, FLAG is its (NULL: not wanted) */
    void (*rtp_done)(const PsxGte *g, int n);
} PortGteWatch;

/* NULL: none (the only watcher, the others dropped) */
void port_gtewatch_set(const PortGteWatch *w);
/* another watcher beside the others (up to 4, called in the order added:
   --interpolate's and the precise path's, port/host/precise.c); 0 when
   there is no room */
int port_gtewatch_add(const PortGteWatch *w);
/* a watcher added before dropped (the others kept, in their order) */
void port_gtewatch_remove(const PortGteWatch *w);
extern const PortGteWatch *port_gtewatch;

/* (after each RTPS and RTPT whose rtp() was called) */
static inline void port_gtewatch_rtp_done(const PsxGte *g, int n) {
    if (port_gtewatch && port_gtewatch->rtp_done)
        port_gtewatch->rtp_done(g, n);
}

#ifdef __cplusplus
}
#endif

#endif /* PORT_GTE_WATCH_H */
