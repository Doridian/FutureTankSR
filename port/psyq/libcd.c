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

   With --drive-timing (off by default: the port loads as fast as it can,
   only the streams keep the console's pace) the drive's mechanics take
   time as on the console (DuckStation's model,
   from its hardware tests: seek_samples() below): a seek by its distance,
   a change of speed, the motor's spin-up; a read or a play's first sector
   comes a sector's time after its seek.  CdRead() reads on the drive's
   clock too, into the buffer sector by sector, and CdReadSync() says how
   many are left (each poll that finds some left runs a vertical blank, as
   the time the game's busy poll spans on the console).  With --timing the
   emulator's answers decide instead, and CdRead() fills its buffer at once,
   as before.  CdSearchFile() waits for the sectors libcd reads to find a
   file (search_time()).  Also only with --drive-timing, DuckStation's
   rules for a pause and the sector buffer: CdlPause takes its own time
   (pause_samples(): reading or playing, the head's jump back a track and
   the way to the sector again, at least 59 ms at single speed or 30 ms at
   double; else a moment), and the next read, play or seek starts after
   it; a pause while a read's or play's seek is under way, before its first
   sector, or a CdlSeekL's, is refused (DuckStation's hardware tests: the
   drive goes on); and
   a sector for the CPU replaces one the game hasn't read (the drive keeps
   the newest), CdGetSector reading on from where the last call left off in
   the same sector.

   What the drive doesn't model: CdlModeRept's reports. */
#include <math.h>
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

/* the mechanics (the drive's clock: port_cdrom_advance's samples) */
static uint64_t now;        /* samples since the start */
static s32 head;            /* the sector the head is at, as cd_pos counts */
static uint64_t busy_until; /* a seek or a change of speed under way until then */
static int fast;            /* the spindle's speed: double (CdlModeSpeed) or single (Init's, psx-spx: mode 20h) */
static uint64_t cmd_until;  /* --drive-timing: a pause's own time under way until then */
static int seeking;         /* a read's or play's first sector not yet come (its seek) */
static uint64_t seekl_until; /* --drive-timing: a CdlSeekL's seek under way until then */
static int cpu_unread;      /* --drive-timing: the sector for the CPU not yet read (CdGetSector) */
static size_t cpu_pos;      /* how far CdGetSector has read it */
static unsigned cpu_overruns;
/* CdRead's: the sectors still to come, where they go */
static s32 cdread_left;
static u8 *cdread_dst;
static int cdread_raw;      /* CdlModeSize1: 2340 bytes a sector */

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

/* the track sector `lba` (absolute) is in, 0 if none: its pregap (INDEX
   00, before its start) included, as the drive's subchannel says (CdGetToc's
   starts are whole seconds: a track is played from its pregap) */
static int track_of(uint32_t lba) {
    int t;

    for (t = 1; t <= port_disc_tracks(); t++) {
        if (lba >= (t > 1 ? port_disc_track_end(t - 1) : port_disc_track_start(t)) &&
            lba < port_disc_track_end(t)) {
            return t;
        }
    }
    return 0;
}

/* the drive stops reading or playing where it is: the CD audio's history
   and the frames waiting go (a seek, a pause, a stop) */
static void halt(void) {
    drive = DRIVE_PAUSED;
    seeking = 0;
    streaming = 0;
    cdread_left = 0;
    psx_cdaudio_reset(audio());
}

/* Whether the drive's mechanics take time: only with --drive-timing (the
   port loads as fast as it can: a read is there at once, a seek takes
   none; what keeps its pace is the streams', a sector's time each), and
   not with --timing, where the emulator's answers stand for them (its
   trace has the emulator's own). */
int port_drive_timing;

static int mechanics(void) {
    return port_drive_timing && !port_timing_following();
}

/* the sectors a track holds at absolute sector lba (DuckStation's table,
   "based on mech behaviour") */
static uint32_t sectors_per_track(uint32_t lba) {
    static const u8 last_minute[] = { 0, 4, 7, 11, 16, 23, 27, 32, 39, 44, 52, 60, 67, 74 };
    uint32_t mm = lba / 4500, n;

    for (n = 0; n < sizeof(last_minute); n++) {
        if (mm <= last_minute[n]) {
            return 8 + n;
        }
    }
    return 22;
}

/* A seek's time in samples, from sector `from` to `to` (as cd_pos counts),
   at the spindle's speed: DuckStation's GetTicksForSeek (its cdrom.cpp,
   "roughly in line with the behavior of hardware tests"), its CPU cycles
   768 to a sample, without its random part (the head landing a little
   apart each time: its mean taken instead):
   - a short way ahead (within a track): reading on to it, at least 2
     sectors' time;
   - a short way back (to a track behind): a track jump back and on;
   - otherwise without the sled: 50 or 100 ms, the switch between them
     from about 330 sectors at the disc's start to 60 at its end;
   - with the sled (7200 sectors or more): 200 to 900 ms;
   - the motor off: a second's spin-up first, from the disc's start. */
