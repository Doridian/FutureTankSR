/* FutureTankSR: the precise GTE path's options and hints (precise.c,
   docs/PORT.md "The precise GTE path"), for the GL renderer above scale 1 */
#ifndef HOST_PRECISE_H
#define HOST_PRECISE_H

/* -1: the default; 1 on, 0 off */
extern int precise_subpixel;    /* --subpixel, --no-subpixel (default on) */
extern int precise_perspective; /* --perspective, --no-perspective (default on) */
extern int precise_filter;      /* --filter nearest|bilinear (default nearest): PSXGL_FILTER_* */
extern int precise_true_color;  /* --true-color, --no-true-color (default off) */
extern int precise_stats;       /* --precise-stats: the association's counts at the end */

struct PsxGl;
/* the options to the renderer, and the GTE's watcher when any needs it */
void host_precise_attach(struct PsxGl *gl);
int host_precise_active(void);
/* the primitive's PsxGlPrecise ahead of the hint chain next, or next */
const void *host_precise_hint(const void *prim, const void *next);

#endif /* HOST_PRECISE_H */
