/* FutureTankSR (a port of Steel Reign): the CD controller's audio output,
   what it hands the SPU's CD input: XA-ADPCM sectors decoded and resampled
   to 44100 Hz as the hardware does, and red-book (CD-DA) sectors passed
   through (port/xa/README.md).

   The caller (libcd) gives it the sectors the drive plays, as it reads
   them: an XA-ADPCM sector (Form 2, the subheader's audio bit; with the
   filter libcd set, CdlSetfilter, applied by the caller) with
   psx_cdaudio_xa(), a CD-DA sector with psx_cdaudio_cdda().  The SPU takes
   44100 Hz stereo frames with psx_cdaudio_read(), one per SPU sample.  The
   CD volume (CdMix) and the SPU's CD volume and mute are the SPU's
   business. */
#ifndef PORT_XA_H
#define PORT_XA_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the subheader's coding byte */
#define PSX_XA_STEREO   0x01
#define PSX_XA_18900    0x04
#define PSX_XA_8BIT     0x10
#define PSX_XA_EMPHASIS 0x40

#define PSX_XA_GROUPS          18
#define PSX_XA_SAMPLES_MAX     (PSX_XA_GROUPS * 8 * 28) /* 4032: 4-bit mono */
#define PSX_CDDA_FRAMES        588                      /* a red-book sector: 2352 bytes */

typedef struct PsxCdAudio {
    /* the ADPCM decoder: the last two samples, per channel */
    int32_t prev[2][2];
    /* the resampler: the last 32 samples a channel, where the next goes,
       and its phase */
    int16_t ring[2][32];
    unsigned pos;
    unsigned sixstep; /* 37800 Hz: input samples until the next 7 outputs */
    unsigned phase;   /* 18900 Hz: in sevenths of an input sample */
    /* 44100 Hz stereo frames waiting for the SPU (left, right) */
    int16_t *out;
    size_t out_len, out_pos, out_cap; /* in frames */
} PsxCdAudio;

void psx_cdaudio_init(PsxCdAudio *a);
void psx_cdaudio_free(PsxCdAudio *a);
/* the decoder's and resampler's history cleared, the frames waiting
   dropped (the drive stops or seeks) */
void psx_cdaudio_reset(PsxCdAudio *a);

/* One XA-ADPCM sector: `coding` the subheader's coding byte, `data` the
   2324 bytes after the subheader (18 sound groups of 128 bytes, then
   padding).  Decoded and resampled into the frames waiting; gives back how
   many frames it added. */
size_t psx_cdaudio_xa(PsxCdAudio *a, uint8_t coding, const uint8_t *data);
/* One CD-DA sector: 2352 bytes, 588 frames of little-endian 16-bit
   left, right. */
size_t psx_cdaudio_cdda(PsxCdAudio *a, const uint8_t *sector);

/* the frames waiting, and up to n of them taken (interleaved left, right):
   how many there were */
size_t psx_cdaudio_available(const PsxCdAudio *a);
size_t psx_cdaudio_read(PsxCdAudio *a, int16_t *lr, size_t n);

/* The ADPCM alone, at the sector's own rate: the samples (mono) or frames
   (stereo: interleaved left, right) of one sector, with the decoder's
   history in prev[2][2] (updated).  4032 samples (4-bit mono), 2016
   frames (4-bit stereo), 2016 (8-bit mono), 1008 (8-bit stereo). */
size_t psx_xa_decode(int32_t prev[2][2], uint8_t coding, const uint8_t *data, int16_t *out);

/* the resampler's tables: psx-spx's seven 29-point tables for 37800 Hz
   (one per output of seven), and the seven 25-point ones for 18900 Hz cut
   from them */
extern const int16_t psx_xa_zigzag[29][7]; /* psx-spx's layout: [tap][table] */
void psx_xa_zigzag_18900(int16_t t[7][25]);

#ifdef __cplusplus
}
#endif

#endif /* PORT_XA_H */
