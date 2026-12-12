/*
 * Mednafen's MDEC (build/tools/av_oracles/mednafen/src/psx/mdec.cpp, from
 * tools/get_av_oracles.sh), compiled on its own with the names it takes
 * from the rest of Mednafen in tools/src/mednafen_shim/, behind a C
 * interface for tools/src/mdec_oracle.c and tools/src/mdec_check.c.  Words
 * go in through the command port's FIFO; the output comes through
 * MDEC_DMARead, placed with the DMA's address steps as the console's DMA
 * channel 1 places it.  A test tool only.
 */
#include "psx.h"
#include "mdec.cpp"

using namespace MDFN_IEN_PSX;

extern "C" {

void med_mdec_reset(void) {
    MDEC_Power();
    MDEC_Write(0, 4, 0x80000000u);
    MDEC_Write(0, 4, 0x60000000u); /* both DMA channels on */
}

/* Feeds n words, running the MDEC until it has taken them all and has
   nothing left to give; out[] gets the output (at most cap words, from
   index *pos on, which it moves).  A decode command starts placing at
   *pos = 0. */
void med_mdec_run(const uint32_t *in, size_t n, uint32_t *out, size_t cap, size_t *pos) {
    size_t i = 0, k = *pos;
    int idle = 0;
    while (idle < 64) {
        int progress = 0;
        if (i < n && InFIFO.CanWrite()) {
            if (!InCommand && (in[i] >> 29) == 1)
                k = 0; /* a decode starts: DMA1 starts its block */
            MDEC_Write(0, 0, in[i++]);
            progress = 1;
        }
        MDEC_Run(128);
        while (OutFIFO.CanRead()) {
            uint32 offs;
            uint32 v = MDEC_DMARead(&offs);
            size_t at = k + (size_t) (int32) offs;
            if (at < cap)
                out[at] = v;
            k++;
            progress = 1;
        }
        idle = progress || i < n ? 0 : idle + 1;
    }
    *pos = k;
}

}
