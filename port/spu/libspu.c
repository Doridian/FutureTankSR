/* FutureTankSR (a port of Steel Reign): Psy-Q's libspu, the functions the
 * game's copy of libsnd and the game reach, for the port.
 *
 * Translated from the game's own copy of the library (asm/libspu/, the
 * objects lib_objects.us.txt names; S_INI, SPU, S_Q, S_SCA, S_SAV, S_SNV,
 * S_M_*, S_STSA, S_STM, S_IT, S_ITC, and SpuWrite), so that the SPU sees the
 * same register writes in the same order with the same values.  What the
 * port does differently, and only that:
 *   - the registers are port/spu's SPU (spu.h), not memory at 0x1F801C00;
 *   - DMA is the SPU's psxspu_dma_write(), done at once, and the DMA
 *     interrupt's handler (_spu_FiDMA) runs right after it, from the caller;
 *     the DMA controller's own registers (DPCR, MADR, BCR, CHCR, the delay
 *     register at 0x1F801014) have no counterpart;
 *   - the kernel's event for a finished transfer is a flag;
 *   - _spu_FwaitFs, a busy loop, runs the SPU for LIBSPU_WAIT_SAMPLES samples
 *     (libspu_port.h), the output kept for libspu_port_render();
 *   - the shadow registers of SpuSetEnv's deferred mode (bit 0 of the state
 *     _SpuSetAnyVoice tests) aren't there: nothing in the game sets it.
 * Nothing here is Sony's code: it is C written from what the library's
 * machine code does.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libspu_int.h"
#include "libspu_port.h"

/* ---- the host side ---- */

static PsxSpu *spu;
static int own_spu;
static LibspuTrace trace;
static void *trace_ctx;

/* samples the libraries' waits ran ahead, for libspu_port_render() */
#define AHEAD_MAX 4096
static int16_t ahead[AHEAD_MAX][2];
static float ahead_hq[AHEAD_MAX][2]; /* the SPU's high-quality output beside them */
static size_t ahead_r, ahead_n;

void libspu_port_init(PsxSpu *s) {
    if (own_spu && spu != s)
        psxspu_destroy(spu);
    own_spu = 0;
    spu = s;
    ahead_r = ahead_n = 0;
}

PsxSpu *libspu_port_spu(void) {
    if (!spu) {
        spu = psxspu_create();
        own_spu = 1;
        if (!spu) {
            fprintf(stderr, "libspu: out of memory\n");
            abort();
        }
    }
    return spu;
}

void libspu_port_set_trace(LibspuTrace fn, void *ctx) {
    trace = fn;
    trace_ctx = ctx;
}

static LibspuReadHook read_hook;
static void *read_hook_ctx;

void libspu_port_set_read_hook(LibspuReadHook fn, void *ctx) {
    read_hook = fn;
    read_hook_ctx = ctx;
}

void libspu_port_render_hq(int16_t *out, float *hq, size_t frames) {
    PsxSpu *s = libspu_port_spu();
    for (size_t i = 0; i < frames; i++) {
        float h[2];
        if (ahead_n) {
            out[2 * i] = ahead[ahead_r][0];
            out[2 * i + 1] = ahead[ahead_r][1];
            h[0] = ahead_hq[ahead_r][0];
            h[1] = ahead_hq[ahead_r][1];
            ahead_r = (ahead_r + 1) % AHEAD_MAX;
            ahead_n--;
        } else
            psxspu_tick_hq(s, out + 2 * i, h);
        if (hq) {
            hq[2 * i] = h[0];
            hq[2 * i + 1] = h[1];
        }
    }
}

void libspu_port_render(int16_t *out, size_t frames) {
    libspu_port_render_hq(out, NULL, frames);
}

size_t libspu_port_ahead(void) {
    return ahead_n;
}

void libspu_reg_write(unsigned reg, uint16_t value) {
    if (trace)
        trace(trace_ctx, 0, reg, value, NULL, 0);
    psxspu_write(libspu_port_spu(), reg, value);
}

