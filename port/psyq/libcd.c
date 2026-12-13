/* FutureTankSR: LIBCD for the port, from the documented interface
   (include/psyq/libcd.h), over the player's disc image (port/host/disc.c).

   Files are found by name in the data track's ISO 9660 tree, and CdRead()
   is done at once: it fills the buffer before it returns and CdReadSync()
   says it's complete.  Everything else the drive does over time runs on a
   virtual drive with its own clock, in the SPU's samples (44100 a second):
   the host moves it on as it renders the sound (port_cdrom_until(),
   port_cdrom_advance(): port/host/audio.c), so a sector comes every 588
   samples at single speed (75 a second) and every 294 at double speed
   (150), the same on every run, whatever the host's speed.  At each sector:

   - CdlPlay (CD-DA): the sector to port/xa's CD audio; with CdlModeAP the
     drive pauses at the track's end;
   - CdlReadN, CdlReadS, CdRead2: with CdlModeRT, a real-time XA-ADPCM
     sector (Form 2, submode's real-time and audio bits) to port/xa's
     decoder, filtered by file and channel only with CdlModeSF
     (CdlSetfilter), and never to the CPU; any other sector to the ring
     (CdRead2 with CdlModeStream: libcd_stream.c, the movies) or to the CPU
     (CdReadyCallback's CdlDataReady, CdGetSector).

   The rules are Mednafen's (its psx/cdc.cpp, checked against the
   hardware), among them the one for an XA sector or a CD-DA sector that
   comes while the last one's sound is still playing: it is dropped.  The
   CD audio's 44100 Hz frames go to the SPU's CD input (port_cdrom_audio(),
   psxspu_set_cd_input), through the CD controller's volumes (CdMix) and
   CdlMute; the SPU's CD volume and enable (SpuSetCommonAttr,
   SsSetSerialVol, SsSetSerialAttr) are port/spu's.

   What the drive doesn't model: seek times (a read or a play starts a
   sector's time after its command), CdlModeRept's reports, the sector
   buffer's overruns (the game's callbacks take each sector as it comes). */
#include <string.h>
#include <strings.h>

#include "common.h"
#include "psyq/libcd.h"
#include "port.h"
#include "libcd_int.h"
#include "xa.h"

/* --timing: the result bytes the emulator's call gave */
static void timing_result(int hook, u8 *result) {
    uint32_t n;
    const uint32_t *w = port_timing_words(hook, &n);

    if (w != NULL && result != NULL) {
        memcpy(result, w, n * 4 < 8 ? n * 4 : 8);
    }
}

enum { DRIVE_PAUSED, DRIVE_READING, DRIVE_PLAYING };

static int drive = DRIVE_PAUSED;
static int motor_on = 1;
static s32 cd_pos;    /* the next sector (Setloc's, SeekL's), as CdPosToInt() counts */
static u8 cd_mode;    /* CdlSetmode's */
static int streaming; /* CdRead2(CdlModeStream): the sectors go to the ring */
static int play_track; /* CdlPlay: the track playing (CdlModeAP's end) */
static u8 filter_file, filter_chan; /* CdlSetfilter's */
static int muted;     /* CdlMute */
static u8 mix[4] = { 0x80, 0x00, 0x80, 0x00 }; /* CdMix: L to L, L to R, R to R, R to L */
static uint32_t countdown; /* samples until the next sector */
static CdlCB ready_cb;
static CdlCB sync_cb;
static CdlCB read_cb;
static void (*data_cb)(void);
static s32 last_com;
static u8 sector[2352]; /* the last sector for the CPU (CdGetSector) */
static PsxCdAudio cd_audio;
static int cd_audio_made;
static unsigned xa_dropped, cdda_dropped;

#define SAMPLES_PER_SECTOR(m) ((m) & CdlModeSpeed ? 44100 / 150 : 44100 / 75)

static PsxCdAudio *audio(void) {
    if (!cd_audio_made) {
        psx_cdaudio_init(&cd_audio);
        cd_audio_made = 1;
    }
    return &cd_audio;
}

void port_cdrom_set_hq(int on) {
    psx_cdaudio_set_hq(audio(), on);
}

/* The CD audio between the drive and the SPU's CD input: the drive takes
   each sample's frame from port/xa's queue on its own clock, before the
   host renders that sample (port_cdrom_feed), and the SPU plays it from
   here PORT_CDROM_LEAD samples later.  libspu's waits run the SPU ahead of
   the host's renders (up to 128 samples in mission1), and before this they
   took the CD's frames early, so a movie's XA ran out a few samples before
   its next sector came: now the SPU's ticks ahead only eat into the lead. */
