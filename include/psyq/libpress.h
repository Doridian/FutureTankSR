/* Psy-Q's MDEC library (LIBPRESS), as the game uses it (the movies): our
   own declarations, from the documented interface. */
#ifndef PSYQ_LIBPRESS_H
#define PSYQ_LIBPRESS_H

#include "common.h"

typedef struct DECDCTENV {
    u8 iq_y[64];
    u8 iq_c[64];
    s16 dct[64];
} DECDCTENV;

void DecDCTReset(s32 mode);
DECDCTENV *DecDCTGetEnv(DECDCTENV *env);
DECDCTENV *DecDCTPutEnv(DECDCTENV *env);
s32 DecDCTBufSize(u32 *bs);
void DecDCTin(u32 *buf, s32 mode);
void DecDCTout(u32 *buf, s32 size);
s32 DecDCTinSync(s32 mode);
s32 DecDCToutSync(s32 mode);
s32 DecDCTinCallback(void (*func)(void));
s32 DecDCToutCallback(void (*func)(void));
s32 DecDCTvlc(u32 *bs, u32 *buf);
s32 DecDCTvlcSize(s32 size);

#endif /* PSYQ_LIBPRESS_H */
