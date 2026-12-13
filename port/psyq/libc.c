/* FutureTankSR: the C library's functions the port can't take from the
   host's: rand() and srand() are the PlayStation BIOS's (A0:0x2F, A0:0x30),
   whose sequence the game's randomness is.  The documented generator: a
   32-bit linear congruential one, x = x * 0x41C64E6D + 0x3039, the result
   bits 16-30 of the new x.  The rest of LIBC (memcpy, strcmp, printf, ...)
   is the host's. */
#include "common.h"
#include "psyq/libc.h"
#include "port.h"

/* the seed before the first srand (the game calls srand; this value is
   not checked against a BIOS) */
static u32 bios_seed = 0x24040001;

/* --draw-distance's pass (port/host/distance.c) draws with the game's code,
   some of which draws random numbers (5DD08's lines): it keeps the seed
   and gives it back after */
u32 port_rand_seed(void) { return bios_seed; }
void port_rand_set_seed(u32 seed) { bios_seed = seed; }

s32 rand(void) {
    s32 r;

    bios_seed = bios_seed * 0x41C64E6D + 0x3039;
    r = (s32) ((bios_seed >> 16) & 0x7FFF);
    /* --timing: checked against the emulator's (the first call that gives
       another number, or that it didn't make, is where the game's state
       left the emulator's) */
    port_timing_check(PORT_T_RAND, (uint32_t) r);
    return r;
}

void srand(u32 seed) {
    port_timing_check(PORT_T_SRAND, seed);
    bios_seed = seed;
}
