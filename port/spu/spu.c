/* FutureTankSR (a port of Steel Reign): the PlayStation's SPU in software.
 *
 * The rules are psx-spx's (problemkaputt.de/psx-spx.htm, "Sound Processing
 * Unit"), and where psx-spx leaves the timing or the arithmetic open, what
 * Mednafen's PSX module found on the hardware (its SPU is the model
 * DuckStation follows too): the ADPCM decoder fed four samples at a time
 * into a 32-sample ring, the four-sample delay after a key-on, the envelope
 * and sweep counters, the reverb's 22050 Hz unit with its resampling
 * filters.  Written for this port; port/spu/README.md lists the rules.
 *
 * Addresses inside the SPU are in halfwords (sound RAM is 0x40000 of them);
 * the registers that hold addresses count 8-byte units (<< 2).
 */
#include "spu.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define SPU_PI   3.14159265358979323846
#define RAM_HW   (PSXSPU_RAM_SIZE / 2)
#define RAM_MASK (RAM_HW - 1)
#define RING     64
#define RING_MASK (RING - 1)

enum { ENV_ATTACK, ENV_DECAY, ENV_SUSTAIN, ENV_RELEASE };

typedef struct Sweep {
    uint16_t control; /* the register as written */
    uint16_t current; /* the volume now (registers 0x200+) */
    uint32_t divider;
} Sweep;

typedef struct Voice {
    uint16_t pitch;
    uint32_t start_addr; /* halfwords */
    uint32_t loop_addr;
    uint32_t cur_addr;
    int ignore_loop; /* the repeat address was written: the blocks' loop-start flag no longer sets it */

    uint32_t adsr_ctl; /* registers 8 (low half) and A (high half) */
    int env_phase;
    uint16_t env_level;
    uint32_t env_divider;

    Sweep sweep[2];

    /* the decoder: a ring of decoded samples (32 would do for the hardware's
       four taps; 64 keeps the last 46 played for the high-quality path) */
    int16_t ring[RING];
    unsigned ring_w, ring_r, avail;
    unsigned shift, weight, flags; /* the current block's header */
    int32_t m1, m2;                /* the last two decoded samples */
    unsigned phase;                /* the pitch counter's 12 fraction bits */
    int play_delay;

    int32_t out; /* this tick's sample after the envelope (pitch modulation's input) */
} Voice;

struct PsxSpu {
    uint16_t ram[RAM_HW];
    uint16_t regs[0x200]; /* every register as last written */
    Voice voice[PSXSPU_NVOICES];
    Sweep main_sweep[2];

    uint16_t ctrl;
    int irq_flag;
    uint32_t irq_addr;
    uint32_t xfer_addr; /* the current transfer address (halfwords) */
    uint32_t key_on, key_off, fm_mode, noise_mode, reverb_mode, endx;

    unsigned capture_pos; /* 0..0x1FF */

    /* noise */
    uint32_t noise_divider, noise_counter;
    uint16_t lfsr;

    /* reverb */
    uint32_t rvb_base, rvb_cur; /* halfwords */
    int16_t rvb_down[2][0x80];
    int16_t rvb_up[2][0x40];
    unsigned rvb_pos; /* 0..0x3F */

    PsxSpuCdInput cd_fn;
    void *cd_ctx;
    void (*irq_fn)(void *);
    void *irq_ctx;
    PsxSpuInterp interp;
    void *interp_ctx;
    uint64_t ticks;

    /* the high-quality path (psxspu_set_hq, "Better sound" in README.md):
       computed beside the hardware's, never read by it */
    int hq;
    float *hq_ram; /* the reverb's work area at full precision (RAM_HW) */
    float hq_rvb_down[2][0x80];
    float hq_rvb_up[2][0x40];
    float hq_out[2];
    PsxSpuCdInputHq cd_hq_fn;
    void *cd_hq_ctx;
};

/* ------------------------------------------------------------------------ */
/* The Gaussian table.  The hardware's own is a ROM; this computes it, the
   way ares does (a windowed sinc: its taps' sum normalised to 0x7F80 as a
   whole, then each phase's four taps to 0x7F80 exactly), which gives every
   one of the 512 entries psx-spx documents.  The rounding has a margin of
   more than 1/1000 everywhere, far beyond double precision's errors. */

static int16_t gauss[512];
static int gauss_done;

static void gauss_init(void) {
    double t[512], sum = 0;
    if (gauss_done)
        return;
    for (int n = 0; n < 512; n++) {
        double k = 0.5 + n;
        double s = sin(SPU_PI * k * 2.048 / 1024);
        double w1 = (cos(SPU_PI * k * 2.0 / 1023) - 1) * 0.50;
        double w2 = (cos(SPU_PI * k * 4.0 / 1023) - 1) * 0.08;
        t[511 - n] = s * (w1 + w2 + 1.0) / k;
    }
    for (int n = 0; n < 512; n++)
        sum += t[n];
    for (int n = 0; n < 512; n++)
        t[n] *= 0x7F80 * 128 / sum;
    for (int p = 0; p < 128; p++) {
        int idx[4] = {p, p + 256, 511 - p, 255 - p};
        double diff = (t[idx[0]] + t[idx[1]] + t[idx[2]] + t[idx[3]] - 0x7F80) / 4;
        for (int i = 0; i < 4; i++)
            gauss[idx[i]] = (int16_t)nearbyint(t[idx[i]] - diff);
    }
    gauss_done = 1;
}

const int16_t *psxspu_gauss_table(void) {
    gauss_init();
    return gauss;
}

int32_t psxspu_interp_gauss(void *ctx, const int16_t s[4], unsigned phase) {
    unsigned i = (phase >> 4) & 0xFF;
    (void)ctx;
    return (gauss[0x0FF - i] * s[0] + gauss[0x1FF - i] * s[1] + gauss[0x100 + i] * s[2] +
            gauss[0x000 + i] * s[3]) >> 15;
}

/* ------------------------------------------------------------------------ */

static int32_t clamp16(int32_t v) {
    return v < -0x8000 ? -0x8000 : v > 0x7FFF ? 0x7FFF : v;
}

static void raise_irq(PsxSpu *spu) {
    if (!spu->irq_flag) {
        spu->irq_flag = 1;
        if (spu->irq_fn)
            spu->irq_fn(spu->irq_ctx);
    }
}

/* the IRQ address compared with an access to sound RAM (SPUCNT bit 6) */
static void check_irq(PsxSpu *spu, uint32_t addr) {
    if ((spu->ctrl & 0x40) && (spu->irq_addr == addr || spu->irq_addr == (addr & ~7u)))
        raise_irq(spu);
}