#define LEAD_CAP (PORT_CDROM_LEAD + 2048)
static int16_t lead[LEAD_CAP][2];
static float lead_hq[LEAD_CAP][2];
static size_t lead_r, lead_n = PORT_CDROM_LEAD; /* (zeros to begin with) */
static float last_hq[2];
static unsigned lead_short;

void port_cdrom_feed(uint32_t samples) {
    PsxCdAudio *a = audio();

    while (samples > 0) {
        size_t w = (lead_r + lead_n) % LEAD_CAP;

        if (lead_n == LEAD_CAP) { /* (a host that feeds without rendering) */
            lead_r = (lead_r + 1) % LEAD_CAP;
            lead_n--;
        }
        if (psx_cdaudio_read_hq(a, lead[w], lead_hq[w], 1) == 0) {
            lead[w][0] = lead[w][1] = 0;
            lead_hq[w][0] = lead_hq[w][1] = 0;
        }
        lead_n++;
        samples--;
    }
}

static u8 status(void) {
    u8 st = motor_on ? CdlStatStandby : 0;

    if (drive == DRIVE_READING) {
        st |= CdlStatRead;
    } else if (drive == DRIVE_PLAYING) {
        st |= CdlStatPlay;
    }
    return st;
}

/* the track sector `lba` (absolute) is in, 0 if none */
static int track_of(uint32_t lba) {
    int t;

    for (t = 1; t <= port_disc_tracks(); t++) {
        if (lba >= port_disc_track_start(t) && lba < port_disc_track_end(t)) {
            return t;
        }
    }
    return 0;
}

/* the drive stops reading or playing where it is: the CD audio's history
   and the frames waiting go (a seek, a pause, a stop) */
static void halt(void) {
    drive = DRIVE_PAUSED;
    streaming = 0;
    psx_cdaudio_reset(audio());
}

static void start(int what) {
    halt();
    motor_on = 1;
    drive = what;
    countdown = SAMPLES_PER_SECTOR(cd_mode);
    if (what == DRIVE_PLAYING) {
        play_track = track_of((uint32_t) (cd_pos + 150));
    }
}

int libcd_drive_reading(void) {
    return drive == DRIVE_READING;
}

/* ---- the drive's clock (the host's: port.h) ---- */

uint32_t port_cdrom_until(void) {
    return drive == DRIVE_PAUSED ? UINT32_MAX : (countdown ? countdown : 1);
}

static void xa_sector(const u8 *raw) {
    PsxCdAudio *a = audio();

    /* the CD controller holds one sector's sound: one that comes while the
       last is still playing is skipped (Mednafen's rule; LEVELS.XA's
       18900 Hz channels at double speed bring twice what they play, and
       every second sector of theirs goes: unverified on the hardware) */
    if (psx_cdaudio_available(a) > 0) {
        if (xa_dropped++ == 0) {
            port_log("libcd: an XA sector came while the last still played: skipped (Mednafen's rule)\n");
        }
        return;
    }
    psx_cdaudio_xa(a, raw[19], raw + 24);
}

static void read_sector(void) {
    u8 raw[2352];
    u8 result[8];

    if (!port_disc_read_raw((uint32_t) (cd_pos + 150), raw, 1)) {
        port_log("libcd: read past the disc's end (sector %d)\n", cd_pos);
        halt();
        if (ready_cb != NULL && !port_timing_following()) {
            result[0] = status() | CdlStatError;
            ready_cb(CdlDiskError, result);
        }
        return;
    }
    cd_pos++;
    /* a real-time XA-ADPCM sector, with real-time audio on: to the CD
       audio if the filter lets it through, to nobody if not */
    if ((cd_mode & CdlModeRT) && raw[15] == 2 && (raw[18] & 0x64) == 0x64) {
        if (!(cd_mode & CdlModeSF) || (raw[16] == filter_file && raw[17] == filter_chan)) {
            xa_sector(raw);
        }
        return;
    }
    if (streaming) {
        libcd_stream_sector(raw);
        return;
    }
    memcpy(sector, raw, sizeof(sector));
    /* (with --timing, the emulator's callbacks instead) */
    if (ready_cb != NULL && !port_timing_following()) {
        result[0] = status();
        ready_cb(CdlDataReady, result);
    }
}

