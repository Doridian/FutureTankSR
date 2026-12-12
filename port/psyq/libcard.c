/* FutureTankSR: LIBCARD (the memory cards) for the port: stubs, from the
   documented interface (include/psyq/libcard.h), until the cards are files
   (docs/ROADMAP.md, phase 6).  No card is in either slot: every operation
   ends at once with the software and hardware events' EvSpTIMOUT
   (port/psyq/libapi.c), as with an empty slot. */
#include "common.h"
#include "psyq/libcard.h"
#include "psyq/libapi.h"
#include "port.h"

/* an operation's end: no card */
static s32 no_card(void) {
    DeliverEvent(SwCARD, EvSpTIMOUT);
    DeliverEvent(HwCARD, EvSpTIMOUT);
    return 1;
}

void InitCARD(s32 val) {
    (void) val;
    PORT_STUB();
}

s32 StartCARD(void) {
    return 1;
}

s32 StopCARD(void) {
    return 1;
}

void _bu_init(void) {
}

s32 _card_info(s32 chan) {
    (void) chan;
    return no_card();
}

s32 _card_load(s32 chan) {
    (void) chan;
    return no_card();
}

s32 _card_write(s32 chan, s32 block, u8 *buf) {
    (void) chan;
    (void) block;
    (void) buf;
    return no_card();
}

s32 _card_read(s32 chan, s32 block, u8 *buf) {
    (void) chan;
    (void) block;
    (void) buf;
    return no_card();
}

s32 _card_clear(s32 chan) {
    (void) chan;
    return no_card();
}

void _new_card(void) {
}

s32 _card_status(s32 drv) {
    (void) drv;
    return 0;
}

s32 _card_format(s32 chan) {
    (void) chan;
    PORT_STUB();
    return 0;
}
