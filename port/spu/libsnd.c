/* FutureTankSR (a port of Steel Reign): Psy-Q's libsnd, the functions the
 * game reaches, for the port.
 *
 * Translated from the game's own copy of the library (asm/libsnd/, the
 * objects lib_objects.us.txt names: SSINIT, PLAYMODE, SSSATTR, SSSMV,
 * SSSTART, SSCALL, SSPLAY, SSSTOP, SSSV, SSTABLE, SSTICK, SSVKOFF, SSVKON,
 * SSVOL, UT_AKO, UT_KEYV, UT_VVOL, VM_ALOC1, VM_ALOC2, VM_F, VM_INIT,
 * VM_KEY, VM_N2P, VM_NO1, VM_NOFF, VM_NOWOF, VM_NOWON, VM_SEQ, VM_STAV,
 * VM_VSU, VS_VAB, VS_VH, VS_VTB, VS_VTC, and the three unnamed wrappers at
 * 0x80071CC8, 0x80071CF8 and 0x80072BB4), so that, called with the same
 * arguments, the SPU sees the same register writes in the same order with
 * the same values as on the PlayStation.  Nothing here is Sony's code or
 * data: it is C written from what the library's machine code does.  What
 * the port does differently, and only that:
 *   - the registers are port/spu's SPU, through libspu's
 *     libspu_reg_write()/libspu_reg_read() (the library's pointer
 *     D_801E1168 = 0x1F801C00, and _SsInit's direct stores);
 *   - the tick: _SsStart installs SsSeqCalledTbyT on an interrupt (VSync or
 *     root counter 2); the port's host calls libsnd_port_tick() once a
 *     VSync instead, which does what that interrupt would have done
 *     (libsnd_port_tick(), below);
 *   - GetVideoMode (libetc's) is what main() set (video_mode(), below);
 *   - the sequence table: SsSetTableSize's records hold pointers, so on a
 *     host with 8-byte pointers they don't fit the game's buffer (0xAC
 *     bytes a record on the PlayStation); the records are the library's
 *     own storage here, the game's buffer left alone;
 *   - the sequence interpreter isn't here: the game doesn't link
 *     SsSeqOpen, so no sequence is ever open (open_seqs, D_801FBC70, stays
 *     0) and SsSeqCalledTbyT never calls it (the stubs below abort);
 *   - paths that would read or write outside the library's tables on the
 *     PlayStation (unreachable from the game) abort with a message instead.
 * The pitch table (D_801E116C) is computed, not copied: 0x1000 * 2^(i/192)
 * rounded down, which is the binary's table, all 192 entries.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "psyq/libsnd.h"

#include "libspu_int.h"
#include "libspu_port.h"

#define W(reg, v) libspu_reg_write((reg), (uint16_t)(v))
#define R(reg)    libspu_reg_read(reg)

static void unreachable(const char *what) {
    fprintf(stderr, "libsnd: %s (not reachable from the game)\n", what);
    abort();
}

/* ---- the VAB's layout: LIBSND.H's VabHdr, ProgAtr, VagAtr ---- */

typedef struct VabHdr {
    int32_t form;       /* 0x00: "pBAV" */
    int32_t ver;        /* 0x04 */
    int32_t id;         /* 0x08 */
    uint32_t fsize;     /* 0x0C */
    uint16_t reserved0; /* 0x10 */
    uint16_t ps;        /* 0x12: programs */
    uint16_t ts;        /* 0x14: tones */
    uint16_t vs;        /* 0x16: VAGs (the library reads its low byte) */
    uint8_t mvol;       /* 0x18 */
    uint8_t pan;        /* 0x19 */
    uint8_t attr1;      /* 0x1A */
    uint8_t attr2;      /* 0x1B */
    uint32_t reserved1; /* 0x1C */
} VabHdr;

typedef struct ProgAtr {
    uint8_t tones;      /* 0x00 */
    uint8_t mvol;       /* 0x01 */
    uint8_t prior;      /* 0x02 */
    uint8_t mode;       /* 0x03 */
    uint8_t mpan;       /* 0x04 */
    uint8_t reserved0;  /* 0x05 */
    int16_t attr;       /* 0x06 */
    /* 0x08: the library's, written by SsVabOpenHeadWithMode: the program's
       block in the tone table (programs with tones counted before it) */
    uint32_t reserved1;
    /* 0x0C: also the library's: the SPU addresses (in 8-byte units) where
       VAG 2i+1 and VAG 2i+2 start (i the program's number), written by
       SsVabOpenHeadWithMode, read by SpuVmDoAllocate */
    union {
        uint32_t reserved2;
        uint16_t vag_addr[2];
    };
} ProgAtr;

typedef struct VagAtr {
    uint8_t prior;      /* 0x00 */
    uint8_t mode;       /* 0x01: bit 2, reverb */
    uint8_t vol;        /* 0x02 */
    uint8_t pan;        /* 0x03 */
    uint8_t center;     /* 0x04 */
    uint8_t shift;      /* 0x05 */
    uint8_t min;        /* 0x06 */
    uint8_t max;        /* 0x07 */
    uint8_t vibW;       /* 0x08 */
    uint8_t vibT;       /* 0x09 */
    uint8_t porW;       /* 0x0A */
    uint8_t porT;       /* 0x0B */
    uint8_t pbmin;      /* 0x0C */
    uint8_t pbmax;      /* 0x0D */
    uint8_t reserved1;  /* 0x0E */
    uint8_t reserved2;  /* 0x0F */
    uint16_t adsr1;     /* 0x10 */
    uint16_t adsr2;     /* 0x12 */
    int16_t prog;       /* 0x14 */
    int16_t vag;        /* 0x16 (the library reads its low byte) */
    int16_t reserved[4]; /* 0x18 */
} VagAtr;

_Static_assert(sizeof(VabHdr) == 0x20, "VabHdr");
_Static_assert(sizeof(ProgAtr) == 0x10, "ProgAtr");
_Static_assert(sizeof(VagAtr) == 0x20, "VagAtr");

#define VAB_MAX 16

/* ---- the library's state ---- */

/* a voice's record (D_801FB638, 0x34 bytes each, 24) */
typedef struct SndVoice {
    int16_t vag;        /* 0x00: the VAG keyed on (0xFF noise), 0 after a key off */
    uint16_t age;       /* 0x02: allocations since this voice's (SpuVmAlloc) */
    uint16_t pitch;     /* 0x04: 0 keyed off, 10 noise */
    uint16_t envx;      /* 0x06: the envelope's level, read back each tick; 0x7FFF at allocation */
    int16_t velocity;   /* 0x08: the key on's volume (sequences only) */
    uint8_t pan;        /* 0x0A: the key on's pan */
    uint8_t unk0B;
    int16_t note;       /* 0x0C */
    int16_t owner;      /* 0x0E: the sequence (seq | sep << 8) that keyed it on, 0x21 the voice functions */
    int16_t prog_block; /* 0x10: the program's block in the tone table (ProgAtr.reserved1) */
    int16_t prog;       /* 0x12 */
    int16_t tone;       /* 0x14 */
    int16_t vab;        /* 0x16 */
    int16_t prior;      /* 0x18 */
    uint8_t unk1A;
    uint8_t state;      /* 0x1B: 0 free, 1 keyed on, 2 noise */
    int16_t unk1C;      /* 0x1C: nonzero, SpuVmFlush calls voice_fn_1c (never: only zeroed in this game) */
    int16_t unk1E, unk20, unk22, unk24; /* 0x1E-0x24: zeroed by SpuVmInit, unused here */
    uint16_t unk26;
    int16_t unk28;      /* 0x28: nonzero, SpuVmFlush calls voice_fn_28 (never: only zeroed) */
    int16_t unk2A, unk2C, unk2E, unk30; /* 0x2A-0x30: zeroed by SpuVmInit, unused here */
    uint16_t unk32;
} SndVoice;

/* the voice registers as the library will write them at the next tick
   (D_801FBCA8, the SPU's own layout, 24) */
typedef struct VoiceShadow {
    uint16_t voll;      /* 0x0 */
    uint16_t volr;      /* 0x2 */
    uint16_t pitch;     /* 0x4 */
    uint16_t addr;      /* 0x6 */
    uint16_t adsr1;     /* 0x8 */
    uint16_t adsr2;     /* 0xA */
    uint16_t unkC, unkE;
} VoiceShadow;

/* which of a voice's shadow registers SpuVmFlush writes (D_801FBB38) */
#define DIRTY_VOLL  0x01 /* voll and volr: the flush tests bit 0 for both */
#define DIRTY_VOLR  0x02
#define DIRTY_PITCH 0x04
#define DIRTY_ADDR  0x08
#define DIRTY_ADSR1 0x10 /* adsr1 and adsr2: the flush tests bit 4 for both */
#define DIRTY_ADSR2 0x20

