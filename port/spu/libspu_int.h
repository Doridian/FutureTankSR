/* FutureTankSR: what port/spu's libspu.c and libsnd.c share (not the game's
   business).  The types are Psy-Q's documented ones (LIBSPU.H's), as the
   library's code uses them; the state is the library's own variables, named
   by what they do (the PlayStation build's addresses beside them). */
#ifndef PORT_SPU_LIBSPU_INT_H
#define PORT_SPU_LIBSPU_INT_H

#include <stdint.h>

#include "spu.h"

typedef struct SpuVolume {
    int16_t left, right;
} SpuVolume;

typedef struct SpuExtAttr {
    SpuVolume volume;
    int32_t reverb;
    int32_t mix;
} SpuExtAttr;

typedef struct SpuCommonAttr {
    uint32_t mask;
    SpuVolume mvol;
    SpuVolume mvolmode;
    SpuVolume mvolx;
    SpuExtAttr cd;
    SpuExtAttr ext;
} SpuCommonAttr;

#define SPU_COMMON_MVOLL     (1 << 0)
#define SPU_COMMON_MVOLR     (1 << 1)
#define SPU_COMMON_MVOLMODEL (1 << 2)
#define SPU_COMMON_MVOLMODER (1 << 3)
#define SPU_COMMON_CDVOLL    (1 << 6)
#define SPU_COMMON_CDVOLR    (1 << 7)
#define SPU_COMMON_CDREV     (1 << 8)
#define SPU_COMMON_CDMIX     (1 << 9)
#define SPU_COMMON_EXTVOLL   (1 << 10)
#define SPU_COMMON_EXTVOLR   (1 << 11)
#define SPU_COMMON_EXTREV    (1 << 12)
#define SPU_COMMON_EXTMIX    (1 << 13)

/* the SPU's registers, by their offset from 0x1F801C00 */
void libspu_reg_write(unsigned reg, uint16_t value);
uint16_t libspu_reg_read(unsigned reg);
#define SPU_VOICE(v, r) ((unsigned)(v) * 0x10 + (r))

/* libspu's functions libsnd calls */
void SpuSetCommonAttr(SpuCommonAttr *attr);
int32_t _SpuSetAnyVoice(int32_t on_off, uint32_t bits, int32_t reg_lo, int32_t reg_hi);
void _spu_setInTransfer(int32_t mode);
int32_t _spu_getInTransfer(void);
int32_t _SpuInit(int32_t mode);
uint32_t SpuWrite(uint8_t *addr, uint32_t size);
/* also, declared in include/psyq/libsnd.h: SpuInit, SpuQuit,
   SpuSetNoiseVoice, SpuMalloc, SpuFree, SpuInitMalloc,
   SpuSetTransferStartAddr, SpuSetTransferMode, SpuIsTransferCompleted */

#endif /* PORT_SPU_LIBSPU_INT_H */
