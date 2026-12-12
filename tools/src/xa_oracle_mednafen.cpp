/*
 * Mednafen's XA-ADPCM decoder and 44100 Hz resampler: the pieces of its CD
 * controller (src/psx/cdc.cpp) that tools/get_av_oracles.sh cuts out into
 * build/tools/av_oracles/mednafen/cdc_xa.inc, compiled in a class of
 * their own with the members they use, behind a C interface for
 * tools/src/xa_oracle.c.  The CD volume (ApplyVolume) is left out, as the
 * port leaves it to the SPU.  A test tool only.
 */
#include "psx.h"

namespace {

struct CD_Audio_Buffer {
    int16 Samples[2][0x1000];
    uint32 Size;
    uint32 Freq;
    uint32 ReadPos;
};

class PS_CDC {
  public:
    CD_Audio_Buffer AudioBuffer;
    int16 xa_previous[2][2];
    int16 ADPCM_ResampBuf[2][32 * 2];
    uint8 ADPCM_ResampCurPhase;
    uint8 ADPCM_ResampCurPos;

    void ReadAudioBuffer(int32 samples[2]);
    void ApplyVolume(int32 samples[2]) { (void) samples; }
    void GetCDAudio(int32 samples[2]);
    void XA_ProcessSector(const uint8 *sdata, CD_Audio_Buffer *ab);
};

#include "cdc_xa.inc"

PS_CDC cdc;

} // namespace

extern "C" {

void med_xa_reset(void) {
    memset(&cdc, 0, sizeof cdc);
}

/* one sector: 2352 bytes as the drive reads it (sync, header, subheader,
   data); the decoded samples, before resampling, into l[] and r[]; how
   many */
size_t med_xa_sector(const uint8_t *raw, int16_t *l, int16_t *r) {
    cdc.XA_ProcessSector(raw, &cdc.AudioBuffer);
    memcpy(l, cdc.AudioBuffer.Samples[0], cdc.AudioBuffer.Size * 2);
    memcpy(r, cdc.AudioBuffer.Samples[1], cdc.AudioBuffer.Size * 2);
    return cdc.AudioBuffer.Size;
}

/* the 44100 Hz frames, until the sector's samples are used up (interleaved
   left, right); how many */
size_t med_xa_output(int16_t *lr, size_t cap) {
    size_t n = 0;
    while (cdc.AudioBuffer.ReadPos < cdc.AudioBuffer.Size && n < cap) {
        int32 s[2];
        cdc.GetCDAudio(s);
        lr[2 * n] = (int16_t) s[0];
        lr[2 * n + 1] = (int16_t) s[1];
        n++;
    }
    return n;
}

const int16_t *med_xa_impulse(void) {
    return &CDADPCMImpulse[0][0];
}

}
