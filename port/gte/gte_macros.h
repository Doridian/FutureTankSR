/* The game's GTE macros (include/psyq/gte.h) as functions over the port's
   one GTE: port_gte_<macro without "gte_">, one per macro, same arguments,
   each doing what the macro's instructions do (port/gte/README.md, "The
   macros").  include/psyq/gte.h's TARGET_PC branch maps each gte_* macro
   to its function here.

   The macros take addresses, of whatever the game keeps there: a pointer
   argument here is the address (void *), read and written as the macro's
   lw/lh/sw/sh/lwc2/swc2 would: words as the host's s32, halfwords as s16,
   at the same offsets.  Primitives (stsxy3_*) are written by their fields'
   offsets in the libgpu.h type the macro is named after.  Words holding
   two halfwords (SXY) are stored as two s16, x first, the PlayStation's
   memory order. */
#ifndef PORT_GTE_MACROS_H
#define PORT_GTE_MACROS_H

#include <stdint.h>

#include "gte.h"

#ifdef __cplusplus
extern "C" {
#endif

struct MATRIX;

/* the port's GTE, which the macros and libgte (port/gte/libgte.c) drive */
PsxGte *port_gte(void);

/* ---- loading the matrices ---- */
void port_gte_SetRotMatrix(const struct MATRIX *r0);
void port_gte_SetTransMatrix(const struct MATRIX *r0);
void port_gte_SetLightMatrix(const struct MATRIX *r0);
void port_gte_ldtr_v(const void *r0);   /* three words */
void port_gte_ldfc_sv(const void *r0);  /* three halfwords, sign-extended */

/* ---- reading the matrices back ---- */
void port_gte_sttr(void *r0);           /* three words */

/* ---- loading vectors ---- */
void port_gte_ldv0(const void *r0);     /* an SVECTOR */
void port_gte_ldv3(const void *r0, const void *r1, const void *r2);
void port_gte_ldlv0(const void *r0);    /* a VECTOR: its words' low halves */
void port_gte_ldclmv(const void *r0);   /* a MATRIX's column: halfwords 0, 3, 6 */
void port_gte_ldsv_s(const void *r0);   /* IR1-IR3 from three halfwords */
void port_gte_lddp(int32_t r0);         /* IR0 */

/* ---- commands ---- */
void port_gte_rtps(void);
void port_gte_rtpt(void);
void port_gte_nclip(void);
void port_gte_avsz3(void);
void port_gte_avsz4(void);
void port_gte_intpl(void);
void port_gte_rtv0(void);
void port_gte_rtv0tr(void);
void port_gte_rtir(void);
void port_gte_llv0(void);
void port_gte_llv0tr(void);

/* ---- storing results ---- */
void port_gte_stclmv(void *r0);         /* IR1-IR3 into halfwords 0, 3, 6 */
void port_gte_stsv(void *r0);           /* IR1-IR3 into three halfwords */
void port_gte_stlvl(void *r0);          /* IR1-IR3 into three words */
void port_gte_stlvnl(void *r0);         /* MAC1-MAC3 into three words */
void port_gte_stsxy(void *r0);          /* SXY2 */
void port_gte_stsz(void *r0);           /* SZ3, a word */
void port_gte_stsxy3(void *r0, void *r1, void *r2);
void port_gte_stopz(void *r0);          /* MAC0, a word */
void port_gte_stotz(void *r0);          /* OTZ, a word */
void port_gte_stsxy3_g4(void *r0);      /* a POLY_G4's corners 0-2 */
void port_gte_stsxy3_gt4(void *r0);     /* a POLY_GT4's */
void port_gte_stsxy3_gt3(void *r0);     /* a POLY_GT3's */
void port_gte_stsxy3_ft3(void *r0);     /* a POLY_FT3's */
void port_gte_stsxy3_ft4(void *r0);     /* a POLY_FT4's */
void port_gte_stsxy3_f4(void *r0);      /* a POLY_F4's */

#ifdef __cplusplus
}
#endif

#endif /* PORT_GTE_MACROS_H */