static void play_sector(void) {
    uint32_t lba = (uint32_t) (cd_pos + 150);
    u8 raw[2352];
    u8 result[8];

    if (play_track != 0 && lba >= port_disc_track_end(play_track) && (cd_mode & CdlModeAP)) {
        /* the track's end: CdlModeAP pauses, with a DataEnd */
        drive = DRIVE_PAUSED;
        if (ready_cb != NULL && !port_timing_following()) {
            result[0] = status();
            ready_cb(CdlDataEnd, result);
        }
        return;
    }
    if (!port_disc_read_raw(lba, raw, 1)) {
        halt();
        return;
    }
    cd_pos++;
    if (!port_disc_track_audio(track_of(lba))) {
        return;
    }
    if (psx_cdaudio_available(audio()) > 0) {
        if (cdda_dropped++ == 0) {
            port_log("libcd: a CD-DA sector came while the last still played: skipped\n");
        }
        return;
    }
    psx_cdaudio_cdda(audio(), raw);
}

void port_cdrom_advance(uint32_t samples) {
    /* (the samples' CD audio was taken before they were rendered:
       port_cdrom_feed) */
    if (drive == DRIVE_PAUSED) {
        return;
    }
    if (samples < countdown) {
        countdown -= samples;
        return;
    }
    /* the next sector's time first: a callback's command may set its own */
    countdown = SAMPLES_PER_SECTOR(cd_mode);
    if (drive == DRIVE_READING) {
        read_sector();
    } else {
        play_sector();
    }
}

/* the SPU's CD input: a 44100 Hz frame of the CD's audio, through the CD
   controller's volumes */
void port_cdrom_audio(void *ctx, int16_t out[2]) {
    int16_t lr[2];
    int32_t l, r;

    (void) ctx;
    if (lead_n > 0) {
        lr[0] = lead[lead_r][0];
        lr[1] = lead[lead_r][1];
        last_hq[0] = lead_hq[lead_r][0];
        last_hq[1] = lead_hq[lead_r][1];
        lead_r = (lead_r + 1) % LEAD_CAP;
        lead_n--;
    } else {
        /* the waits further ahead than the lead: straight from the queue */
        if (lead_short++ == 0) {
            port_log("libcd: the SPU ran more than %d samples ahead of the drive\n", PORT_CDROM_LEAD);
        }
        if (psx_cdaudio_read_hq(audio(), lr, last_hq, 1) == 0) {
            lr[0] = lr[1] = 0;
            last_hq[0] = last_hq[1] = 0;
        }
    }
    if (muted) {
        out[0] = out[1] = 0;
        last_hq[0] = last_hq[1] = 0;
        return;
    }
    l = (lr[0] * mix[0] + lr[1] * mix[3]) >> 7;
    r = (lr[1] * mix[2] + lr[0] * mix[1]) >> 7;
    out[0] = (int16_t) (l < -0x8000 ? -0x8000 : l > 0x7FFF ? 0x7FFF : l);
    out[1] = (int16_t) (r < -0x8000 ? -0x8000 : r > 0x7FFF ? 0x7FFF : r);
}

void port_cdrom_audio_hq(void *ctx, float out[2]) {
    float l, r;

    (void) ctx;
    l = (last_hq[0] * mix[0] + last_hq[1] * mix[3]) / 128.0f;
    r = (last_hq[1] * mix[2] + last_hq[0] * mix[1]) / 128.0f;
    out[0] = l < -32768.0f ? -32768.0f : l > 32767.0f ? 32767.0f : l;
    out[1] = r < -32768.0f ? -32768.0f : r > 32767.0f ? 32767.0f : r;
}

/* ---- the library ---- */

s32 CdInit(void) {
    uint32_t v;

    /* --timing: the frame the emulator's ended in (it resets the drive and
       waits for it) */
    (void) port_timing_call(PORT_T_CDINIT, 'R', -1, &v);
    halt();
    cd_pos = 0;
    cd_mode = 0;
    motor_on = 1;
    muted = 0;
    return 1;
}

s32 CdReset(s32 mode) {
    (void) mode;
    return 1;
}

void CdFlush(void) {
}

s32 CdSetDebug(s32 level) {
    (void) level;
    return 0;
}

s32 CdStatus(void) {
    return status();
}

s32 CdMode(void) {
    return cd_mode;
}

s32 CdLastCom(void) {
    return last_com;
}

s32 CdSync(s32 mode, u8 *result) {
    uint32_t v;

    (void) mode;
    if (result != NULL) {
        result[0] = status();
    }
    if (port_timing_call(PORT_T_CDSYNC, 'R', -1, &v)) {
        timing_result(PORT_T_CDSYNC, result);
        return (s32) v;
    }
    return CdlComplete;
}

/* the drive's sectors come to CdReadyCallback's function as they are
   read: a poll sees none waiting */
