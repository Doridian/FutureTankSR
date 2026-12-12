/* FutureTankSR: libpress's DecDCTvlc, the movies' bitstream to the MDEC's
   run-level halfwords, done by the CPU on the PlayStation
   (port/mdec/README.md, "The bitstream").

   A frame (what StGetNext gives: the .STR sectors' payloads put
   together) starts with four halfwords: the run-level data's size in
   words, 0x3800, the quantizer scale, the version (2 or 3).  Then the
   bitstream, in little-endian halfwords read from the top bit: each
   macroblock's six blocks (Cr, Cb, Y0-Y3), each a DC (version 2: 10 bits;
   version 3: MPEG-1's DC size codes and a difference from the last block
   of the same component, times 4) and MPEG-1's AC run-level codes
   (ISO/IEC 11172-2 table B.14; `10` the block's end, `000001` an escape
   followed by the halfword itself), until a DC of 0x1FF (version 2) or
   0x3FF (version 3) ends the frame.

   The output: the MDEC's decode command (the size in its low 16 bits,
   0x3800 above), then the halfwords: (qscale << 10 | DC) for a DC, (run
   << 10 | level & 0x3FF) for a coefficient, 0xFE00 for a block's end;
   then 65 more 0xFE00. */
#ifndef PORT_MDEC_VLC_H
#define PORT_MDEC_VLC_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The decoder's state between calls, as libpress keeps it. */
typedef struct PsxVlc {
    const uint8_t *in;  /* the next halfword of the bitstream */
    uint32_t *out;      /* the output buffer */
    size_t out_hw;      /* the next halfword of it */
    uint32_t bits;      /* the bitstream's next 32 bits, from the top */
    unsigned used;      /* bits used of the last halfword loaded (0-15) */
    uint32_t qscale;    /* the quantizer scale << 10 */
    unsigned block;     /* version 3: 1 Cr, 2 Cb, 3-6 Y; version 2: 0 */
    int32_t dc[3];      /* version 3's DC predictors: Cr, Cb, Y */
    uint32_t limit;     /* DecDCTvlcSize's word, as libpress keeps it */
} PsxVlc;

void psx_vlc_init(PsxVlc *v);
/* DecDCTvlcSize: at most n words written a call (n < 2: no limit); gives
   back the word libpress kept before (twice the last n, or 0xFFFFFF) */
uint32_t psx_vlc_size(PsxVlc *v, int32_t n);
/* DecDCTvlc: bs a frame (NULL: go on with the last one), out the buffer.
   0 when the frame is done, 1 when the limit stopped it (call again with
   bs NULL; out is then ignored, the last one goes on). */
int psx_vlc_decode(PsxVlc *v, const void *bs, uint32_t *out);

/* libpress's lookup tables, generated (port/mdec/README.md): the AC
   table by the bitstream's top 13 bits (two words: the first code's
   halfword << 16 | the bits it and the codes packed with it use, then up
   to two more halfwords, low first; 0 for a code longer than that), the
   long codes' table by the 9 bits after 8 zeroes, the DC size tables by
   the top 8 bits (the code's length | the size << 16).  On the
   PlayStation: 0x10000, 0x800 and 2 x 0x400 bytes of libpress's data. */
typedef struct PsxVlcTables {
    uint32_t ac[8192][2];
    uint32_t ac_long[512];
    uint32_t dc_luma[256];
    uint32_t dc_chroma[256];
} PsxVlcTables;

const PsxVlcTables *psx_vlc_tables(void);

#ifdef __cplusplus
}
#endif

#endif /* PORT_MDEC_VLC_H */
