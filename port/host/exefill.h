/* FutureTankSR: the table port/tools/exe_data.py writes (gen/exe_fill.c):
   where the executable has each variable's bytes (docs/PORT.md, "The
   executable's data"). */
#ifndef EXEFILL_H
#define EXEFILL_H

typedef struct PortExeFill {
    const char *name;
    void *dst;               /* the variable (gen/tu's definition) */
    unsigned exe_off;        /* its bytes' offset in the executable's file */
    unsigned psx_size;       /* their number: the variable's size on the PlayStation */
} PortExeFill;

extern const PortExeFill port_exe_fill[];
extern const int port_exe_fill_count;
/* FNV-1a of all those bytes, in the table's order: this version's executable */
extern const unsigned port_exe_fill_fnv;
/* each variable's size on the host (gen/exe_fill_sizes.c) */
extern const unsigned long *const port_exe_fill_host_size[];

#endif /* EXEFILL_H */
