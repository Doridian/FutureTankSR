/* FutureTankSR: the disc's little-endian data in the host's byte order
   (docs/PORT.md, "Big-endian and 32-bit hosts").  gen/byteorder.c,
   written by port/tools/exe_data.py, has each variable the game's C names
   in a port_le_var() call: runs of its scalars in the host's layout. */
#ifndef BYTEORDER_H
#define BYTEORDER_H

typedef struct PortLeRun {
    unsigned off;      /* where the run starts in the variable (host) */
    unsigned n;        /* how many scalars */
    unsigned unit;     /* their width: 2, 4 or 8 */
} PortLeRun;

typedef struct PortLeVar {
    const char *name;
    void *addr;        /* the variable, or NULL for an alias: */
    char **alias;      /* port_aliases.h's pointer to the part it is */
    const PortLeRun *runs; /* ending with n == 0 */
} PortLeVar;

extern const PortLeVar port_le_vars[];

#endif /* BYTEORDER_H */