static void ram_write(PsxSpu *spu, uint32_t addr, uint16_t v) {
    addr &= RAM_MASK;
    check_irq(spu, addr);
    spu->ram[addr] = v;
    if (spu->hq_ram) /* what the game writes into the reverb's area, the HQ copy sees too */
        spu->hq_ram[addr] = (int16_t)v;
}

/* ------------------------------------------------------------------------ */
/* Envelopes and sweeps: a counter that adds `divinco` each sample and steps
   the level by `increment` whenever its bit 15 comes up. */

static void env_delta(uint8_t zs, uint8_t rate, int exp_mode, int dec_mode, int inv_increment,
                      int16_t current, int *increment, int *divinco) {
    int inc = 7 - (rate & 3), div = 0x8000;
    if (inv_increment)
        inc = ~inc;
    if (rate < 0x2C)
        inc = (int)((unsigned)inc << ((0x2F - rate) >> 2));
    if (rate >= 0x30)
        div >>= (rate - 0x2C) >> 2;
    if (exp_mode) {
        if (dec_mode)
            inc = (current * inc) >> 15;
        else if ((current & 0x7FFF) >= 0x6000) {
            if (rate < 0x28)
                inc >>= 2;
            else if (rate >= 0x2C)
                div >>= 2;
            else {
                inc >>= 1;
                div >>= 1;
            }
        }
    }
    if (div == 0 && rate < zs)
        div = 1;
    *increment = inc;
    *divinco = div;
}

static void run_envelope(Voice *v) {
    uint32_t c = v->adsr_ctl;
    int inc, div;
    uint16_t reset;
    if (v->env_phase == ENV_ATTACK && v->env_level == 0x7FFF)
        v->env_phase = ENV_DECAY;
    switch (v->env_phase) {
    case ENV_ATTACK:
        env_delta(0x7F, (c >> 8) & 0x7F, (c >> 15) & 1, 0, 0, (int16_t)v->env_level, &inc, &div);
        reset = 0x7FFF;
        break;
    case ENV_DECAY:
        env_delta(0x1F << 2, ((c >> 4) & 0xF) << 2, 1, 1, 1, (int16_t)v->env_level, &inc, &div);
        reset = 0;
        break;
    case ENV_SUSTAIN: {
        int dec = (c >> 30) & 1;
        env_delta(0x7F, (c >> 22) & 0x7F, (c >> 31) & 1, dec, dec, (int16_t)v->env_level, &inc, &div);
        reset = dec ? 0 : 0x7FFF;
        break;
    }
    default:
        env_delta(0x1F << 2, ((c >> 16) & 0x1F) << 2, (c >> 21) & 1, 1, 1, (int16_t)v->env_level, &inc, &div);
        reset = 0;
        break;
    }
    v->env_divider += div;
    if (v->env_divider & 0x8000) {
        uint16_t prev = v->env_level;
        v->env_divider = 0;
        v->env_level = (uint16_t)(v->env_level + inc);
        if (v->env_phase == ENV_ATTACK) {
            if ((prev ^ v->env_level) & v->env_level & 0x8000)
                v->env_level = reset;
        } else if (v->env_level & 0x8000)
            v->env_level = reset;
        if (v->env_phase == ENV_DECAY && v->env_level < (((c & 0xF) + 1) << 11))
            v->env_phase = ENV_SUSTAIN;
    }
}

static void sweep_clock(Sweep *s) {
    uint16_t ctl = s->control;
    if (!(ctl & 0x8000)) {
        s->current = (uint16_t)(ctl << 1);
        return;
    }
    int exp_mode = (ctl >> 14) & 1, dec = (ctl >> 13) & 1, inv = (ctl >> 12) & 1;
    int inv_increment = (dec ^ inv) | (dec & exp_mode);
    uint16_t cv_xor = (inv && !(dec && exp_mode)) ? 0xFFFF : 0;
    uint16_t test_invert = inv ? 0xFFFF : 0;
    int inc, div;
    env_delta(0x7F, ctl & 0x7F, exp_mode, dec, inv_increment, (int16_t)(s->current ^ cv_xor), &inc, &div);
    if ((dec && !(inv && exp_mode)) &&
        ((s->current & 0x8000) == (inv ? 0x0000 : 0x8000) || s->current == 0)) {
        s->current = 0;
        return;
    }
    s->divider += div;
    if (s->divider & 0x8000) {
        s->divider = 0;
        if (dec || (s->current ^ test_invert) != 0x7FFF) {
            uint16_t prev = s->current;
            s->current = (uint16_t)(s->current + inc);
            if (!dec && ((s->current ^ prev) & 0x8000) && ((s->current ^ test_invert) & 0x8000))
                s->current = 0x7FFF ^ test_invert;
        }
    }
}

/* ------------------------------------------------------------------------ */
/* The ADPCM decoder: while fewer than 11 samples wait in the ring, four more
   (one halfword of the block) are decoded each sample. */

static void run_decoder(PsxSpu *spu, Voice *v, int n) {
    static const int32_t weights[16][2] = {{0, 0}, {60, 0}, {115, -52}, {98, -55}, {122, -60}};
    if (v->avail >= 11) {
        check_irq(spu, (v->cur_addr - 1) & RAM_MASK);
        return;
    }
    if ((v->cur_addr & 7) == 0) {
        /* the previous block's end flag, acted on now */
        if (v->flags & 1) {
            v->cur_addr = v->loop_addr & ~7u;
            spu->endx |= 1u << n;
            if (!(v->flags & 2) && !(spu->noise_mode & (1u << n))) {
                v->env_phase = ENV_RELEASE;
                v->env_level = 0;
            }
        }
    }
    check_irq(spu, v->cur_addr & RAM_MASK);
    if ((v->cur_addr & 7) == 0) {
        uint16_t h = spu->ram[v->cur_addr];
        v->shift = h & 0xF;
        v->weight = (h >> 4) & 0xF;
        v->flags = (h >> 8) & 0xFF;
        if ((v->flags & 4) && !v->ignore_loop)
            v->loop_addr = v->cur_addr;
        v->cur_addr = (v->cur_addr + 1) & RAM_MASK;
    }
    {
        int32_t w1 = weights[v->weight][0], w2 = weights[v->weight][1];
        uint16_t h = spu->ram[v->cur_addr];
        unsigned shift = v->shift;
        uint32_t coded;
        if (shift > 12) { /* shifts 13-15 act as 8 with only each nibble's sign bit */
            shift = 8;
            h &= 0x8888;
        }
        coded = (uint32_t)h << 12;
        for (int i = 0; i < 4; i++) {
            int32_t s = (int16_t)(coded & 0xF000) >> shift;
            s += (v->m2 * w2) >> 6;
            s += (v->m1 * w1) >> 6;
            s = clamp16(s);
            v->ring[(v->ring_w + i) & RING_MASK] = (int16_t)s;
            v->m2 = v->m1;
            v->m1 = s;
            coded >>= 4;
        }
        v->ring_w = (v->ring_w + 4) & RING_MASK;
        v->avail += 4;
        v->cur_addr = (v->cur_addr + 1) & RAM_MASK;
    }
}

