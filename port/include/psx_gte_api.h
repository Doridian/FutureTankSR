/* FutureTankSR: the GTE (the PlayStation's coprocessor 2) as the port's
   game code calls it.  include/psyq/gte.h's macros (gte_ldv0, gte_rtps,
   ...) are inline asm on the PlayStation; under TARGET_PC each calls
   port_gte_<the same name> here, one to one, with the macro's
   argument cast to the type the asm reads or writes (docs/PORT.md, "The
   GTE").  port/gte (library psx_gte) implements them over a GTE state of
   its own, bit-exact; until it is built, port/psyq/stub_gte.c has stubs that do nothing.

   Each function does what its macro's instructions do, in order: a load
   writes the GTE's registers, a command runs (with its flags, saturation
   and the divider as the hardware has them), a store reads the registers.
   The registers are the macros' (gte.h's comment): data $0-$5 V0-V2, $7
   OTZ, $8 IR0, $9-$11 IR1-IR3, $12-$14 SXY0-SXY2, $19 SZ3, $24 MAC0,
   $25-$27 MAC1-MAC3; control $0-$4 the rotation, $5-$7 the translation,
   $8-$12 the light matrix, $21-$23 the far colour.

   A "word" store writes 32 bits wherever the game points (an s32, a
   DVECTOR, a primitive's x/y pair: the caller's type, as on the
   PlayStation).  Not part of the game's C: no Sony code here, only the
   GTE's documented registers and commands. */
#ifndef PSX_GTE_API_H
#define PSX_GTE_API_H

#include "psyq/libgte.h"

/* ---- loading the matrices (control registers) ---- */
void port_gte_SetRotMatrix(const MATRIX *m);   /* m->m: the rotation, control $0-$4 */
void port_gte_SetTransMatrix(const MATRIX *m); /* m->t: the translation, $5-$7 */
void port_gte_SetLightMatrix(const MATRIX *m); /* m->m: the light matrix, $8-$12 */
void port_gte_ldtr_v(const s32 *t);            /* three words: the translation */
void port_gte_ldfc_sv(const s16 *c);           /* three halfwords, sign-extended: the far colour */

/* ---- reading the matrices back ---- */
void port_gte_sttr(s32 *t);                    /* the translation into three words */

/* ---- loading vectors (data registers) ---- */
void port_gte_ldv0(const SVECTOR *v);          /* V0 */
void port_gte_ldv3(const SVECTOR *v0, const SVECTOR *v1, const SVECTOR *v2); /* V0-V2 */
void port_gte_ldlv0(const VECTOR *v);          /* V0 from a VECTOR's words' low halves */
void port_gte_ldclmv(const s16 *m);            /* IR1-IR3 from m[0], m[3], m[6] (a MATRIX's column) */
void port_gte_ldsv_s(const s16 *v);            /* IR1-IR3 from three halfwords, sign-extended */
void port_gte_lddp(s32 ir0);                   /* IR0 */

/* ---- commands ---- */
void port_gte_rtps(void);   /* 0x4A180001: perspective transform of V0 */
void port_gte_rtpt(void);   /* 0x4A280030: ... of V0-V2 */
void port_gte_nclip(void);  /* 0x4B400006: normal clip of SXY0-SXY2 */
void port_gte_avsz3(void);  /* 0x4B58002D: average of SZ1-SZ3 */
void port_gte_avsz4(void);  /* 0x4B68002E: average of SZ0-SZ3 */
void port_gte_intpl(void);  /* 0x4A980011: IR towards the far colour by IR0 */
void port_gte_rtv0(void);   /* 0x4A486012: rotation * V0 */
void port_gte_rtv0tr(void); /* 0x4A480012: rotation * V0 + translation */
void port_gte_rtir(void);   /* 0x4A49E012: rotation * IR */
void port_gte_llv0(void);   /* 0x4A4A6012: light matrix * V0 */
void port_gte_llv0tr(void); /* 0x4A4A0012: light matrix * V0 + translation */

/* ---- storing results ---- */
void port_gte_stclmv(s16 *m);   /* IR1-IR3 into m[0], m[3], m[6] (a MATRIX's column) */
void port_gte_stsv(SVECTOR *v); /* IR1-IR3 into vx, vy, vz (pad untouched) */
void port_gte_stlvl(s32 *v);    /* IR1-IR3 into three words */
void port_gte_stlvnl(s32 *v);   /* MAC1-MAC3 into three words */
void port_gte_stsxy(void *w);   /* SXY2 into a word */
void port_gte_stsz(void *w);    /* SZ3 into a word */
void port_gte_stsxy3(void *w0, void *w1, void *w2); /* SXY0-SXY2 into three words */
void port_gte_stopz(void *w);   /* MAC0 into a word */
void port_gte_stotz(void *w);   /* OTZ into a word */

#endif /* PSX_GTE_API_H */