s32 CdReady(s32 mode, u8 *result) {
    uint32_t v;

    (void) mode;
    if (result != NULL) {
        result[0] = status();
    }
    if (port_timing_call(PORT_T_CDREADY, 'R', -1, &v)) {
        timing_result(PORT_T_CDREADY, result);
        return (s32) v;
    }
    return CdlNoIntr;
}

CdlCB CdSyncCallback(CdlCB func) {
    CdlCB old = sync_cb;

    sync_cb = func;
    return old;
}

/* --timing: the emulator's CdReadyCallback calls (its interrupts), in
   place of the port's drive's */
static void timing_ready_cb(uint32_t intr, uint32_t result) {
    static u8 res[8];

    (void) result;
    if (ready_cb != NULL) {
        ready_cb((u8) intr, res);
    }
}

CdlCB CdReadyCallback(CdlCB func) {
    CdlCB old = ready_cb;

    port_timing_set_callback(PORT_T_CDREADY_CB, timing_ready_cb);
    ready_cb = func;
    return old;
}

CdlCB CdReadCallback(CdlCB func) {
    CdlCB old = read_cb;

    read_cb = func;
    return old;
}

void (*CdDataCallback(void (*func)(void)))(void) {
    void (*old)(void) = data_cb;

    data_cb = func;
    return old;
}

CdlLOC *CdIntToPos(s32 i, CdlLOC *p) {
    i += 150;
    p->sector = itob(i % 75);
    p->second = itob(i / 75 % 60);
    p->minute = itob(i / 75 / 60);
    return p;
}

s32 CdPosToInt(CdlLOC *p) {
    return (btoi(p->minute) * 60 + btoi(p->second)) * 75 + btoi(p->sector) - 150;
}

/* a command with a position (libcd sends CdlSetloc first when there is
   one) */
static s32 control_now(u8 com, u8 *param, u8 *result) {
    last_com = com;
    switch (com) {
        case CdlNop:
            break;
        case CdlSetloc:
            if (param != NULL) {
                cd_pos = CdPosToInt((CdlLOC *) param);
            }
            break;
        case CdlSeekL:
        case CdlSeekP:
            if (param != NULL) {
                cd_pos = CdPosToInt((CdlLOC *) param);
            }
            halt();
            motor_on = 1;
            break;
        case CdlSetmode:
            if (param != NULL) {
                cd_mode = param[0];
            }
            break;
        case CdlSetfilter:
            if (param != NULL) {
                filter_file = ((CdlFILTER *) param)->file;
                filter_chan = ((CdlFILTER *) param)->chan;
            }
            break;
        case CdlReadN:
        case CdlReadS:
            if (param != NULL) {
                cd_pos = CdPosToInt((CdlLOC *) param);
            }
            start(DRIVE_READING);
            break;
        case CdlPlay:
            if (param != NULL) {
                cd_pos = CdPosToInt((CdlLOC *) param);
            }
            start(DRIVE_PLAYING);
            break;
        case CdlStop:
            halt();
            motor_on = 0;
            break;
        case CdlStandby:
            halt();
            motor_on = 1;
            break;
        case CdlPause:
            halt();
            break;
        case CdlMute:
            muted = 1;
            break;
        case CdlDemute:
            muted = 0;
            break;
        default:
            port_log("libcd: command 0x%02X: not yet\n", com);
            break;
    }
    if (result != NULL) {
        result[0] = status();
    }
    return 1;
}

/* the command; with --timing, what the emulator's gave (0: the drive
   didn't take it, and the game sends it again) */
static s32 control(int hook, u8 com, u8 *param, u8 *result) {
    uint32_t v;
    s32 r;

    if (!port_timing_call(hook, 'R', -1, &v)) {
        return control_now(com, param, result);
    }
    if (v == 0) {
        return 0;
    }
    r = control_now(com, param, result);
    timing_result(hook, result);
    return r;
}

s32 CdControl(u8 com, u8 *param, u8 *result) {
    return control(PORT_T_CDCONTROL, com, param, result);
}

s32 CdControlF(u8 com, u8 *param) {
    return control(PORT_T_CDCONTROLF, com, param, NULL);
}

s32 CdControlB(u8 com, u8 *param, u8 *result) {
    return control(PORT_T_CDCONTROLB, com, param, result);
}

/* the CD controller's volumes into the SPU: CD left to SPU left, left to
   right, right to right, right to left (CdlATV's order); 0x80 is 1 */
s32 CdMix(void *vol) {
    memcpy(mix, vol, sizeof(mix));
    return 1;
}

/* the last sector the drive gave the CPU, `size` words of it: its 2048
   data bytes (2340 from the header on with CdlModeSize1, 2328 from the
   data on with CdlModeSize0) */
