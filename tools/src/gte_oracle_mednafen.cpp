/*
 * Mednafen's GTE (build/tools/gte_oracles/mednafen/src/psx/gte.cpp, from
 * tools/get_gte_oracles.sh), compiled on its own for tools/src/gte_oracle.c:
 * its PSXDEV_GTE_TESTING mode, with the few names it takes from the rest
 * of Mednafen defined here, and a C interface.  A test tool only.
 */
#include <stdint.h>
#include <string.h>
#include <algorithm>

typedef int8_t int8;
typedef int16_t int16;
typedef int32_t int32;
typedef int64_t int64;
typedef uint8_t uint8;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef uint64_t uint64;

#define INLINE inline
#define MDFN_COLD
#define MDFN_NOWARN_UNUSED __attribute__((unused))

static inline uint32 MDFN_lzcount32(uint32 v) {
    return v ? (uint32) __builtin_clz(v) : 32;
}

/* GTE_StateAction's save states: compiled to nothing */
struct StateMem;
#define SFORMAT int
#define SFVAR(x) 0
#define SFVARN(x, n) 0
#define SFEND 0
#define MDFNSS_StateAction(...) ((void) StateRegs)

#define PSXDEV_GTE_TESTING 1
#include "gte.cpp"

extern "C" {

void med_gte_init(void) {
    GTE_Init();
    GTE_Power();
}

void med_gte_power(void) {
    GTE_Power();
}

uint32_t med_gte_read_data(unsigned r) {
    return GTE_ReadDR(r);
}

void med_gte_write_data(unsigned r, uint32_t v) {
    GTE_WriteDR(r, v);
}

uint32_t med_gte_read_ctrl(unsigned r) {
    return GTE_ReadCR(r);
}

void med_gte_write_ctrl(unsigned r, uint32_t v) {
    GTE_WriteCR(r, v);
}

void med_gte_op(uint32_t cmd) {
    GTE_Instruction(cmd);
}

/* the divider alone: its quotient, and whether it overflowed */
uint32_t med_gte_divide(uint16_t h, uint16_t sz, int *overflow) {
    uint32_t q;
    FLAGS = 0;
    q = Divide(h, sz);
    *overflow = (FLAGS >> 17) & 1;
    return q;
}

}