/* ------------------------------------------------------------------------ */
/* Reverb: the 44100 Hz input resampled to 22050 Hz (39-tap filter), the
   unit run on every second sample on its work area in sound RAM, its output
   resampled back up. */

static const int16_t rvb_fir[20] = {
    -0x0001, 0x0002, -0x000A, 0x0023, -0x0067, 0x010A, -0x0268, 0x0534, -0x0B90, 0x2806,
    0x2806, -0x0B90, 0x0534, -0x0268, 0x010A, -0x0067, 0x0023, -0x000A, 0x0002, -0x0001,
};

/* reverb registers, as indexes into regs[] (offset 0x1C0 on) */
enum {
    R_dAPF1 = 0x1C0 / 2, R_dAPF2, R_vIIR, R_vCOMB1, R_vCOMB2, R_vCOMB3, R_vCOMB4, R_vWALL,
    R_vAPF1, R_vAPF2, R_mLSAME, R_mRSAME, R_mLCOMB1, R_mRCOMB1, R_mLCOMB2, R_mRCOMB2,
    R_dLSAME, R_dRSAME, R_mLDIFF, R_mRDIFF, R_mLCOMB3, R_mRCOMB3, R_mLCOMB4, R_mRCOMB4,
    R_dLDIFF, R_dRDIFF, R_mLAPF1, R_mRAPF1, R_mLAPF2, R_mRAPF2, R_vLIN, R_vRIN,
};

static uint32_t rvb_addr(PsxSpu *spu, uint32_t a) {
    uint32_t off = spu->rvb_cur + (a & RAM_MASK);
    if (off & RAM_HW) /* past the end: wraps into the work area */
        off += spu->rvb_base;
    return off & RAM_MASK;
}

static int16_t rvb_read(PsxSpu *spu, unsigned reg, int32_t offset) {
    return (int16_t)spu->ram[rvb_addr(spu, ((uint32_t)spu->regs[reg] << 2) + (uint32_t)offset)];
}

static int16_t rvb_read_at(PsxSpu *spu, uint32_t a) {
    return (int16_t)spu->ram[rvb_addr(spu, a)];
}

static void rvb_write(PsxSpu *spu, unsigned reg, int16_t v) {
    spu->ram[rvb_addr(spu, (uint32_t)spu->regs[reg] << 2)] = (uint16_t)v;
}

static int32_t rvb_neg(int32_t s) {
    return s == -0x8000 ? 0x7FFF : -s;
}

static int32_t iir_asm(int16_t alpha, int16_t s) {
    if (alpha == -0x8000)
        return s == -0x8000 ? 0 : s * -0x10000;
    return s * (0x8000 - alpha);
}

static void reverb(PsxSpu *spu, const int16_t in[2], int32_t out[2]) {
    unsigned pos = spu->rvb_pos;
    int32_t up[2];
    for (int lr = 0; lr < 2; lr++)
        spu->rvb_down[lr][pos] = spu->rvb_down[lr][pos | 0x40] = in[lr];

    if (pos & 1) {
        int32_t down[2];
        for (int lr = 0; lr < 2; lr++) {
            const int16_t *s = &spu->rvb_down[lr][(pos - 38) & 0x3F];
            int32_t acc = 0;
            for (int i = 0; i < 20; i++)
                acc += rvb_fir[i] * s[i * 2];
            acc += 0x4000 * s[19];
            down[lr] = clamp16(acc >> 15);
        }
        for (int lr = 0; lr < 2; lr++) {
            int16_t ivb = 0;
            if (spu->ctrl & 0x80) {
                int16_t vIIR = (int16_t)spu->regs[R_vIIR], vWALL = (int16_t)spu->regs[R_vWALL];
                int16_t vAPF1 = (int16_t)spu->regs[R_vAPF1], vAPF2 = (int16_t)spu->regs[R_vAPF2];
                int16_t vIN = (int16_t)spu->regs[R_vLIN + lr];
                unsigned same_src = R_dLSAME + lr, diff_src = R_dRDIFF - lr;
                unsigned same_dst = R_mLSAME + lr, diff_dst = R_mLDIFF + lr;
                int16_t in_a = (int16_t)clamp16((((rvb_read(spu, same_src, 0) * vWALL) >> 14) +
                                                 ((down[lr] * vIN) >> 14)) >> 1);
                int16_t in_b = (int16_t)clamp16((((rvb_read(spu, diff_src, 0) * vWALL) >> 14) +
                                                 ((down[lr] * vIN) >> 14)) >> 1);
                int16_t iir_a = (int16_t)clamp16((((in_a * vIIR) >> 14) +
                                                  (iir_asm(vIIR, rvb_read(spu, same_dst, -1)) >> 14)) >> 1);
                int16_t iir_b = (int16_t)clamp16((((in_b * vIIR) >> 14) +
                                                  (iir_asm(vIIR, rvb_read(spu, diff_dst, -1)) >> 14)) >> 1);
                rvb_write(spu, same_dst, iir_a);
                rvb_write(spu, diff_dst, iir_b);

                int32_t acc = ((rvb_read(spu, R_mLCOMB1 + lr, 0) * (int16_t)spu->regs[R_vCOMB1]) >> 14) +
                              ((rvb_read(spu, R_mLCOMB2 + lr, 0) * (int16_t)spu->regs[R_vCOMB2]) >> 14) +
                              ((rvb_read(spu, R_mLCOMB3 + lr, 0) * (int16_t)spu->regs[R_vCOMB3]) >> 14) +
                              ((rvb_read(spu, R_mLCOMB4 + lr, 0) * (int16_t)spu->regs[R_vCOMB4]) >> 14);
                int16_t fb_a = rvb_read_at(spu, ((uint32_t)spu->regs[R_mLAPF1 + lr] << 2) -
                                                    ((uint32_t)spu->regs[R_dAPF1] << 2));
                int16_t fb_b = rvb_read_at(spu, ((uint32_t)spu->regs[R_mLAPF2 + lr] << 2) -
                                                    ((uint32_t)spu->regs[R_dAPF2] << 2));
                int16_t mda = (int16_t)clamp16((acc + ((fb_a * rvb_neg(vAPF1)) >> 14)) >> 1);
                int16_t mdb = (int16_t)clamp16(fb_a + ((((mda * vAPF1) >> 14) + ((fb_b * rvb_neg(vAPF2)) >> 14)) >> 1));
                ivb = (int16_t)clamp16(fb_b + ((mdb * vAPF2) >> 15));
                rvb_write(spu, R_mLAPF1 + lr, mda);
                rvb_write(spu, R_mLAPF2 + lr, mdb);
            }
            spu->rvb_up[lr][(pos >> 1) | 0x20] = spu->rvb_up[lr][pos >> 1] = ivb;
        }
        spu->rvb_cur = (spu->rvb_cur + 1) & RAM_MASK;
        if (spu->rvb_cur == 0)
            spu->rvb_cur = spu->rvb_base;
        for (int lr = 0; lr < 2; lr++) {
            const int16_t *s = &spu->rvb_up[lr][((pos >> 1) - 19) & 0x1F];
            int32_t acc = 0;
            for (int i = 0; i < 20; i++)
                acc += rvb_fir[i] * s[i];
            up[lr] = clamp16(acc >> 14);
        }
    } else {
        for (int lr = 0; lr < 2; lr++)
            up[lr] = spu->rvb_up[lr][(((pos >> 1) - 19) & 0x1F) + 9];
    }
    spu->rvb_pos = (pos + 1) & 0x3F;
    out[0] = (up[0] * (int16_t)spu->regs[0x184 / 2]) >> 15;
    out[1] = (up[1] * (int16_t)spu->regs[0x186 / 2]) >> 15;
}