s32 CdGetSector(void *madr, s32 size) {
    uint32_t v, nw;
    const uint32_t *w;
    size_t off = (cd_mode & CdlModeSize1) && !(cd_mode & CdlModeSize0) ? 12 : 24;
    size_t max = sizeof(sector) - off;
    size_t n = (size_t) size * 4;

    /* --timing: the words the emulator's call got */
    if (port_timing_call(PORT_T_CDGETSECTOR, 'R', -1, &v)) {
        w = port_timing_words(PORT_T_CDGETSECTOR, &nw);
        if (w != NULL) {
            memcpy(madr, w, (size_t) (nw < (uint32_t) size ? nw : (uint32_t) size) * 4);
        }
        return (s32) v;
    }
    memcpy(madr, sector + off, n < max ? n : max);
    return 1;
}

s32 CdDataSync(s32 mode) {
    (void) mode;
    return 0;
}

/* the tracks: loc[0] the disc's end, loc[1..] each track's start; the
   number of tracks */
s32 CdGetToc(CdlLOC *loc) {
    s32 n = port_disc_tracks();
    s32 i;

    for (i = 1; i <= n; i++) {
        CdIntToPos((s32) port_disc_track_start(i) - 150, &loc[i]);
        loc[i].track = (u8) i;
    }
    CdIntToPos((s32) port_disc_track_end(n) - 150, &loc[0]);
    return n;
}

s32 CdGetToc2(s32 sess, CdlLOC *loc) {
    (void) sess;
    return CdGetToc(loc);
}

CdlFILE *CdSearchFile(CdlFILE *fp, char *name) {
    uint32_t lba;
    uint32_t size;
    const char *base;
    s32 i;
    uint32_t v;

    /* --timing: the frame the emulator's search ended in (the BIOS reads
       the directory from the disc: the intro's took 28 frames) */
    (void) port_timing_call(PORT_T_CDSEARCHFILE, 'R', -1, &v);
    if (!port_disc_find(name, &lba, &size)) {
        port_log("libcd: CdSearchFile(\"%s\"): not on the disc\n", name);
        return NULL;
    }
    CdIntToPos((s32) lba - 150, &fp->pos);
    fp->size = size;
    base = name;
    for (i = 0; name[i] != '\0'; i++) {
        if (name[i] == '\\') {
            base = &name[i + 1];
        }
    }
    for (i = 0; i < 15 && base[i] != '\0'; i++) {
        fp->name[i] = base[i];
    }
    fp->name[i] = '\0';
    return fp;
}

/* sectors of 2048 bytes (or 2340 with CdlModeSize1: the sector after its
   sync and header), read at once; the drive is paused after them, as
   libcd leaves it */
s32 CdRead(s32 sectors, u32 *buf, s32 mode) {
    uint32_t v;

    if (port_timing_call(PORT_T_CDREAD, 'R', -1, &v) && v == 0) {
        return 0;
    }
    halt();
    cd_mode = (u8) mode;
    if (mode & CdlModeSize1) {
        static u8 raw[2352];
        u8 *dst = (u8 *) buf;
        s32 i;

        for (i = 0; i < sectors; i++) {
            if (!port_disc_read_raw((uint32_t) (cd_pos + 150 + i), raw, 1)) {
                return 0;
            }
            memcpy(dst, raw + 12, 2340);
            dst += 2340;
        }
    } else if (!port_disc_read((uint32_t) (cd_pos + 150), buf, (uint32_t) sectors)) {
        port_log("libcd: CdRead(%d sectors at %d): past the disc's end\n", sectors, cd_pos);
        return 0;
    }
    cd_pos += sectors;
    return 1;
}

s32 CdReadSync(s32 mode, u8 *result) {
    uint32_t v;

    (void) mode;
    if (result != NULL) {
        result[0] = status();
    }
    /* --timing: the sectors still to come when the emulator's call was
       made (each poll of 48A24's loop draws and flips the screen) */
    if (port_timing_call(PORT_T_CDREADSYNC, 'R', -1, &v)) {
        timing_result(PORT_T_CDREADSYNC, result);
        return (s32) v;
    }
    return 0;
}

/* reading from the current position on (CdlSetloc's, CdlSeekL's) in
   `mode`; with CdlModeStream the sectors go to the ring (StSetRing:
   libcd_stream.c) */
s32 CdRead2(s32 mode) {
    cd_mode = (u8) mode;
    start(DRIVE_READING);
    streaming = (mode & CdlModeStream) != 0;
    return 1;
}