/* the key on under way (D_801FBC78-D_801FBC97): what SpuVmVSetUp and
   SpuVmKeyOn gather for SpuVmAlloc, SpuVmDoAllocate, note2pitch,
   SpuVmKeyOnNow and vmNoiseOn */
typedef struct KeyOn {
    uint8_t tones;      /* D_801FBC78: the program's tones */
    uint8_t vab;        /* D_801FBC79 */
    uint8_t note;       /* D_801FBC7A */
    uint8_t unk7B;      /* D_801FBC7B: zeroed by SpuVmKeyOn */
    uint8_t vol;        /* D_801FBC7C */
    uint8_t pan;        /* D_801FBC7D */
    uint8_t prog;       /* D_801FBC7E */
    uint8_t prog_block; /* D_801FBC7F: ProgAtr.reserved1 */
    uint8_t prog_mvol;  /* D_801FBC82 */
    uint8_t prog_mpan;  /* D_801FBC83 */
    uint8_t tone;       /* D_801FBC84 */
    uint8_t tone_vol;   /* D_801FBC85 */
    uint8_t tone_pan;   /* D_801FBC86 */
    uint8_t tone_prior; /* D_801FBC87 */
    uint8_t tone_center; /* D_801FBC88 */
    uint8_t tone_shift; /* D_801FBC89 */
    uint8_t tone_min;   /* D_801FBC8A */
    uint8_t tone_max;   /* D_801FBC8B */
    uint8_t tone_mode;  /* D_801FBC8C */
    uint16_t seq_sep;   /* D_801FBC8E: seq | sep << 8, 0x21 the voice functions */
    uint16_t vag;       /* D_801FBC90 */
    uint16_t voice;     /* D_801FBC92 */
    int16_t shadow8;    /* D_801FBC94: voice * 8 (the shadow's index in halfwords) */
    uint16_t tone_slot; /* D_801FBC96: prog_block * 16 + tone */
} KeyOn;

/* a sequence's record (SsSetTableSize's, 0xAC bytes each on the
   PlayStation).  Fields by their PlayStation offset; most are the
   sequence interpreter's, which isn't here (the header's comment). */
typedef struct SeqRec {
    uint8_t unk0;       /* 0x00 */
    uint8_t *unk4;      /* 0x04: a pointer into the sequence's data */
    uint8_t *unk8;      /* 0x08: likewise: _SsSndStop copies it to 0x04 and 0x0C */
    uint8_t *unkC;      /* 0x0C */
    uint8_t unk10, unk11; /* 0x10, 0x11 */
    uint8_t chan;       /* 0x12: indexes chan_vol at a key on */
    uint8_t unk13, unk14, unk15, unk16;
    uint8_t unk17[16];  /* 0x17: 0x40 each after a stop */
    uint8_t unk27, unk28, unk29, unk2A;
    uint8_t unk2B;      /* 0x2B: 1 when played, 0 when stopped */
    uint8_t unk2C[16];  /* 0x2C: 0..15 after a stop */
    uint8_t unk3C;      /* 0x3C: 0xFF from SsSetTableSize */
    int16_t unk3E, unk40, unk42, unk44;
    int16_t l_count;    /* 0x46: SsSeqPlay's */
    int16_t unk48;      /* 0x48 */
    int16_t unk4A, unk4C;
    int16_t chan_vol[16]; /* 0x4E: scales the key on's volume (/127) */
    int16_t unk6E;
    uint16_t unk70, unk72; /* 0x70: 0x72 copied to it by a stop */
    uint16_t voll, volr; /* 0x74, 0x76: SpuVmSetSeqVol's (1-127) */
    int16_t unk78, unk7A; /* 0x78, 0x7A: 0x7F */
    uint32_t unk7C, unk80, unk84, unk88, unk8C; /* 0x88 = 0x7C, 0x8C = 0x84 after a stop */
    uint32_t flags;     /* 0x90: SEQ_* */
    uint32_t unk94, unk98, unk9C, unkA0, unkA4, unkA8;
} SeqRec;

/* SeqRec.flags: what SsSeqCalledTbyT does for the sequence */
#define SEQ_PLAY    0x001 /* _SsSndPlay */
#define SEQ_PAUSE   0x002 /* _SsSndPause */
#define SEQ_STOP    0x004 /* _SsSndStop, then flags cleared */
#define SEQ_REPLAY  0x008 /* _SsSndReplay */
#define SEQ_CRES    0x010 /* _SsSndCrescendo */
#define SEQ_DECRES  0x020 /* _SsSndDecrescendo */
#define SEQ_TEMPO1  0x040 /* _SsSndTempo */
#define SEQ_TEMPO2  0x080 /* _SsSndTempo too */
#define SEQ_UNK200  0x200 /* cleared by Snd_SetPlayMode */

#define SEQ_MAX 32           /* D_801FD650's entries */
#define SEQ_RECORDS_MAX 512  /* the port's storage for them */

static SndVoice voices[24];          /* D_801FB638 */
static VoiceShadow shadow[24];       /* D_801FBCA8 */
static uint8_t dirty[24];            /* D_801FBB38 */
static KeyOn kon;                    /* D_801FBC78 */
static uint8_t voice_count;          /* D_801FBC6C: the voices the library allocates (24) */
static uint16_t kon_lo, kon_hi;      /* D_801FB590, D_801FB592: key on, for the next tick */
static uint16_t koff_lo, koff_hi;    /* D_801FDFFC, D_801FDFFE: key off, for the next tick */
static uint16_t rev_lo, rev_hi;      /* D_801FB594, D_801FB596: reverb on, written each tick */
static uint32_t silent[16];          /* D_801FDFB8: each tick's voices at envelope level 0 */
static uint32_t silent_idx;          /* D_801FBE34 */
static uint8_t no_silence_check;     /* D_801FBE30 */
static int16_t mono;                 /* D_801FBC44: 1, the voices' volumes made equal */
static int32_t in_tick;              /* D_801FBC48: SsSeqCalledTbyT (and SsUtKeyOffV) under way */
static int16_t max_progs;            /* D_801FBC4C: 0x40 or 0x80 programs a VAB */
static ProgAtr *cur_progs;           /* D_801FBC50 */
static VabHdr *cur_hdr;              /* D_801FBC58 */
static VagAtr *cur_tones;            /* D_801FBC5C */
static uint32_t open_seqs;           /* D_801FBC70: open sequences, a bit each (never set: no SsSeqOpen) */
static void (*voice_fn_1c)(int32_t); /* D_801FBE28: never set in this game */
static void (*voice_fn_28)(int32_t); /* D_801FBC74: never set in this game */
static uint16_t adsr2_add;           /* D_801FBBE0: added to the tone's adsr2 */
static uint16_t unk_bb20, unk_bb22;  /* D_801FBB20, D_801FBB22: 0x3FFF, unused here */
static uint32_t unk_bb18, unk_bb1c;  /* D_801FBB18, D_801FBB1C: 0, unused here */
static uint8_t malloc_table[(32 + 1) * 8]; /* D_801F8CA8: SpuInitMalloc's records */

static uint8_t vab_status[VAB_MAX];  /* D_801FBC98: 0 free, 1 open (or opening), 2 head open, body not sent */
static uint16_t vab_open_count;      /* D_801FDF30 */
static VabHdr *vab_hdr[VAB_MAX];     /* D_801FBBA0 */
static ProgAtr *vab_progs[VAB_MAX];  /* D_801FBB58 */
static VagAtr *vab_tones[VAB_MAX];   /* D_801FBBE8 */
static uint8_t *vab_vagoff_end[VAB_MAX]; /* D_801FDF78: the header past its VAG size table */
static uint32_t vab_spu_addr[VAB_MAX]; /* D_801FDF38 */
static uint32_t vab_body_size[VAB_MAX]; /* D_801FDEF0 */

static SeqRec *seq_table[SEQ_MAX];   /* D_801FD650 */
static SeqRec seq_records[SEQ_RECORDS_MAX]; /* the port's: the game's table on the PlayStation */
static int16_t seq_s_max, seq_t_max; /* D_801FDED0, D_801FDED8 */
static uint32_t seq_unk_d6d0[32][16]; /* D_801FD6D0: zeroed by _SsInit, unused here */

static int32_t tick_rate;            /* D_801FD638: ticks a second */
static int32_t tick_mode = 0x3C;     /* D_801E1150 */
static int32_t tick_none = 1;        /* D_801E1154: SS_NOTICK given */
static void (*tick_fn)(void) = SsSeqCalledTbyT; /* D_801E1158 */
static uint8_t tick_by_vsync_cb;     /* D_801E1160 */
static uint8_t tick_1per2;           /* D_801E1161 */
static uint8_t tick_irq = 0x7F;      /* D_801E1162 */
static int32_t tick_half;            /* D_801E1164: _SsSeqCalledTbyT_1per2's toggle */

