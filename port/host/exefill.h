/* FutureTankSR: the table port/tools/exe_data.py writes (gen/exe_fill.c):
   where the executable has each variable's bytes and how they map onto the
   host's layout (docs/PORT.md, "The executable's data"). */
#ifndef EXEFILL_H
#define EXEFILL_H

/* A run of the variable's bytes (target -1), or a pointer (target >= 0:
   port_exe_targets[target] + delta; -2: one the port can't resolve, delta
   the word the executable has) */
typedef struct PortExeLeaf {
    unsigned host_off;       /* where it goes in the host's variable */
    unsigned psx_off;        /* where it is in the PlayStation's */
    unsigned size;           /* bytes (a pointer: 4 on the PlayStation) */
    int target;
    long delta;
    unsigned unit;           /* a run's scalars' width (1: bytes): a big-endian host swaps them */
} PortExeLeaf;

typedef struct PortExeFill {
    const char *name;
    void *dst;               /* the variable (gen/tu's definition, or the C's own) */
    unsigned exe_off;        /* its bytes' offset in the executable's file */
    unsigned psx_size;       /* their number: the variable's size on the PlayStation */
    const PortExeLeaf *leaves;
    int nleaves;
    int problems;            /* parts not converted (gen/exe_fill.c says which) */
} PortExeFill;

extern const PortExeFill port_exe_fill[];
extern const int port_exe_fill_count;
/* FNV-1a of all those bytes, in the table's order: this version's executable */
extern const unsigned port_exe_fill_fnv;
/* what pointers point into, and their names */
extern void *port_exe_targets[];
void port_exe_targets_init(void);
extern const char *const port_exe_target_names[];

#endif /* EXEFILL_H */