static uint32_t seek_samples(s32 from_pos, s32 to_pos) {
    const double rate = 44100.0;
    uint32_t sps = fast ? 44100 / 150 : 44100 / 75;
    uint32_t from = motor_on ? (uint32_t) (from_pos + 150) : 0, to = (uint32_t) (to_pos + 150);
    uint32_t diff = from > to ? from - to : to - from;
    uint32_t spt = sectors_per_track(from);
    uint32_t tjump = from >= spt ? from - spt : 0;
    double t = motor_on ? 0 : rate;

    if (from < to && diff <= spt) {
        t += (double) sps * (diff > 2 ? diff : 2);
    } else if (from >= to && tjump <= to) {
        t += (double) sps * (to - tjump > 1 ? to - tjump : 1);
    } else if (diff < 7200) {
        double m = from / 4500.0;
        double sw = 330.0 - 63.1333 * log(m < 1 ? 1 : m > 72 ? 72 : m);

        t += (diff < sw ? 0.05 : 0.1) * rate;
    } else {
        const double fixed = 0.05, var = 0.9 - fixed, lw = 0.4, max_lba = 72.0 * 4500;

        t += (fixed + var * (log((double) diff) / log(max_lba)) * lw + var * (diff / max_lba) * (1 - lw)) * rate;
    }
    /* (DuckStation's random part: 0.5 ms to 1 ms and a sector) */
    t += (rate / 2000 + rate / 1000 + sps) / 2;
    return (uint32_t) t;
}

/* samples until a seek or speed change under way is done */
static uint32_t busy_left(void) {
    return busy_until > now ? (uint32_t) (busy_until - now) : 0;
}

/* samples until a pause under way is done (its second response: libcd
   sends the next command after it) */
static uint32_t cmd_left(void) {
    return cmd_until > now ? (uint32_t) (cmd_until - now) : 0;
}

/* CdlPause's own time, in samples: DuckStation's GetTicksForPause (its
   CPU cycles 768 to a sample).  Reading or playing, the head jumps back a
   track and holds there: a track's sectors' time (2 fewer reading, its
   hold going by the data's subcode) less the time since the last sector,
   at least 2,000,000 cycles at single speed and 1,000,000 at double; not
   reading, 7400 cycles. */
static uint32_t pause_samples(void) {
    uint32_t sps = SAMPLES_PER_SECTOR(cd_mode), spt, since, t, min;

    if (drive == DRIVE_PAUSED) {
        return (7400 + 767) / 768;
    }
    spt = sectors_per_track((uint32_t) (cd_pos + 150));
    since = countdown < sps ? sps - countdown : 0;
    t = (spt - (drive == DRIVE_READING ? 2 : 0)) * sps;
    t = t > since ? t - since : 0;
    min = (cd_mode & CdlModeSpeed ? 1000000 : 2000000) / 768;
    return t > min ? t : min;
}

/* the spindle to the speed CdlSetmode asks for: 0.55 s from single to
   double speed, 0.83 s back (DuckStation's measurements); a seek overlaps
   it, a read or play waits for it */
static void set_speed(int to_fast) {
    uint32_t change;

    if (to_fast == fast) {
        return;
    }
    fast = to_fast;
    if (!mechanics()) {
        return;
    }
    change = (uint32_t) ((to_fast ? 0.55 : 0.83) * 44100);
    if (drive != DRIVE_PAUSED) {
        countdown += change;
    } else {
        busy_until = (busy_until > now ? busy_until : now) + change;
    }
}

static void start(int what) {
    uint32_t wait = 0;

    halt();
    if (mechanics()) {
        /* after a pause's own time; to the position first (a seek under
           way to it goes on), then a sector's time to the first */
        uint32_t hold = cmd_left(), left = busy_left();

        left = left > hold ? left - hold : 0;
        if (head == cd_pos && left > 0) {
            wait = left;
        } else {
            uint32_t seek = seek_samples(head, cd_pos);

            wait = seek > left ? seek : left;
        }
        wait += hold;
        seeking = 1;
    }
    motor_on = 1;
    head = cd_pos;
    busy_until = now;
    drive = what;
    countdown = wait + SAMPLES_PER_SECTOR(cd_mode);
    if (what == DRIVE_PLAYING) {
        play_track = track_of((uint32_t) (cd_pos + 150));
    }
}