/* ---- the pitch table (D_801E116C): a semitone in 16 steps, 12 semitones,
   0x1000 to 0x2000.  The binary's 192 entries are 0x1000 * 2^(i/192)
   rounded down (the nearest any of them comes to an integer is 0.007, so
   double precision gets every one right). ---- */

static uint16_t pitch_table[192];
static int pitch_table_made;

static uint16_t pitch_entry(int i) {
    if (!pitch_table_made) {
        for (int k = 0; k < 192; k++)
            pitch_table[k] = (uint16_t)floor(4096.0 * exp2(k / 192.0));
        pitch_table_made = 1;
    }
    if (i < 0 || i >= 192)
        /* a note more than 60 semitones below the tone's centre: the
           PlayStation reads before the table (the library's variables) */
        unreachable("note2pitch: a note too far below the tone's centre");
    return pitch_table[i];
}

/* ---- the host: libetc's GetVideoMode, the tick ---- */

/* GetVideoMode returns what SetVideoMode set: main() (src/3370.c) calls
   SetVideoMode(MODE_PAL) first thing in eu, before the sound is set up,
   and nothing in us, where the variable keeps its initial MODE_NTSC (0). */
static int32_t video_mode(void) {
    return VERSION_EU ? 1 : 0;
}

/* what _SsStart installed (on the PlayStation, kernel callbacks) */
static void (*vsync_callback)(void); /* VSyncCallback's */
static void (*irq0_callback)(void);  /* InterruptCallback(0, ...)'s: the VSync interrupt */
static void (*rcnt2_callback)(void); /* InterruptCallback(6, ...)'s: root counter 2 */
static uint32_t rcnt2_target;        /* SetRCnt(RCntCNT2, target, RCntMdINTR) */
static uint32_t rcnt2_count;

/* root counter 2 counts the system clock / 8 (the library's constants,
   0x409980 = 33868800 / 8, assume it); the host's VSync is 1/60 s (us) or
   1/50 s (eu) exactly, as libspu_port.h's frames */
#define RCNT2_PER_VSYNC (33868800 / 8 / (VERSION_EU ? 50 : 60))

static void _SsTrapIntrVSync(void) {
    /* first the VSync interrupt's handler it replaced (D_801E115C,
       libetc's): not the port's business */
    tick_fn();
}

static void _SsSeqCalledTbyT_1per2(void) {
    if (tick_half == 0)
        tick_half = 1;
    else {
        tick_half = 0;
        tick_fn();
    }
}

/* In the game's tick mode, SsSetTickMode(1): us takes SS_TICKVSYNC, and
   SsStart puts _SsTrapIntrVSync on the VSync interrupt, so a tick a VSync;
   eu takes 60 ticks a second, and SsStart puts _SsSeqCalledTbyT_1per2 on
   root counter 2 at 120 Hz, so 60 ticks a second against 50 VSyncs (1.2
   a VSync, as the counter's interrupts fall). */
void libsnd_port_tick(void) {
    if (vsync_callback)
        vsync_callback();
    if (irq0_callback)
        irq0_callback();
    if (rcnt2_callback && rcnt2_target) {
        rcnt2_count += RCNT2_PER_VSYNC;
        while (rcnt2_count >= rcnt2_target) {
            rcnt2_count -= rcnt2_target;
            rcnt2_callback();
        }
    }
}

/* ---- vm_nowof.c: SpuVmKeyOffNow ---- */

static void SpuVmKeyOffNow(void) {
    uint16_t v = kon.voice;
    uint16_t lo, hi;
    if (v < 16) {
        lo = (uint16_t)(1u << v);
        hi = 0;
    } else {
        lo = 0;
        hi = (uint16_t)(1u << (v - 16));
    }
    voices[v].state = 0;
    voices[v].pitch = 0;
    voices[v].vag = 0;
    koff_lo |= lo;
    kon_lo &= (uint16_t)~koff_lo;
    koff_hi |= hi;
    kon_hi &= (uint16_t)~koff_hi;
}

/* ---- vm_f.c: SpuVmFlush, the tick's register writes ---- */

static void SpuVmFlush(void) {
    int32_t v;
    uint32_t *now;

    silent_idx = (silent_idx + 1) & 0xF;
    now = &silent[silent_idx];
    *now = 0;
    for (v = 0; v < voice_count; v++) {
        voices[v].envx = R(SPU_VOICE(v, 0xC));
        if (voices[v].envx == 0)
            *now |= 1u << v;
    }
    if (!no_silence_check) {
        /* the voices silent in every one of the last ticks: 15 of the 16
           entries, the loop stops one short */
        uint32_t all = 0xFFFFFFFF;
        for (int i = 0; i < 15; i++)
            all &= silent[i];
        for (v = 0; v < voice_count; v++) {
            if (all & (1u << v)) {
                if (voices[v].state == 2)
                    SpuSetNoiseVoice(0, 0xFFFFFF);
                voices[v].state = 0;
            }
        }
    }
    kon_lo &= (uint16_t)~koff_lo;
    kon_hi &= (uint16_t)~koff_hi;
    for (v = 0; v < 24; v++) {
        if (voices[v].unk1C)
            voice_fn_1c(v);
        if (voices[v].unk28)
            voice_fn_28(v);
    }
    for (v = 0; v < 24; v++) {
        if (dirty[v] & DIRTY_VOLL) {
            W(SPU_VOICE(v, 0x0), shadow[v].voll);
            W(SPU_VOICE(v, 0x2), shadow[v].volr);
        }
        if (dirty[v] & DIRTY_PITCH)
            W(SPU_VOICE(v, 0x4), shadow[v].pitch);
        if (dirty[v] & DIRTY_ADDR)
            W(SPU_VOICE(v, 0x6), shadow[v].addr);
        if (dirty[v] & DIRTY_ADSR1) {
            W(SPU_VOICE(v, 0x8), shadow[v].adsr1);
            W(SPU_VOICE(v, 0xA), shadow[v].adsr2);
        }
        dirty[v] = 0;
    }
    {
        uint16_t off_lo = koff_lo, off_hi = koff_hi;
        uint16_t on_lo = kon_lo, on_hi = kon_hi;
        uint16_t r_lo = rev_lo, r_hi = rev_hi;
        koff_lo = 0;
        koff_hi = 0;
        kon_lo = 0;
        kon_hi = 0;
        W(0x18C, off_lo);
        W(0x18E, off_hi);
        W(0x188, on_lo);
        W(0x18A, on_hi);
        W(0x198, r_lo);
        W(0x19A, r_hi);
    }
}

/* ---- vm_init.c: SpuVmInit ---- */

static void SpuVmInit(uint8_t vnum) {
    _spu_setInTransfer(0);
    adsr2_add = 0;
    SpuInitMalloc(32, (char *)malloc_table);
    memset(shadow, 0, sizeof shadow); /* 0xC0 halfwords */
    memset(dirty, 0, sizeof dirty);
    vab_open_count = 0;
    memset(vab_status, 0, sizeof vab_status);
    voice_count = vnum < 24 ? vnum : 24;
    for (uint16_t v = 0; v < voice_count; v++) {
        voices[v].age = 0x18;
        voices[v].owner = -1;
        voices[v].vag = 0xFF;
        voices[v].state = 0;
        voices[v].pitch = 0;
        voices[v].envx = 0;
        voices[v].prog_block = 0;
        voices[v].prog = 0;
        voices[v].tone = 0xFF;
        voices[v].velocity = 0;
        voices[v].pan = 0x40;
        voices[v].unk1C = 0;
        voices[v].unk1E = 0;
        voices[v].unk20 = 0;
        voices[v].unk22 = 0;
        voices[v].unk28 = 0;
        voices[v].unk2A = 0;
        voices[v].unk2C = 0;
        voices[v].unk2E = 0;
        voices[v].unk30 = 0;
        voices[v].unk24 = 0;
        W(SPU_VOICE(v, 0x6), 0x200);
        W(SPU_VOICE(v, 0x4), 0x1000);
        W(SPU_VOICE(v, 0x8), 0x80FF);
        W(SPU_VOICE(v, 0x0), 0);
        W(SPU_VOICE(v, 0x2), 0);
        W(SPU_VOICE(v, 0xA), 0x4000);
        kon.voice = v;
        SpuVmKeyOffNow();
    }
    unk_bb20 = 0x3FFF;
    unk_bb22 = 0x3FFF;
    kon_lo = 0;
    kon_hi = 0;
    koff_lo = 0; /* koff_hi isn't: voices 16-23's key off goes out at the flush */
    rev_lo = 0;
    rev_hi = 0;
    unk_bb18 = 0;
    unk_bb1c = 0;
    no_silence_check = 0;
    mono = 0;
    max_progs = 0x80;
    SpuVmFlush();
}

