/* FutureTankSR: what port/psyq's libcard.c and bu.c (the BIOS's memory
   card files) share: the card image's frames (port/host/cards.c). */
#ifndef CARD_INT_H
#define CARD_INT_H

#include "common.h"

#define CARD_FRAME_SIZE 128
#define CARD_FRAMES 1024
#define CARD_BLOCK_SIZE 0x2000 /* 64 frames: block 0 the directory, 1-15 the files' */

/* a channel's slot (0x00 slot 1, 0x10 slot 2), -1 for none */
int port_card_slot(s32 chan);
/* a frame of slot's card, NULL with no card or past its end */
u8 *port_card_frame(int slot, int frame);
/* a directory frame's checksum (its last byte, the XOR of the others) */
void port_card_checksum(u8 *frame);
/* --card-timing (libcard.c): the BIOS's files' time, `frames` vertical
   blanks (nothing without it) */
void port_card_busy(int frames);
/* a card put in or taken out (bu.c): the files open on it closed */
void port_bu_changed(int slot);

#endif /* CARD_INT_H */
