/* FutureTankSR: the game's state as the PlayStation lays it out
   (port/tools/exe_data.py's gen/digest.c; port/host/digest.c). */
#ifndef PORT_DIGEST_H
#define PORT_DIGEST_H

#include <stdint.h>

typedef struct PortDigestRun {
    uint32_t host;  /* its offset in the host's variable */
    uint32_t psx;   /* and in the PlayStation's */
    uint32_t size;  /* bytes */
    uint32_t unit;  /* the scalars' width: 2, 4, 8, else bytes; 3, a pointer (size 4) */
} PortDigestRun;

typedef struct PortDigestVar {
    const char *name;
    uint32_t addr;  /* the link's (us's or eu's) */
    const PortDigestRun *runs;  /* ending with a 0 size */
} PortDigestVar;

extern const PortDigestVar port_digest_vars[];

#endif /* PORT_DIGEST_H */