/* ---- ssinit.c: _SsInit; the wrappers ---- */

static void _SsInit(void) {
    /* the voices' registers, then the common ones from main volume to
       ENDX (D_801E1120, D_801E1130) */
    static const uint16_t voice_init[8] = {0x0000, 0x0000, 0x1000, 0x3000, 0x00BF, 0x0000, 0x0000, 0x0000};
    static const uint16_t common_init[16] = {0x3FFF, 0x3FFF};
    for (int v = 0; v < 24; v++)
        for (int i = 0; i < 8; i++)
            W(SPU_VOICE(v, i * 2), voice_init[i]);
    for (int i = 0; i < 16; i++)
        W(0x180 + i * 2, common_init[i]);
    SpuVmInit(0x18);
    memset(seq_unk_d6d0, 0, sizeof seq_unk_d6d0);
    tick_rate = 0x3C;
    open_seqs = 0;
    in_tick = 0;
}

static void func_80071CF8(void) {
    _SpuInit(0);
}

/* LIBSND's SsInit or SsInitHot (the same code) */
void func_80071CC8(void) {
    /* ResetCallback() first: libetc's, not the port's business */
    func_80071CF8();
    _SsInit();
}

/* one of several library functions with this code (SsQuit among them) */
void func_80072BB4(void) {
    SpuQuit();
}

/* ---- sstable.c, sstick.c, ssstart.c ---- */

void SsSetTableSize(char *table, s16 s_max, s16 t_max) {
    (void)table; /* the port's records are its own (the header's comment) */
    seq_s_max = s_max;
    seq_t_max = t_max;
    if (s_max > SEQ_MAX || (s_max > 0 && t_max > 0 && (int32_t)s_max * t_max > SEQ_RECORDS_MAX))
        unreachable("SsSetTableSize: more sequences than the tables hold");
    for (int32_t i = 0; i < s_max; i++)
        seq_table[i] = seq_records + i * t_max;
    for (int32_t i = 0; i < seq_s_max; i++) {
        for (int32_t j = 0; j < seq_t_max; j++) {
            SeqRec *r = seq_table[i] + j;
            r->flags = 0;
            r->unk3C = 0xFF;
            r->unk0 = 0;
            r->unk3E = 0;
            r->unk40 = 0;
            r->unk94 = 0;
            r->unk98 = 0;
            r->unk42 = 0;
            r->unkA4 = 0;
            r->unkA0 = 0;
            r->unk9C = 0;
            r->unk44 = 0;
            r->voll = 0x7F;
            r->volr = 0x7F;
            r->unk78 = 0x7F;
            r->unk7A = 0x7F;
        }
    }
}

void SsSetTickMode(s32 mode) {
    int32_t vmode = video_mode();
    if (mode & 0x1000) {
        tick_none = 1;
        tick_mode = mode & 0xFFF;
    } else {
        tick_none = 0;
        tick_mode = mode;
    }
    if (tick_mode >= 6) {
        tick_rate = tick_mode;
        return;
    }
    switch (tick_mode) {
    case 0: /* SS_NOTICK0 */
        tick_rate = vmode == 1 ? 50 : 60;
        break;
    case 1: /* SS_TICK60 */
        tick_rate = 60;
        tick_mode = vmode != 0 ? 60 : 5;
        break;
    case 2: /* SS_TICK240 */
        tick_rate = 240;
        break;
    case 3: /* SS_TICK120 */
        tick_rate = 120;
        break;
    case 4: /* SS_TICK50 */
        tick_rate = 50;
        tick_mode = vmode == 1 ? 5 : 50;
        break;
    case 5: /* SS_TICKVSYNC */
        tick_rate = vmode == 1 ? 50 : 60;
        break;
    default: /* negative */
        tick_rate = 60;
        break;
    }
}

static void _SsStart(int32_t root_counter) {
    uint32_t rcnt = 2;          /* RCntCNT2 (0xF2000002) */
    uint32_t target = 0x44E8;

    /* a busy loop of 1000 iterations first: nothing to the port */
    tick_by_vsync_cb = 0;
    tick_irq = 6;
    tick_1per2 = 0;
    /* D_801E115C (the VSync handler _SsTrapIntrVSync chains to) = 0 */
    switch (tick_mode) {
    case 0:
        tick_irq = 0x7F;
        return;
    case 2:
        break;
    case 3:
        target = 0x89D0;
        break;
    case 5:
        tick_irq = 0;
        if (!root_counter)
            tick_by_vsync_cb = 1;
        else {
            rcnt = 3; /* RCntCNT3, the VSync */
            target = 1;
        }
        break;
    default:
        if (tick_none)
            return;
        if (tick_mode < 70) {
            target = (uint32_t)(0x204CC0 / tick_mode);
            tick_1per2++;
        } else
            target = (uint32_t)(0x409980 / tick_mode);
        break;
    }
    /* EnterCriticalSection() ... ExitCriticalSection() around the rest */
    if (tick_by_vsync_cb) {
        vsync_callback = tick_fn; /* VSyncCallback(D_801E1158) */
        return;
    }
    /* ResetRCnt(rcnt); SetRCnt(rcnt, target & 0xFFFF, RCntMdINTR) */
    if (rcnt == 2) {
        rcnt2_target = target & 0xFFFF;
        rcnt2_count = 0;
    }
    if (tick_irq == 0) {
        /* D_801E115C = InterruptCallback(0, NULL): libetc's handler */
        irq0_callback = _SsTrapIntrVSync;
    } else
        /* InterruptCallback(tick_irq = 6, ...): root counter 2 */
        rcnt2_callback = tick_1per2 ? _SsSeqCalledTbyT_1per2 : tick_fn;
}

void SsStart(void) {
    _SsStart(1);
}

void SsStart2(void) {
    _SsStart(0);
}

/* ---- the sequence interpreter: not linked in effect (the header's
   comment).  SsSeqCalledTbyT calls these only for an open sequence, and no
   sequence is ever open: SsSeqOpen isn't in the game. ---- */

static void _SsSndPlay(int16_t seq, int16_t sep) {
    (void)seq, (void)sep;
    unreachable("_SsSndPlay: a sequence is open");
}
static void _SsSndCrescendo(int16_t seq, int16_t sep) {
    (void)seq, (void)sep;
    unreachable("_SsSndCrescendo: a sequence is open");
}
static void _SsSndDecrescendo(int16_t seq, int16_t sep) {
    (void)seq, (void)sep;
    unreachable("_SsSndDecrescendo: a sequence is open");
}
static void _SsSndTempo(int16_t seq, int16_t sep) {
    (void)seq, (void)sep;
    unreachable("_SsSndTempo: a sequence is open");
}
static void _SsSndPause(int16_t seq, int16_t sep) {
    (void)seq, (void)sep;
    unreachable("_SsSndPause: a sequence is open");
}
static void _SsSndReplay(int16_t seq, int16_t sep) {
    (void)seq, (void)sep;
    unreachable("_SsSndReplay: a sequence is open");
}
static void _SsSndStop(int16_t seq, int16_t sep);

/* ---- sscall.c: SsSeqCalledTbyT, the tick ---- */

void SsSeqCalledTbyT(void) {
    if (in_tick == 1)
        return;
    in_tick = 1;
    SpuVmFlush();
    for (int32_t i = 0; i < seq_s_max; i++) {
        if (!(open_seqs & (1u << i)))
            continue;
        for (int32_t j = 0; j < seq_t_max; j++) {
            SeqRec *r = seq_table[i] + j;
            if (r->flags & SEQ_PLAY) {
                _SsSndPlay((int16_t)i, (int16_t)j);
                if (r->flags & SEQ_CRES)
                    _SsSndCrescendo((int16_t)i, (int16_t)j);
                if (r->flags & SEQ_DECRES)
                    _SsSndDecrescendo((int16_t)i, (int16_t)j);
                if (r->flags & SEQ_TEMPO1)
                    _SsSndTempo((int16_t)i, (int16_t)j);
                if (r->flags & SEQ_TEMPO2)
                    _SsSndTempo((int16_t)i, (int16_t)j);
            }
            if (r->flags & SEQ_PAUSE)
                _SsSndPause((int16_t)i, (int16_t)j);
            if (r->flags & SEQ_REPLAY)
                _SsSndReplay((int16_t)i, (int16_t)j);
            if (r->flags & SEQ_STOP) {
                _SsSndStop((int16_t)i, (int16_t)j);
                r->flags = 0;
            }
        }
    }
    in_tick = 0;
}

/* a sequence's record: SsSetTableSize's pointer for seq, sep records on
   (on the PlayStation an unset pointer is 0, the record the kernel's RAM) */