/* ------------------------------------------------------------------------ */
/* The high-quality path ("Better sound", README.md).  Beside the hardware's
   output, never instead of it: every voice is also resampled from its ADPCM
   stream (the same decoded ring, so loops, ends, key on and off and pitch
   modulation are the hardware's) by a band-limited windowed sinc at its
   pitch, and mixed, the reverb run and the CD audio added in floating
   point.  Nothing the hardware path computes reads any of it: the voices'
   outputs that pitch modulation, the capture buffers and ENVX see stay the
   Gaussian ones, so the game and the drive see the same SPU either way. */

#define HQ_ZEROS   16   /* the sinc's zero crossings a side, at pitch 0x1000 and below */
#define HQ_DELAY   8    /* source samples the HQ voice is behind the hardware's */
#define HQ_CUT     0.90 /* the cutoff, of the lower of the source's and the output's Nyquist */
#define HQ_BETA    7.0  /* the Kaiser window's (about 70 dB stopband) */
#define SINC_RES   512  /* the tables' steps a unit */
#define SINC_LEN   40   /* units of sinc tabulated */
#define KAISER_RES 4096

static float sinc_tab[SINC_LEN * SINC_RES + 2];
static float kaiser_tab[KAISER_RES + 2];
/* at pitch 0x1000 and below the kernel is always the same: its 32 taps
   (k = -15..16 from the point's base) at 256 phases, the taps interpolated
   between neighbouring phases */
#define POLY_PHASES 256
#define POLY_TAPS   (2 * HQ_ZEROS)
static float poly_tab[POLY_PHASES + 1][POLY_TAPS];
/* and those interpolated at each of the pitch counter's 4096 phases, as
   hq_voice would between its two phases (the same floats: the same sums) */
static float poly_fine[POLY_PHASES * 16][POLY_TAPS];
static int hq_tables_done;

static double bessel_i0(double x) {
    double sum = 1, term = 1;
    for (int k = 1; k < 64; k++) {
        term *= (x / (2 * k)) * (x / (2 * k));
        sum += term;
        if (term < sum * 1e-17)
            break;
    }
    return sum;
}

static void hq_tables(void) {
    if (hq_tables_done)
        return;
    sinc_tab[0] = 1;
    for (int i = 1; i < SINC_LEN * SINC_RES + 2; i++) {
        double t = SPU_PI * i / SINC_RES;
        sinc_tab[i] = (float)(sin(t) / t);
    }
    for (int i = 0; i < KAISER_RES + 2; i++) {
        double u = (double)i / KAISER_RES;
        kaiser_tab[i] = u >= 1 ? 0 : (float)(bessel_i0(HQ_BETA * sqrt(1 - u * u)) / bessel_i0(HQ_BETA));
    }
    for (int p = 0; p <= POLY_PHASES; p++) {
        double t[POLY_TAPS], sum = 0;
        for (int m = 0; m < POLY_TAPS; m++) {
            double x = (m - HQ_ZEROS + 1) - (double)p / POLY_PHASES, u = x / HQ_ZEROS;
            double sinc = x == 0 ? 1 : sin(SPU_PI * HQ_CUT * x) / (SPU_PI * HQ_CUT * x);
            t[m] = u * u >= 1 ? 0 : sinc * bessel_i0(HQ_BETA * sqrt(1 - u * u)) / bessel_i0(HQ_BETA);
            sum += t[m];
        }
        for (int m = 0; m < POLY_TAPS; m++)
            poly_tab[p][m] = (float)(t[m] / sum);
    }
    for (int ph = 0; ph < POLY_PHASES * 16; ph++) {
        const float *t0 = poly_tab[ph >> 4], *t1 = poly_tab[(ph >> 4) + 1];
        float w = (float)(ph & 15) / 16.0f;
        for (int m = 0; m < POLY_TAPS; m++)
            poly_fine[ph][m] = t0[m] + (t1[m] - t0[m]) * w;
    }
    hq_tables_done = 1;
}

static float tab_lerp(const float *t, float x) { /* x >= 0, inside the table */
    int i = (int)x;
    float f = x - (float)i;
    return t[i] + (t[i + 1] - t[i]) * f;
}

/* the band-limited kernel at x source samples from the point, for a cutoff
   fc (of the source's Nyquist) and a half width hw (source samples) */
static float hq_kernel(float x, float fc, float inv_hw) {
    float ax = x < 0 ? -x : x, u = ax * inv_hw;
    if (u >= 1)
        return 0;
    return tab_lerp(sinc_tab, ax * fc * SINC_RES) * tab_lerp(kaiser_tab, u * KAISER_RES);
}

/* voice v's sample at full quality: `step` its pitch counter's step this
   sample (0x1000: the source's rate is the output's) */