uint16_t libspu_reg_read(unsigned reg) {
    uint16_t v = psxspu_read(libspu_port_spu(), reg);
    return read_hook ? read_hook(read_hook_ctx, reg, v) : v;
}

#define W(reg, v) libspu_reg_write((reg), (uint16_t)(v))
#define R(reg)    libspu_reg_read(reg)

/* ---- the library's state ---- */

static int32_t trans_by_io;     /* D_801E0DD4: transfers by I/O, not DMA */
static int32_t trans_mode;      /* D_801E0954: SpuSetTransferMode's argument */
static uint16_t tsa;            /* D_801E0DD0: the transfer start address, in 8-byte units */
static int32_t mem_mode = 2;    /* D_801E0DDC */
static int32_t mem_shift = 3;   /* D_801E0DE0 */
static int32_t mem_unit = 8;    /* D_801E0DE4 */
static int32_t mem_mask = 7;    /* D_801E0DE8 */
static int32_t in_transfer = 1; /* D_801E0DEC: 1 when no transfer is going on */
static void (*transfer_callback)(void); /* D_801E0DF0 */
static void (*irq_callback)(void);      /* D_801E0DF4 */
static int32_t dma_reading;     /* D_801E0E08: the DMA under way reads SPU RAM */
static int32_t started;         /* D_801E0DB4: SpuStart has run */
static int32_t env_flags;       /* D_801E0DB0 */
static int dma_event;           /* the kernel event (HwSPU, EvSpCOMP): delivered */
static uint16_t key_shadow[10]; /* D_801FBC28 */
static uint16_t voice_note[24] = {
    0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
    0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
}; /* D_801E0980: each voice's centre note (SpuSetVoiceAttr's) */
static uint32_t rev_reserve;    /* D_801E095C: the reverb work area is reserved */
static uint32_t rev_start;      /* D_801E0960: the reverb work area's start, 8-byte units */
static uint32_t rev_state[8];   /* D_801E0958, D_801E0968-D_801E0974, D_801E0950, D_801E097C, D_801E0978 */
static uint32_t rev_default_start = 0xFFFE; /* D_801E0E20: reverb mode 0's work area */

/* the SPU RAM allocator (SpuInitMalloc's table) */
typedef struct SpuMallocRec {
    uint32_t addr; /* | 0x80000000 free, | 0x40000000 the rest of RAM */
    uint32_t size;
} SpuMallocRec;
static int32_t malloc_max;      /* D_801E0E14 */
static int32_t malloc_last;     /* D_801E0E18 */
static SpuMallocRec *malloc_rec; /* D_801E0E1C */

#define MALLOC_FREE  0x80000000u
#define MALLOC_TAIL  0x40000000u
#define MALLOC_ADDR  0x0FFFFFFFu
#define MALLOC_EMPTY 0x2FFFFFFFu

/* ---- spu.c: the core ---- */

static void wait_fs(void) { /* _spu_FwaitFs */
    PsxSpu *s = libspu_port_spu();
    if (trace)
        trace(trace_ctx, 3, 0, 0, NULL, LIBSPU_WAIT_SAMPLES);
    for (int i = 0; i < LIBSPU_WAIT_SAMPLES && ahead_n < AHEAD_MAX; i++) {
        size_t k = (ahead_r + ahead_n) % AHEAD_MAX;
        psxspu_tick_hq(s, ahead[k], ahead_hq[k]);
        ahead_n++;
    }
}

static void timeout(const char *what) {
    printf("SPU:T/O [%s]\n", what);
}

/* SPU RAM's halfwords from the game's memory, where they are bytes (the
   disc's VAG data), little-endian, on any host (docs/PORT.md, "Big-endian
   and 32-bit hosts") */
static uint16_t le_half(const uint16_t *p) {
    const uint8_t *b = (const uint8_t *)p;
    return (uint16_t)(b[0] | b[1] << 8);
}

