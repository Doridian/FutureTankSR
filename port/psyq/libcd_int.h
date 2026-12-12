/* FutureTankSR: what the port's LIBCD (libcd.c, the drive) and its
   streaming (libcd_stream.c, the St* ring) give each other. */
#ifndef PORT_PSYQ_LIBCD_INT_H
#define PORT_PSYQ_LIBCD_INT_H

#include <stdint.h>

/* libcd.c: whether the drive is reading (a CdlReadN/CdlReadS/CdRead2 under
   way), so that a poll of the ring with nothing in it may wait for it */
int libcd_drive_reading(void);

/* libcd_stream.c: a sector the drive read in streaming mode (CdRead2 with
   CdlModeStream), raw (2352 bytes): a movie's video sector goes into the
   ring through port/mdec's demuxer */
void libcd_stream_sector(const uint8_t *raw);

#endif /* PORT_PSYQ_LIBCD_INT_H */
