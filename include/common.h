/* Included first by every C file of the game (docs/DECOMPILING.md). */
#ifndef COMMON_H
#define COMMON_H

/* The R3000A's types: char 8, short 16, int and long 32 bits, pointers
   32 bits; Psy-Q's GCC 2.7.2 has `long long` too (64 bits, in pairs of
   registers). */
typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef signed long long s64;
typedef unsigned long long u64;
/* No FPU: float and double are Psy-Q's software routines (none found in
   the game so far). */
typedef float f32;
typedef double f64;

#ifndef NULL
#define NULL ((void *) 0)
#endif

/* An integer as wide as a pointer, for the arithmetic the game does on
   addresses (alignment, distances): u32 on the PlayStation (the same type,
   so the same code), the host's uintptr_t on the port, where a pointer
   may not fit in 32 bits (docs/PORT.md, "Where pointers are 8 bytes"). */
#ifdef TARGET_PC
#include <stdint.h>
#else
typedef u32 uintptr_t;
#endif

/* The version being built: exactly one is 1.  The C is us's; eu's
   differences are `#if VERSION_EU` (docs/DECOMPILING.md, "Versions"). */
#ifndef VERSION_US
#define VERSION_US 0
#endif
#ifndef VERSION_EU
#define VERSION_EU 0
#endif
#if VERSION_US + VERSION_EU != 1
#error "build with -DVERSION_US=1 or -DVERSION_EU=1"
#endif

/* A function still in asm: splat writes asm/nonmatchings/<object>/<name>.s
   for each one a C file names here.  GCC 2.7.2 at -G8 puts every function
   after the file's data and after top-level asm, so each is wrapped in a
   function maspsx drops, keeping only the `# maspsx-keep` lines in place
   (tools/maspsx's README, "INCLUDE_ASM reordering workaround hack"). */
#if !defined(M2CTX) && !defined(PERMUTER) && !defined(TARGET_PC)
#define INCLUDE_ASM(FOLDER, NAME) \
    void __maspsx_include_asm_hack_##NAME(void) { \
        __asm__( \
            ".text # maspsx-keep\n" \
            "\t.align\t2 # maspsx-keep\n" \
            "\t.set noreorder # maspsx-keep\n" \
            "\t.set noat # maspsx-keep\n" \
            ".include \"" FOLDER "/" #NAME ".s\" # maspsx-keep\n" \
            "\t.set reorder # maspsx-keep\n" \
            "\t.set at # maspsx-keep\n" \
        ); \
    }
#else
#define INCLUDE_ASM(FOLDER, NAME)
#endif

#define ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))

/* After every struct of the game's: fails to compile if a field moved.
   The sizes are the PlayStation's, with 4-byte pointers: a port build on a
   host with other pointers (TARGET_PC, LP64) doesn't check them. */
#if defined(TARGET_PC) && defined(__SIZEOF_POINTER__) && __SIZEOF_POINTER__ != 4
#define SIZE_CHECK(type, size) typedef char SIZE_CHECK_##type[1]
#else
#define SIZE_CHECK(type, size) \
    typedef char SIZE_CHECK_##type[(sizeof(type) == (size)) ? 1 : -1]
#endif

#endif /* COMMON_H */