static void halves_le(uint16_t *p, size_t n) {
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    for (size_t i = 0; i < n; i++)
        p[i] = __builtin_bswap16(p[i]);
#else
    (void)p;
    (void)n;
#endif
}

static void write_by_io(const uint16_t *addr, uint32_t size) { /* _spu_writeByIO */
    uint16_t stat = R(0x1AE) & 0x7FF;
    W(0x1A6, tsa);
    wait_fs();
    while (size) {
        uint32_t n = size > 0x40 ? 0x40 : size;
        for (uint32_t i = 0; i < n; i += 2)
            W(0x1A8, le_half(addr++));
        W(0x1AA, (R(0x1AA) & 0xFFCF) | 0x10);
        wait_fs();
        if (R(0x1AE) & 0x400) {
            uint32_t i = 1;
            for (;;) {
                if (i >= 0xF01) {
                    timeout("wait (wrdy H -> L)");
                    break;
                }
                i++;
                if (!(R(0x1AE) & 0x400))
                    break;
            }
        }
        size -= n;
        wait_fs();
        wait_fs();
    }
    W(0x1AA, R(0x1AA) & 0xFFCF);
    if ((R(0x1AE) & 0x7FF) != stat) {
        uint32_t i = 1;
        for (;;) {
            if (i >= 0xF01) {
                timeout("wait (dmaf clear/W)");
                break;
            }
            i++;
            if ((R(0x1AE) & 0x7FF) == stat)
                break;
        }
    }
}

static int32_t spu_init(int32_t mode) { /* _spu_init */
    trans_by_io = 0;
    /* D_801E0DD8 = 0 */
    tsa = 0;
    W(0x180, 0);
    W(0x182, 0);
    W(0x1AA, 0);
    wait_fs();
    W(0x180, 0);
    W(0x182, 0);
    if (R(0x1AE) & 0x7FF) {
        uint32_t i = 1;
        for (;;) {
            if (i >= 0xF01) {
                timeout("wait (reset)");
                break;
            }
            i++;
            if (!(R(0x1AE) & 0x7FF))
                break;
        }
    }
    mem_mode = 2;
    mem_shift = 3;
    mem_unit = 8;
    mem_mask = 7;
    W(0x1AC, 4);
    W(0x184, 0);
    W(0x186, 0);
    W(0x18C, 0xFFFF);
    W(0x18E, 0xFFFF);
    W(0x198, 0);
    W(0x19A, 0);
    memset(key_shadow, 0, sizeof key_shadow);
    if (!mode) {
        /* a silent block that loops on itself, at 0x1000, for every voice */
        static const uint16_t silence[8] = {0x0707, 0x0707, 0x0707, 0x0707, 0x0707, 0x0707, 0x0707, 0x0707};
        tsa = 0x200;
        W(0x190, 0);
        W(0x192, 0);
        W(0x194, 0);
        W(0x196, 0);
        W(0x1B0, 0);
        W(0x1B2, 0);
        W(0x1B4, 0);
        W(0x1B6, 0);
        write_by_io(silence, 0x10);
        for (int v = 0; v < 24; v++) {
            W(SPU_VOICE(v, 0x0), 0);
            W(SPU_VOICE(v, 0x2), 0);
            W(SPU_VOICE(v, 0x4), 0x3FFF);
            W(SPU_VOICE(v, 0x6), 0x200);
            W(SPU_VOICE(v, 0x8), 0);
            W(SPU_VOICE(v, 0xA), 0);
        }
        W(0x188, 0xFFFF);
        W(0x18A, 0xFF);
        wait_fs();
        wait_fs();
        wait_fs();
        wait_fs();
        W(0x18C, 0xFFFF);
        W(0x18E, 0xFF);
        wait_fs();
        wait_fs();
        wait_fs();
        wait_fs();
    }
    in_transfer = 1;
    W(0x1AA, 0xC000);
    transfer_callback = NULL;
    irq_callback = NULL;
    return 0;
}

