/* FutureTankSR: LIBCARD (the memory cards) for the port, from the
   documented interface (include/psyq/libcard.h) and the BIOS's card
   functions as psx-spx describes them, over port/host/cards.c's card
   images (docs/PORT.md, "Memory cards").

   A channel is (port << 4) | card: 0x00 is slot 1, 0x10 slot 2 (a
   multitap's cards 1-3 are never there).  Each operation finishes within
   its call and delivers its event before it returns, as the PlayStation
   delivers it once the card has answered: the software events (SwCARD,
   _card_info and _card_load's) or the hardware ones (HwCARD, _card_read and
   _card_write's), EvSpIOE when done, EvSpTIMOUT with no card, EvSpERROR for
   a frame past the card's end, EvSpNEW for a new card (below).  No time
   passes: the port's card is as fast as the host's file, where the
   PlayStation's takes some milliseconds a frame (lag frames there).

   The new card: a card's FLAG bit is set when it is inserted (here, at
   startup) and cleared by its first write.  While it is set, _card_info,
   _card_read and _card_write end in EvSpNEW, unless _new_card() came just
   before (it lets the next operation through).  _card_load ends in
   EvSpNEW when the card isn't formatted (its first frame isn't "MC"). */
#include <string.h>

#include "common.h"
#include "psyq/libcard.h"
#include "psyq/libapi.h"
#include "port.h"
#include "card_int.h"

static int card_new[2] = { 1, 1 }; /* the FLAG bit: inserted, not yet written */
static int skip_new;               /* _new_card(): the next operation ignores it */

/* the slot of a channel, -1 when nothing can be there */
int port_card_slot(s32 chan) {
    if ((chan & 0x0F) != 0 || ((chan >> 4) & ~1) != 0) {
        return -1;
    }
    return (chan >> 4) & 1;
}

u8 *port_card_frame(int slot, int frame) {
    u8 *image = port_card_image(slot);

    if (image == NULL || frame < 0 || frame >= CARD_FRAMES) {
        return NULL;
    }
    return image + frame * CARD_FRAME_SIZE;
}

void port_card_checksum(u8 *frame) {
    u8 x = 0;
    int i;

    for (i = 0; i < CARD_FRAME_SIZE - 1; i++) {
        x ^= frame[i];
    }
    frame[CARD_FRAME_SIZE - 1] = x;
}

/* what an operation on `slot` ends in: no card, a new card, or done */
static u32 status(int slot, int check_new) {
    int skip = skip_new;

    skip_new = 0;
    if (slot < 0 || port_card_image(slot) == NULL) {
        return EvSpTIMOUT;
    }
    if (check_new && card_new[slot] && !skip) {
        return EvSpNEW;
    }
    return EvSpIOE;
}

void InitCARD(s32 val) {
    (void) val;
}

s32 StartCARD(void) {
    return 1;
}

s32 StopCARD(void) {
    return 1;
}

void _bu_init(void) {
}

/* whether a card is there (a read that stops after the card's ID) */
s32 _card_info(s32 chan) {
    DeliverEvent(SwCARD, status(port_card_slot(chan), 1));
    return 1;
}

/* the card's directory read into the BIOS's (here: the files read the
   image itself, so it only says whether the card is formatted) */
s32 _card_load(s32 chan) {
    int slot = port_card_slot(chan);
    u32 ev = status(slot, 0);

    if (ev == EvSpIOE) {
        u8 *f = port_card_frame(slot, 0);

        if (f[0] != 'M' || f[1] != 'C') {
            ev = EvSpNEW;
        }
    }
    DeliverEvent(SwCARD, ev);
    return 1;
}

s32 _card_read(s32 chan, s32 block, u8 *buf) {
    int slot = port_card_slot(chan);
    u32 ev = status(slot, 1);

    if (ev != EvSpTIMOUT) {
        u8 *f = port_card_frame(slot, block);

        if (f == NULL) {
            ev = EvSpERROR;
        } else if (buf != NULL) {
            memcpy(buf, f, CARD_FRAME_SIZE);
        }
    }
    DeliverEvent(HwCARD, ev);
    return 1;
}