static SeqRec *seq_rec(int32_t seq, int32_t sep) {
    if (seq < 0 || seq >= SEQ_MAX || !seq_table[seq])
        unreachable("a sequence SsSetTableSize didn't make");
    SeqRec *r = seq_table[seq] + sep;
    if (r < seq_records || r >= seq_records + SEQ_RECORDS_MAX)
        unreachable("a sequence past SsSetTableSize's table");
    return r;
}

/* the record of seq | sep << 8, as the SpuVm functions find it */
static SeqRec *seq_rec_of(uint16_t seq_sep) {
    return seq_rec(seq_sep & 0xFF, (seq_sep >> 8) & 0xFF);
}

/* ---- sssmv.c, sssattr.c, sssv.c ---- */

void SsSetMVol(s16 voll, s16 volr) {
    SpuCommonAttr attr;
    memset(&attr, 0, sizeof attr); /* the rest is the stack's: unread */
    attr.mask = SPU_COMMON_MVOLL | SPU_COMMON_MVOLR;
    attr.mvol.left = (int16_t)(voll * 129);
    attr.mvol.right = (int16_t)(volr * 129);
    SpuSetCommonAttr(&attr);
}

void SsSetSerialAttr(char s_num, char attr_, char mode) {
    SpuCommonAttr attr;
    /* the rest is the stack's; and so is the mask, for an s_num or attr
       other than 0 or 1 (the game's are 0, 0) */
    memset(&attr, 0, sizeof attr);
    if ((uint8_t)s_num == 0) {
        if ((uint8_t)attr_ == 0) { /* SS_MIX */
            attr.mask = SPU_COMMON_CDMIX;
            attr.cd.mix = (uint8_t)mode;
        }
        if ((uint8_t)attr_ == 1) { /* SS_REV */
            attr.mask = SPU_COMMON_CDREV;
            attr.cd.reverb = (uint8_t)mode;
        }
    }
    if ((uint8_t)s_num == 1) {
        if ((uint8_t)attr_ == 0) {
            attr.mask = SPU_COMMON_EXTMIX;
            attr.ext.mix = (uint8_t)mode;
        }
        if ((uint8_t)attr_ == 1) {
            attr.mask = SPU_COMMON_EXTREV;
            attr.ext.reverb = (uint8_t)mode;
        }
    }
    SpuSetCommonAttr(&attr);
}

void SsSetSerialVol(char s_num, s16 voll, s16 volr) {
    SpuCommonAttr attr;
    memset(&attr, 0, sizeof attr); /* as SsSetSerialAttr's */
    if ((uint8_t)s_num == 0) {
        attr.mask = SPU_COMMON_CDVOLL | SPU_COMMON_CDVOLR;
        if (voll >= 0x80)
            voll = 0x7F;
        if (volr >= 0x80)
            volr = 0x7F;
        attr.cd.volume.left = (int16_t)(voll * 258);
        attr.cd.volume.right = (int16_t)(volr * 258);
    }
    if ((uint8_t)s_num == 1) {
        attr.mask = SPU_COMMON_EXTVOLL | SPU_COMMON_EXTVOLR;
        if (voll >= 0x80)
            voll = 0x7F;
        if (volr >= 0x80)
            volr = 0x7F;
        attr.ext.volume.left = (int16_t)(voll * 258);
        attr.ext.volume.right = (int16_t)(volr * 258);
    }
    SpuSetCommonAttr(&attr);
}

/* ---- vm_seq.c: the sequences' volumes ---- */

static int16_t SpuVmSetSeqVol(int16_t seq_sep, uint16_t voll, uint16_t volr, int16_t mode) {
    SeqRec *r = seq_rec_of((uint16_t)seq_sep);

    kon.seq_sep = (uint16_t)seq_sep;
    if (voll == 0)
        voll = 1;
    r->voll = voll;
    if (volr == 0)
        volr = 1;
    r->volr = volr;
    if (r->voll >= 0x80)
        r->voll = 0x7F;
    if (r->volr >= 0x80)
        r->volr = 0x7F;
    if (mode == 1 && voice_count) {
        for (int16_t v = 0; v < voice_count; v++) {
            SndVoice *vc = &voices[v];
            int32_t a;
            uint32_t vol, left, right, l2, r2;
            uint8_t pan;
            VagAtr *tone;

            if ((uint16_t)vc->owner != (uint16_t)seq_sep)
                continue;
            /* the VAB is the last key on's (cur_*), not the voice's */
            a = vc->velocity * r->chan_vol[r->chan] / 127;
            a = cur_hdr->mvol * (a * 0x3FFF) / 16129;
            tone = &cur_tones[vc->prog_block * 16 + vc->tone];
            vol = (uint32_t)(a * cur_progs[vc->prog].mvol * tone->vol) / 16129u;
            left = vol * r->voll / 127u;
            right = vol * r->volr / 127u;
            pan = tone->pan;
            if (pan < 0x40)
                right = right * pan / 63u;
            else
                left = left * (127u - pan) / 63u;
            /* the programs' and the key on's pans: the 16-bit values */
            pan = cur_progs[vc->prog].mpan;
            if (pan < 0x40)
                right = (uint32_t)((int32_t)(uint16_t)right * pan / 63);
            else
                left = (uint32_t)((int32_t)(uint16_t)left * (127 - pan) / 63);
            pan = vc->pan;
            if (pan < 0x40)
                right = (uint32_t)((int32_t)(uint16_t)right * pan / 63);
            else
                left = (uint32_t)((int32_t)(uint16_t)left * (127 - pan) / 63);
            if (mono == 1) {
                if ((uint16_t)left < (uint16_t)right)
                    left = right;
                else
                    right = left;
            }
            /* signed products and division here */
            l2 = (uint32_t)((int32_t)((uint32_t)(uint16_t)left * (uint16_t)left) / 16383);
            r2 = (uint32_t)((int32_t)((uint32_t)(uint16_t)right * (uint16_t)right) / 16383);
            shadow[v].voll = (uint16_t)l2;
            shadow[v].volr = (uint16_t)r2;
            dirty[v] |= DIRTY_VOLL | DIRTY_VOLR;
        }
    }
    return (int16_t)kon.seq_sep;
}

static int16_t SpuVmGetSeqVol(int16_t seq_sep, s16 *voll, s16 *volr) {
    SeqRec *r = seq_rec_of((uint16_t)seq_sep);
    kon.seq_sep = (uint16_t)seq_sep;
    *voll = (s16)r->voll;
    *volr = (s16)r->volr;
    return (int16_t)kon.seq_sep;
}

static void SpuVmSeqKeyOff(int16_t seq_sep) {
    for (uint8_t v = 0; v < voice_count; v++) {
        if (voices[v].owner == seq_sep) {
            kon.voice = v;
            SpuVmKeyOffNow();
        }
    }
}

/* ---- ssvol.c, playmode.c, ssplay.c, ssstop.c ---- */

void SsSeqSetVol(s16 seq_access_num, s16 voll, s16 volr) {
    SpuVmSetSeqVol(seq_access_num, (uint16_t)voll, (uint16_t)volr, 1);
}

void SsSepSetVol(s16 sep_access_num, s16 seq_num, s16 voll, s16 volr) {
    SpuVmSetSeqVol((int16_t)(sep_access_num | seq_num << 8), (uint16_t)voll, (uint16_t)volr, 1);
}

void SsSeqGetVol(s16 access_num, s16 seq_num, s16 *voll, s16 *volr) {
    SpuVmGetSeqVol((int16_t)(access_num | seq_num << 8), voll, volr);
}

static void Snd_SetPlayMode(int16_t seq, int16_t sep, uint8_t mode, int16_t l_count) {
    SeqRec *r = seq_rec(seq, sep);
    r->flags &= ~(uint32_t)SEQ_UNK200;
    r->flags &= ~(uint32_t)SEQ_STOP;
    r->l_count = l_count;
    if (mode == 1) { /* SSPLAY_PLAY */
        r->flags |= SEQ_PLAY;
        r->unk48 = 0;
        r->unk2B = 1;
        SpuVmSetSeqVol((int16_t)(seq | sep << 8), r->voll, r->volr, 0);
    } else if (mode == 0) /* SSPLAY_PAUSE */
        r->flags |= SEQ_PAUSE;
}

void SsSeqPlay(s16 seq_access_num, char play_mode, s16 l_count) {
    Snd_SetPlayMode(seq_access_num, 0, (uint8_t)play_mode, l_count);
}

void SsSepPlay(s16 sep_access_num, s16 seq_num, char play_mode, s16 l_count) {
    Snd_SetPlayMode(sep_access_num, seq_num, (uint8_t)play_mode, l_count);
}