/* the DMA interrupt's handler (_spu_FiDMA) */
static void fi_dma(void) {
    if (!dma_reading) {
        wait_fs();
        wait_fs();
        wait_fs();
    }
    W(0x1AA, R(0x1AA) & 0xFFCF);
    for (uint32_t i = 1; (R(0x1AA) & 0x30) && i < 0xF01; i++)
        ;
    if (transfer_callback)
        transfer_callback();
    else
        dma_event = 1; /* DeliverEvent(HwSPU, EvSpCOMP) */
}

/* _spu_t: 0 set up a DMA read, 1 a DMA write, 2 set the address, 3 start */
static int32_t spu_t(int32_t mode, uint32_t a1, uint16_t *data, uint32_t size) {
    switch (mode) {
    case 2:
        tsa = (uint16_t)(a1 >> mem_shift);
        W(0x1A6, tsa);
        return 0;
    case 1:
    case 0: {
        dma_reading = mode == 0;
        if (R(0x1A6) != tsa) {
            uint32_t i = 1;
            for (;;) {
                if (i >= 0xF01)
                    return -2;
                if (R(0x1A6) == tsa)
                    break;
                i++;
            }
        }
        if (mode == 1)
            W(0x1AA, (R(0x1AA) & 0xFFCF) | 0x20);
        else
            W(0x1AA, R(0x1AA) | 0x30);
        return 0;
    }
    case 3: {
        uint16_t want = dma_reading == 1 ? 0x30 : 0x20;
        if ((R(0x1AA) & 0x30) != want) {
            uint32_t i = 1;
            for (;;) {
                if (i >= 0xF01)
                    return -2;
                if ((R(0x1AA) & 0x30) == want)
                    break;
                i++;
            }
        }
        /* DMA channel 4: blocks of 16 words, size rounded up to one */
        uint32_t blocks = (size >> 6) + ((size & 0x3F) != 0);
        size_t n = (size_t)blocks * 32, have = (size + 1) / 2;
        PsxSpu *s = libspu_port_spu();
        if (dma_reading) {
            uint16_t *tmp = calloc(n, 2);
            if (!tmp)
                abort();
            psxspu_dma_read(s, tmp, n);
            halves_le(tmp, n);
            memcpy(data, tmp, have * 2);
            free(tmp);
            if (trace)
                trace(trace_ctx, 2, 0, 0, NULL, n);
        } else {
            /* the PlayStation's DMA reads past the caller's data to the end
               of the block; the port sends zeros there */
            uint16_t *tmp = calloc(n, 2);
            if (!tmp)
                abort();
            memcpy(tmp, data, have * 2);
            halves_le(tmp, n);
            if (trace)
                trace(trace_ctx, 1, 0, 0, tmp, n);
            psxspu_dma_write(s, tmp, n);
            free(tmp);
        }
        fi_dma();
        return 0;
    }
    }
    return 0;
}

static uint32_t spu_write(uint16_t *addr, uint32_t size) { /* _spu_write */
    if (!trans_by_io) {
        spu_t(2, (uint32_t)tsa << mem_shift, NULL, 0);
        spu_t(1, 0, NULL, 0);
        spu_t(3, 0, addr, size);
    } else
        write_by_io(addr, size);
    return size;
}

/* _spu_FsetRXX: a register (index in halfwords) set to a value, or to an
   address in bytes */
static void fset_rxx(int32_t index, uint32_t value, int32_t is_addr) {
    W((unsigned)index * 2, is_addr ? value >> mem_shift : value);
}

/* _spu_FsetRXXa: an address, rounded up to the allocation unit; index -2
   gives it back in bytes, -1 in units, else writes the register */
static uint32_t fset_rxxa(int32_t index, uint32_t addr) {
    uint32_t units;
    if (mem_mode && addr % (uint32_t)mem_unit)
        addr = (addr + (uint32_t)mem_unit) & ~(uint32_t)mem_mask;
    units = addr >> mem_shift;
    if (index == -2)
        return addr;
    if (index == -1)
        return units & 0xFFFF;
    W((unsigned)index * 2, units);
    return addr;
}

