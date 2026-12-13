/* FutureTankSR (a port of Steel Reign): the PlayStation's SPU in software.
 * port/spu/README.md has the model and its sources (psx-spx; Mednafen's
 * findings on the hardware where psx-spx leaves things open).
 *
 * The interface is the hardware's: 16-bit registers at their offsets from
 * 0x1F801C00, sound RAM transfers as DMA does them, and one stereo sample
 * at 44100 Hz per psxspu_tick().  Nothing here knows about the game, or
 * about Psy-Q's libraries (port/spu/libspu.c sits on top).
 *
 * Not thread-safe: one thread drives it (README.md, "The host").
 */
#ifndef PSX_SPU_H
#define PSX_SPU_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PSXSPU_RAM_SIZE  0x80000 /* 512 KiB of sound RAM */
#define PSXSPU_RATE      44100   /* samples a second */
#define PSXSPU_NVOICES   24

typedef struct PsxSpu PsxSpu;

/* A voice's interpolation: s[0..3] the last four decoded samples, oldest
   first, phase the pitch counter's 12 fraction bits (0..0xFFF).  Returns the
   sample (it is clamped to 16 bits).  The default is the hardware's
   Gaussian interpolation, psxspu_interp_gauss. */
typedef int32_t (*PsxSpuInterp)(void *ctx, const int16_t s[4], unsigned phase);

/* the CD audio input (CD-DA or XA, after the CD-ROM's own volume): one
   stereo sample a tick */
typedef void (*PsxSpuCdInput)(void *ctx, int16_t out[2]);

PsxSpu *psxspu_create(void);
void psxspu_destroy(PsxSpu *spu);
size_t psxspu_state_size(void); /* (one struct, its pointers set once) */
/* power-on: registers, voices and sound RAM all zero */
void psxspu_reset(PsxSpu *spu);

/* reg: the byte offset from 0x1F801C00 (0x000-0x3FF; the register's
   address & 0x3FF does too), even */
void psxspu_write(PsxSpu *spu, unsigned reg, uint16_t value);
uint16_t psxspu_read(PsxSpu *spu, unsigned reg);

/* sound RAM transfers from the transfer address on (register 0x1A6), as DMA
   channel 4 does them (n halfwords) */
void psxspu_dma_write(PsxSpu *spu, const uint16_t *data, size_t n);
void psxspu_dma_read(PsxSpu *spu, uint16_t *data, size_t n);

/* one sample: out[0] left, out[1] right */
void psxspu_tick(PsxSpu *spu, int16_t out[2]);
/* frames samples, interleaved left/right */
void psxspu_render(PsxSpu *spu, int16_t *out, size_t frames);

void psxspu_set_cd_input(PsxSpu *spu, PsxSpuCdInput fn, void *ctx);
/* called when the SPU raises its interrupt (SPUSTAT bit 6 goes up) */
void psxspu_set_irq_callback(PsxSpu *spu, void (*fn)(void *ctx), void *ctx);
/* NULL: the Gaussian interpolation */
void psxspu_set_interpolator(PsxSpu *spu, PsxSpuInterp fn, void *ctx);

/* The high-quality output (README.md, "Better sound"): computed beside the
   hardware's, which stays as it is (the game and the CD drive see the same
   SPU either way).  On: each voice resampled by a band-limited windowed sinc
   at its pitch, the reverb at full precision, the CD audio from the HQ CD
   input; psxspu_tick_hq() gives both outputs (hq in 16-bit units, not
   clamped below the main volume).  Off (the default): hq is out.  0 when
   there is no memory for it. */
typedef void (*PsxSpuCdInputHq)(void *ctx, float out[2]); /* out holds the hardware CD input's frame */
int psxspu_set_hq(PsxSpu *spu, int on);
int psxspu_hq(const PsxSpu *spu);
void psxspu_set_cd_input_hq(PsxSpu *spu, PsxSpuCdInputHq fn, void *ctx);
void psxspu_tick_hq(PsxSpu *spu, int16_t out[2], float hq[2]);

/* sound RAM: 0x40000 halfwords in the host's byte order */
uint16_t *psxspu_ram(PsxSpu *spu);

/* the Gaussian interpolation, and its 512-entry table (computed at start,
   README.md, "Interpolation") */
int32_t psxspu_interp_gauss(void *ctx, const int16_t s[4], unsigned phase);
const int16_t *psxspu_gauss_table(void);

/* what the replay test looks at: a voice's envelope level and phase
   (0 attack, 1 decay, 2 sustain, 3 release), the samples ticked so far */
uint16_t psxspu_voice_env(PsxSpu *spu, int voice, int *phase);
uint64_t psxspu_ticks(PsxSpu *spu);

#ifdef __cplusplus
}
#endif

#endif /* PSX_SPU_H */
