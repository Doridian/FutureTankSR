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

#ifdef __cplusplus
}
#endif

#endif /* PORT_GPU_LIBGPU_PORT_H */