/* ---- s_ini.c, s_q.c ---- */

static void spu_start(void) { /* SpuStart */
    if (!started) {
        started = 1;
        /* EnterCriticalSection(); DMACallback(4, _spu_FiDMA); the event
           opened and enabled; ExitCriticalSection(): the port's DMA calls
           fi_dma() itself */
        dma_event = 0;
    }
}

int32_t _SpuInit(int32_t mode) {
    /* ResetCallback() */
    spu_init(mode);
    if (!mode)
        for (int v = 23; v >= 0; v--)
            voice_note[v] = 0xC000;
    spu_start();
    memset(rev_state, 0, sizeof rev_state);
    rev_reserve = 0;
    rev_start = rev_default_start;
    fset_rxx(0xD1, rev_default_start, 0);
    malloc_max = 0;
    malloc_last = 0;
    malloc_rec = NULL;
    trans_mode = 0;
    trans_by_io = 0;
    env_flags = 0;
    return 0;
}

void SpuInit(void) {
    _SpuInit(0);
}

void SpuQuit(void) {
    if (started == 1) {
        started = 0;
        transfer_callback = NULL;
        irq_callback = NULL;
        /* DMACallback(4, NULL); CloseEvent; DisableEvent */
    }
}

/* ---- s_sca.c ---- */

void SpuSetCommonAttr(SpuCommonAttr *attr) {
    uint32_t mask = attr->mask;
    int all = mask == 0;
    uint16_t mode, vol;

    if (all || (mask & SPU_COMMON_MVOLL)) {
        mode = 0;
        vol = 0;
        if ((all || (mask & SPU_COMMON_MVOLMODEL)) && (uint16_t)attr->mvolmode.left < 8 && attr->mvolmode.left)
            mode = (uint16_t)(0x8000 + (attr->mvolmode.left - 1) * 0x1000);
        else
            vol = (uint16_t)attr->mvol.left;
        if (mode) {
            int16_t l = attr->mvol.left;
            vol = l >= 0x80 ? 0x7F : l < 0 ? 0 : (uint16_t)l;
        }
        W(0x180, (vol & 0x7FFF) | mode);
    }
    if (all || (mask & SPU_COMMON_MVOLR)) {
        mode = 0;
        vol = 0;
        if ((all || (mask & SPU_COMMON_MVOLMODER)) && (uint16_t)attr->mvolmode.right < 8 && attr->mvolmode.right)
            mode = (uint16_t)(0x8000 + (attr->mvolmode.right - 1) * 0x1000);
        else
            vol = (uint16_t)attr->mvol.right;
        if (mode) {
            int16_t r = attr->mvol.right;
            vol = r >= 0x80 ? 0x7F : r < 0 ? 0 : (uint16_t)r;
        }
        W(0x182, (vol & 0x7FFF) | mode);
    }
    if (all || (mask & SPU_COMMON_CDVOLL))
        W(0x1B0, attr->cd.volume.left);
    if (all || (mask & SPU_COMMON_CDVOLR))
        W(0x1B2, attr->cd.volume.right);
    if (all || (mask & SPU_COMMON_EXTVOLL))
        W(0x1B4, attr->ext.volume.left);
    if (all || (mask & SPU_COMMON_EXTVOLR))
        W(0x1B6, attr->ext.volume.right);
    if (all || (mask & SPU_COMMON_CDREV))
        W(0x1AA, attr->cd.reverb ? R(0x1AA) | 0x4 : R(0x1AA) & 0xFFFB);
    if (all || (mask & SPU_COMMON_CDMIX))
        W(0x1AA, attr->cd.mix ? R(0x1AA) | 0x1 : R(0x1AA) & 0xFFFE);
    if (all || (mask & SPU_COMMON_EXTREV))
        W(0x1AA, attr->ext.reverb ? R(0x1AA) | 0x8 : R(0x1AA) & 0xFFF7);
    if (all || (mask & SPU_COMMON_EXTMIX))
        W(0x1AA, attr->ext.mix ? R(0x1AA) | 0x2 : R(0x1AA) & 0xFFFD);
}