static float hq_voice(const Voice *v, uint32_t step) {
    if (step <= 0x1000) {
        /* (the taps past the newest decoded sample are the zeros key on
           left, in the samples just after it: avail is 11 or more after) */
        unsigned base = (v->ring_r + 1 - HQ_DELAY - (HQ_ZEROS - 1)) & RING_MASK;
        float acc = 0;
        const float *t = poly_fine[v->phase & 0xFFF];
        if (base + POLY_TAPS <= RING) {
            const int16_t *r = &v->ring[base];
            for (int m = 0; m < POLY_TAPS; m++)
                acc += t[m] * (float)r[m];
        } else {
            for (int m = 0; m < POLY_TAPS; m++)
                acc += t[m] * (float)v->ring[(base + (unsigned)m) & RING_MASK];
        }
        return acc < -32768.0f ? -32768.0f : acc > 32767.0f ? 32767.0f : acc;
    }
    /* the point: where the Gaussian's is (between the ring's second and
       third taps, at the phase), HQ_DELAY samples back, so that HQ_DELAY + 9
       decoded samples lie ahead of it (the decoder keeps at least 11
       waiting) and the ring's last 46 behind */
    float ratio = step ? (float)step / 4096.0f : 1.0f;
    float fc = (ratio > 1 ? 1.0f / ratio : 1.0f) * (float)HQ_CUT;
    float hw = (float)HQ_ZEROS / (ratio > 1 ? 1.0f / ratio : 1.0f);
    float lim = (float)(HQ_DELAY + 9 - 1);
    float frac = (float)v->phase / 4096.0f, acc = 0, sum = 0, inv_hw;
    int lo, hi, newest = (int)v->avail - 2 + HQ_DELAY; /* the newest decoded sample, from the point's base */
    if (hw > lim)
        hw = lim;
    inv_hw = 1.0f / hw;
    lo = (int)ceilf(frac - hw); /* (hw <= lim: the ring's past reaches far enough) */
    hi = (int)floorf(frac + hw);
    if (hi > newest)
        hi = newest;
    for (int k = lo; k <= hi; k++) {
        float h = hq_kernel((float)k - frac, fc, inv_hw);
        unsigned idx = (v->ring_r + 1 - HQ_DELAY + (unsigned)k) & RING_MASK;
        acc += h * (float)v->ring[idx];
        sum += h;
    }
    acc = sum > 0.01f ? acc / sum : 0;
    return acc < -32768.0f ? -32768.0f : acc > 32767.0f ? 32767.0f : acc;
}

static float clampf16(float v) {
    return v < -32768.0f ? -32768.0f : v > 32767.0f ? 32767.0f : v;
}

static float hq_rvb_get(PsxSpu *spu, uint32_t a) {
    return spu->hq_ram[rvb_addr(spu, a)];
}

static float hq_rvb_read(PsxSpu *spu, unsigned reg, int32_t offset) {
    return hq_rvb_get(spu, ((uint32_t)spu->regs[reg] << 2) + (uint32_t)offset);
}

static void hq_rvb_write(PsxSpu *spu, unsigned reg, float v) {
    spu->hq_ram[rvb_addr(spu, (uint32_t)spu->regs[reg] << 2)] = v;
}

/* the reverb as reverb() runs it, on the same registers and addresses, at
   full precision: no truncating shifts, the work area in floats (clamped to
   16 bits' range where the hardware saturates).  Called before reverb() in
   the same sample (reverb() moves the work area's address on). */
static void hq_reverb(PsxSpu *spu, const float in[2], float out[2]) {
    unsigned pos = spu->rvb_pos;
    float up[2];
    for (int lr = 0; lr < 2; lr++)
        spu->hq_rvb_down[lr][pos] = spu->hq_rvb_down[lr][pos | 0x40] = in[lr];
    if (pos & 1) {
        float down[2];
        for (int lr = 0; lr < 2; lr++) {
            const float *s = &spu->hq_rvb_down[lr][(pos - 38) & 0x3F];
            float acc = 0;
            for (int i = 0; i < 20; i++)
                acc += (float)rvb_fir[i] * s[i * 2];
            acc += 16384.0f * s[19];
            down[lr] = clampf16(acc / 32768.0f);
        }
        for (int lr = 0; lr < 2; lr++) {
            float ivb = 0;
            if (spu->ctrl & 0x80) {
                const float k = 1.0f / 16384.0f;
                float vIIR = (int16_t)spu->regs[R_vIIR], vWALL = (int16_t)spu->regs[R_vWALL];
                float vAPF1 = (int16_t)spu->regs[R_vAPF1], vAPF2 = (int16_t)spu->regs[R_vAPF2];
                float vIN = (int16_t)spu->regs[R_vLIN + lr];
                unsigned same_src = R_dLSAME + lr, diff_src = R_dRDIFF - lr;
                unsigned same_dst = R_mLSAME + lr, diff_dst = R_mLDIFF + lr;
                float in_a = clampf16((hq_rvb_read(spu, same_src, 0) * vWALL * k + down[lr] * vIN * k) * 0.5f);
                float in_b = clampf16((hq_rvb_read(spu, diff_src, 0) * vWALL * k + down[lr] * vIN * k) * 0.5f);
                float iir_k = (int16_t)spu->regs[R_vIIR] == -0x8000 ? -65536.0f : 32768.0f - vIIR;
                float iir_a = clampf16((in_a * vIIR * k + hq_rvb_read(spu, same_dst, -1) * iir_k * k) * 0.5f);
                float iir_b = clampf16((in_b * vIIR * k + hq_rvb_read(spu, diff_dst, -1) * iir_k * k) * 0.5f);
                hq_rvb_write(spu, same_dst, iir_a);
                hq_rvb_write(spu, diff_dst, iir_b);

                float acc = hq_rvb_read(spu, R_mLCOMB1 + lr, 0) * (float)(int16_t)spu->regs[R_vCOMB1] * k +
                            hq_rvb_read(spu, R_mLCOMB2 + lr, 0) * (float)(int16_t)spu->regs[R_vCOMB2] * k +
                            hq_rvb_read(spu, R_mLCOMB3 + lr, 0) * (float)(int16_t)spu->regs[R_vCOMB3] * k +
                            hq_rvb_read(spu, R_mLCOMB4 + lr, 0) * (float)(int16_t)spu->regs[R_vCOMB4] * k;
                float fb_a = hq_rvb_get(spu, ((uint32_t)spu->regs[R_mLAPF1 + lr] << 2) -
                                                 ((uint32_t)spu->regs[R_dAPF1] << 2));
                float fb_b = hq_rvb_get(spu, ((uint32_t)spu->regs[R_mLAPF2 + lr] << 2) -
                                                 ((uint32_t)spu->regs[R_dAPF2] << 2));
                float mda = clampf16((acc - fb_a * vAPF1 * k) * 0.5f);
                float mdb = clampf16(fb_a + (mda * vAPF1 * k - fb_b * vAPF2 * k) * 0.5f);
                ivb = clampf16(fb_b + mdb * vAPF2 / 32768.0f);
                hq_rvb_write(spu, R_mLAPF1 + lr, mda);
                hq_rvb_write(spu, R_mLAPF2 + lr, mdb);
            }
            spu->hq_rvb_up[lr][(pos >> 1) | 0x20] = spu->hq_rvb_up[lr][pos >> 1] = ivb;
        }
        for (int lr = 0; lr < 2; lr++) {
            const float *s = &spu->hq_rvb_up[lr][((pos >> 1) - 19) & 0x1F];
            float acc = 0;
            for (int i = 0; i < 20; i++)
                acc += (float)rvb_fir[i] * s[i];
            up[lr] = clampf16(acc / 16384.0f);
        }
    } else {
        for (int lr = 0; lr < 2; lr++)
            up[lr] = spu->hq_rvb_up[lr][(((pos >> 1) - 19) & 0x1F) + 9];
    }
    out[0] = up[0] * (float)(int16_t)spu->regs[0x184 / 2] / 32768.0f;
    out[1] = up[1] * (float)(int16_t)spu->regs[0x186 / 2] / 32768.0f;
}

