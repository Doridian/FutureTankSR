/* FutureTankSR (a port of Steel Reign): the PlayStation's MDEC, the
   movie decoder, as the hardware does it (port/mdec/README.md).

   The MDEC takes a stream of words at its command port (MDEC0, or DMA
   channel 0): a command word, then its parameters.  Commands:

     1  decode: run-level halfwords (see psx_vlc_decode) into pixels, the
        low 16 bits the number of parameter words, bits 27-28 the depth
        (0 4-bit, 1 8-bit: monochrome; 2 24-bit, 3 15-bit: colour), bit 26
        signed output, bit 25 bit 15 set on every 15-bit pixel;
     2  the quantization tables: 64 bytes (luma), or 128 (luma, then
        chroma) when bit 0 is set, in zigzag order;
     3  the IDCT's matrix: 64 signed halfwords, row by row;
     others: nothing (the word alone; the status shows its low 16 bits).

   What it outputs (DMA channel 1) is given here in the order it lands in
   RAM: a colour macroblock as 16x16 pixels row by row (the DMA's address
   steps put the four 8x8 luma blocks side by side), a monochrome block as
   8x8.  Everything runs at once: a write decodes what it completes, and
   the pixels wait to be read.  No timing, no FIFO limits. */
#ifndef PORT_MDEC_H
#define PORT_MDEC_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct PsxMdec {
    /* the tables, as uploaded */
    uint8_t iq[2][64];   /* [0] luma, [1] chroma, zigzag order */
    int16_t idct[64];    /* the matrix's entries >> 3, [frequency][position] */

    /* the command being run */
    uint32_t cmd;        /* 0: waiting for a command */
    uint32_t remaining;  /* parameter words still to come */
    unsigned table_pos;  /* commands 2 and 3: the next entry */

    /* decoding: the block being filled, the macroblock being built */
    int16_t coeff[64];   /* dequantized, [row][column] (frequencies) */
    unsigned coeff_index;
    unsigned block;      /* 0 Cr, 1 Cb, 2-5 Y (colour); always 2 (monochrome) */
    unsigned qscale;
    int8_t cr[64], cb[64], y[64];
    uint8_t mb[768];     /* the macroblock's pixels, 15- or 24-bit */

    /* pixels decoded, waiting for DMA1, in RAM order */
    uint32_t *out;
    size_t out_len, out_pos, out_cap;
} PsxMdec;

void psx_mdec_init(PsxMdec *m);
void psx_mdec_free(PsxMdec *m);
/* MDEC1 bit 31: the reset (the tables are kept, everything else
   cleared) */
void psx_mdec_reset(PsxMdec *m);
/* words to the command port, as written or DMA'd */
void psx_mdec_write(PsxMdec *m, const uint32_t *words, size_t n);
/* the next n words of output (DMA1): the number there were (the rest
   of out is left as it was) */
size_t psx_mdec_read(PsxMdec *m, uint32_t *out, size_t n);
/* output words waiting */
size_t psx_mdec_pending(const PsxMdec *m);
/* MDEC1 as read: the status word (the FIFOs empty or not, busy, the
   current command's bits 25-28, the words left minus one) */
uint32_t psx_mdec_status(const PsxMdec *m);

/* The tables libpress uploads (DecDCTReset; generated, not copied):
   MPEG-1's default intra quantizer matrix in zigzag order with 2 for the
   DC, the same for chroma; and the IDCT matrix, floor(c(u) cos((2x+1)u
   pi/16) 2^15) with c(0) = 1/sqrt(2), c(u) = 1 otherwise. */
void psx_mdec_default_iq(uint8_t iq[64]);
void psx_mdec_default_idct(int16_t m[64]);

/* the zigzag order: the k-th coefficient's place, row * 8 + column */
extern const uint8_t psx_mdec_zigzag[64];

#ifdef __cplusplus
}
#endif

#endif /* PORT_MDEC_H */
