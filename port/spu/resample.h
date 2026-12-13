/* FutureTankSR (a port of Steel Reign): a stereo resampler from one fixed
   rate to another, for the sound's way out (port/host/audio.c: the SPU's
   44100 Hz to the device's rate with --hq-audio).  README.md, "Better
   sound". */
#ifndef PSX_RESAMPLE_H
#define PSX_RESAMPLE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct PsxResampler PsxResampler;

/* in_rate frames a second in, out_rate out; NULL without memory */
PsxResampler *psx_resampler_create(int in_rate, int out_rate);
void psx_resampler_destroy(PsxResampler *r);
/* n frames in (interleaved left, right), the frames they complete out (at
   most max; about n * out_rate / in_rate): the first output comes
   PSX_RESAMPLER_ZEROS input frames late */
size_t psx_resampler_run(PsxResampler *r, const float *in, size_t n, float *out, size_t max);

#define PSX_RESAMPLER_ZEROS 24

#ifdef __cplusplus
}
#endif

#endif /* PSX_RESAMPLE_H */
