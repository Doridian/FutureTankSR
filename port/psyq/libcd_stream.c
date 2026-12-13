/* FutureTankSR: LIBCD's streaming for the port (StSetRing, StSetStream,
   StGetNext, StFreeRing, ...), from the documented interface
   (include/psyq/libcd.h), for the movies (src/48EB4.c).

   The drive (libcd.c) reads the movie at its pace, in its own clock, with
   CdRead2(CdlModeStream ...), and gives each sector that isn't real-time
   audio here; port/mdec's demuxer puts the video sectors together into
   frames.  The ring holds the frames that are complete and not yet freed,
   at most as many sectors as StSetRing() gave it: when it is full, a frame
   that comes is lost, as libcd loses the sectors it has no room for.  A
   frame's bytes and its header (StHEADER, the first 32 bytes of its first
   sector) are in the port's own buffers rather than the game's ring, which
   the game only hands over: StGetNext gives them, StFreeRing takes them
   back.

   StGetNext with nothing ready lets the drive move on: the game polls it
   with a timeout of 0x800000 tries (48EB4's func_80058BC0), which the
   PlayStation spends while the drive reads, so a call that finds nothing
   while the drive reads runs the next vertical blank (port_idle(): the
   frame, the sound, the drive's sectors), as the busy wait would have
   spanned it. */
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "psyq/libcd.h"
#include "port.h"
#include "libcd_int.h"
#include "str.h"

void port_idle(void);

#define SLOTS 32 /* at most a frame a sector of the ring */

typedef struct Slot {
    u32 *data;          /* the frame's bitstream (what DecDCTvlc reads) */
    size_t cap;         /* in bytes */
    PsxStrHeader header; /* StHEADER: laid out as the sector's 32 bytes */
    u32 sectors;
    u32 seq;            /* the order frames came in */
    int state;          /* 0 free, 1 ready, 2 handed to the game */
} Slot;

static Slot slots[SLOTS];
static u32 ring_sectors;      /* StSetRing's size; 0: no ring */
static u32 first_frame, last_frame; /* StSetStream's */
static void (*frame_cb)(void); /* StSetStream's func1: a frame is in */
static PsxStrDemux demux;
static int demux_made;
static u32 seq;
static unsigned lost;

static void clear(void) {
    int i;

    for (i = 0; i < SLOTS; i++) {
        slots[i].state = 0;
    }
    if (demux_made) {
        psx_str_free(&demux);
    }
    psx_str_init(&demux);
    demux_made = 1;
}

void StSetRing(u32 *ring_addr, u32 ring_size) {
    (void) ring_addr;
    ring_sectors = ring_size;
    clear();
}

void StUnSetRing(void) {
    ring_sectors = 0;
    clear();
}

void StClearRing(void) {
    clear();
}

/* mode: the MDEC's depth (the game's 0, 16 bits) is libpress's business,
   not the ring's; frames from start_frame to end_frame; func1 called when
   a frame is in, func2 at the stream's end (the game gives neither) */
void StSetStream(u32 mode, u32 start_frame, u32 end_frame, void (*func1)(void), void (*func2)(void)) {
    (void) mode;
    (void) func2;
    first_frame = start_frame;
    last_frame = end_frame;
    frame_cb = func1;
}

void StSetMask(u32 mask, u32 start, u32 end) {
    (void) mask;
    (void) start;
    (void) end;
}

void libcd_stream_sector(const uint8_t *raw) {
    const uint8_t *bs;
    size_t size;
    size_t bytes;
    PsxStrHeader h;
    u32 used = 0;
    Slot *free_slot = NULL;
    int i;

    if (ring_sectors == 0 || psx_str_feed(&demux, raw, PSX_SECTOR_RAW) != PSX_STR_FRAME) {
        return;
    }
    bs = psx_str_frame(&demux, &size, &h);
    if (h.frame < first_frame || h.frame > last_frame) {
        return;
    }
    for (i = 0; i < SLOTS; i++) {
        if (slots[i].state != 0) {
            used += slots[i].sectors;
        } else if (free_slot == NULL) {
            free_slot = &slots[i];
        }
    }
    if (free_slot == NULL || used + h.sectors > ring_sectors) {
        if (lost++ == 0) {
            port_log("libcd: the ring is full: a movie frame lost\n");
        }
        return;
    }
    /* the sectors' payloads, all of them (DecDCTvlc may read a little past
       the frame's size), and a word of zeros after */
    bytes = (size_t) h.sectors * PSX_STR_PAYLOAD;
    if (free_slot->cap < bytes + 4) {
        free(free_slot->data);
        free_slot->cap = bytes + 4;
        free_slot->data = malloc(free_slot->cap);
        if (free_slot->data == NULL) {
            port_fatal("libcd: out of memory for a movie frame\n");
        }
    }
    memset(free_slot->data, 0, free_slot->cap);
    memcpy(free_slot->data, bs, bytes);
    (void) size;
    free_slot->header = h;
    free_slot->sectors = h.sectors;
    free_slot->seq = seq++;
    free_slot->state = 1;
    if (frame_cb != NULL) {
        frame_cb();
    }
}

/* 0 and the oldest frame not handed out yet, or 1: none */
static Slot *oldest(void) {
    Slot *best = NULL;
    int i;

    for (i = 0; i < SLOTS; i++) {
        if (slots[i].state == 1 && (best == NULL || slots[i].seq - best->seq >= 0x80000000u)) {
            best = &slots[i];
        }
    }
    return best;
}

u32 StGetNext(u32 **addr, u32 **header) {
    Slot *best = oldest();

    if (best == NULL && port_timing_following()) {
        /* --timing: the emulator's interrupts of this frame first (its
           sectors, libcd.c), which come while the game polls */
        port_timing_vblank(port_vblanks + 1);
        best = oldest();
    }
    if (best == NULL) {
        if (libcd_drive_reading()) {
            port_idle();
        }
        return 1;
    }
    best->state = 2;
    *addr = best->data;
    *header = (u32 *) &best->header;
    return 0;
}

/* the frame at `base` back to the ring: 0, or 1 if it isn't one */
u32 StFreeRing(u32 *base) {
    int i;

    for (i = 0; i < SLOTS; i++) {
        if (slots[i].state != 0 && slots[i].data == base) {
            slots[i].state = 0;
            return 0;
        }
    }
    return 1;
}