/* CdlSeekL, CdlSeekP: the head to cd_pos, the drive paused there */
static void seek_to(void) {
    halt();
    if (mechanics()) {
        uint32_t hold = cmd_left(), seek = seek_samples(head, cd_pos), left = busy_left();

        left = left > hold ? left - hold : 0;
        busy_until = now + hold + (seek > left ? seek : left);
        seekl_until = busy_until;
    }
    motor_on = 1;
    head = cd_pos;
}

int libcd_drive_reading(void) {
    return drive == DRIVE_READING;
}

/* ---- the drive's clock (the host's: port.h) ---- */

uint32_t port_cdrom_until(void) {
    /* (the clock runs while the drive is paused too: port_cdrom_advance) */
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

/* --timing: a stream's sectors (CdRead2's, to the ring) come no sooner
   than the emulator's (libcd's StCdInterrupt, one a sector): no call of the
   game's waits for them, so the port's drive would fill the ring while the
   game is still busy, and lose frames the emulator doesn't.  The drive
   stops at a stream sector until the emulator's has come. */
static unsigned stream_allowed; /* the emulator's stream sectors not yet read */
static int stream_held;         /* the drive waits at one */

static void read_sector(void);

static void timing_stream_cb(uint32_t a0, uint32_t a1) {
    (void) a0;
    (void) a1;
    int n = 0;

    stream_allowed++;
    /* to the sector the emulator's libcd took: the real-time audio before
       it too, as the emulator's drive read them before it */
    while (stream_allowed > 0 && drive == DRIVE_READING && streaming && n++ < 16) {
        stream_held = 0;
        read_sector();
    }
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
    if (streaming && cdread_left == 0 && port_timing_following()
        && !((cd_mode & CdlModeRT) && raw[15] == 2 && (raw[18] & 0x64) == 0x64)) {
        if (stream_allowed == 0) {
            stream_held = 1;
            return;
        }
        stream_allowed--;
    }
    cd_pos++;
    head = cd_pos;
    if (cdread_left > 0) {
        /* CdRead's: into its buffer; paused after the last, as libcd
           leaves the drive */
        if (cdread_raw) {
            memcpy(cdread_dst, raw + 12, 2340);
            cdread_dst += 2340;
        } else {
            memcpy(cdread_dst, raw + 24, 2048);
            cdread_dst += 2048;
        }
        if (--cdread_left == 0) {
            drive = DRIVE_PAUSED;
        }
        return;
    }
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
    /* --drive-timing: the drive's buffer keeps the newest sector; one the
       game didn't read is gone (DuckStation's "sector buffer was not
       read"; the briefing's callback reads only each block's first) */
    if (mechanics()) {
        if (cpu_unread && cpu_overruns++ == 0) {
            port_log("libcd: a sector for the CPU came before the last was read: the last replaced\n");
        }
        cpu_unread = 1;
        cpu_pos = 0;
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
    head = cd_pos;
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
    now += samples;
    if (drive == DRIVE_PAUSED) {
        return;
    }
    if (samples < countdown) {
        countdown -= samples;
        return;
    }
    /* the next sector's time first: a callback's command may set its own */
    countdown = SAMPLES_PER_SECTOR(cd_mode);
    seeking = 0;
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
    set_speed(0);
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
            seek_to();
            break;
        case CdlSetmode:
            if (param != NULL) {
                cd_mode = param[0];
                set_speed((cd_mode & CdlModeSpeed) != 0);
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
            if (mechanics()) {
                /* refused while a read's or play's seek is under way
                   (DuckStation's hardware tests): the drive goes on */
                if ((drive != DRIVE_PAUSED && seeking) || (drive == DRIVE_PAUSED && seekl_until > now)) {
                    port_log("libcd: frame %u: CdlPause during a seek (%s): refused, the drive goes on "
                             "(DuckStation's rule)\n", port_vblanks,
                             drive == DRIVE_PLAYING ? "a play's" : drive == DRIVE_READING ? "a read's" : "CdlSeekL's");
                    if (result != NULL) {
                        result[0] = status() | CdlStatError;
                    }
                    return 0;
                }
                cmd_until = now + pause_samples();
            }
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
    if (mechanics()) {
        /* (on from where the last call left off in this sector, as the
           data FIFO reads) */
        max = max > cpu_pos ? max - cpu_pos : 0;
        memcpy(madr, sector + off + cpu_pos, n < max ? n : max);
        cpu_pos += n < max ? n : max;
        cpu_unread = 0;
        return 1;
    }
    memcpy(madr, sector + off, n < max ? n : max);
    return 1;
}

s32 CdDataSync(s32 mode) {
    (void) mode;
    return 0;
}

/* the tracks: loc[0] the disc's end, loc[1..] each track's start; the
   number of tracks.  As libcd's, from the drive's GetTD: its minute and
   second only (the drive gives no sector), the sector and track bytes
   left as they were (the game's are zero, so a track plays from the start
   of its second, as on the PlayStation: port-ram-check) */
static void toc_entry(s32 lba, CdlLOC *loc) {
    CdlLOC p;

    CdIntToPos(lba, &p);
    loc->minute = p.minute;
    loc->second = p.second;
}

s32 CdGetToc(CdlLOC *loc) {
    s32 n = port_disc_tracks();
    s32 i;

    for (i = 1; i <= n; i++) {
        toc_entry((s32) port_disc_track_start(i) - 150, &loc[i]);
    }
    toc_entry((s32) port_disc_track_end(n) - 150, &loc[0]);
    return n;
}

s32 CdGetToc2(s32 sess, CdlLOC *loc) {
    (void) sess;
    return CdGetToc(loc);
}

/* libcd's own reads (CdSearchFile's): n sectors at pos, waited for (the
   vertical blanks run meanwhile, as the console's interrupts do while
   libcd's CdReadSync(0) spins) */
static void mech_read(s32 pos, s32 n) {
    uint32_t hold = cmd_left(), seek = seek_samples(head, pos), left = busy_left();

    left = left > hold ? left - hold : 0;
    halt();
    motor_on = 1;
    busy_until = now + hold + (seek > left ? seek : left) + (uint32_t) n * SAMPLES_PER_SECTOR(cd_mode);
    head = pos + n;
    while (now < busy_until) {
        port_idle();
    }
}

/* CdSearchFile's time: libcd reads the volume descriptor and the path
   table the first time, then the directory's first sector whenever the
   file is in another directory than the last one's (it keeps one) */
static void search_time(const char *name) {
    static int media_read;
    static uint32_t cached_dir = UINT32_MAX;
    char dir[256];
    const char *end = strrchr(name, '\\');
    size_t n = end ? (size_t) (end - name) : 0;
    uint32_t lba, size;

    if (n >= sizeof(dir)) {
        return;
    }
    memcpy(dir, name, n);
    dir[n] = '\0';
    if (!port_disc_find(dir, &lba, &size)) {
        return;
    }
    if (!media_read) {
        u8 pvd[2048];

        media_read = 1;
        mech_read(16, 1);
        if (port_disc_read(150 + 16, pvd, 1)) {
            uint32_t pt = (uint32_t) pvd[140] | (uint32_t) pvd[141] << 8 | (uint32_t) pvd[142] << 16 |
                          (uint32_t) pvd[143] << 24;
            uint32_t ptsize = (uint32_t) pvd[132] | (uint32_t) pvd[133] << 8;

            mech_read((s32) pt, (s32) ((ptsize + 2047) / 2048));
        }
    }
    if (lba != cached_dir) {
        cached_dir = lba;
        mech_read((s32) lba - 150, 1);
    }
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
    if (mechanics()) {
        search_time(name);
    }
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
    set_speed((cd_mode & CdlModeSpeed) != 0);
    if (mechanics()) {
        /* libcd's CdlSetloc and CdlReadN: on the drive's clock, the
           sectors into buf as they come (CdReadSync) */
        if (sectors <= 0) {
            return 1;
        }
        start(DRIVE_READING);
        cdread_left = sectors;
        cdread_dst = (u8 *) buf;
        cdread_raw = (mode & CdlModeSize1) != 0;
        return 1;
    }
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
    head = cd_pos;
    return 1;
}

s32 CdReadSync(s32 mode, u8 *result) {
    uint32_t v;

    if (result != NULL) {
        result[0] = status();
    }
    /* --timing: the sectors still to come when the emulator's call was
       made (each poll of 48A24's loop draws and flips the screen) */
    if (port_timing_call(PORT_T_CDREADSYNC, 'R', -1, &v)) {
        timing_result(PORT_T_CDREADSYNC, result);
        return (s32) v;
    }
    /* the sectors still to come; a poll that finds some runs the next
       vertical blank (the time the game's busy poll spans on the
       console), mode 0 waits for them all */
    while (cdread_left > 0 && drive == DRIVE_READING) {
        if (mode != 0) {
            v = (uint32_t) cdread_left;
            port_idle();
            return (s32) v;
        }
        port_idle();
    }
    return 0;
}

/* reading from the current position on (CdlSetloc's, CdlSeekL's) in
   `mode`; with CdlModeStream the sectors go to the ring (StSetRing:
   libcd_stream.c) */
s32 CdRead2(s32 mode) {
    cd_mode = (u8) mode;
    set_speed((cd_mode & CdlModeSpeed) != 0);
    start(DRIVE_READING);
    streaming = (mode & CdlModeStream) != 0;
    stream_allowed = 0;
    stream_held = 0;
    port_timing_set_callback(PORT_T_STREAM, timing_stream_cb);
    return 1;
}