/* ------------------------------------------------------------------------ */

static void noise_clock(PsxSpu *spu) {
    unsigned rf = (spu->ctrl >> 8) & 0x3F;
    uint32_t div_inc = 2u << (rf >> 2), cnt_inc = 4 + (rf & 3);
    if (rf >= 0x3C) {
        div_inc = 0x8000;
        cnt_inc = 8;
    }
    spu->noise_divider += div_inc;
    if (spu->noise_divider & 0x8000) {
        spu->noise_divider = 0;
        spu->noise_counter += cnt_inc;
        if (spu->noise_counter & 8) {
            unsigned l = spu->lfsr;
            spu->noise_counter &= 7;
            spu->lfsr = (uint16_t)((l << 1) | (((l >> 15) ^ (l >> 12) ^ (l >> 11) ^ (l >> 10) ^ 1) & 1));
        }
    }
}

void psxspu_tick(PsxSpu *spu, int16_t out[2]) {
    int32_t acc_l = 0, acc_r = 0, rvb_l = 0, rvb_r = 0;
    float hq_l = 0, hq_r = 0, hq_rvb_l = 0, hq_rvb_r = 0;

    for (int n = 0; n < PSXSPU_NVOICES; n++) {
        Voice *v = &spu->voice[n];
        uint32_t bit = 1u << n;
        int32_t s, l, r;
        uint32_t step;

        run_decoder(spu, v, n);
        /* the pitch counter's step this sample (the previous voice's output
           is this sample's already) */
        if ((spu->fm_mode & bit) && n > 0)
            step = ((uint32_t)v->pitch * (uint32_t)(0x8000 + spu->voice[n - 1].out)) >> 15;
        else
            step = v->pitch;
        if (step > 0x3FFF)
            step = 0x3FFF;
        if (!v->env_level)
            s = 0; /* (silent: its sample times the level is 0 whatever it is) */
        else if (spu->noise_mode & bit)
            s = (int16_t)spu->lfsr;
        else {
            int16_t taps[4];
            for (int i = 0; i < 4; i++)
                taps[i] = v->ring[(v->ring_r + i) & RING_MASK];
            /* (the hardware's own Gaussian called straight: no indirect
               call a voice a sample) */
            s = clamp16(spu->interp == psxspu_interp_gauss ? psxspu_interp_gauss(NULL, taps, v->phase)
                                                            : spu->interp(spu->interp_ctx, taps, v->phase));
        }
        s = (s * (int16_t)v->env_level) >> 15;
        v->out = s;
        if (n == 1 || n == 3)
            ram_write(spu, 0x400 | ((unsigned)(n >> 1) * 0x200) | spu->capture_pos, (uint16_t)s);

        l = (s * (int16_t)v->sweep[0].current) >> 15;
        r = (s * (int16_t)v->sweep[1].current) >> 15;
        acc_l += l;
        acc_r += r;
        if (spu->reverb_mode & bit) {
            rvb_l += l;
            rvb_r += r;
        }
        if (spu->hq && v->env_level) {
            float h = (spu->noise_mode & bit) ? (float)(int16_t)spu->lfsr : hq_voice(v, step);
            float hl, hr;
            h *= (float)(int16_t)v->env_level / 32768.0f;
            hl = h * (float)(int16_t)v->sweep[0].current / 32768.0f;
            hr = h * (float)(int16_t)v->sweep[1].current / 32768.0f;
            hq_l += hl;
            hq_r += hr;
            if (spu->reverb_mode & bit) {
                hq_rvb_l += hl;
                hq_rvb_r += hr;
            }
        }
        sweep_clock(&v->sweep[0]);
        sweep_clock(&v->sweep[1]);

        if (!v->play_delay) {
            uint32_t inc = step;
            run_envelope(v);
            inc += v->phase;
            v->phase = inc & 0xFFF;
            v->avail -= inc >> 12;
            v->ring_r = (v->ring_r + (inc >> 12)) & RING_MASK;
        } else
            v->play_delay--;

        if ((spu->key_off & bit) && v->env_phase != ENV_RELEASE && v->play_delay < 3) {
            v->env_phase = ENV_RELEASE;
            v->env_divider = 0;
        }
        if (spu->key_on & bit) {
            v->env_phase = ENV_ATTACK;
            v->env_level = 0;
            v->env_divider = 0;
            v->flags = 0;
            /* the interpolation's newest tap is the first decoded sample, the
               three before it zero (psx-spx's "new, old, older, oldest") */
            memset(v->ring, 0, sizeof v->ring);
            v->ring_w = 0;
            v->ring_r = RING - 3;
            v->avail = 3;
            v->play_delay = 4;
            spu->endx &= ~bit;
            v->m1 = v->m2 = 0;
            v->phase = 0;
            v->cur_addr = v->start_addr & ~7u;
            v->ignore_loop = 0;
        }
        if (!(spu->ctrl & 0x8000)) {
            v->env_phase = ENV_RELEASE;
            v->env_level = 0;
        }
    }
    spu->key_on = spu->key_off = 0;

    if (!(spu->ctrl & 0x4000)) { /* muted: the voices, not CD audio */
        acc_l = acc_r = 0;
        hq_l = hq_r = 0;
    }

    {
        int16_t cd[2] = {0, 0};
        if (spu->cd_fn)
            spu->cd_fn(spu->cd_ctx, cd);
        if (spu->ctrl & 1) {
            int32_t cl = (cd[0] * (int16_t)spu->regs[0x1B0 / 2]) >> 15;
            int32_t cr = (cd[1] * (int16_t)spu->regs[0x1B2 / 2]) >> 15;
            acc_l += cl;
            acc_r += cr;
            if (spu->ctrl & 4) {
                rvb_l += cl;
                rvb_r += cr;
            }
        }
        if (spu->hq) {
            float cdf[2] = {cd[0], cd[1]};
            if (spu->cd_hq_fn)
                spu->cd_hq_fn(spu->cd_hq_ctx, cdf);
            if (spu->ctrl & 1) {
                float cl = cdf[0] * (float)(int16_t)spu->regs[0x1B0 / 2] / 32768.0f;
                float cr = cdf[1] * (float)(int16_t)spu->regs[0x1B2 / 2] / 32768.0f;
                hq_l += cl;
                hq_r += cr;
                if (spu->ctrl & 4) {
                    hq_rvb_l += cl;
                    hq_rvb_r += cr;
                }
            }
        }
        ram_write(spu, 0x000 | spu->capture_pos, (uint16_t)cd[0]);
        ram_write(spu, 0x200 | spu->capture_pos, (uint16_t)cd[1]);
    }

    if (spu->hq) { /* (before reverb(), which moves the work area on) */
        float in[2] = {clampf16(hq_rvb_l), clampf16(hq_rvb_r)}, ro[2];
        hq_reverb(spu, in, ro);
        hq_l += ro[0];
        hq_r += ro[1];
        spu->hq_out[0] = clampf16(hq_l) * (float)(int16_t)spu->main_sweep[0].current / 32768.0f;
        spu->hq_out[1] = clampf16(hq_r) * (float)(int16_t)spu->main_sweep[1].current / 32768.0f;
    }

    {
        int16_t in[2] = {(int16_t)clamp16(rvb_l), (int16_t)clamp16(rvb_r)};
        int32_t ro[2];
        reverb(spu, in, ro);
        acc_l += ro[0];
        acc_r += ro[1];
    }

    out[0] = (int16_t)((clamp16(acc_l) * (int16_t)spu->main_sweep[0].current) >> 15);
    out[1] = (int16_t)((clamp16(acc_r) * (int16_t)spu->main_sweep[1].current) >> 15);
    if (!spu->hq) {
        spu->hq_out[0] = out[0];
        spu->hq_out[1] = out[1];
    }
    sweep_clock(&spu->main_sweep[0]);
    sweep_clock(&spu->main_sweep[1]);

    spu->capture_pos = (spu->capture_pos + 1) & 0x1FF;
    noise_clock(spu);
    spu->ticks++;
}

