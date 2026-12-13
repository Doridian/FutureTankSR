/* FutureTankSR: what the port's Psy-Q libraries (port/psyq, port/gte,
   port/gpu) and the host (port/host) give each other.  Not seen by the
   game's C, which knows only include/psyq/'s declarations. */
#ifndef PORT_H
#define PORT_H

#include <stddef.h>
#include <stdint.h>

/* the host's byte order (include/common.h's, for the game's C too) */
#ifndef PORT_BIG_ENDIAN
#define PORT_BIG_ENDIAN (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
#endif
/* n little-endian halfwords or words in place to the host's order
   (port/host/byteorder.c; nothing on a little-endian host) */
void port_le16(void *p, uintptr_t n);
void port_le32(void *p, uintptr_t n);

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
/* the drive's CD audio for the next `samples` samples, taken before they
   are rendered (on the drive's clock: the SPU's CD input plays them a fixed
   PORT_CDROM_LEAD samples later, so libspu's waits, which run the SPU ahead
   of the host, never take them early) */
void port_cdrom_feed(uint32_t samples);
#define PORT_CDROM_LEAD 256
/* the high-quality CD audio beside it (psxspu_set_cd_input_hq): the frame
   port_cdrom_audio() just gave, resampled by port/xa's windowed sinc */
void port_cdrom_audio_hq(void *ctx, float out[2]);
void port_cdrom_set_hq(int on);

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
/* port/psyq/libcard.c: a card put in or taken out (the new card's flag
   set, as the hardware sets it on insertion); --card-timing's switch; the
   card events on their way delivered once due (TestEvent waits for them,
   the frames between run) */
void port_card_changed(int slot);
extern int port_card_timing;
void port_card_wait(void);

/* ---- the controllers (port/host/input.c) ---- */
/* the pad in port `port` (0, 1) as the PlayStation's digital pad sends
   its buttons: active low, bit 0 SELECT ... bit 15 SQUARE */
uint16_t port_pad_buttons(int port);
/* whether a pad is plugged in port `port`: 1 always; 2 when something can
   drive it (a script's 2: buttons or --input2, --pads, an online match, a
   second game controller), else the BIOS reads no pad there, as the
   emulator's run without one */
int port_pad_present(int port);

/* the kind that pad answers when analog (0x73 a DualShock in its analog
   mode, 0x53 the analog joystick; 0: the digital pad), its sticks in
   sticks[] as it sends them: RX RY LX LY, 0x80 centred */
int port_pad_analog(int port, uint8_t sticks[4]);

/* one vertical blank, as VSync() runs it (port/psyq/libetc.c): the
   picture, the input, the pace, then what the interrupt does */
void port_vblank(void);

/* ---- the emulator's timing (port/host/timing.c, --timing) ---- */
enum {
    PORT_T_VSYNC,
    PORT_T_DRAWSYNC,
    PORT_T_CDREADSYNC,
    PORT_T_CDSYNC,
    PORT_T_CDREADY,
    PORT_T_CDREAD,
    PORT_T_CDCONTROL,
    PORT_T_CDCONTROLF,
    PORT_T_CDCONTROLB,
    PORT_T_CDGETSECTOR,
    PORT_T_GETRCNT,
    PORT_T_TESTEVENT,
    PORT_T_DRAWSYNC_CB,
    PORT_T_CDREADY_CB,
    PORT_T_VSYNC_CB,
    PORT_T_CDSEARCHFILE,
    PORT_T_CDINIT,
    PORT_T_SETDISPMASK,
    PORT_T_PUTDISPENV,
    PORT_T_LOADIMAGE,
    PORT_T_DRAWOTAG,
    PORT_T_RADAR,
    PORT_T_POOLS,
    PORT_T_SHOTS,
    PORT_T_HIT,
    PORT_T_UNIT,
    PORT_T_SFX,
    PORT_T_STREAM,
    PORT_T_RAND,
    PORT_T_SRAND,
    PORT_T_SHOT_GROUND, /* (after the others: the calls' digests keep their numbers) */
    PORT_TIMING_HOOKS
};
/* A call whose value the port works out itself, checked against the
   emulator's next (rand()'s return, srand()'s seed): the first that
   differs is reported. */
void port_timing_check(int hook, uint32_t value);
/* --drive-timing: the drive's seeks, spin-up and reads take the console's
   time (libcd); off by default, as the port loads as fast as it can and
   keeps only the streams' pace (movies, XA, CD audio) */
extern int port_drive_timing;
/* whether --timing is on */
int port_timing_active(void);
/* whether it is on: the emulator's CdReadyCallback calls in place of the
   port's drive's (libcd) */
int port_timing_following(void);
/* A call of a hooked library function, its entry ('E', key its first
   argument, or -1 for any) or its return ('R'): the emulator's next such
   call is found, the port's frame brought to its frame, and 1 returned
   with *value what the emulator's call gave ($a0 for 'E', $v0 for 'R');
   0 if --timing is off or there is no such call (the port's own value
   then). */
int port_timing_call(int hook, char kind, long key, uint32_t *value);
/* what the last call of hook followed wrote, by the emulator's (flag M:
   CdGetSector's words), or NULL */
const uint32_t *port_timing_words(int hook, uint32_t *n);
/* the function that makes callback hook's call (an I hook), with the
   emulator's $a0 and $a1 */
void port_timing_set_callback(int hook, void (*fn)(uint32_t a0, uint32_t a1));
/* the vertical blank that ends frame `frame`: the callbacks due by then */
void port_timing_vblank(uint32_t frame);
/* whether the emulator's VSyncCallback function ran after the vertical
   blank that ends frame `frame` (in frame + 1): 1 or 0, -1 without
   --timing (the port runs it at every one) */
int port_timing_vsync_callback(uint32_t frame);

#endif /* PORT_H */