/* With buf NULL (_card_clear's) the PlayStation writes the 128 bytes at
   address 0, the kernel's; the port leaves the frame as it is. */
s32 _card_write(s32 chan, s32 block, u8 *buf) {
    int slot = port_card_slot(chan);
    u32 ev = status(slot, 1);

    if (ev != EvSpTIMOUT) {
        u8 *f = port_card_frame(slot, block);

        if (f == NULL) {
            ev = EvSpERROR;
        } else {
            if (buf != NULL && memcmp(f, buf, CARD_FRAME_SIZE) != 0) {
                memcpy(f, buf, CARD_FRAME_SIZE);
                port_card_flush(slot);
            }
            card_new[slot] = 0; /* a write clears the FLAG bit */
        }
    }
    DeliverEvent(HwCARD, ev);
    return 1;
}

/* the new card's flag cleared: a write of frame 0x3F (LIBCARD's CARD.OBJ) */
s32 _card_clear(s32 chan) {
    _new_card();
    return _card_write(chan, 0x3F, NULL);
}

void _new_card(void) {
    skip_new = 1;
}

/* bit 0: ready for the next operation (always: each finishes in its call) */
s32 _card_status(s32 drv) {
    (void) drv;
    return 1;
}

/* LIBCARD's FORMAT.OBJ: a frame written and read back until its checksum
   reads right (8 tries); 1 when it did */
static s32 card_sector_write(s32 chan, s32 frame, u8 *buf) {
    u8 back[CARD_FRAME_SIZE];
    int tries;

    port_card_checksum(buf);
    for (tries = 0; tries < 8; tries++) {
        int slot = port_card_slot(chan);
        u8 x = 0;
        int i;

        _new_card();
        if (slot < 0 || port_card_image(slot) == NULL) {
            _card_write(chan, frame, buf); /* its event: no card */
            return 0;
        }
        _card_write(chan, frame, buf);
        memset(back, 0, sizeof(back));
        _new_card();
        _card_read(chan, frame, back);
        for (i = 0; i < CARD_FRAME_SIZE - 1; i++) {
            x ^= back[i];
        }
        if (x == buf[CARD_FRAME_SIZE - 1]) {
            return 1;
        }
    }
    return 0;
}

/* The card formatted as LIBCARD's _card_format does: the 15 directory
   frames free, the 20 broken-sector frames empty (their first word
   0xFFFFFFFF), then the header frame "MC"; the other frames are left as
   they are.  1 when it is done. */
s32 _card_format(s32 chan) {
    u8 f[CARD_FRAME_SIZE];
    int i;

    for (i = 1; i < 16; i++) {
        memset(f, 0, sizeof(f));
        f[0] = 0xA0;
        f[8] = f[9] = 0xFF;
        if (!card_sector_write(chan, i, f)) {
            return 0;
        }
    }
    for (i = 0; i < 20; i++) {
        memset(f, 0, sizeof(f));
        f[0] = f[1] = f[2] = f[3] = 0xFF;
        if (!card_sector_write(chan, 0x10 + i, f)) {
            return 0;
        }
    }
    memset(f, 0, sizeof(f));
    f[0] = 'M';
    f[1] = 'C';
    return card_sector_write(chan, 0, f);
}

/* 6A07C (3370's func_800176E4 calls it with "bu00:"): after LIBCARD's
   FORMAT.OBJ, no signature explains it; from its asm, a device "buXY:" is
   formatted by _card_format(channel 0xXY) (digits), any other by the
   BIOS's format() (not used: 0). */
s32 func_8007987C(char *device) {
    s32 chan = 0;

    if (strncmp(device, "bu", 2) != 0) {
        return 0;
    }
    if (device[2] >= '0' && device[2] <= '9') {
        chan = (device[2] - '0') << 4;
        if (device[3] >= '0' && device[3] <= '9') {
            chan += device[3] - '0';
        }
    }
    return _card_format(chan);
}
