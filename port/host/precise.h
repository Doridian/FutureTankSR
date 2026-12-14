/* FutureTankSR: the precise GTE path's options and hints (precise.c,
   docs/PORT.md "The precise GTE path"), for the GL renderer above scale 1 */
#ifndef HOST_PRECISE_H
#define HOST_PRECISE_H

/* -1: the default; 1 on, 0 off */
extern int precise_subpixel;    /* --subpixel, --no-subpixel (default on) */
extern int precise_perspective; /* --perspective, --no-perspective (default on) */
extern int precise_filter;      /* --filter nearest|bilinear (default nearest): PSXGL_FILTER_* */
extern int precise_true_color;  /* --true-color, --no-true-color (default on) */
extern int precise_stats;       /* --precise-stats: the association's counts at the end */

struct PsxGl;
/* the options to the renderer, and the GTE's watcher when any needs it */
void host_precise_attach(struct PsxGl *gl);
int host_precise_active(void);
/* the primitive's PsxGlPrecise ahead of the hint chain next, or next */
const void *host_precise_hint(const void *prim, const void *next);

/* one GTE watcher for both the precise path and --interpolate's recorder
   (interp.c, while it records): the precise path's own watcher (NULL when
   it is off), to be taken off meanwhile; an RTPS/RTPT's camera-space
   positions (c[k] = TR + R V_k / 4096, as psx_gte_project has them) into
   its FIFO; a screen position's store */
struct PortGteWatch;
struct PsxGte;
const struct PortGteWatch *host_precise_watch(void);
void host_precise_rtp_c(const struct PsxGte *g, int n, const double (*c)[3]);
void host_precise_store(void *dst, unsigned reg);

#endif /* HOST_PRECISE_H */
