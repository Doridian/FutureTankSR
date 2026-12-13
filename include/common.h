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
/* A loop that waits for what an interrupt changes (a counter the vertical
   blank's callback steps) calls this on the port, which has no interrupts:
   it runs the next vertical blank (port/psyq/libetc.c). */
void port_idle(void);
/* A camera's view matrix (game/camera.h's unk18) is the GTE's from here
   until the next: the host's in-between frames (--interpolate) tell the
   world's vertices from the moving things' by it.  Only looks. */
void port_view(const void *view);
/* Where the game reads that counter after a frame's work, with no library
   call before it to bring the port to the emulator's frame (--timing:
   port/host/timing.c), this does: the frame of the emulator's next call.
   Without --timing, nothing. */
void port_timing_now(void);
/* The same, where the read is in a game function the emulator's trace has
   the entries of (port/host/timing.c's hooks, by its symbol): the frame of
   the emulator's entry into it. */
void port_timing_mark(const char *fn);
/* And where it follows a call of such a function: the frame of the
   emulator's return from it. */
void port_timing_return(const char *fn);
/* The mission loop's step (D_801F8540, the vertical blanks the next frame's
   simulation moves on by), told as it is set: the in-between images
   (--interpolate, port/host/interp.c) take the frame being drawn as lasting
   that long.  Only looks. */
void port_interp_step(int step);
/* Widescreen (port/host/wide.c; docs/PORT.md, "Widescreen"): the frame
   being built has the 3D view, and the HUD's primitives taken from the
   pools (the cursors at pools, game/display.h's UnkStruct_8001C088) from
   now on are at the left (-1) or right (1) side, until a call with 0.
   Neither changes anything of the game's. */
void port_wide_world(void);
void port_wide_hud(const void *pools, int side);
/* The sky's ring past the quarter the game draws: how many more columns on
   each side of it (0: none), a primitive of the host's for one (copied),
   and the GTE's registers kept (1) and given back (0) around them. */
int port_wide_sky_columns(int n);
void port_wide_sky_first(const void *f4, const void *ft4); /* the pools' next */
void port_wide_sky_prim(const void *prim);
void port_wide_gte(int save);
/* --skip-intro (port/host/intro.c; docs/PORT.md, "Skipping the logos and
   the introductions"): whether to leave out what is shown before the main
   menu, 1 (eu's anti-piracy screen), 2 (the intro movie, at boot) or 3
   (the logos), by the game's own ways of leaving each out.  Only asks. */
int port_skip_intro(int what);
/* --debug-menu (port/host/intro.c): 1 once, at the main menu, for the
   front end to open its debug menu (func_800194E8) instead.  Only asks. */
int port_debug_menu(void);
/* --draw-distance (port/host/distance.c; docs/PORT.md, "Draw distance"):
   259C4's func_80037164 asks first, and when this returns 1 the host has
   drawn the view (the game's own run of it, then its pass that draws
   further, everything the pass changed given back); port_far_dist(d) is
   d, or d times the distance in that pass. */
int port_far_view(void *map, int player, void *cam);
int port_far_dist(int d);
/* The byte order (docs/PORT.md, "Big-endian and 32-bit hosts"): memory
   holds every value in the host's order, at its PlayStation offset; what
   comes from the disc as bytes (its little-endian data) is put in the
   host's order where it arrives, by what the C reads it as: n halfwords or
   words in place, or a variable by its type (port/host/byteorder.c, from
   exe_data.py's layouts).  All of it does nothing on a little-endian
   host. */
#ifndef PORT_BIG_ENDIAN
#define PORT_BIG_ENDIAN (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
#endif
void port_le16(void *p, uintptr_t n);
void port_le32(void *p, uintptr_t n);
void port_le_var(void *var);
/* n objects of type T (a typedef's name) at p */
struct PortLeRun { /* (port/host/byteorder.h's) */
    unsigned off, n, unit;
};
void port_le_runs(void *p, uintptr_t n, uintptr_t size, const struct PortLeRun *runs);
#define port_le_array(p, n, T) \
    do { \
        extern const struct PortLeRun port_le_type_##T[]; \
        port_le_runs((p), (n), sizeof(T), port_le_type_##T); \
    } while (0)
/* Two players (port/host/views.c; docs/PORT.md, "Multiplayer"): after the
   split screen's drawing, the local player's own full view drawn as one
   player's game draws it (everything given back after: only looks), and
   the number of players the game has (2 in that view's pass, where
   D_801F8578 says 1). */
void port_own_view(void *map, void *units, void *cams);
int port_game_players(void);
#else
typedef u32 uintptr_t;
#endif

/* The scratchpad, the R3000A's 1 KB of fast RAM at 0x1F800000 (3370 and
   259C4 keep D_8008EBC4's stack there): an array of the port's own. */
#ifdef TARGET_PC
extern s64 port_scratchpad[0x100]; /* (0x100 of game/stack.h's 8-byte words) */
#define SCRATCHPAD ((void *) port_scratchpad)
#else
#define SCRATCHPAD ((s32 *) 0x1F800000)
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
   The sizes are the PlayStation's, with 4-byte pointers and 4-byte
   ordering-table tags: the port (TARGET_PC: other pointers, and OTTag a
   pointer and a length) doesn't check them. */
#if defined(TARGET_PC)
#define SIZE_CHECK(type, size) typedef char SIZE_CHECK_##type[1]
#else
#define SIZE_CHECK(type, size) \
    typedef char SIZE_CHECK_##type[(sizeof(type) == (size)) ? 1 : -1]
#endif

/* A symbol's name in an asm label (`__asm__(ASM_NAME("D_8008E6AC"))`): the
   C's name as the object file has it, which on macOS (Mach-O) begins with
   an underscore. */
#if defined(TARGET_PC)
#define ASM_NAME_STR_(x) #x
#define ASM_NAME_STR(x) ASM_NAME_STR_(x)
#define ASM_NAME(name) ASM_NAME_STR(__USER_LABEL_PREFIX__) name
#else
#define ASM_NAME(name) name
#endif

#endif /* COMMON_H */
