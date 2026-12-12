/*
 * What PCSX-ReARMed's libpcsxcore/mdec.c takes from the rest of the
 * emulator, for tools/src/mdec_oracle_pcsx.c, which compiles it on its own
 * (tools/get_av_oracles.sh fetches it): its DMA reads and writes go to a
 * RAM of the oracle's, its events and interrupts are dropped.  A test tool
 * only.
 */
#ifndef PCSX_SHIM_MDEC_H
#define PCSX_SHIM_MDEC_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef uint8_t u8;
typedef int8_t s8;
typedef uint16_t u16;
typedef int16_t s16;
typedef uint32_t u32;
typedef int32_t s32;

#define SWAP16(x) (x)
#define SWAP32(x) (x)
#define INVALID_PTR NULL
#define PSXINT_MDECINDMA 0
#define PSXINT_MDECOUTDMA 1

#define PCSX_RAM_WORDS (0x200000 / 4)
extern u32 pcsx_ram[PCSX_RAM_WORDS];
extern u32 pcsx_dma0_chcr, pcsx_dma1_chcr;
#define HW_DMA0_CHCR pcsx_dma0_chcr
#define HW_DMA1_CHCR pcsx_dma1_chcr
#define DMA_INTERRUPT(n) ((void) 0)
#define set_event(a, b) ((void) 0)
#define log_unhandled(...) fprintf(stderr, "pcsx mdec: " __VA_ARGS__)

static inline void *getDmaRam(u32 adr, u32 *words_max) {
    adr &= 0x1FFFFC;
    *words_max = PCSX_RAM_WORDS - adr / 4;
    return (u8 *) pcsx_ram + adr;
}

struct pcsx_regs {
    struct { u8 *psxM; } ptrs;
    u32 cycle;
};
extern struct pcsx_regs psxRegs;

/* the emulator's options: colour movies (Config.Mdec 0, libretro's default) */
static struct { int Mdec; } Config;

/* its freeze code */
#define gzfreeze(p, n) ((void) 0)

void mdecInit(void);
void mdecWrite0(u32 data);
void mdecWrite1(u32 data);
u32 mdecRead0(void);
u32 mdecRead1(void);
void psxDma0(u32 madr, u32 bcr, u32 chcr);
void psxDma1(u32 madr, u32 bcr, u32 chcr);
void mdec0Interrupt(void);
void mdec1Interrupt(void);
int mdecFreeze(void *f, int Mode);

#endif
