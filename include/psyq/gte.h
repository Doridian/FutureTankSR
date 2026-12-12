/* The GTE (coprocessor 2) as inline asm, the way Psy-Q's inline macros
   drive it: our own macros, written from the GTE's documented registers
   and commands and named after Psy-Q's inline-macro API (gte_ldv0,
   gte_rtps, gte_stsxy, ...).  The game's GTE code is compiled C using
   such macros (docs/LAYOUT.md, "Objects"): each macro is one asm
   statement, so the compiler can schedule its own code between two of
   them, as the original does.

   Conventions (as Psy-Q's): a macro's argument is a pointer (or, for the
   *dir/lddp forms, a value) the compiler puts in a register of its
   choice; data goes through $12-$14 (t4-t6), which every macro lists as
   clobbered; a command is preceded by two nops (the GTE needs the last
   register write settled) and is emitted as its cop2 word.

   The GTE's registers, as the macros use them:
     data:    $0-$5 V0-V2, $7 OTZ, $8 IR0, $9-$11 IR1-IR3, $12-$14 SXY0-SXY2,
              $19 SZ3, $24 MAC0, $25-$27 MAC1-MAC3
     control: $0-$4 the rotation matrix, $5-$7 the translation,
              $8-$12 the light matrix, $21-$23 the far colour

   Usage: #include "psyq/gte.h", then e.g.
       gte_SetRotMatrix(m); gte_SetTransMatrix(m);
       gte_ldv0(&v); gte_rtps(); gte_stsxy(&xy); gte_stsz(&z);
   Add a macro here (append-only, in its group) when a function needs one:
   find its words in the function's asm, check them against the GTE's
   documented encoding, name it after Psy-Q's macro for that operation. */
#ifndef PSYQ_GTE_H
#define PSYQ_GTE_H

#include "psyq/libgte.h"

#if !defined(M2CTX) && !defined(TARGET_PC)

/* ---- loading the matrices (control registers) ---- */