/* ---- s_sav.c, s_snv.c ---- */

int32_t _SpuSetAnyVoice(int32_t on_off, uint32_t bits, int32_t reg_lo, int32_t reg_hi) {
    uint32_t cur = (uint32_t)R((unsigned)reg_lo * 2) | ((uint32_t)(R((unsigned)reg_hi * 2) & 0xFF) << 16);
    if (on_off == 1) {
        W((unsigned)reg_lo * 2, R((unsigned)reg_lo * 2) | (uint16_t)bits);
        W((unsigned)reg_hi * 2, R((unsigned)reg_hi * 2) | ((bits >> 16) & 0xFF));
        cur |= bits & 0xFFFFFF;
    } else if (on_off == 0) {
        W((unsigned)reg_lo * 2, R((unsigned)reg_lo * 2) & ~(uint16_t)bits);
        W((unsigned)reg_hi * 2, R((unsigned)reg_hi * 2) & ~((bits >> 16) & 0xFF));
        cur &= ~(bits & 0xFFFFFF);
    }
    return (int32_t)(cur & 0xFFFFFF);
}

void SpuSetNoiseVoice(int32_t on_off, uint32_t voice_bit) {
    _SpuSetAnyVoice(on_off, voice_bit, 0xCA, 0xCB);
}

/* ---- s_stm.c, s_stsa.c, s_it.c, s_itc.c, SpuWrite ---- */

int32_t SpuSetTransferMode(int32_t mode) {
    trans_mode = mode;
    trans_by_io = mode == 1;
    return trans_by_io;
}

uint32_t SpuSetTransferStartAddr(uint32_t addr) {
    if (addr - 0x1010 > 0x7EFE8)
        return 0;
    tsa = (uint16_t)fset_rxxa(-1, addr);
    return tsa;
}

void _spu_setInTransfer(int32_t mode) {
    in_transfer = mode == 1 ? 0 : 1;
}

int32_t _spu_getInTransfer(void) {
    return in_transfer != 1;
}

static int test_event(void) { /* TestEvent on the transfer's event */
    int r = dma_event;
    dma_event = 0;
    return r;
}

int32_t SpuIsTransferCompleted(int32_t flag) {
    int r;
    if (trans_mode == 1 || in_transfer == 1)
        return 1;
    r = test_event();
    if (flag == 1) {
        /* the PlayStation waits for the event; the port's DMA is done */
        r = 1;
    } else if (r != 1)
        return r;
    in_transfer = r;
    return 1;
}

/* SpuWrite (its object isn't named: lib_objects.us.txt's S_R|S_W) */
uint32_t SpuWrite(uint8_t *addr, uint32_t size) {
    if (size > 0x7EFF0)
        size = 0x7EFF0;
    spu_write((uint16_t *)addr, size);
    if (!transfer_callback)
        in_transfer = 0;
    return size;
}

/* ---- s_m_*.c: SPU RAM allocation ---- */

int32_t SpuInitMalloc(int32_t num, char *top) {
    if (num <= 0)
        return 0;
    malloc_rec = (SpuMallocRec *)top;
    malloc_rec[0].addr = MALLOC_TAIL | 0x1010;
    malloc_rec[0].size = (0x10000u << mem_shift) - 0x1010;
    malloc_last = 0;
    malloc_max = num;
    return num;
}

