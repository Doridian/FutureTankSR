/* What the port's LIBGTE (port/gte/libgte.c) needs from the host, beyond
   include/psyq/libgte.h's functions. */
#ifndef PORT_LIBGTE_PORT_H
#define PORT_LIBGTE_PORT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ratan2's table, from the player's executable (its PS-X EXE file, whole
   or its text): 0, or -1 when it isn't there.  Until then ratan2 uses an
   approximation of it, not bit-exact (port/gte/README.md). */
int port_libgte_load_tables(const void *exe, size_t size);

/* 1 once ratan2's table is the executable's */
int port_libgte_tables_exact(void);

/* rcossin_tbl as the library has it: 4096 pairs of sin, cos (4096 = 1.0) */
const int16_t (*port_libgte_rcossin_tbl(void))[2];

#ifdef __cplusplus
}
#endif

#endif /* PORT_LIBGTE_PORT_H */