/* the rotation matrix from a MATRIX: m[3][3] as five words */
#define gte_SetRotMatrix(r0)                                                        \
    __asm__ volatile("lw\t$12, 0(%0)\n\t"                                           \
                     "lw\t$13, 4(%0)\n\t"                                           \
                     "ctc2\t$12, $0\n\t"                                            \
                     "ctc2\t$13, $1\n\t"                                            \
                     "lw\t$12, 8(%0)\n\t"                                           \
                     "lw\t$13, 12(%0)\n\t"                                          \
                     "lw\t$14, 16(%0)\n\t"                                          \
                     "ctc2\t$12, $2\n\t"                                            \
                     "ctc2\t$13, $3\n\t"                                            \
                     "ctc2\t$14, $4"                                                \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13", "$14")

/* the translation from a MATRIX's t[3] */
#define gte_SetTransMatrix(r0)                                                      \
    __asm__ volatile("lw\t$12, 20(%0)\n\t"                                          \
                     "lw\t$13, 24(%0)\n\t"                                          \
                     "ctc2\t$12, $5\n\t"                                            \
                     "lw\t$14, 28(%0)\n\t"                                          \
                     "ctc2\t$13, $6\n\t"                                            \
                     "ctc2\t$14, $7"                                                \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13", "$14")

/* the light matrix from a MATRIX: m[3][3] as five words */
#define gte_SetLightMatrix(r0)                                                      \
    __asm__ volatile("lw\t$12, 0(%0)\n\t"                                           \
                     "lw\t$13, 4(%0)\n\t"                                           \
                     "ctc2\t$12, $8\n\t"                                            \
                     "ctc2\t$13, $9\n\t"                                            \
                     "lw\t$12, 8(%0)\n\t"                                           \
                     "lw\t$13, 12(%0)\n\t"                                          \
                     "lw\t$14, 16(%0)\n\t"                                          \
                     "ctc2\t$12, $10\n\t"                                           \
                     "ctc2\t$13, $11\n\t"                                           \
                     "ctc2\t$14, $12"                                               \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13", "$14")

/* the translation from three words (a VECTOR, or a MATRIX's t) */
#define gte_ldtr_v(r0)                                                              \
    __asm__ volatile("lw\t$12, 0(%0)\n\t"                                           \
                     "lw\t$13, 4(%0)\n\t"                                           \
                     "lw\t$14, 8(%0)\n\t"                                           \
                     "ctc2\t$12, $5\n\t"                                            \
                     "ctc2\t$13, $6\n\t"                                            \
                     "ctc2\t$14, $7"                                                \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13", "$14")

/* the far colour from three halfwords, sign-extended (an SVECTOR) */
#define gte_ldfc_sv(r0)                                                             \
    __asm__ volatile("lh\t$12, 0(%0)\n\t"                                           \
                     "lh\t$13, 2(%0)\n\t"                                           \
                     "lh\t$14, 4(%0)\n\t"                                           \
                     "ctc2\t$12, $21\n\t"                                           \
                     "ctc2\t$13, $22\n\t"                                           \
                     "ctc2\t$14, $23"                                               \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13", "$14")

/* ---- reading the matrices back ---- */

/* the translation into three words */
#define gte_sttr(r0)                                                                \
    __asm__ volatile("cfc2\t$12, $5\n\t"                                            \
                     "cfc2\t$13, $6\n\t"                                            \
                     "cfc2\t$14, $7\n\t"                                            \
                     "sw\t$12, 0(%0)\n\t"                                           \
                     "sw\t$13, 4(%0)\n\t"                                           \
                     "sw\t$14, 8(%0)"                                               \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13", "$14", "memory")

/* ---- loading vectors (data registers) ---- */

/* V0 from an SVECTOR */
#define gte_ldv0(r0)                                                                \
    __asm__ volatile("lwc2\t$0, 0(%0)\n\t"                                          \
                     "lwc2\t$1, 4(%0)"                                              \
                     :                                                              \
                     : "r"(r0))

/* V0, V1, V2 from three SVECTORs */
#define gte_ldv3(r0, r1, r2)                                                        \
    __asm__ volatile("lwc2\t$0, 0(%0)\n\t"                                          \
                     "lwc2\t$1, 4(%0)\n\t"                                          \
                     "lwc2\t$2, 0(%1)\n\t"                                          \
                     "lwc2\t$3, 4(%1)\n\t"                                          \
                     "lwc2\t$4, 0(%2)\n\t"                                          \
                     "lwc2\t$5, 4(%2)"                                              \
                     :                                                              \
                     : "r"(r0), "r"(r1), "r"(r2))

/* V0 from a VECTOR (its words' low halves) */
#define gte_ldlv0(r0)                                                               \
    __asm__ volatile("lhu\t$13, 4(%0)\n\t"                                          \
                     "lhu\t$12, 0(%0)\n\t"                                          \
                     "sll\t$13, $13, 16\n\t"                                        \
                     "or\t$12, $12, $13\n\t"                                        \
                     "mtc2\t$12, $0\n\t"                                            \
                     "lwc2\t$1, 8(%0)"                                              \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13")

/* IR1-IR3 from a column of a MATRIX's m (m[0][i], m[1][i], m[2][i]) */
#define gte_ldclmv(r0)                                                              \
    __asm__ volatile("lhu\t$12, 0(%0)\n\t"                                          \
                     "lhu\t$13, 6(%0)\n\t"                                          \
                     "lhu\t$14, 12(%0)\n\t"                                         \
                     "mtc2\t$12, $9\n\t"                                            \
                     "mtc2\t$13, $10\n\t"                                           \
                     "mtc2\t$14, $11"                                               \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13", "$14")

/* IR1-IR3 from three halfwords, sign-extended (an SVECTOR) */
#define gte_ldsv_s(r0)                                                              \
    __asm__ volatile("lh\t$12, 0(%0)\n\t"                                           \
                     "lh\t$13, 2(%0)\n\t"                                           \
                     "lh\t$14, 4(%0)\n\t"                                           \
                     "mtc2\t$12, $9\n\t"                                            \
                     "mtc2\t$13, $10\n\t"                                           \
                     "mtc2\t$14, $11"                                               \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13", "$14")

/* IR0 from a value (the interpolation factor, 4096 = 1.0) */
#define gte_lddp(r0) __asm__ volatile("mtc2\t%0, $8" : : "r"(r0))

/* ---- commands ---- */

#define GTE_COMMAND(word) __asm__ volatile("nop\n\tnop\n\t.word\t" #word)

#define gte_rtps() GTE_COMMAND(0x4A180001)   /* perspective transform of V0 */
#define gte_rtpt() GTE_COMMAND(0x4A280030)   /* ... of V0-V2 */
#define gte_nclip() GTE_COMMAND(0x4B400006)  /* normal clip of SXY0-SXY2 */
#define gte_avsz3() GTE_COMMAND(0x4B58002D)  /* average of SZ1-SZ3 */
#define gte_avsz4() GTE_COMMAND(0x4B68002E)  /* average of SZ0-SZ3 */
#define gte_intpl() GTE_COMMAND(0x4A980011)  /* IR towards the far colour by IR0 */
#define gte_rtv0() GTE_COMMAND(0x4A486012)   /* rotation * V0 */
#define gte_rtv0tr() GTE_COMMAND(0x4A480012) /* rotation * V0 + translation */
#define gte_rtir() GTE_COMMAND(0x4A49E012)   /* rotation * IR */
#define gte_llv0() GTE_COMMAND(0x4A4A6012)   /* light matrix * V0 */
#define gte_llv0tr() GTE_COMMAND(0x4A4A0012) /* light matrix * V0 + translation */

/* ---- storing results ---- */

/* IR1-IR3 into a column of a MATRIX's m */
#define gte_stclmv(r0)                                                              \
    __asm__ volatile("mfc2\t$12, $9\n\t"                                            \
                     "mfc2\t$13, $10\n\t"                                           \
                     "mfc2\t$14, $11\n\t"                                           \
                     "sh\t$12, 0(%0)\n\t"                                           \
                     "sh\t$13, 6(%0)\n\t"                                           \
                     "sh\t$14, 12(%0)"                                              \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13", "$14", "memory")

/* IR1-IR3 into an SVECTOR */
#define gte_stsv(r0)                                                                \
    __asm__ volatile("mfc2\t$12, $9\n\t"                                            \
                     "mfc2\t$13, $10\n\t"                                           \
                     "mfc2\t$14, $11\n\t"                                           \
                     "sh\t$12, 0(%0)\n\t"                                           \
                     "sh\t$13, 2(%0)\n\t"                                           \
                     "sh\t$14, 4(%0)"                                               \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13", "$14", "memory")

/* IR1-IR3 into a VECTOR */
#define gte_stlvl(r0)                                                               \
    __asm__ volatile("swc2\t$9, 0(%0)\n\t"                                          \
                     "swc2\t$10, 4(%0)\n\t"                                         \
                     "swc2\t$11, 8(%0)"                                             \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "memory")

/* MAC1-MAC3 into a VECTOR */
#define gte_stlvnl(r0)                                                              \
    __asm__ volatile("swc2\t$25, 0(%0)\n\t"                                         \
                     "swc2\t$26, 4(%0)\n\t"                                         \
                     "swc2\t$27, 8(%0)"                                             \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "memory")

/* SXY2 (the last screen position) into a DVECTOR or word */
#define gte_stsxy(r0) __asm__ volatile("swc2\t$14, 0(%0)" : : "r"(r0) : "memory")

/* SZ3 (the last depth) into a word */
#define gte_stsz(r0) __asm__ volatile("swc2\t$19, 0(%0)" : : "r"(r0) : "memory")

/* SXY0-SXY2 (the three screen positions) into three DVECTORs or words */
#define gte_stsxy3(r0, r1, r2)                                                      \
    __asm__ volatile("swc2\t$12, 0(%0)\n\t"                                         \
                     "swc2\t$13, 0(%1)\n\t"                                         \
                     "swc2\t$14, 0(%2)"                                             \
                     :                                                              \
                     : "r"(r0), "r"(r1), "r"(r2)                                    \
                     : "memory")

/* MAC0 (the normal clip's result) into a word */
#define gte_stopz(r0) __asm__ volatile("swc2\t$24, 0(%0)" : : "r"(r0) : "memory")

/* OTZ (the average depth) into a word */
#define gte_stotz(r0) __asm__ volatile("swc2\t$7, 0(%0)" : : "r"(r0) : "memory")

/* SXY0-SXY2 into a POLY_G4's (or POLY_G3's) first three corners */
#define gte_stsxy3_g4(r0)                                                           \
    __asm__ volatile("swc2\t$12, 8(%0)\n\t"                                         \
                     "swc2\t$13, 16(%0)\n\t"                                        \
                     "swc2\t$14, 24(%0)"                                            \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "memory")
/* SXY0-SXY2 into a POLY_GT3's (or POLY_GT4's) three corners */
#define gte_stsxy3_gt3(r0) gte_stsxy3_gt4(r0)
/* SXY0-SXY2 into a POLY_GT4's (or POLY_GT3's) first three corners */
#define gte_stsxy3_gt4(r0)                                                          \
    __asm__ volatile("swc2\t$12, 8(%0)\n\t"                                         \
                     "swc2\t$13, 20(%0)\n\t"                                        \
                     "swc2\t$14, 32(%0)"                                            \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "memory")

/* the same into a POLY_FT3's or POLY_FT4's (their corners are as far apart) */
#define gte_stsxy3_ft3(r0) gte_stsxy3_g4(r0)
#define gte_stsxy3_ft4(r0) gte_stsxy3_g4(r0)

/* SXY0-SXY2 into a POLY_F3's or POLY_F4's first three corners */
#define gte_stsxy3_f4(r0)                                                           \
    __asm__ volatile("swc2\t$12, 8(%0)\n\t"                                         \
                     "swc2\t$13, 12(%0)\n\t"                                        \
                     "swc2\t$14, 16(%0)"                                            \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "memory")

#elif defined(TARGET_PC)

/* The port: each macro calls its function in port/include/psx_gte_api.h
   (port/gte implements them), one to one, the argument cast to what the
   asm reads or writes; the corners of a primitive by their fields, since
   the port's primitives have a wider tag (include/psyq/libgpu.h). */
#include "psx_gte_api.h"

#define gte_SetRotMatrix(r0) port_gte_SetRotMatrix((const MATRIX *) (r0))
#define gte_SetTransMatrix(r0) port_gte_SetTransMatrix((const MATRIX *) (r0))
#define gte_SetLightMatrix(r0) port_gte_SetLightMatrix((const MATRIX *) (r0))
#define gte_ldtr_v(r0) port_gte_ldtr_v((const s32 *) (r0))
#define gte_ldfc_sv(r0) port_gte_ldfc_sv((const s16 *) (r0))
#define gte_sttr(r0) port_gte_sttr((s32 *) (r0))
#define gte_ldv0(r0) port_gte_ldv0((const SVECTOR *) (r0))
#define gte_ldv3(r0, r1, r2) \
    port_gte_ldv3((const SVECTOR *) (r0), (const SVECTOR *) (r1), (const SVECTOR *) (r2))
#define gte_ldlv0(r0) port_gte_ldlv0((const VECTOR *) (r0))
#define gte_ldclmv(r0) port_gte_ldclmv((const s16 *) (r0))
#define gte_ldsv_s(r0) port_gte_ldsv_s((const s16 *) (r0))
#define gte_lddp(r0) port_gte_lddp(r0)
#define gte_rtps() port_gte_rtps()
#define gte_rtpt() port_gte_rtpt()
#define gte_nclip() port_gte_nclip()
#define gte_avsz3() port_gte_avsz3()
#define gte_avsz4() port_gte_avsz4()
#define gte_intpl() port_gte_intpl()
#define gte_rtv0() port_gte_rtv0()
#define gte_rtv0tr() port_gte_rtv0tr()
#define gte_rtir() port_gte_rtir()
#define gte_llv0() port_gte_llv0()
#define gte_llv0tr() port_gte_llv0tr()
#define gte_stclmv(r0) port_gte_stclmv((s16 *) (r0))
#define gte_stsv(r0) port_gte_stsv((SVECTOR *) (r0))
#define gte_stlvl(r0) port_gte_stlvl((s32 *) (r0))
#define gte_stlvnl(r0) port_gte_stlvnl((s32 *) (r0))
#define gte_stsxy(r0) port_gte_stsxy(r0)
#define gte_stsz(r0) port_gte_stsz(r0)
#define gte_stsxy3(r0, r1, r2) port_gte_stsxy3(r0, r1, r2)
#define gte_stopz(r0) port_gte_stopz(r0)
#define gte_stotz(r0) port_gte_stotz(r0)
#define gte_stsxy3_g4(r0) port_gte_stsxy3(&(r0)->x0, &(r0)->x1, &(r0)->x2)
#define gte_stsxy3_gt4(r0) port_gte_stsxy3(&(r0)->x0, &(r0)->x1, &(r0)->x2)
#define gte_stsxy3_gt3(r0) gte_stsxy3_gt4(r0)
#define gte_stsxy3_ft3(r0) gte_stsxy3_g4(r0)
#define gte_stsxy3_ft4(r0) gte_stsxy3_g4(r0)
#define gte_stsxy3_f4(r0) port_gte_stsxy3(&(r0)->x0, &(r0)->x1, &(r0)->x2)

#else /* M2CTX: no GTE */

#define gte_SetRotMatrix(r0)
#define gte_SetTransMatrix(r0)
#define gte_SetLightMatrix(r0)
#define gte_ldtr_v(r0)
#define gte_ldfc_sv(r0)
#define gte_sttr(r0)
#define gte_ldv0(r0)
#define gte_ldv3(r0, r1, r2)
#define gte_ldlv0(r0)
#define gte_ldclmv(r0)
#define gte_ldsv_s(r0)
#define gte_lddp(r0)
#define gte_rtps()
#define gte_rtpt()
#define gte_nclip()
#define gte_avsz3()
#define gte_avsz4()
#define gte_intpl()
#define gte_rtv0()
#define gte_rtv0tr()
#define gte_rtir()
#define gte_llv0()
#define gte_llv0tr()
#define gte_stclmv(r0)
#define gte_stsv(r0)
#define gte_stlvl(r0)
#define gte_stlvnl(r0)
#define gte_stsxy(r0)
#define gte_stsz(r0)
#define gte_stsxy3(r0, r1, r2)
#define gte_stopz(r0)
#define gte_stotz(r0)
#define gte_stsxy3_g4(r0)
#define gte_stsxy3_gt4(r0)
#define gte_stsxy3_gt3(r0)
#define gte_stsxy3_ft3(r0)
#define gte_stsxy3_ft4(r0)
#define gte_stsxy3_f4(r0)

#endif

#endif /* PSYQ_GTE_H */
