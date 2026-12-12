/* FutureTankSR: LIBPRESS (the MDEC, the movies) for the port: stubs, from
   the documented interface (include/psyq/libpress.h), until the MDEC
   decoder is written (docs/ROADMAP.md, phase 6). */
#include "common.h"
#include "psyq/libpress.h"
#include "port.h"

static DECDCTENV dct_env;

void DecDCTReset(s32 mode) {
    (void) mode;
}

DECDCTENV *DecDCTGetEnv(DECDCTENV *env) {
    *env = dct_env;
    return env;
}

DECDCTENV *DecDCTPutEnv(DECDCTENV *env) {
    dct_env = *env;
    return env;
}

/* the size of the frame the bitstream decodes to: 0 here, no frame */
s32 DecDCTBufSize(u32 *bs) {
    (void) bs;
    PORT_STUB();
    return 0;
}

void DecDCTin(u32 *buf, s32 mode) {
    (void) buf;
    (void) mode;
    PORT_STUB();
}

void DecDCTout(u32 *buf, s32 size) {
    (void) buf;
    (void) size;
    PORT_STUB();
}

s32 DecDCTinSync(s32 mode) {
    (void) mode;
    return 0;
}

s32 DecDCToutSync(s32 mode) {
    (void) mode;
    return 0;
}

s32 DecDCTinCallback(void (*func)(void)) {
    (void) func;
    return 0;
}

s32 DecDCToutCallback(void (*func)(void)) {
    (void) func;
    PORT_STUB();
    return 0;
}

s32 DecDCTvlc(u32 *bs, u32 *buf) {
    (void) bs;
    (void) buf;
    PORT_STUB();
    return 0;
}

s32 DecDCTvlcSize(s32 size) {
    return size;
}
