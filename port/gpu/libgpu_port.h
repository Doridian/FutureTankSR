/* FutureTankSR: the host's side of the port's libgpu (port/gpu/libgpu.c).
 *
 * The game calls libgpu's functions (include/psyq/libgpu.h, TARGET_PC); they
 * feed one GPU front end (gpu.h), which draws through a renderer.  Unless
 * the host attaches another, the renderer is the software one (gpu_soft.h)
 * with its VRAM; the host reads the displayed picture from it.
 */
#ifndef PORT_GPU_LIBGPU_PORT_H
#define PORT_GPU_LIBGPU_PORT_H

#include "gpu.h"
#include "gpu_soft.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Attaches a renderer to the GPU (NULL: the software one), and resets the
   GPU (GP1(00)) and libgpu's state.  Optional: the first libgpu call
   attaches the software renderer. */
void libgpu_port_init(const PsxRenderer *r);

/* the GPU front end libgpu feeds */
PsxGpu *libgpu_port_gpu(void);

/* the software renderer, when it is the one attached (else NULL) */
PsxSoft *libgpu_port_soft(void);

/* Per-primitive host hints: when set, DrawOTag and DrawPrim call it with
   each primitive (its tag, OTTag *) before sending its words, and the
   primitives the GPU decodes from them carry what it returns in
   PsxPrim.hint (gpu.h).  For the accelerated back end: the glyph a
   character's POLY_FT4 is, sub-pixel vertices kept beside a primitive, ...
   NULL (the default) turns it off. */
typedef const void *(*LibgpuPrimHint)(const void *prim);
void libgpu_port_set_prim_hint(LibgpuPrimHint hook);
/* Called with 1 at the start of each DrawOTag, DrawOTagEnv and DrawPrim,
   0 at its end (the wide picture: which draw call the primitives are of).
   NULL (the default) turns it off. */
void libgpu_port_set_draw_hook(void (*fn)(int begin));
/* A primitive's words (an OTTag and what follows it) straight to the GPU,
   not recorded, without a hint or the draw hook. */
void libgpu_port_send_direct(const void *prim);

/* A watcher beside the hint: called with each primitive (its tag) after
   the hint hook, just before its words, and with NULL at the end of each DrawOTag()
   (FutureTankSR's --interpolate: which primitive the renderer is about to
   get, and where a frame's ordering table ends); libgpu_port_send_direct()'s
   primitives too.  It only looks; NULL (the default) turns it off. */
typedef void (*LibgpuPrimWatch)(const void *prim);
void libgpu_port_set_prim_watch(LibgpuPrimWatch hook);
/* Called at the very end of each DrawOTag() (the draw hook's end passed:
   the renderer between draw calls), for the host's frame loop (the page's
   pictures inside the game's frame); NULL (the default) turns it off. */
void libgpu_port_set_after_otag(void (*fn)(void));

/* The host's hand in DrawOTag's walk (FutureTankSR's --draw-distance):
   called with each primitive (its tag) the walk is about to send, it may
   send others first (libgpu_port_send_prim) and returns the one the walk
   sends and goes on from.  NULL (the default) turns it off. */
typedef const void *(*LibgpuOtWalk)(const void *prim);
void libgpu_port_set_ot_walk(LibgpuOtWalk hook);
LibgpuOtWalk libgpu_port_get_ot_walk(void); /* (to chain another) */
/* A primitive's words to the GPU as DrawOTag sends them: with the hint and
   the watcher. */
void libgpu_port_send_prim(const void *prim);

/* FutureTankSR's two windows (--windows 2, port/host/views.c): fn is
   called with the list at the start of each DrawOTag, before it draws;
   libgpu_port_draw_alt() (from fn) draws a list once more through another
   renderer r (NULL: the one attached, which the host has pointed at
   another target), with walk as the walk hook and the draw hook called,
   GP0's state given back afterwards; neither recorded nor watched. */
void libgpu_port_set_otag_hook(void (*fn)(const void *ot));
void libgpu_port_draw_alt(const void *ot, const PsxRenderer *r, LibgpuOtWalk walk);

/* The recorder: what libgpu feeds the GPU, written to a file in the format
   of tools/src/psx_run.c's $PSX_RUN_GPULOG (GP0 words, GP1 words, GPUREAD
   words, and at each frame's end its number and VRAM's changes), so that
   the port's run can be compared with an emulator's (port/tools/
   port_check.c).  libgpu_port_log_open() starts it (a range from frame 1,
   the state and VRAM as they are), 0 if the file can't be written;
   libgpu_port_log_frame() ends a frame (from the host's vertical blank). */
int libgpu_port_log_open(const char *path);
void libgpu_port_log_frame(uint32_t frame);
void libgpu_port_log_close(void);

/* The host's timing (FutureTankSR's --timing, port/host/timing.c): when
   set, fn(call, &value) is called at the start of each of these calls of
   the game's, DrawSync() returning the value if fn returns non-zero, and
   the DrawSyncCallback() function is no longer called at the end of each
   operation but by the host, with libgpu_port_drawsync_callback(). */
enum {
    LIBGPU_T_DRAWSYNC,
    LIBGPU_T_SETDISPMASK,
    LIBGPU_T_PUTDISPENV,
    LIBGPU_T_LOADIMAGE,
    LIBGPU_T_DRAWOTAG
};
void libgpu_port_set_timing(int (*fn)(int call, uint32_t *value));
void libgpu_port_drawsync_callback(void);

#ifdef __cplusplus
}
#endif

#endif /* PORT_GPU_LIBGPU_PORT_H */
