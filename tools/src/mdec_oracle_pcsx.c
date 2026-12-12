/*
 * PCSX-ReARMed's MDEC (build/tools/av_oracles/pcsx/libpcsxcore/mdec.c,
 * from tools/get_av_oracles.sh), compiled on its own with what it takes
 * from the rest of the emulator in tools/src/pcsx_shim/mdec.h, behind a C
 * interface for tools/src/mdec_check.c: the emulator's own decoding, to
 * tell its MDEC's differences from the hardware's (port/mdec's) apart
 * from everything else on the way to VRAM.  A test tool only.
 */
#include "mdec.c"

u32 pcsx_ram[PCSX_RAM_WORDS];
u32 pcsx_dma0_chcr, pcsx_dma1_chcr;
struct pcsx_regs psxRegs;

#define IN_AT  0x100000u
#define OUT_AT 0x180000u

void pcsx_mdec_init(void) {
    psxRegs.ptrs.psxM = (u8 *) pcsx_ram;
    mdecInit();
    mdecWrite1(0x80000000u);
}

/* a command and its words, as libpress's MDEC_in sends them: the command
   to MDEC0, the words by DMA0 in blocks of 32 */
void pcsx_mdec_in(const u32 *words, size_t n) {
    size_t blocks = (n - 1) / 32;
    memcpy(pcsx_ram + IN_AT / 4, words + 1, blocks * 32 * 4);
    mdecWrite0(words[0]);
    pcsx_dma0_chcr = 0x01000201;
    psxDma0(IN_AT, (u32) blocks << 16 | 32, 0x01000201);
    mdec0Interrupt();
}

/* DMA1: n words of output (a multiple of 32) */
void pcsx_mdec_out(u32 *out, size_t n) {
    pcsx_dma1_chcr = 0x01000200;
    psxDma1(OUT_AT, (u32) (n / 32) << 16 | 32, 0x01000200);
    memcpy(out, pcsx_ram + OUT_AT / 4, n * 4);
    mdec1Interrupt();
}
