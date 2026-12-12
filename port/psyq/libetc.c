/* FutureTankSR: LIBETC for the port, from the documented interface
   (include/psyq/libetc.h).  The vertical blank is the port's frame: VSync()
   waits for the next one (port_host_vblank: the picture shown, the input
   read, the pace kept), then runs what the interrupt would have, in the
   PlayStation's order (the pad buffers, then VSyncCallback's function). */
#include "common.h"
#include "psyq/libetc.h"
#include "port.h"

void port_libapi_vblank(void);

static void (*vsync_cb)(void);
static u32 vsync_last;

/* one vertical blank: what its interrupt does (and, with --timing, the
   emulator's callbacks due by the end of the frame it ends) */
static void vblank(void) {
    port_timing_vblank(port_vblanks + 1);
    port_host_vblank();
    port_libapi_vblank();
    if (vsync_cb != NULL && port_timing_vsync_callback(port_vblanks) != 0) {
        vsync_cb();
    }
    port_vsync_hooks(); /* the sound and the CD drive (port/host/audio.c) */
}

/* mode 0: the next vertical blank; n > 1: the n-th since the last call
   (counting from the last VSync's); 1: no wait, the horizontal lines since
   the last (0 here: the port has no time within a frame); -1: the
   vertical blanks so far */
s32 VSync(s32 mode) {
    uint32_t v;

    /* --timing: the emulator's call, from its frame to its return's */
    if (port_timing_call(PORT_T_VSYNC, 'E', (long) (u32) mode, NULL)) {
        if (port_timing_call(PORT_T_VSYNC, 'R', -1, &v)) {
            if (mode >= 0) {
                vsync_last = port_vblanks;
            }
            return (s32) v;
        }
    }
    if (mode < 0) {
        return (s32) port_vblanks;
    }
    if (mode == 1) {
        return 0;
    }
    if (mode == 0) {
        vblank();
    } else {
        do {
            vblank();
        } while (port_vblanks - vsync_last < (u32) mode);
    }
    vsync_last = port_vblanks;
    return 0;
}

/* a busy wait's turn (include/common.h): the next vertical blank */
void port_idle(void) {
    vblank();
}

void port_vblank(void) {
    vblank();
}

s32 VSyncCallback(void (*func)(void)) {
    vsync_cb = func;
    return 0;
}

s32 VSyncCallbacks(s32 ch, void (*func)(void)) {
    (void) ch;
    (void) func;
    PORT_STUB();
    return 0;
}

s32 ResetCallback(void) {
    vsync_cb = NULL;
    return 0;
}

s32 StopCallback(void) {
    vsync_cb = NULL;
    return 0;
}

s32 RestartCallback(void) {
    return 0;
}

s32 CheckCallback(void) {
    return 0;
}

void *InterruptCallback(s32 irq, void (*func)(void)) {
    (void) irq;
    (void) func;
    PORT_STUB();
    return NULL;
}

void *DMACallback(s32 dma, void (*func)(void)) {
    (void) dma;
    (void) func;
    PORT_STUB();
    return NULL;
}

s32 GetIntrMask(void) {
    return 0;
}

s32 SetIntrMask(s32 mask) {
    (void) mask;
    return 0;
}

void PadInit(s32 mode) {
    (void) mode;
}

u32 PadRead(s32 id) {
    (void) id;
    return (u16) ~port_pad_buttons(0) | ((u32) (u16) ~port_pad_buttons(1) << 16);
}

void PadStop(void) {
}

/* (SetVideoMode and GetVideoMode: port/gpu/libgpu.c has them) */
