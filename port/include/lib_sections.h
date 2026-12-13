/* FutureTankSR: in a build with -DPORT_ROLLBACK=ON, included before every
   file of the libraries the game calls (port/psyq, port/gte, libgpu.c,
   port/spu, port/mdec, port/xa: port/CMakeLists.txt).  Their variables go
   in sections of their own, sr_ldata and sr_lbss, so that a snapshot
   (port/host/rollback.c) takes the libraries' whole state between frames
   with the game's (port/host/gamevars.c) and nothing of the host's.  What
   they allocate (the movies' frames, the CD stream's slots, the CD audio's
   buffers) comes from an arena in those sections too (port/psyq/lib_heap.c),
   so it is in the snapshot with the pointers to it.

   The sections' bounds (rollback.c's LIB_SECTION_BOUNDS) by the object
   format: ELF's and WebAssembly's linkers give __start_ and __stop_
   symbols for a section named as a C identifier; Mach-O's
   section$start$ and section$end$ (the section in __DATA); COFF's
   linkers sort a section's parts named name$suffix by the suffix and
   merge them, so the variables go in the $m parts, between markers in
   the $a and $z parts (rollback.c's). */
#include <stdlib.h>
#include <string.h>

#if defined(__APPLE__)
#pragma clang section data = "__DATA,sr_ldata" bss = "__DATA,sr_lbss,zerofill"
#define PORT_LIB_OTHER_SECTION(name) __attribute__((section("__DATA," name ",zerofill")))
#elif defined(_WIN32)
#pragma clang section data = "sr_ldata$m" bss = "sr_lbss$m"
#define PORT_LIB_OTHER_SECTION(name) __attribute__((section(".bss$" name)))
#else
#pragma clang section data = "sr_ldata" bss = "sr_lbss"
#define PORT_LIB_OTHER_SECTION(name) __attribute__((section(".bss." name)))
#endif

/* a library's variable that isn't the game's state (--gpu-log's buffers):
   not in the snapshot */
#define PORT_NOT_STATE PORT_LIB_OTHER_SECTION("pn_state")

#ifndef PORT_LIB_HEAP_IMPL
void *port_lib_malloc(size_t n);
void *port_lib_calloc(size_t n, size_t size);
void *port_lib_realloc(void *p, size_t n);
void port_lib_free(void *p);
/* the arena (not in sr_lbss: a snapshot takes its used part) and how much
   of it is used */
unsigned char *port_lib_heap(size_t *used);
#define malloc port_lib_malloc
#define calloc port_lib_calloc
#define realloc port_lib_realloc
#define free port_lib_free
#endif
