/* FutureTankSR: LIBCD for the port, from the documented interface
   (include/psyq/libcd.h), over the player's disc image (port/host/disc.c).
   Files are found by name in the data track's ISO 9660 tree, and a read
   is done at once: CdRead() fills the buffer before it returns and
   CdReadSync() says it's complete.  Streaming (the movies), XA-ADPCM and
   CD-DA (the music) are not yet: they report no data. */
#include <string.h>
#include <strings.h>

#include "common.h"
#include "psyq/libcd.h"
#include "port.h"

/* --timing: the result bytes the emulator's call gave */
static void timing_result(int hook, u8 *result) {
    uint32_t n;
    const uint32_t *w = port_timing_words(hook, &n);

    if (w != NULL && result != NULL) {
        memcpy(result, w, n * 4 < 8 ? n * 4 : 8);
    }
}

static s32 cd_pos;    /* the sector the next read starts at (Setloc's, SeekL's) */
static u8 cd_mode;    /* CdlSetmode's */
static u8 cd_status = CdlStatStandby;
static CdlCB ready_cb;
static CdlCB sync_cb;
static CdlCB read_cb;
static void (*data_cb)(void);
static s32 last_com;

s32 CdInit(void) {
    cd_pos = 0;
    cd_mode = 0;
    cd_status = CdlStatStandby;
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
    return cd_status;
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
        result[0] = cd_status;
    }
    if (port_timing_call(PORT_T_CDSYNC, 'R', -1, &v)) {
        timing_result(PORT_T_CDSYNC, result);
        return (s32) v;
    }
    return CdlComplete;
}

/* no sector is ever ready: the port reads at once (CdRead) and has no
   streaming or XA yet */
s32 CdReady(s32 mode, u8 *result) {
    uint32_t v;

    (void) mode;
    if (result != NULL) {
        result[0] = cd_status;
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

/* --timing: the emulator's CdReadyCallback calls (its interrupts) */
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
    if (func == NULL) {
        port_timing_resume_movie(); /* (48EB4's func_80058784: a movie's end) */
    }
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

static s32 control_now(u8 com, u8 *param, u8 *result) {
    last_com = com;
    switch (com) {
        case CdlSetloc:
        case CdlSeekL:
        case CdlSeekP:
            if (param != NULL) {
                cd_pos = CdPosToInt((CdlLOC *) param);
            }
            break;
        case CdlSetmode:
            if (param != NULL) {
                cd_mode = param[0];
            }
            break;
        case CdlStop:
            cd_status = 0;
            break;
        case CdlStandby:
        case CdlPause:
        case CdlNop:
        case CdlMute:
        case CdlDemute:
        case CdlSetfilter:
            cd_status = CdlStatStandby;
            break;
        case CdlPlay:
        case CdlReadN:
        case CdlReadS:
            port_log("libcd: command 0x%02X (CD-DA, XA, streaming): not yet\n", com);
            cd_status = CdlStatStandby;
            break;
        default:
            port_log("libcd: command 0x%02X: not yet\n", com);
            break;
    }
    if (result != NULL) {
        result[0] = cd_status;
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

s32 CdMix(void *vol) {
    (void) vol;
    return 1;
}

s32 CdGetSector(void *madr, s32 size) {
    uint32_t v, n;
    const uint32_t *w;

    /* --timing: the words the emulator's call got */
    if (port_timing_call(PORT_T_CDGETSECTOR, 'R', -1, &v)) {
        w = port_timing_words(PORT_T_CDGETSECTOR, &n);
        if (w != NULL) {
            memcpy(madr, w, (size_t) (n < (uint32_t) size ? n : (uint32_t) size) * 4);
        }
        return (s32) v;
    }
    (void) madr;
    (void) size;
    PORT_STUB();
    return 1;
}

s32 CdDataSync(s32 mode) {
    (void) mode;
    return 0;
}

/* the tracks: loc[0] the disc's end (not known here: the last track's
   start), loc[1..] each track's start; the number of tracks */
s32 CdGetToc(CdlLOC *loc) {
    s32 n = port_disc_tracks();
    s32 i;

    for (i = 1; i <= n; i++) {
        CdIntToPos((s32) port_disc_track_start(i) - 150, &loc[i]);
        loc[i].track = (u8) i;
    }
    CdIntToPos((s32) port_disc_track_start(n) - 150, &loc[0]);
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

    /* the movies (48EB4) stream through the St* functions and the MDEC,
       neither written yet: with no frame ever coming, the player would
       wait 0x800000 * 0x800000 tries; a movie that isn't there is skipped
       (func_80059160 gives up on it), so until then they aren't */
    {
        size_t n = strlen(name);

        if (n >= 6 && strncasecmp(name + n - 6, ".STR;1", 6) == 0) {
            port_log("libcd: %s: a movie, skipped (no streaming yet)\n", name);
            port_timing_suspend();
            return NULL;
        }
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
   sync and header), read at once */
s32 CdRead(s32 sectors, u32 *buf, s32 mode) {
    uint32_t v;

    if (port_timing_call(PORT_T_CDREAD, 'R', -1, &v) && v == 0) {
        return 0;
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
    cd_status = CdlStatStandby;
    return 1;
}

s32 CdReadSync(s32 mode, u8 *result) {
    uint32_t v;

    (void) mode;
    if (result != NULL) {
        result[0] = cd_status;
    }
    /* --timing: the sectors still to come when the emulator's call was
       made (each poll of 48A24's loop draws and flips the screen) */
    if (port_timing_call(PORT_T_CDREADSYNC, 'R', -1, &v)) {
        timing_result(PORT_T_CDREADSYNC, result);
        return (s32) v;
    }
    return 0;
}

s32 CdRead2(s32 mode) {
    (void) mode;
    PORT_STUB();
    return 1;
}

/* ---- streaming (the movies, 48EB4): no frames yet ---- */
void StSetRing(u32 *ring_addr, u32 ring_size) {
    (void) ring_addr;
    (void) ring_size;
    PORT_STUB();
}

void StClearRing(void) {
}

void StSetStream(u32 mode, u32 start_frame, u32 end_frame, void (*func1)(void), void (*func2)(void)) {
    (void) mode;
    (void) start_frame;
    (void) end_frame;
    (void) func1;
    (void) func2;
    PORT_STUB();
}

u32 StFreeRing(u32 *base) {
    (void) base;
    return 0;
}

/* 1: no frame in the ring */
u32 StGetNext(u32 **addr, u32 **header) {
    (void) addr;
    (void) header;
    PORT_STUB();
    return 1;
}

void StSetMask(u32 mask, u32 start, u32 end) {
    (void) mask;
    (void) start;
    (void) end;
}