static void _SsSndStop(int16_t seq, int16_t sep) {
    SeqRec *r = seq_rec(seq, sep);
    r->flags &= ~(uint32_t)SEQ_PLAY;
    r->flags &= ~(uint32_t)SEQ_PAUSE;
    r->flags &= ~(uint32_t)SEQ_REPLAY;
    r->flags |= SEQ_STOP;
    SpuVmSeqKeyOff((int16_t)(seq | sep << 8));
    r->unk2B = 0;
    r->unk80 = 0;
    r->unk27 = 0;
    r->unk13 = 0;
    r->unk14 = 0;
    r->unk29 = 0;
    r->unk15 = 0;
    r->unk16 = 0;
    r->unk2A = 0;
    r->chan = 0;
    r->unk48 = 0;
    r->unk28 = 0;
    r->unk10 = 0;
    r->unk11 = 0;
    r->unk88 = r->unk7C;
    r->unk8C = r->unk84;
    r->unk70 = r->unk72;
    r->unk4 = r->unk8;
    r->unkC = r->unk8;
    for (int i = 0; i < 16; i++) {
        r->unk2C[i] = (uint8_t)i;
        r->unk17[i] = 0x40;
        r->chan_vol[i] = 0x7F;
    }
    r->unk78 = 0x7F;
    r->unk7A = 0x7F;
}

void SsSeqStop(s16 seq_access_num) {
    _SsSndStop(seq_access_num, 0);
}

void SsSepStop(s16 sep_access_num, s16 seq_num) {
    _SsSndStop(sep_access_num, seq_num);
}

/* ---- vm_vsu.c, vm_stav.c, vm_n2p.c ---- */

static int32_t SpuVmVSetUp(int16_t vab, int16_t prog) {
    if ((uint16_t)vab >= VAB_MAX)
        return -1;
    if (vab_status[vab] != 1)
        return -1;
    if (!(prog < max_progs))
        return -1;
    cur_tones = vab_tones[vab];
    cur_hdr = vab_hdr[vab];
    cur_progs = vab_progs[vab];
    kon.vab = (uint8_t)vab;
    kon.prog = (uint8_t)prog;
    kon.prog_block = (uint8_t)cur_progs[prog].reserved1;
    return 0;
}

/* the program's tones whose range holds the note: their numbers and VAGs */
static uint8_t SpuVmSelectToneAndVag(uint8_t *tone_out, uint8_t *vag_out) {
    uint8_t n = 0;
    for (uint8_t i = 0; i < kon.tones; i++) {
        VagAtr *t = &cur_tones[kon.prog_block * 16 + i];
        if (kon.note < t->min || t->max < kon.note)
            continue;
        vag_out[n] = (uint8_t)t->vag;
        tone_out[n] = i;
        n++;
    }
    return n;
}

static uint16_t note2pitch(void) {
    int16_t n = (int16_t)(kon.note + 60 - kon.tone_center);
    int32_t oct = n / 12;
    uint32_t fine = kon.tone_shift >> 3;
    int16_t semi, sh;
    uint32_t p;

    if (fine >= 16)
        fine = 15;
    semi = (int16_t)(n - oct * 12);
    p = pitch_entry((int32_t)fine + semi * 16);
    sh = (int16_t)(oct - 5);
    if (sh > 0)
        p <<= sh;
    else if (sh < 0)
        p = (p & 0xFFFF) >> -sh;
    return (uint16_t)p;
}

/* ---- vm_aloc1.c, vm_aloc2.c: the voice for a key on ---- */

/* a free, silent voice; else the lowest priority's, of those the quietest,
   of those the oldest */
static uint8_t SpuVmAlloc(void) {
    uint8_t found = 99, best = 99;
    uint16_t envx = 0xFFFF;
    uint8_t count = 0;
    int32_t age = 0;
    int32_t prior = kon.tone_prior;
    uint8_t v;

    for (v = 0; v < voice_count; v++) {
        SndVoice *vc = &voices[v];
        int16_t p;
        if (vc->state == 0 && vc->envx == 0) {
            found = v;
            break;
        }
        p = vc->prior;
        if (p < (prior & 0xFFFF)) {
            prior = p;
            best = v;
            envx = vc->envx;
            age = vc->age;
            count = 1;
        } else if (p == (prior & 0xFFFF)) {
            count++;
            if (vc->envx < envx) {
                age = vc->age;
                envx = vc->envx;
                best = v;
            } else if (vc->envx == envx) {
                if (age < (int16_t)vc->age) {
                    age = (int16_t)vc->age;
                    best = v;
                }
            }
        }
    }
    if (found == 99) {
        found = best;
        if (count == 0)
            found = voice_count;
    }
    if (found < voice_count) {
        for (v = 0; v < voice_count; v++)
            voices[v].age++;
        voices[found].age = 0;
        voices[found].prior = kon.tone_prior;
        if (voices[found].state == 2)
            SpuSetNoiseVoice(0, 0xFFFFFF);
    }
    return found;
}

static void SpuVmDoAllocate(void) {
    int16_t v = (int16_t)kon.voice;
    int16_t vag;
    uint16_t addr;
    VagAtr *t;

    kon.shadow8 = (int16_t)(v << 3);
    kon.tone_slot = (uint16_t)(kon.tone + kon.prog_block * 16);
    voices[v].envx = 0x7FFF;
    for (int i = 0; i < 16; i++)
        silent[i] &= ~(1u << (v & 31));
    vag = (int16_t)kon.vag;
    if (kon.vag & 1)
        addr = cur_progs[(vag - 1) / 2].vag_addr[0];
    else
        addr = cur_progs[(vag - 1) / 2].vag_addr[1];
    shadow[kon.shadow8 >> 3].addr = addr;
    dirty[v] |= DIRTY_ADDR;
    t = &cur_tones[kon.prog_block * 16 + kon.tone];
    shadow[kon.shadow8 >> 3].adsr1 = t->adsr1;
    shadow[kon.shadow8 >> 3].adsr2 = (uint16_t)(t->adsr2 + adsr2_add);
    dirty[v] |= DIRTY_ADSR1 | DIRTY_ADSR2;
}

/* ---- vm_nowon.c, vm_no1.c, vm_noff.c: the key on's registers ---- */

static void SpuVmKeyOnNow(uint8_t tones, uint16_t pitch) {
    int32_t a;
    uint32_t vol, left, right, l2, r2;
    int16_t v = (int16_t)kon.voice;
    uint16_t lo, hi;

    (void)tones;
    a = kon.vol * (cur_hdr->mvol * 0x3FFF) / 16129;
    vol = (uint32_t)(a * kon.prog_mvol * kon.tone_vol) / 16129u;
    left = right = vol;
    if ((int16_t)kon.seq_sep != 0x21) {
        SeqRec *r = seq_rec_of(kon.seq_sep);
        left = vol * r->voll / 127u;
        right = vol * r->volr / 127u;
    }
    if (kon.tone_pan < 0x40)
        right = right * kon.tone_pan / 63u;
    else
        left = left * (127u - kon.tone_pan) / 63u;
    if (kon.prog_mpan < 0x40)
        right = right * kon.prog_mpan / 63u;
    else
        left = left * (127u - kon.prog_mpan) / 63u;
    if (kon.pan < 0x40)
        right = right * kon.pan / 63u;
    else
        left = left * (127u - kon.pan) / 63u;
    if (mono == 1) {
        if (left < right)
            left = right;
        else
            right = left;
    }
    l2 = left * left / 16383u;
    r2 = right * right / 16383u;
    shadow[kon.voice].pitch = pitch;
    shadow[kon.voice].voll = (uint16_t)l2;
    shadow[kon.voice].volr = (uint16_t)r2;
    dirty[v] |= DIRTY_VOLL | DIRTY_VOLR | DIRTY_PITCH;
    voices[v].pitch = pitch;
    voices[v].state = 1;
    if (v < 16) {
        lo = (uint16_t)(1u << v);
        hi = 0;
    } else {
        lo = 0;
        hi = (uint16_t)(1u << (v - 16));
    }
    if (kon.tone_mode & 4) {
        rev_lo |= lo;
        rev_hi |= hi;
    } else {
        rev_lo &= (uint16_t)~lo;
        rev_hi &= (uint16_t)~hi;
    }
    kon_lo |= lo;
    koff_lo &= (uint16_t)~kon_lo;
    kon_hi |= hi;
    koff_hi &= (uint16_t)~kon_hi;
}

