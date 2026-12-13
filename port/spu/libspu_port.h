/* FutureTankSR: the host's side of port/spu's libspu and libsnd
   (port/spu/README.md, "The host"). */
#ifndef PORT_SPU_LIBSPU_PORT_H
#define PORT_SPU_LIBSPU_PORT_H

#include <stddef.h>
#include <stdint.h>

#include "spu.h"

#ifdef __cplusplus
extern "C" {
#endif

/* attaches an SPU (NULL: one of its own, created on the first call of any
   library function) */
void libspu_port_init(PsxSpu *spu);
PsxSpu *libspu_port_spu(void);

/* the next frames samples of the SPU's output (interleaved stereo s16):
   first those the libraries' waits already ran the SPU for, then new ones.
   The host calls it for every sample it plays: 735 a frame at 60 Hz (us),
   882 at 50 Hz (eu). */
void libspu_port_render(int16_t *out, size_t frames);
/* the same, with the SPU's high-quality output beside it (hq: interleaved
   stereo floats in 16-bit units, or NULL; psxspu_set_hq) */
void libspu_port_render_hq(int16_t *out, float *hq, size_t frames);
/* the samples the waits have run ahead of the host's renders */
size_t libspu_port_ahead(void);

/* libsnd's tick: what the PlayStation's interrupt calls (SsSeqCalledTbyT
   at 60 Hz in the game's tick mode): the host calls it once a VSync, from
   the same thread as the game's calls. */
void libsnd_port_tick(void);

/* sees every register write, DMA transfer and wait the libraries do, in
   order (the replay tests): kind 0 a register write (reg, value), 1 a DMA
   write (data, n halfwords), 2 a DMA read (n), 3 a wait (n samples) */
typedef void (*LibspuTrace)(void *ctx, int kind, unsigned reg, uint16_t value, const uint16_t *data, size_t n);
void libspu_port_set_trace(LibspuTrace fn, void *ctx);

/* what the libraries' register reads give, from what the SPU has (the
   replay tests: snd_replay's --emu-timing, an emulator's ENVX); NULL: the
   SPU's own */
typedef uint16_t (*LibspuReadHook)(void *ctx, unsigned reg, uint16_t value);
void libspu_port_set_read_hook(LibspuReadHook fn, void *ctx);

/* samples a wait of the libraries' (_spu_FwaitFs, a busy loop of 240
   iterations) runs the SPU for: about 6300 CPU cycles in PCSX-ReARMed */
#define LIBSPU_WAIT_SAMPLES 8

#ifdef __cplusplus
}
#endif

#endif /* PORT_SPU_LIBSPU_PORT_H */
