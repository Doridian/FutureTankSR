/* The PlayStation's geometry coprocessor (the GTE, coprocessor 2) in C,
   bit-exact: every command, every FLAG bit, the saturations, the UNR
   divider, and the registers as reads and writes see them on the hardware
   (port/gte/README.md).  Our own code, written from the GTE's documented
   behaviour (psx-spx, "Geometry Transformation Engine"), tested against
   two emulators' GTEs (tools/src/gte_oracle.c).

   A PsxGte is one GTE's whole state; any number of them may exist (the
   port uses one, port/gte/gte_macros.c).  Registers are numbered as the
   CPU's mfc2/mtc2 (data, 0-31) and cfc2/ctc2 (control, 0-31) see them. */
#ifndef PORT_GTE_H
#define PORT_GTE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct PsxGte {
    /* ---- data registers ---- */
    int16_t v[3][3];       /* V0-V2: x, y, z (r0-r5) */
    uint8_t rgbc[4];       /* RGBC: r, g, b, code (r6) */
    uint16_t otz;          /* OTZ (r7) */
    int16_t ir[4];         /* IR0-IR3 (r8-r11) */
    int16_t sxy[3][2];     /* SXY0-SXY2: x, y (r12-r14; SXYP, r15, reads as SXY2) */
    uint16_t sz[4];        /* SZ0-SZ3 (r16-r19) */
    uint8_t rgb[3][4];     /* RGB0-RGB2, the colour FIFO (r20-r22) */
    uint32_t res1;         /* r23: no use, but it keeps what is written */
    int32_t mac[4];        /* MAC0-MAC3 (r24-r27) */
    uint32_t lzcs;         /* LZCS (r30) */
    uint32_t lzcr;         /* LZCR (r31): LZCS's leading sign bits */

    /* ---- control registers ---- */
    int16_t mtx[3][9];     /* rotation, light, light colour: row-major 3x3 (c0-c4, c8-c12, c16-c20) */
    int32_t vec[3][3];     /* translation, background colour, far colour (c5-c7, c13-c15, c21-c23) */
    int32_t ofx, ofy;      /* screen offset, 16.16 (c24, c25) */
    uint16_t h;            /* projection plane distance (c26) */
    int16_t dqa;           /* depth cueing coefficient (c27) */
    int32_t dqb;           /* depth cueing offset (c28) */
    int16_t zsf3, zsf4;    /* AVSZ3's and AVSZ4's scale (c29, c30) */
    uint32_t flag;         /* FLAG (c31) */
} PsxGte;

/* the matrices and control vectors, as mtx[] and vec[] index them */
enum { PSX_GTE_ROT = 0, PSX_GTE_LIGHT = 1, PSX_GTE_COLOR = 2 };
enum { PSX_GTE_TR = 0, PSX_GTE_BK = 1, PSX_GTE_FC = 2 };

/* every register 0 */
void psx_gte_reset(PsxGte *g);

/* mfc2/lwc2's and mtc2/swc2's view of the data registers */
uint32_t psx_gte_read_data(const PsxGte *g, unsigned reg);
void psx_gte_write_data(PsxGte *g, unsigned reg, uint32_t value);

/* cfc2's and ctc2's view of the control registers */
uint32_t psx_gte_read_ctrl(const PsxGte *g, unsigned reg);
void psx_gte_write_ctrl(PsxGte *g, unsigned reg, uint32_t value);

/* Executes a cop2 command word (0x4A000000 | the command's 25 bits; only
   the low 25 bits are looked at): its opcode (bits 0-5) and fields sf (19),
   mx (17-18), v (15-16), cv (13-14) and lm (10).  FLAG is the command's. */
void psx_gte_op(PsxGte *g, uint32_t cmd);

/* the UNR divider, as RTPS/RTPT use it: (h * 0x20000 / sz + 1) / 2,
   0x1FFFF and *overflow set when h >= sz * 2 */
uint32_t psx_gte_divide(uint16_t h, uint16_t sz, int *overflow);

#ifdef __cplusplus
}
#endif

#endif /* PORT_GTE_H */