static void vmNoiseOn(uint8_t v) {
    /* the sequence's record even for the voice functions' 0x21: on the
       PlayStation past SsSetTableSize's pointers, D_801FD6D0's zeros, so
       the volumes read from the kernel's RAM at 0x74.  The game's one VAB
       (BATT) has no noise tone (VAG 0xFF). */
    SeqRec *r;
    uint32_t left, right;
    uint16_t ctl, lo, hi;

    r = seq_rec_of(kon.seq_sep);
    left = (uint32_t)(r->voll * 129 * kon.prog_mvol) / 127u;
    right = (uint32_t)(r->volr * 129 * kon.prog_mvol) / 127u;
    left = (uint32_t)(left * kon.tone_vol) / 127u;
    right = (uint32_t)(right * kon.tone_vol) / 127u;
    ctl = R(0x1AA);
    if (kon.tone_pan < 0x40)
        right = right * kon.tone_pan / 63u;
    else
        left = left * (127u - kon.tone_pan) / 63u;
    if (kon.prog_mpan < 0x40)
        right = right * kon.prog_mpan / 63u;
    else
        left = left * (127u - kon.prog_mpan) / 63u;
    if (kon.pan < 0x40)
        right = kon.pan * right / 63u;
    else
        left = left * (127u - kon.pan) / 63u;
    if (mono == 1) {
        if (left < right)
            left = right;
        else
            right = left;
    }
    /* the noise clock: the note less the tone's centre */
    ctl = (uint16_t)((ctl & 0xC0FF) | (((kon.note - kon.tone_center) & 0x3F) << 8));
    W(0x1AA, ctl);
    shadow[v].volr = (uint16_t)right;
    shadow[v].voll = (uint16_t)left;
    dirty[v] |= DIRTY_VOLL | DIRTY_VOLR;
    if (v < 16) {
        lo = (uint16_t)(1u << v);
        hi = 0;
    } else {
        lo = 0;
        hi = (uint16_t)(1u << (v - 16));
    }
    voices[v].pitch = 10;
    for (int16_t i = 0; i < voice_count; i++)
        voices[i].state &= 1;
    voices[v].state = 2;
    kon_lo |= lo;
    kon_hi |= hi;
    koff_lo &= (uint16_t)~kon_lo;
    koff_hi &= (uint16_t)~kon_hi;
    if (kon.tone_mode & 4) {
        rev_lo |= lo;
        rev_hi |= hi;
    } else {
        rev_lo &= (uint16_t)~lo;
        rev_hi &= (uint16_t)~hi;
    }
    W(0x194, lo);
    W(0x196, hi);
}

static void vmNoiseOff(uint8_t v) {
    voices[v].state = 0;
    voices[v].pitch = 0;
    W(0x194, 0);
    W(0x196, 0);
}

/* ---- vm_key.c: key on and off ---- */

static int32_t SpuVmKeyOff(int16_t seq_sep, int16_t vab, int16_t prog, uint16_t note) {
    int32_t n = 0;
    for (uint8_t v = 0; v < voice_count; v++) {
        SndVoice *vc = &voices[v];
        if (vc->note != (int32_t)note || vc->prog != prog || vc->owner != seq_sep || vc->vab != vab)
            continue;
        if (vc->vag == 0xFF)
            vmNoiseOff(v);
        else {
            kon.voice = v;
            SpuVmKeyOffNow();
        }
        n++;
    }
    return n;
}

static int32_t SpuVmKeyOn(int16_t seq_sep, int16_t vab, int16_t prog, uint16_t note, uint16_t vol, uint16_t pan) {
    int32_t keyed = 0;
    uint8_t tone_no[128], vag_no[128];
    uint8_t n;

    if (SpuVmVSetUp(vab, prog) != 0)
        return -1;
    kon.seq_sep = (uint16_t)seq_sep;
    kon.note = (uint8_t)note;
    kon.unk7B = 0;
    if (seq_sep == 0x21)
        kon.vol = (uint8_t)vol;
    else {
        SeqRec *r = seq_rec_of((uint16_t)seq_sep);
        kon.vol = (uint8_t)(vol * r->chan_vol[r->chan] / 127);
    }
    kon.pan = (uint8_t)pan;
    kon.prog_mvol = cur_progs[prog].mvol;
    kon.prog_mpan = cur_progs[prog].mpan;
    kon.tones = cur_progs[prog].tones;
    if (!(kon.prog_block < cur_hdr->ps))
        return -1;
    if (vol == 0)
        return SpuVmKeyOff(seq_sep, vab, prog, note);
    n = SpuVmSelectToneAndVag(tone_no, vag_no);
    for (uint8_t i = 0; i < n; i++) {
        VagAtr *t;
        uint8_t v;
        kon.vag = vag_no[i];
        kon.tone = tone_no[i];
        t = &cur_tones[kon.prog_block * 16 + kon.tone];
        kon.tone_prior = t->prior;
        kon.tone_vol = t->vol;
        kon.tone_pan = t->pan;
        kon.tone_center = t->center;
        kon.tone_shift = t->shift;
        kon.tone_mode = t->mode;
        kon.tone_min = t->min;
        kon.tone_max = t->max;
        v = SpuVmAlloc();
        kon.voice = v;
        if (v < voice_count) {
            SndVoice *vc = &voices[v];
            vc->state = 1;
            vc->age = 0;
            vc->owner = seq_sep;
            vc->vab = kon.vab;
            vc->prog_block = kon.prog_block;
            vc->prog = prog;
            if (seq_sep != 0x21)
                vc->velocity = (int16_t)vol;
            vc->pan = (uint8_t)pan;
            vc->tone = kon.tone;
            vc->note = (int16_t)note;
            vc->prior = kon.tone_prior;
            vc->vag = (int16_t)kon.vag;
            SpuVmDoAllocate();
            if ((int16_t)kon.vag == 0xFF)
                vmNoiseOn((uint8_t)kon.voice);
            else
                SpuVmKeyOnNow(n, note2pitch());
            keyed |= 1 << ((int16_t)kon.voice & 31);
        } else
            keyed = -1;
    }
    return keyed;
}

static int32_t SpuVmSeKeyOn(int16_t vab, int16_t prog, uint16_t note, uint16_t fine, uint16_t voll, uint16_t volr) {
    uint16_t vol, pan;
    (void)fine; /* dropped */
    if (voll == volr) {
        pan = 0x40;
        vol = voll;
    } else if (volr < voll) {
        pan = (uint16_t)((volr << 6) / voll);
        vol = voll;
    } else {
        pan = (uint16_t)(127 - (voll << 6) / volr);
        vol = volr;
    }
    return SpuVmKeyOn(0x21, vab, prog, note, vol, pan);
}

static int32_t SpuVmSeKeyOff(int16_t vab, int16_t prog, uint16_t note) {
    return SpuVmKeyOff(0x21, vab, prog, note);
}

/* ---- ssvkon.c, ssvkoff.c ---- */

s32 SsVoKeyOn(s32 vab_pro, s32 pitch, u16 voll, u16 volr) {
    return SpuVmSeKeyOn((int16_t)(vab_pro >> 8), (int16_t)(vab_pro & 0xFF), (uint16_t)((uint32_t)pitch >> 8),
                        (uint16_t)(pitch & 0xFF), voll, volr);
}

s32 SsVoKeyOff(s32 vab_pro, s32 pitch) {
    return SpuVmSeKeyOff((int16_t)(vab_pro >> 8), (int16_t)(vab_pro & 0xFF), (uint16_t)((uint32_t)pitch >> 8));
}

/* ---- ut_keyv.c, ut_ako.c, ut_vvol.c ---- */

s16 SsUtKeyOffV(s16 voice) {
    if (in_tick == 1)
        return -1;
    in_tick = 1;
    if ((uint16_t)voice >= 24) {
        in_tick = 0;
        return -1;
    }
    kon.voice = (uint16_t)voice;
    SpuVmKeyOffNow();
    in_tick = 0;
    return 0;
}

void SsUtAllKeyOff(s16 mode) {
    (void)mode;
    for (int16_t v = 0; v < voice_count; v++) {
        voices[v].age = 0x18;
        voices[v].vag = 0xFF;
        voices[v].state = 0;
        voices[v].pitch = 0;
        voices[v].envx = 0;
        voices[v].owner = 0xFF;
        voices[v].prog_block = 0;
        voices[v].prog = 0;
        voices[v].tone = 0xFF;
        W(SPU_VOICE(v, 0x6), 0x200);
        W(SPU_VOICE(v, 0x4), 0x1000);
        W(SPU_VOICE(v, 0x8), 0x80FF);
        W(SPU_VOICE(v, 0x0), 0);
        W(SPU_VOICE(v, 0x2), 0);
        W(SPU_VOICE(v, 0xA), 0x4000);
        kon.voice = (uint16_t)v;
        SpuVmKeyOffNow();
    }
}

s16 SsUtGetDetVVol(s16 vc, s16 *detvoll, s16 *detvolr) {
    if ((uint16_t)vc >= 24)
        return -1;
    *detvoll = (s16)R(SPU_VOICE(vc, 0x0));
    *detvolr = (s16)R(SPU_VOICE(vc, 0x2));
    return 0;
}