static void gc_spu(void) { /* _spu_gcSPU */
    SpuMallocRec *t = malloc_rec;
    int32_t i, j;

    /* free blocks next to each other merged */
    for (i = 0; i <= malloc_last;) {
        if (t[i].addr & MALLOC_FREE) {
            j = i + 1;
            while (t[j].addr == MALLOC_EMPTY)
                j++;
            if ((t[j].addr & MALLOC_FREE) &&
                (t[j].addr & MALLOC_ADDR) == (t[i].addr & MALLOC_ADDR) + t[i].size) {
                t[j].addr = MALLOC_EMPTY;
                t[i].size += t[j].size;
                continue; /* the same record again */
            }
        }
        i++;
    }
    /* empty records */
    for (i = 0; i <= malloc_last; i++)
        if (t[i].size == 0)
            t[i].addr = MALLOC_EMPTY;
    /* sorted by address, up to the rest of RAM */
    for (i = 0; i <= malloc_last; i++) {
        if (t[i].addr & MALLOC_TAIL)
            break;
        for (j = i + 1; j <= malloc_last; j++) {
            uint32_t a = t[j].addr;
            if (a & MALLOC_TAIL)
                break;
            if ((a & MALLOC_ADDR) < (t[i].addr & MALLOC_ADDR)) {
                uint32_t ia = t[i].addr, is = t[i].size;
                t[i].addr = a;
                t[i].size = t[j].size;
                t[j].addr = ia;
                t[j].size = is;
            }
        }
    }
    /* the first empty record takes the rest of RAM's */
    for (i = 0; i <= malloc_last; i++) {
        if (t[i].addr & MALLOC_TAIL)
            break;
        if (t[i].addr == MALLOC_EMPTY) {
            t[i].addr = t[malloc_last].addr;
            t[i].size = t[malloc_last].size;
            malloc_last = i;
            break;
        }
    }
    /* free blocks before the rest of RAM joined to it */
    for (i = malloc_last - 1; i >= 0; i--) {
        int32_t last;
        if (!(t[i].addr & MALLOC_FREE))
            break;
        t[i].addr = (t[i].addr & MALLOC_ADDR) | MALLOC_TAIL;
        last = malloc_last;
        malloc_last = i;
        t[i].size += t[last].size;
    }
}

uint32_t SpuMalloc(int32_t size) {
    SpuMallocRec *t = malloc_rec;
    int32_t i, found = -1;
    uint32_t reserved = rev_reserve ? (0x10000u - rev_start) << mem_shift : 0;
    uint32_t sz = (uint32_t)size;

    if (sz & ~(uint32_t)mem_mask)
        sz += (uint32_t)mem_mask;
    sz = (uint32_t)((int32_t)sz >> mem_shift) << mem_shift;

    if (t[0].addr & MALLOC_TAIL)
        found = 0;
    else {
        gc_spu();
        for (i = 0; i < malloc_max; i++) {
            if ((t[i].addr & MALLOC_TAIL) || ((t[i].addr & MALLOC_FREE) && t[i].size >= sz)) {
                found = i;
                break;
            }
        }
    }
    if (found == -1)
        return (uint32_t)-1;
    if (t[found].addr & MALLOC_TAIL) {
        if (found >= malloc_max || t[found].size - reserved < sz)
            return (uint32_t)-1;
        t[found + 1].addr = ((t[found].addr & MALLOC_ADDR) + sz) | MALLOC_TAIL;
        t[found + 1].size = t[found].size - sz;
        malloc_last = found + 1;
        t[found].size = sz;
        t[found].addr &= MALLOC_ADDR;
        gc_spu();
        return t[found].addr;
    }
    if (sz < t[found].size && malloc_last < malloc_max) {
        SpuMallocRec saved = t[malloc_last];
        t[malloc_last].addr = (t[found].addr + sz) | MALLOC_FREE;
        t[malloc_last].size = t[found].size - sz;
        malloc_last++;
        t[malloc_last] = saved;
    }
    t[found].size = sz;
    t[found].addr &= MALLOC_ADDR;
    gc_spu();
    return t[found].addr;
}

void SpuFree(uint32_t addr) {
    for (int32_t i = 0; i < malloc_max; i++) {
        uint32_t a = malloc_rec[i].addr;
        if (a & MALLOC_TAIL)
            break;
        if (a == addr) {
            malloc_rec[i].addr = addr | MALLOC_FREE;
            break;
        }
    }
    gc_spu();
}
