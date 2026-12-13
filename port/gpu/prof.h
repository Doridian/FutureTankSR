/* FutureTankSR: the port's own profiler (--bench, docs/PORT.md
 * "Performance").  Each frame's CPU time, from one vertical blank to the
 * next, split into sections: a section's time is its own, without the
 * sections entered inside it (a stack), and what is in none of them is
 * the game's C (and the libraries not named).  Off, a section costs one
 * test of a global.  The GPU's time is the host's (video_gl.c's timer
 * queries, through prof_gpu_ms). */
#ifndef PORT_GPU_PROF_H
#define PORT_GPU_PROF_H

enum {
    PROF_GAME,        /* the game's C, the GTE, the libraries but these */
    PROF_LIBGPU,      /* libgpu's DrawOTag walk and the GPU's front end */
    PROF_SOFT,        /* the software renderer */
    PROF_GL_PRIM,     /* the GL renderer: primitives into batches */
    PROF_GL_DRAW,     /* the GL renderer: batches drawn (the GL calls) */
    PROF_GL_VRAM,     /* the GL renderer: uploads, fills, reads, copies, syncs */
    PROF_WIDE,        /* the wide picture's share of those (gl_wide.c) */
    PROF_HINT,        /* the primitives' hints: precise, HD text, the HUD's side */
    PROF_INTERP_REC,  /* --interpolate: the frame's primitives recorded */
    PROF_INTERP_IMG,  /* --interpolate: the in-between images (but their drawing) */
    PROF_FAR_PASS,    /* --draw-distance: the second pass's set-up and collection */
    PROF_FAR_STATE,   /* --draw-distance: the game's state taken and given back */
    PROF_AUDIO,       /* the SPU's samples, the CD's audio */
    PROF_PRESENT,     /* the picture shown (the window's, or flushed headless) */
    PROF_N
};

extern int prof_on;

void prof_enter_(int id);
void prof_leave_(void);

static inline void prof_enter(int id) {
    if (prof_on)
        prof_enter_(id);
}
static inline void prof_leave(void) {
    if (prof_on)
        prof_leave_();
}

/* the end of a frame (each vertical blank); gpu_ms the GPU's time of a
   frame lately done (negative: none known) */
void prof_frame(double gpu_ms);
/* the time since the last call not counted (the host's waits) */
void prof_skip(void);
/* this frame's counts of the GL renderer (draws, batches...) */
void prof_count(int which, double n);
enum {
    PROF_C_DRAWS, PROF_C_BATCHES, PROF_C_PRIMS, PROF_C_INBETWEENS,
    PROF_C_OVERLAP, PROF_C_STATE, PROF_C_TEXTURE, PROF_C_VRAM, PROF_C_FULL, /* why batches ended */
    PROF_C_N
};
/* the report from frame `from` on, to stderr (and the frames as CSV to
   csv, if not NULL) */
void prof_report(long from, const char *csv);
/* the section's name */
const char *prof_name(int id);
/* the time now, in milliseconds */
double prof_now_ms(void);

#endif