void psxspu_render(PsxSpu *spu, int16_t *out, size_t frames) {
    for (size_t i = 0; i < frames; i++)
        psxspu_tick(spu, out + 2 * i);
}

void psxspu_tick_hq(PsxSpu *spu, int16_t out[2], float hq[2]) {
    psxspu_tick(spu, out);
    hq[0] = spu->hq_out[0];
    hq[1] = spu->hq_out[1];
}

int psxspu_set_hq(PsxSpu *spu, int on) {
    if (on && !spu->hq_ram) {
        hq_tables();
        spu->hq_ram = malloc(RAM_HW * sizeof *spu->hq_ram);
        if (!spu->hq_ram)
            return 0;
        /* (from what the hardware's work area holds now) */
        for (size_t i = 0; i < RAM_HW; i++)
            spu->hq_ram[i] = (int16_t)spu->ram[i];
        memset(spu->hq_rvb_down, 0, sizeof spu->hq_rvb_down);
        memset(spu->hq_rvb_up, 0, sizeof spu->hq_rvb_up);
    } else if (!on && spu->hq_ram) {
        free(spu->hq_ram);
        spu->hq_ram = NULL;
    }
    spu->hq = on != 0;
    return 1;
}

int psxspu_hq(const PsxSpu *spu) {
    return spu->hq;
}

void psxspu_set_cd_input_hq(PsxSpu *spu, PsxSpuCdInputHq fn, void *ctx) {
    spu->cd_hq_fn = fn, spu->cd_hq_ctx = ctx;
}

/* ------------------------------------------------------------------------ */
/* Registers */

void psxspu_write(PsxSpu *spu, unsigned reg, uint16_t value) {
    reg &= 0x3FE;
    if (reg < 0x200)
        spu->regs[reg >> 1] = value;
    if (reg < 0x180) {
        Voice *v = &spu->voice[reg >> 4];
        switch (reg & 0xF) {
        case 0x0: v->sweep[0].control = value; break;
        case 0x2: v->sweep[1].control = value; break;
        case 0x4: v->pitch = value; break;
        case 0x6: v->start_addr = ((uint32_t)value << 2) & RAM_MASK; break;
        case 0x8: v->adsr_ctl = (v->adsr_ctl & 0xFFFF0000u) | value; break;
        case 0xA: v->adsr_ctl = (v->adsr_ctl & 0x0000FFFFu) | (uint32_t)value << 16; break;
        case 0xC: v->env_level = value; break;
        case 0xE:
            v->loop_addr = ((uint32_t)value << 2) & RAM_MASK;
            v->ignore_loop = 1;
            break;
        }
        return;
    }
    if (reg >= 0x200) {
        if (reg < 0x260) {
            Voice *v = &spu->voice[(reg - 0x200) >> 2];
            v->sweep[(reg >> 1) & 1].current = value;
        }
        return;
    }
    switch (reg) {
    case 0x180: spu->main_sweep[0].control = value; break;
    case 0x182: spu->main_sweep[1].control = value; break;
    case 0x188: spu->key_on = (spu->key_on & 0xFFFF0000u) | value; break;
    case 0x18A: spu->key_on = (spu->key_on & 0xFFFFu) | (uint32_t)(value & 0xFF) << 16; break;
    case 0x18C: spu->key_off = (spu->key_off & 0xFFFF0000u) | value; break;
    case 0x18E: spu->key_off = (spu->key_off & 0xFFFFu) | (uint32_t)(value & 0xFF) << 16; break;
    case 0x190: spu->fm_mode = (spu->fm_mode & 0xFFFF0000u) | value; break;
    case 0x192: spu->fm_mode = (spu->fm_mode & 0xFFFFu) | (uint32_t)(value & 0xFF) << 16; break;
    case 0x194: spu->noise_mode = (spu->noise_mode & 0xFFFF0000u) | value; break;
    case 0x196: spu->noise_mode = (spu->noise_mode & 0xFFFFu) | (uint32_t)(value & 0xFF) << 16; break;
    case 0x198: spu->reverb_mode = (spu->reverb_mode & 0xFFFF0000u) | value; break;
    case 0x19A: spu->reverb_mode = (spu->reverb_mode & 0xFFFFu) | (uint32_t)(value & 0xFF) << 16; break;
    case 0x1A2:
        spu->rvb_base = spu->rvb_cur = ((uint32_t)value << 2) & RAM_MASK;
        break;
    case 0x1A4: spu->irq_addr = ((uint32_t)value << 2) & RAM_MASK; break;
    case 0x1A6: spu->xfer_addr = ((uint32_t)value << 2) & RAM_MASK; break;
    case 0x1A8:
        ram_write(spu, spu->xfer_addr, value);
        spu->xfer_addr = (spu->xfer_addr + 1) & RAM_MASK;
        break;
    case 0x1AA:
        spu->ctrl = value;
        if (!(value & 0x40))
            spu->irq_flag = 0;
        break;
    default: break; /* 0x1AC, 0x1B0-0x1B6, the reverb's: read from regs[] */
    }
}

