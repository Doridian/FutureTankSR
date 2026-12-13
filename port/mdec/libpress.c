/* FutureTankSR: Psy-Q's LIBPRESS as the game calls it (include/psyq/
   libpress.h), over the MDEC (mdec.h) and DecDCTvlc (vlc.h).  Written
   from the library's documented interface and from what the game's copy
   of it (asm/libpress/) does; port/mdec/README.md, "libpress".

   The MDEC runs at once: DecDCTin hands it its words, DecDCTout takes
   the pixels and its callback runs when the transfer would have ended
   (from the caller's thread, not an interrupt).  A DecDCTout the callback
   starts runs after the callback returns, not inside it, so a movie's
   slices don't nest.  A DecDCTout asking for more than the MDEC has
   waits, as the DMA would, until a DecDCTin brings the rest. */
#include "common.h"
#include "psyq/libpress.h"

#include "libpress_port.h"
#include "mdec.h"
#include "vlc.h"

#include <string.h>

static PsxMdec mdec;
static PsxVlc vlc;
static int initialised;

/* libpress's tables (its .data): what DecDCTReset uploads, what
   DecDCTPutEnv changes */
static u8 env_iq[2][64];
static s16 env_dct[64];

static void (*in_callback)(void);
static void (*out_callback)(void);

/* the DecDCTout waiting to finish */
static struct {
    u32 *buf;
    size_t words, done;
    int active;
} out_req;
static int dispatching;

static void init(void) {
    if (initialised)
        return;
    initialised = 1;
    psx_mdec_init(&mdec);
    psx_vlc_init(&vlc);
    psx_mdec_default_iq(env_iq[0]);
    psx_mdec_default_iq(env_iq[1]);
    psx_mdec_default_idct(env_dct);
}

PsxMdec *libpress_port_mdec(void) {
    init();
    return &mdec;
}

void libpress_port_shutdown(void) {
    if (initialised)
        psx_mdec_free(&mdec);
    initialised = 0;
    in_callback = out_callback = NULL;
    memset(&out_req, 0, sizeof out_req);
}

static void upload_iq(void) {
    u32 w[33];
    w[0] = 0x40000001; /* both tables */
    for (int i = 0; i < 32; i++) {
        const u8 *b = &env_iq[i >> 4][(i & 15) * 4];
        w[1 + i] = b[0] | (u32)b[1] << 8 | (u32)b[2] << 16 | (u32)b[3] << 24;
    }
    psx_mdec_write(&mdec, w, 33);
}

static void upload_idct(void) {
    u32 w[33];
    w[0] = 0x60000000;
    for (int i = 0; i < 32; i++)
        w[1 + i] = (u16)env_dct[2 * i] | (u32)(u16)env_dct[2 * i + 1] << 16;
    psx_mdec_write(&mdec, w, 33);
}

/* the waiting DecDCTout, as far as the MDEC's pixels go; its callback
   when it's done, and any DecDCTout that starts, until none is left */
static void run_out(void) {
    if (dispatching)
        return;
    dispatching = 1;
    while (out_req.active) {
        size_t from = out_req.done;
        out_req.done += psx_mdec_read(&mdec, out_req.buf + out_req.done, out_req.words - out_req.done);
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
        /* (a big-endian host: memory holds the pixels as halfwords in the
           host's order, two to a word, as LoadImage takes them) */
        for (size_t i = from; i < out_req.done; i++) {
            u32 w = out_req.buf[i];
            u16 h[2] = {(u16)w, (u16)(w >> 16)};
            memcpy(&out_req.buf[i], h, 4);
        }
#else
        (void)from;
#endif
        if (out_req.done < out_req.words)
            break; /* waits for more input */
        out_req.active = 0;
        if (out_callback)
            out_callback();
    }
    dispatching = 0;
}

void DecDCTReset(s32 mode) {
    init();
    if (mode == 0) {
        /* ResetCallback(): libpress's two callbacks with the rest */
        in_callback = out_callback = NULL;
    }
    if (mode != 0 && mode != 1)
        return; /* libpress prints an error */
    psx_mdec_reset(&mdec);
    out_req.active = 0;
    if (mode == 0) {
        upload_iq();
        upload_idct();
    }
}

DECDCTENV *DecDCTGetEnv(DECDCTENV *env) {
    init();
    memcpy(env->iq_y, env_iq[0], 64);
    memcpy(env->iq_c, env_iq[1], 64);
    memcpy(env->dct, env_dct, sizeof env->dct);
    return env;
}

/* the quantization tables only: libpress uploads its IDCT matrix as it
   is, whatever env->dct holds */
DECDCTENV *DecDCTPutEnv(DECDCTENV *env) {
    init();
    memcpy(env_iq[0], env->iq_y, 64);
    memcpy(env_iq[1], env->iq_c, 64);
    upload_iq();
    upload_idct();
    return env;
}

/* the run-level data's size in words: the frame's first halfword */
s32 DecDCTBufSize(u32 *bs) {
    const u8 *b = (const u8 *)bs; /* (the disc's bytes, little-endian) */
    return (s32)(b[0] | b[1] << 8);
}

/* mode bit 0: 24-bit (else 15-bit); bit 1: bit 15 set on every pixel */
void DecDCTin(u32 *buf, s32 mode) {
    init();
    if (mode & 1)
        buf[0] &= ~0x08000000u;
    else
        buf[0] |= 0x08000000u;
    if (mode & 2)
        buf[0] |= 0x02000000u;
    else
        buf[0] &= ~0x02000000u;
    /* the command, then DMA0 in blocks of 32 words */
    psx_mdec_write(&mdec, buf, 1);
    psx_mdec_write(&mdec, buf + 1, (buf[0] & 0xFFFF) >> 5 << 5);
    if (in_callback)
        in_callback();
    run_out();
}

/* size in words, DMA1 in blocks of 32 */
void DecDCTout(u32 *buf, s32 size) {
    init();
    out_req.buf = buf;
    out_req.words = (size_t)((u32)size >> 5 << 5);
    out_req.done = 0;
    out_req.active = 1;
    run_out();
}

s32 DecDCTinSync(s32 mode) {
    (void)mode;
    return 0; /* the input is always taken at once */
}

s32 DecDCToutSync(s32 mode) {
    if (mode)
        return out_req.active;
    return 0; /* the PlayStation's would wait (and time out): nothing more comes here */
}

s32 DecDCTinCallback(void (*func)(void)) {
    in_callback = func;
    return 0;
}

s32 DecDCToutCallback(void (*func)(void)) {
    out_callback = func;
    return 0;
}

s32 DecDCTvlc(u32 *bs, u32 *buf) {
    init();
    return psx_vlc_decode(&vlc, bs, buf);
}

s32 DecDCTvlcSize(s32 size) {
    init();
    return (s32)psx_vlc_size(&vlc, size);
}
