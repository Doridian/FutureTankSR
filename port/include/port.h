/* FutureTankSR: what the port's Psy-Q libraries (port/psyq, port/gte,
   port/gpu) and the host (port/host) give each other.  Not seen by the
   game's C, which knows only include/psyq/'s declarations. */
#ifndef PORT_H
#define PORT_H

#include <stddef.h>
#include <stdint.h>

/* ---- the log (stderr; -q quiets it) ---- */
void port_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
/* a stub's first call, once per name (port/psyq: what isn't written yet) */
void port_stub(const char *name);
#define PORT_STUB() port_stub(__func__)
/* the run can't go on: says why and exits */
void port_fatal(const char *fmt, ...) __attribute__((format(printf, 1, 2), noreturn));

/* ---- the disc (port/host/disc.c: a bin/cue image, its data track's ISO 9660) ---- */
/* the version the disc is ("us", "eu"), from its executable's name */
const char *port_disc_version(void);
/* the executable's name on the disc, as SYSTEM.CNF's BOOT line has it ("SCUS_949.02") */
const char *port_disc_exe_name(void);
/* a file by its ISO 9660 name ("\\STEEL\\FOO.BIN;1", CdSearchFile's): its
   first sector (an absolute sector number, 150 = 00:02:00) and size; 0 if
   it isn't there */
int port_disc_find(const char *name, uint32_t *lba, uint32_t *size);
/* n sectors' 2048 data bytes from sector lba on (mode 2 form 1, or mode 1);
   0 past the end of the track */
int port_disc_read(uint32_t lba, void *buf, uint32_t n);
/* n raw 2352-byte sectors (the subheader, for XA's and the movies) */
int port_disc_read_raw(uint32_t lba, void *buf, uint32_t n);
/* the tracks: how many, and where each starts (absolute sectors) */
int port_disc_tracks(void);
uint32_t port_disc_track_start(int track);
/* the sector after the track's last (its .bin's end: the next track's
   pregap isn't in the image's sectors), and whether it is an audio track */
uint32_t port_disc_track_end(int track);
int port_disc_track_audio(int track);

/* ---- the frame (port/host/main.c) ---- */
/* the end of a vertical blank: the window shows the picture, the input is
   read, the host keeps the pace (60 Hz; 50 Hz for eu), the run stops after
   --frames; VSync() calls it */
void port_host_vblank(void);
/* vertical blanks since the start */
extern uint32_t port_vblanks;

/* ---- the CD drive's clock and its audio (port/psyq/libcd.c), for the
   host's sound (port/host/audio.c) ---- */
/* the SPU's samples (1/44100 s) until the drive's next sector, at least 1;
   UINT32_MAX while it is neither reading nor playing */
uint32_t port_cdrom_until(void);
/* the drive moves on `samples` (at most port_cdrom_until()'s): the sector
   due then is read (to the CD audio, the ring, or the CPU's callback) */
void port_cdrom_advance(uint32_t samples);
/* the SPU's CD input (psxspu_set_cd_input's PsxSpuCdInput): one 44100 Hz
   stereo frame of the CD's audio, through CdMix's volumes */
void port_cdrom_audio(void *ctx, int16_t out[2]);

/* ---- what the VSync interrupt does besides libetc's and libapi's
   (port/host/audio.c): libsnd's tick, then the frame's sound rendered,
   with the CD drive's sectors in their time; libetc's vertical blank
   calls it last ---- */
void port_vsync_hooks(void);

/* ---- the memory cards (port/host/cards.c): slot 0 or 1's card image,
   1024 frames of 128 bytes as the card stores them, NULL when the slot is
   empty; port_card_flush() writes it to its file (at the end of each
   operation that changed it) ---- */
uint8_t *port_card_image(int slot);
void port_card_flush(int slot);

/* ---- the controllers (port/host/input.c) ---- */
/* the pad in port `port` (0, 1) as the PlayStation's digital pad sends
   its buttons: active low, bit 0 SELECT ... bit 15 SQUARE */
uint16_t port_pad_buttons(int port);

#endif /* PORT_H */
