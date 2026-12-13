/*
 * The few names Mednafen's src/psx/mdec.cpp and cdc.cpp take from the rest
 * of Mednafen, defined for tools/src/mdec_oracle_mednafen.cpp and
 * tools/src/xa_oracle_mednafen.cpp, which compile those files on their
 * own, and its GPU (gpu_core.cpp, gpu_polygon.cpp, gpu_line.cpp,
 * gpu_sprite.cpp) for tools/src/gpu_oracle_mednafen.cpp
 * (tools/get_av_oracles.sh fetches them).  Test tools only.
 */
#ifndef MEDNAFEN_SHIM_PSX_H
#define MEDNAFEN_SHIM_PSX_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <assert.h>
#include <stdlib.h>

typedef int8_t int8;
typedef int16_t int16;
typedef int32_t int32;
typedef int64_t int64;
typedef uint8_t uint8;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef uint64_t uint64;
typedef int32 pscpu_timestamp_t;

#define INLINE inline
#define NO_INLINE __attribute__((noinline))
#define MDFN_COLD
#define MDFN_FASTCALL
#define MDFN_LIKELY(x) (x)
#define MDFN_UNLIKELY(x) (x)
#define MDAP(x) (&(x)[0][0])

/* save states: compiled to nothing */
struct StateMem;
#define SFORMAT int
#define SFVAR(...) 0
#define SFVARN(...) 0
#define SFPTR32(...) 0
#define SFPTR16(...) 0
#define SFPTR8(...) 0
#define SFEND 0
#define MDFNSS_StateAction(...) ((void) StateRegs)

/* the GPU's: its interrupts, timers and video output are not drawn here */
#define MDFN_HIDE
#define MDFN_NOWARN_UNUSED
struct EmulateSpecStruct;
struct MDFN_Surface;
struct MDFN_Rect;
struct MDFNGI;
enum { IRQ_GPU, IRQ_VBLANK };
#define IRQ_Assert(...) ((void) 0)
#define TIMER_SetVBlank(...) ((void) 0)

#define PSX_DBG(...) ((void) 0)
#define PSX_WARNING(...) ((void) 0)

static inline int32 sign_x_to_s32(int bits, uint32 v) {
    return (int32) (v << (32 - bits)) >> (32 - bits);
}
static inline int16 sign_10_to_s16(uint16 v) {
    return (int16) (uint16) (v << 6) >> 6;
}
template<bool aligned> static inline uint32 MDFN_de32lsb(const void *p) {
    uint32 v;
    memcpy(&v, p, 4);
    return v;
}
template<bool aligned> static inline void MDFN_en16lsb(void *p, uint16 v) {
    memcpy(p, &v, 2);
}
template<typename T> static inline void clamp(T *v, T lo, T hi) {
    if (*v < lo) *v = lo;
    if (*v > hi) *v = hi;
}

#endif
