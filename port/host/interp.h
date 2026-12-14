/* FutureTankSR: --interpolate, in-between images (interp.c, docs/PORT.md,
   "Frame rate") */
#ifndef HOST_INTERP_H
#define HOST_INTERP_H

#include "gpu.h"

extern int interp_on;       /* --interpolate (1), --no-interpolate (0); -1: the default (on with a window and gl) */
extern int interp_fps;      /* --fps N: headless, N images a second on the PlayStation's clock (0: none between) */
extern int interp_debug;    /* $PORT_INTERP_DEBUG: a line per in-between image */
extern int interp_replay;   /* --interp-replay: every in-between image replayed through the renderer (the reference) */

/* the renderer libgpu draws with, wrapped so that each frame's primitives
   are recorded (gl: the GL renderer, a PsxGl *); the GTE's watcher and
   libgpu's primitive watcher set */
PsxRenderer host_interp_wrap(PsxRenderer r, void *gl);
/* whether the wrapper is attached */
int host_interp_active(void);

/* after each vertical blank's picture: which frame it showed */
/* each vertical blank: want, whether in-between images may be drawn (the
   frames are recorded only then) */
void host_interp_vblank(int want);

/* An in-between image `phase` of a vertical blank (0..1) after the last
   one's picture: drawn into the GL renderer's twin and left there (the
   caller presents it, then calls host_interp_done); 0 when there is
   nothing to draw between (no newer frame, a cut, a frame of only 2D),
   and nothing is changed. */
int host_interp_image(double phase);
void host_interp_done(void);

/* whether frames are being recorded, and how many times the display has
   flipped (moved to another buffer) so far */
int host_interp_recording(void);
uint32_t host_interp_flips(void);

/* the counts, at the end of the run */
void host_interp_report(void);

#endif /* HOST_INTERP_H */
