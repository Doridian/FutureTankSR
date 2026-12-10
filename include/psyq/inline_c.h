/* The GTE's instructions as inline assembly: Psy-Q's documented gte_*
   macros (the library reference's "GTE inline functions"), our own
   definitions.  Each is what the game's code shows: the loads and stores
   take an address in a register ("r"), and a command is preceded by two
   nops, as Psy-Q's are.  The commands are the mnemonics of
   gte_macros.inc, which the build's assembler includes (maspsx's
   --macro-inc, through macro.inc). */
#ifndef PSYQ_INLINE_C_H
#define PSYQ_INLINE_C_H

/* set the light matrix from a MATRIX's m */
#define gte_SetLightMatrix(r0) \
    __asm__ volatile("lw $12, 0(%0); lw $13, 4(%0); ctc2 $12, $8; ctc2 $13, $9; " \
                     "lw $12, 8(%0); lw $13, 12(%0); lw $14, 16(%0); " \
                     "ctc2 $12, $10; ctc2 $13, $11; ctc2 $14, $12" \
                     : \
                     : "r"(r0) \
                     : "$12", "$13", "$14")

/* load one vector (SVECTOR) into V0 */
#define gte_ldv0(r0) \
    __asm__ volatile("lwc2 $0, 0(%0); lwc2 $1, 4(%0)" : : "r"(r0))

/* load three vectors into V0, V1, V2 */
#define gte_ldv3(r0, r1, r2) \
    __asm__ volatile("lwc2 $0, 0(%0); lwc2 $1, 4(%0); lwc2 $2, 0(%1); lwc2 $3, 4(%1); " \
                     "lwc2 $4, 0(%2); lwc2 $5, 4(%2)" \
                     : \
                     : "r"(r0), "r"(r1), "r"(r2))

/* the perspective transformation of V0, and of V0..V2 */
#define gte_rtps() __asm__ volatile("nop; nop; rtps")
#define gte_rtpt() __asm__ volatile("nop; nop; rtpt")

/* V0 times the light matrix, into IR1..IR3 */
#define gte_llv0() __asm__ volatile("nop; nop; mvmva 1, 1, 0, 3, 0")

/* the normal clipping of the three screen points */
#define gte_nclip() __asm__ volatile("nop; nop; nclip")

/* the average of three Z values */
#define gte_avsz3() __asm__ volatile("nop; nop; avsz3")

/* store SXY2 */
#define gte_stsxy(r0) __asm__ volatile("swc2 $14, 0(%0)" : : "r"(r0) : "memory")

/* store SXY0..SXY2 at three addresses */
#define gte_stsxy3(r0, r1, r2) \
    __asm__ volatile("swc2 $12, 0(%0); swc2 $13, 0(%1); swc2 $14, 0(%2)" \
                     : \
                     : "r"(r0), "r"(r1), "r"(r2) \
                     : "memory")

/* store SZ3 */
#define gte_stsz(r0) __asm__ volatile("swc2 $19, 0(%0)" : : "r"(r0) : "memory")

/* store MAC0 (the normal clipping's result) */
#define gte_stopz(r0) __asm__ volatile("swc2 $24, 0(%0)" : : "r"(r0) : "memory")

/* store IR1..IR3 as a VECTOR's three words */
#define gte_stlvl(r0) \
    __asm__ volatile("swc2 $9, 0(%0); swc2 $10, 4(%0); swc2 $11, 8(%0)" : : "r"(r0) : "memory")

/* store OTZ */
#define gte_stotz(r0) __asm__ volatile("swc2 $7, 0(%0)" : : "r"(r0) : "memory")

#endif /* PSYQ_INLINE_C_H */