s16 SsUtSetDetVVol(s16 vc, s16 detvoll, s16 detvolr) {
    if ((uint16_t)vc >= 24)
        return -1;
    shadow[vc].volr = (uint16_t)detvolr;
    shadow[vc].voll = (uint16_t)detvoll;
    dirty[vc] |= DIRTY_VOLL | DIRTY_VOLR;
    return 0;
}

s16 SsUtGetVVol(s16 vc, s16 *voll, s16 *volr) {
    if ((uint16_t)vc >= 24)
        return -1;
    *voll = (s16)((int16_t)R(SPU_VOICE(vc, 0x0)) / 129);
    *volr = (s16)((int16_t)R(SPU_VOICE(vc, 0x2)) / 129);
    return 0;
}

s16 SsUtSetVVol(s16 vc, s16 voll, s16 volr) {
    if ((uint16_t)vc >= 24)
        return -1;
    shadow[vc].volr = (uint16_t)(volr * 129);
    shadow[vc].voll = (uint16_t)(voll * 129);
    dirty[vc] |= DIRTY_VOLL | DIRTY_VOLR;
    return 0;
}

/* ---- vs_vh.c, vs_vtb.c, vs_vtc.c, vs_vab.c: the VABs ---- */

#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
/* A big-endian host (docs/PORT.md, "Big-endian and 32-bit hosts"): the
   VAB's header as the disc has it (little-endian) into the host's order,
   in place, once (its form tells: "pBAV" read the host's way is
   0x70424156 until then): the header, every program and tone, the VAGs'
   sizes. */
static void vh_to_host(u8 *addr) {
    VabHdr *hdr = (VabHdr *)addr;
    if ((uint32_t)hdr->form != 0x70424156u)
        return;
    hdr->form = (int32_t)__builtin_bswap32((uint32_t)hdr->form);
    hdr->ver = (int32_t)__builtin_bswap32((uint32_t)hdr->ver);
    hdr->id = (int32_t)__builtin_bswap32((uint32_t)hdr->id);
    hdr->fsize = __builtin_bswap32(hdr->fsize);
    hdr->reserved0 = __builtin_bswap16(hdr->reserved0);
    hdr->ps = __builtin_bswap16(hdr->ps);
    hdr->ts = __builtin_bswap16(hdr->ts);
    hdr->vs = __builtin_bswap16(hdr->vs);
    hdr->reserved1 = __builtin_bswap32(hdr->reserved1);
    int nprogs = ((hdr->form & 0xFF) == 'p' && hdr->ver >= 5) ? 0x80 : 0x40;
    ProgAtr *progs = (ProgAtr *)(addr + sizeof(VabHdr));
    for (int i = 0; i < nprogs; i++) {
        progs[i].attr = (int16_t)__builtin_bswap16((uint16_t)progs[i].attr);
        progs[i].reserved1 = __builtin_bswap32(progs[i].reserved1);
        progs[i].reserved2 = __builtin_bswap32(progs[i].reserved2);
    }
    VagAtr *tones = (VagAtr *)(progs + nprogs);
    for (int i = 0; i < hdr->ps * 16; i++) {
        tones[i].adsr1 = __builtin_bswap16(tones[i].adsr1);
        tones[i].adsr2 = __builtin_bswap16(tones[i].adsr2);
        tones[i].prog = (int16_t)__builtin_bswap16((uint16_t)tones[i].prog);
        tones[i].vag = (int16_t)__builtin_bswap16((uint16_t)tones[i].vag);
        for (int k = 0; k < 4; k++)
            tones[i].reserved[k] = (int16_t)__builtin_bswap16((uint16_t)tones[i].reserved[k]);
    }
    uint16_t *vagoff = (uint16_t *)(tones + hdr->ps * 16);
    for (int i = 0; i < 256; i++)
        vagoff[i] = __builtin_bswap16(vagoff[i]);
}
#endif

static int16_t SsVabOpenHeadWithMode(u8 *addr, int16_t vabid, int16_t mode, uint32_t sbaddr) {
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    vh_to_host(addr);
#endif
    int16_t id = VAB_MAX;
    VabHdr *hdr = (VabHdr *)addr;
    ProgAtr *progs;
    VagAtr *tones;
    uint8_t *vagoff;
    uint8_t vags;
    int32_t size[256];
    uint32_t total, spu;

    if (_spu_getInTransfer() == 1)
        return -1;
    _spu_setInTransfer(1);
    if (vabid >= VAB_MAX) {
        _spu_setInTransfer(0);
        return -1;
    }
    if (vabid == -1) {
        for (int16_t i = 0; i < VAB_MAX; i++) {
            if (vab_status[i] == 0) {
                vab_status[i] = 1;
                id = i;
                vab_open_count++;
                break;
            }
        }
    } else if (vabid < 0) {
        /* on the PlayStation, the status before the table */
        unreachable("SsVabOpenHead: a negative VAB id other than -1");
    } else if (vab_status[vabid] == 0) {
        vab_status[vabid] = 1;
        id = vabid;
        vab_open_count++;
    }
    if (id >= VAB_MAX) {
        _spu_setInTransfer(0);
        return -1;
    }
    vab_hdr[id] = hdr;
    progs = (ProgAtr *)(addr + sizeof(VabHdr));
    if (((uint32_t)hdr->form >> 8) != 0x564142) { /* "VAB" */
        vab_status[id] = 0;
        goto fail;
    }
    max_progs = ((hdr->form & 0xFF) == 'p' && hdr->ver >= 5) ? 0x80 : 0x40;
    if (max_progs < hdr->ps) {
        vab_status[id] = 0;
        goto fail;
    }
    vab_progs[id] = progs;
    total = 0;
    for (int32_t i = 0; i < max_progs; i++) {
        progs[i].reserved1 = total; /* every program, the count only for those with tones */
        if (progs[i].tones)
            total++;
    }
    total = 0;
    tones = (VagAtr *)(progs + max_progs);
    vab_tones[id] = tones;
    vagoff = (uint8_t *)(tones + hdr->ps * 16);
    vags = (uint8_t)hdr->vs;
    for (int32_t i = 0; i < 256; i++, vagoff += 2) {
        if (i <= vags) {
            uint16_t off;
            memcpy(&off, vagoff, 2);
            size[i] = hdr->ver < 5 ? off << 2 : off << 3;
            total += (uint32_t)size[i];
        }
    }
    vab_vagoff_end[id] = vagoff;
    if (mode == 0) {
        spu = SpuMalloc((int32_t)total);
        if (spu == (uint32_t)-1) {
            vab_status[id] = 0;
            goto fail;
        }
    } else
        spu = sbaddr;
    if (spu + total > 0x80000) {
        /* (an allocation stays allocated) */
        vab_status[id] = 0;
        goto fail;
    }
    total = 0;
    vab_spu_addr[id] = spu;
    for (int32_t i = 0; i <= vags; i++) {
        total += (uint32_t)size[i];
        progs[i / 2].vag_addr[i & 1] = (uint16_t)((spu + total) >> 3);
    }
    vab_body_size[id] = total;
    vab_status[id] = 2;
    return id;

fail:
    _spu_setInTransfer(0);
    vab_open_count--;
    return -1;
}

s16 SsVabOpenHead(u8 *addr, s16 vabid) {
    return SsVabOpenHeadWithMode(addr, vabid, 0, 0);
}

s16 SsVabOpenHeadSticky(u8 *addr, s16 vabid, u32 sbaddr) {
    return SsVabOpenHeadWithMode(addr, vabid, 1, sbaddr);
}

s16 SsVabTransBody(u8 *addr, s16 vabid) {
    uint8_t status;
    if ((uint16_t)vabid > VAB_MAX) /* 16 passes: a bug of the library's */
        goto fail;
    /* for 16, the PlayStation reads the byte after the table: the first
       of the voice shadow (voice 0's left volume's low byte) */
    status = vabid == VAB_MAX ? (uint8_t)shadow[0].voll : vab_status[vabid];
    if (status != 2)
        goto fail;
    if (vabid == VAB_MAX)
        unreachable("SsVabTransBody: VAB 16");
    SpuSetTransferMode(0);
    SpuSetTransferStartAddr(vab_spu_addr[vabid]);
    SpuWrite(addr, vab_body_size[vabid]); /* func_80078CCC */
    vab_status[vabid] = 1;
    return vabid;
fail:
    _spu_setInTransfer(0);
    return -1;
}

s16 SsVabTransCompleted(s16 immediate_flag) {
    return (s16)SpuIsTransferCompleted(immediate_flag);
}

void SsVabClose(s16 vabid) {
    if ((uint16_t)vabid >= VAB_MAX)
        return;
    if (vab_status[vabid] != 1)
        return;
    SpuFree(vab_spu_addr[vabid]);
    vab_status[vabid] = 0;
    vab_open_count--;
}
