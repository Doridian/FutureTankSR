/* FutureTankSR: LIBAPI (the kernel's interface) for the port, written from
   the library's documented interface (include/psyq/libapi.h): the root
   counters on the frame count, events, the pad buffers (the BIOS's files,
   the memory cards', are port/psyq/bu.c). */
#include "common.h"
#include "psyq/libapi.h"
#include "port.h"

/* the scratchpad (include/common.h) */
s64 port_scratchpad[0x100];

void EnterCriticalSection(void) {
}

void ExitCriticalSection(void) {
}

void SetMem(s32 size) {
    (void) size;
}

void InitHeap(u32 *head, u32 size) {
    (void) head;
    (void) size;
}

void FlushCache(void) {
}

/* ---- the root counters ----
   RCntCNT1 counts horizontal syncs: 53738's timing meter reads it within a
   frame.  The port has no time within a frame: the count is the lines of
   the frames so far (263 a frame, NTSC's; 313 PAL's), so a meter reads
   0 for work done between two vertical blanks. */
static u16 rcnt_target[4];

s32 SetRCnt(u32 spec, u16 target, s32 mode) {
    (void) mode;
    rcnt_target[spec & 3] = target;
    return 1;
}

s32 GetRCnt(u32 spec) {
    uint32_t v;

    if (port_timing_call(PORT_T_GETRCNT, 'R', -1, &v)) {
        return (s32) v;
    }
    if ((spec & 3) == 1) {
#if VERSION_EU
        return (s32) ((port_vblanks * 313u) & 0xFFFF);
#else
        return (s32) ((port_vblanks * 263u) & 0xFFFF);
#endif
    }
    PORT_STUB();
    return 0;
}

s32 StartRCnt(u32 spec) {
    (void) spec;
    return 1;
}

s32 StopRCnt(u32 spec) {
    (void) spec;
    return 1;
}

s32 ResetRCnt(u32 spec) {
    (void) spec;
    return 1;
}

/* ---- events: the memory card's (3370's func_80016ED0, 4B16C): an
   event is its descriptor (SwCARD, HwCARD) and spec (EvSpIOE: done,
   EvSpERROR, EvSpTIMOUT: no card, EvSpNEW: a new card).  The cards
   (port/psyq/libcard.c, bu.c) deliver them, before the call that ends
   in one returns, or with --card-timing once due: TestEvent waits for
   them (port_card_wait) ---- */
#define MAX_EVENTS 32

static struct {
    u32 desc;
    s32 spec;
    s32 open;
    s32 pending;
} events[MAX_EVENTS];

s32 OpenEvent(u32 desc, s32 spec, s32 mode, s32 (*func)(void)) {
    s32 i;

    (void) mode;
    if (func != NULL) {
        PORT_STUB();
    }
    for (i = 0; i < MAX_EVENTS; i++) {
        if (!events[i].open) {
            events[i].desc = desc;
            events[i].spec = spec;
            events[i].open = 1;
            events[i].pending = 0;
            return (s32) (0xF1000000u | (u32) i);
        }
    }
    return -1;
}

s32 CloseEvent(s32 event) {
    events[event & (MAX_EVENTS - 1)].open = 0;
    return 1;
}

s32 TestEvent(s32 event) {
    s32 i = event & (MAX_EVENTS - 1);
    uint32_t v;

    if (port_timing_call(PORT_T_TESTEVENT, 'R', -1, &v)) {
        events[i].pending = 0;
        return (s32) v;
    }
    if (!events[i].pending) {
        port_card_wait(); /* (--card-timing: the card's event, once due) */
    }
    if (events[i].pending) {
        events[i].pending = 0;
        return 1;
    }
    return 0;
}

/* nothing would ever deliver it: it doesn't wait */
s32 WaitEvent(s32 event) {
    if (TestEvent(event)) {
        return 1;
    }
    PORT_STUB();
    return 0;
}

s32 EnableEvent(s32 event) {
    (void) event;
    return 1;
}

s32 DisableEvent(s32 event) {
    (void) event;
    return 1;
}

void DeliverEvent(u32 ev1, u32 ev2) {
    s32 i;

    for (i = 0; i < MAX_EVENTS; i++) {
        if (events[i].open && events[i].desc == ev1 && events[i].spec == (s32) ev2) {
            events[i].pending = 1;
        }
    }
}

void UnDeliverEvent(u32 ev1, u32 ev2) {
    s32 i;

    for (i = 0; i < MAX_EVENTS; i++) {
        if (events[i].open && events[i].desc == ev1 && events[i].spec == (s32) ev2) {
            events[i].pending = 0;
        }
    }
}

/* (the BIOS's files, the memory cards' "bu00:": port/psyq/bu.c) */

/* ---- the controllers: InitPAD's two buffers, which the BIOS fills at each
   vertical blank (port_libapi_vblank) as the pad answers: a status byte (0:
   there), the pad's kind (0x41, the digital pad; 0x73, a DualShock in its
   analog mode, 0x53 the analog joystick: port_pad_analog), its two bytes of buttons, active low, and
   the DualShock's four sticks; for a port with no pad (port_pad_present),
   0xFF 0xFF ---- */
static u8 *pad_buf[2];
static s32 pad_len[2];
static s32 pad_started;

s32 InitPAD(char *bufA, s32 lenA, char *bufB, s32 lenB) {
    pad_buf[0] = (u8 *) bufA;
    pad_len[0] = lenA;
    pad_buf[1] = (u8 *) bufB;
    pad_len[1] = lenB;
    return 1;
}

s32 StartPAD(void) {
    pad_started = 1;
    return 1;
}

void StopPAD(void) {
    pad_started = 0;
}

void ChangeClearPAD(s32 val) {
    (void) val;
}

void EnablePAD(void) {
}

void DisablePAD(void) {
}

void port_libapi_vblank(void) {
    s32 i;

    for (i = 0; i < 2; i++) {
        u16 b;

        if (pad_buf[i] == NULL || pad_len[i] < 4) {
            continue;
        }
        if (!port_pad_present(i)) {
            /* no pad: the poll's answer is the bus's 0xFF, the status 0xFF
               (no more data), the rest left as it was (the BIOS's
               PADpoll; the emulator's HLE BIOS's, psxbios.c) */
            pad_buf[i][0] = 0xFF;
            pad_buf[i][1] = 0xFF;
            continue;
        }
        b = port_pad_buttons(i);
        pad_buf[i][0] = 0x00;
        pad_buf[i][1] = 0x41;
        pad_buf[i][2] = (u8) b;
        pad_buf[i][3] = (u8) (b >> 8);
        if (pad_len[i] >= 8) {
            uint8_t sticks[4];
            int kind = port_pad_analog(i, sticks);

            if (kind) {
                pad_buf[i][1] = (u8) kind;
                pad_buf[i][4] = sticks[0];
                pad_buf[i][5] = sticks[1];
                pad_buf[i][6] = sticks[2];
                pad_buf[i][7] = sticks[3];
            }
        }
    }
}