uint16_t psxspu_read(PsxSpu *spu, unsigned reg) {
    reg &= 0x3FE;
    if (reg < 0x180) {
        Voice *v = &spu->voice[reg >> 4];
        switch (reg & 0xF) {
        case 0xC: return v->env_level;
        case 0xE: return (uint16_t)(v->loop_addr >> 2);
        default: return spu->regs[reg >> 1];
        }
    }
    if (reg >= 0x200) {
        if (reg < 0x260)
            return spu->voice[(reg - 0x200) >> 2].sweep[(reg >> 1) & 1].current;
        return 0;
    }
    switch (reg) {
    case 0x19C: return (uint16_t)spu->endx;
    case 0x19E: return (uint16_t)(spu->endx >> 16);
    case 0x1AA: return spu->ctrl;
    case 0x1AE: {
        unsigned mode = (spu->ctrl >> 4) & 3;
        return (uint16_t)((spu->ctrl & 0x3F) | (spu->irq_flag << 6) | ((spu->ctrl & 0x20) << 2) |
                          (mode == 2 ? 0x100 : 0) | (mode == 3 ? 0x200 : 0) |
                          ((spu->capture_pos & 0x100) << 3));
    }
    case 0x1B8: return spu->main_sweep[0].current;
    case 0x1BA: return spu->main_sweep[1].current;
    default: return spu->regs[reg >> 1];
    }
}

void psxspu_dma_write(PsxSpu *spu, const uint16_t *data, size_t n) {
    for (size_t i = 0; i < n; i++) {
        ram_write(spu, spu->xfer_addr, data[i]); /* (and the HQ reverb's copy) */
        spu->xfer_addr = (spu->xfer_addr + 1) & RAM_MASK;
    }
}

void psxspu_dma_read(PsxSpu *spu, uint16_t *data, size_t n) {
    for (size_t i = 0; i < n; i++) {
        check_irq(spu, spu->xfer_addr);
        data[i] = spu->ram[spu->xfer_addr];
        spu->xfer_addr = (spu->xfer_addr + 1) & RAM_MASK;
    }
}

/* ------------------------------------------------------------------------ */

void psxspu_reset(PsxSpu *spu) {
    PsxSpuCdInput cd_fn = spu->cd_fn;
    void *cd_ctx = spu->cd_ctx, *irq_ctx = spu->irq_ctx, *interp_ctx = spu->interp_ctx;
    void (*irq_fn)(void *) = spu->irq_fn;
    PsxSpuInterp interp = spu->interp;
    PsxSpuCdInputHq cd_hq_fn = spu->cd_hq_fn;
    void *cd_hq_ctx = spu->cd_hq_ctx;
    float *hq_ram = spu->hq_ram;
    int hq = spu->hq;
    memset(spu, 0, sizeof *spu);
    spu->hq = hq, spu->hq_ram = hq_ram;
    if (hq_ram)
        memset(hq_ram, 0, RAM_HW * sizeof *hq_ram);
    spu->cd_hq_fn = cd_hq_fn, spu->cd_hq_ctx = cd_hq_ctx;
    for (int n = 0; n < PSXSPU_NVOICES; n++)
        spu->voice[n].env_phase = ENV_RELEASE;
    spu->cd_fn = cd_fn, spu->cd_ctx = cd_ctx;
    spu->irq_fn = irq_fn, spu->irq_ctx = irq_ctx;
    spu->interp = interp ? interp : psxspu_interp_gauss, spu->interp_ctx = interp_ctx;
}

PsxSpu *psxspu_create(void) {
    PsxSpu *spu = calloc(1, sizeof *spu);
    if (!spu)
        return NULL;
    gauss_init();
    psxspu_reset(spu);
    return spu;
}

/* the whole state's size (a snapshot's: port/host/rollback.c) */
size_t psxspu_state_size(void) {
    return sizeof(PsxSpu);
}

void psxspu_destroy(PsxSpu *spu) {
    if (spu)
        free(spu->hq_ram);
    free(spu);
}

void psxspu_set_cd_input(PsxSpu *spu, PsxSpuCdInput fn, void *ctx) {
    spu->cd_fn = fn, spu->cd_ctx = ctx;
}

void psxspu_set_irq_callback(PsxSpu *spu, void (*fn)(void *), void *ctx) {
    spu->irq_fn = fn, spu->irq_ctx = ctx;
}

void psxspu_set_interpolator(PsxSpu *spu, PsxSpuInterp fn, void *ctx) {
    spu->interp = fn ? fn : psxspu_interp_gauss;
    spu->interp_ctx = ctx;
}

uint16_t *psxspu_ram(PsxSpu *spu) {
    return spu->ram;
}

uint16_t psxspu_voice_env(PsxSpu *spu, int voice, int *phase) {
    if (phase)
        *phase = spu->voice[voice].env_phase;
    return spu->voice[voice].env_level;
}

uint64_t psxspu_ticks(PsxSpu *spu) {
    return spu->ticks;
}
