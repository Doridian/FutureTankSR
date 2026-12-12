/*
 * equiv_libgte: the port's LIBGTE (port/gte/libgte.c) against Psy-Q's, the
 * asm in the player's executable, on the same inputs.
 *
 *   equiv_libgte EXE SYMBOLS [SEED]
 *
 * EXE is the version's executable (assets/disc/files/<exe>, from `make
 * extract`: read at run time, never committed); SYMBOLS its
 * symbol_addrs.<v>.txt, for the library's functions' addresses.  Without
 * EXE it says so and exits 0.
 *
 * The asm runs in the R3000A interpreter of tools/src/r3000_gte.h, whose
 * GTE is the port's (itself checked against two emulators' by
 * tools/src/gte_oracle.c); the C runs on the host with the port's GTE; both
 * set to the same registers.  The whole executable is loaded at its
 * address, so the library reads its own tables; InitGeom's call of
 * _patch_gte (the kernel's handler patched: BIOS calls) returns at once.
 * Every case compares the return value, what the function stored, and all
 * 64 GTE registers after.  Exit status 1 on the first differences (up to
 * 10 shown), 2 when the asm does what the interpreter lacks.
 */
#include "psyq/libgte.h"

#include "libgte_port.h"

#define TOOL "equiv_libgte"
#include "r3000_gte.h"

/* ---- the cases ---- */

static u32 a_InitGeom, a_SquareRoot0, a_SetBackColor, a_SetGeomOffset, a_SetGeomScreen,
    a_RotAverageNclip3, a_RotAverageNclip4, a_RotMatrix, a_ratan2;
static long n_init, n_sqrt, n_set, n_nclip3, n_nclip4, n_rot, n_atan, n_atan_trap;

static void case_InitGeom(void) {
    gte_both_random();
    setup(0, 0, 0, 0);
    run(a_InitGeom);
    InitGeom();
    gte_compare("InitGeom");
    n_init++;
}

static void case_SquareRoot0(s32 a) {
    s32 c;
    setup((u32) a, 0, 0, 0);
    run(a_SquareRoot0);
    c = SquareRoot0(a);
    if ((u32) c != reg[2]) fail("SquareRoot0(%d): asm %d, C %d", a, (s32) reg[2], c);
    n_sqrt++;
}

static void case_set(void) {
    s32 a = (s32) pick32(), b = (s32) pick32(), c = (s32) pick32();
    gte_both_random();
    setup((u32) a, (u32) b, (u32) c, 0);
    run(a_SetBackColor);
    SetBackColor(a, b, c);
    gte_compare("SetBackColor");
    setup((u32) a, (u32) b, 0, 0);
    run(a_SetGeomOffset);
    SetGeomOffset(a, b);
    gte_compare("SetGeomOffset");
    setup((u32) c, 0, 0, 0);
    run(a_SetGeomScreen);
    SetGeomScreen(c);
    gte_compare("SetGeomScreen");
    n_set++;
}

static void sv_both(SVECTOR *v, u32 at) {
    v->vx = (s16) pick16();
    v->vy = (s16) pick16();
    v->vz = (s16) pick16();
    v->pad = (s16) rnd();
    if (rnd() % 2) { /* a model's vertex in front of the camera */
        v->vx = (s16) (rnd() % 0x801 - 0x400);
        v->vy = (s16) (rnd() % 0x801 - 0x400);
        v->vz = (s16) (rnd() % 0x801 - 0x400);
    }
    wr16(at, (u16) v->vx);
    wr16(at + 2, (u16) v->vy);
    wr16(at + 4, (u16) v->vz);
    wr16(at + 6, (u16) v->pad);
}

/* RotAverageNclip3 (four 0) or 4: its outputs at DATA + 0x100 + 4 * k
   (sxy0.., p, otz, flag), prefilled, compared word by word */
static void case_nclip(int four) {
    SVECTOR v[4];
    s32 out[8];
    u32 vin = DATA, o = DATA + 0x100, sp = STACK - 0x40;
    int nout = four ? 7 : 6, k;
    s32 ret;

    gte_both_random();
    if (rnd() % 2) { /* a camera: TR in front, a game's projection */
        u32 tz = (u32) (rnd() % 0x4000);
        psx_gte_write_ctrl(&asm_gte, 7, tz);
        psx_gte_write_ctrl(port_gte(), 7, tz);
    }
    for (k = 0; k < 4; k++) sv_both(&v[k], vin + 8 * k);
    for (k = 0; k < 8; k++) {
        out[k] = (s32) rnd();
        wr32(o + 4 * k, (u32) out[k]);
    }
    if (four) {
        setup(vin, vin + 8, vin + 16, vin + 24);
    } else {
        setup(vin, vin + 8, vin + 16, o);
    }
    reg[29] = sp;
    /* the stack arguments: the outputs not in a3 (RotAverageNclip3's
       sxy0 is) */
    for (k = four ? 0 : 1; k < nout; k++) {
        wr32(sp + 0x10 + 4 * (u32) (k - !four), o + 4 * (u32) k);
    }
    run(four ? a_RotAverageNclip4 : a_RotAverageNclip3);
    if (four) {
        ret = RotAverageNclip4(&v[0], &v[1], &v[2], &v[3], &out[0], &out[1], &out[2], &out[3], &out[4],
                               &out[5], &out[6]);
    } else {
        ret = RotAverageNclip3(&v[0], &v[1], &v[2], &out[0], &out[1], &out[2], &out[3], &out[4], &out[5]);
    }
    if ((u32) ret != reg[2]) fail("RotAverageNclip%d: returns asm %d, C %d", 3 + four, (s32) reg[2], ret);
    for (k = 0; k < 8; k++) {
        if (rd32(o + 4 * k) != (u32) out[k]) {
            fail("RotAverageNclip%d: output %d: asm %08X, C %08X", 3 + four, k, rd32(o + 4 * k), (u32) out[k]);
        }
    }
    gte_compare(four ? "RotAverageNclip4" : "RotAverageNclip3");
    if (four) n_nclip4++; else n_nclip3++;
}

static void case_RotMatrix(s16 x, s16 y, s16 z) {
    SVECTOR r;
    MATRIX m;
    u32 ra = DATA, ma = DATA + 0x40;
    int i, j;

    r.vx = x;
    r.vy = y;
    r.vz = z;
    r.pad = (s16) rnd();
    wr16(ra, (u16) x);
    wr16(ra + 2, (u16) y);
    wr16(ra + 4, (u16) z);
    wr16(ra + 6, (u16) r.pad);
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            m.m[i][j] = (s16) rnd();
            wr16(ma + 6 * i + 2 * j, (u16) m.m[i][j]);
        }
        m.t[i] = (s32) rnd();
        wr32(ma + 20 + 4 * i, (u32) m.t[i]);
    }
    wr16(ma + 18, 0x5A5A);
    setup(ra, ma, 0, 0);
    run(a_RotMatrix);
    if (RotMatrix(&r, &m) != &m || reg[2] != ma) fail("RotMatrix: returns not m");
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            if ((s16) rd16(ma + 6 * i + 2 * j) != m.m[i][j]) {
                fail("RotMatrix(%d, %d, %d): m[%d][%d]: asm %d, C %d", x, y, z, i, j, (s16) rd16(ma + 6 * i + 2 * j),
                     m.m[i][j]);
                return;
            }
        }
        if (rd32(ma + 20 + 4 * i) != (u32) m.t[i]) fail("RotMatrix: t[%d] differs", i);
    }
    if (rd16(ma + 18) != 0x5A5A) fail("RotMatrix: the asm wrote past m");
    n_rot++;
}

static void case_ratan2(s32 y, s32 x) {
    s32 c;
    setup((u32) y, (u32) x, 0, 0);
    if (run(a_ratan2)) {
        n_atan_trap++;
        return;
    }
    c = ratan2(y, x);
    if ((u32) c != reg[2]) fail("ratan2(%d, %d): asm %d, C %d", y, x, (s32) reg[2], c);
    n_atan++;
}

/* ---- main ---- */

static u32 sym(const char *path, const char *name) {
    FILE *f = fopen(path, "r");
    char line[512];
    size_t n = strlen(name);
    u32 a = 0;
    if (f == NULL) {
        fprintf(stderr, "equiv_libgte: no %s\n", path);
        exit(2);
    }
    while (fgets(line, sizeof(line), f) != NULL) {
        if (strncmp(line, name, n) == 0 && strncmp(line + n, " = 0x", 5) == 0) {
            a = (u32) strtoul(line + n + 3, NULL, 16);
            break;
        }
    }
    fclose(f);
    if (a == 0) {
        fprintf(stderr, "equiv_libgte: no %s in %s\n", name, path);
        exit(2);
    }
    return a;
}

int main(int argc, char **argv) {
    FILE *f;
    u8 hdr[0x800];
    u32 t_addr, t_size;
    long i;
    s32 a, b;

    if (argc < 3) {
        fprintf(stderr, "usage: equiv_libgte EXE SYMBOLS [SEED]\n");
        return 2;
    }
    f = fopen(argv[1], "rb");
    if (f == NULL) {
        printf("equiv_libgte: no %s (make VERSION=<v> extract first): skipped\n", argv[1]);
        return 0;
    }
    if (argc > 3) rng = strtoull(argv[3], NULL, 0) | 1;
    if (fread(hdr, 1, sizeof(hdr), f) != sizeof(hdr) || memcmp(hdr, "PS-X EXE", 8) != 0) {
        fprintf(stderr, "equiv_libgte: %s is not a PS-X EXE\n", argv[1]);
        return 2;
    }
    t_addr = hdr[0x18] | hdr[0x19] << 8 | hdr[0x1A] << 16 | (u32) hdr[0x1B] << 24;
    t_size = hdr[0x1C] | hdr[0x1D] << 8 | hdr[0x1E] << 16 | (u32) hdr[0x1F] << 24;
    if (t_addr < RAM_BASE || t_addr + t_size > DATA) {
        fprintf(stderr, "equiv_libgte: text %08X+%X doesn't fit\n", t_addr, t_size);
        return 2;
    }
    if (fread(mem(t_addr, t_size), 1, t_size, f) != t_size) {
        fprintf(stderr, "equiv_libgte: %s is short\n", argv[1]);
        return 2;
    }
    fclose(f);
    if (port_libgte_load_tables(mem(t_addr, t_size), t_size) != 0) {
        fail("rcossin_tbl and ratan2's table not found in %s (the computed rcossin_tbl differs?)", argv[1]);
        return 1;
    }

    a_InitGeom = sym(argv[2], "InitGeom");
    a_SquareRoot0 = sym(argv[2], "SquareRoot0");
    a_SetBackColor = sym(argv[2], "SetBackColor");
    a_SetGeomOffset = sym(argv[2], "SetGeomOffset");
    a_SetGeomScreen = sym(argv[2], "SetGeomScreen");
    a_RotAverageNclip3 = sym(argv[2], "RotAverageNclip3");
    a_RotAverageNclip4 = sym(argv[2], "RotAverageNclip4");
    a_RotMatrix = sym(argv[2], "RotMatrix");
    a_ratan2 = sym(argv[2], "ratan2");
    stub_addr = sym(argv[2], "_patch_gte");

    for (i = 0; i < 1000; i++) case_InitGeom();
    for (i = 0; i < 100000; i++) case_set();

    /* SquareRoot0: 0..2^20 all, every power of two and its neighbours,
       then at random (not below 0, where the library reads other
       libraries' variables: port/gte/README.md) */
    for (a = 0; a < 0x100000; a++) case_SquareRoot0(a);
    for (i = 0; i < 31; i++) {
        for (b = -3; b <= 3; b++) {
            s64 v = ((s64) 1 << i) + b;
            if (v >= 0 && v <= INT32_MAX) case_SquareRoot0((s32) v);
        }
    }
    case_SquareRoot0(INT32_MAX);
    case_SquareRoot0(-1);
    for (i = 0; i < 2000000; i++) case_SquareRoot0((s32) (rnd() & 0x7FFFFFFF) >> (rnd() % 31));

    /* RotMatrix: every angle on each axis, the others at random; then any */
    for (a = -0x8000; a < 0x8000; a++) {
        case_RotMatrix((s16) a, (s16) rnd(), (s16) rnd());
        case_RotMatrix((s16) rnd(), (s16) a, (s16) rnd());
        case_RotMatrix((s16) rnd(), (s16) rnd(), (s16) a);
    }
    for (i = 0; i < 500000; i++) case_RotMatrix((s16) rnd(), (s16) rnd(), (s16) rnd());

    /* ratan2: a square around 0 whole, then edges and any */
    for (a = -600; a <= 600; a++) {
        for (b = -600; b <= 600; b++) case_ratan2(a, b);
    }
    for (i = 0; i < 2000000; i++) {
        s32 y = (s32) pick32(), x = (s32) pick32();
        if (rnd() % 2) y >>= rnd() % 32;
        if (rnd() % 2) x >>= rnd() % 32;
        case_ratan2(y, x);
    }

    for (i = 0; i < 300000; i++) case_nclip(0);
    for (i = 0; i < 300000; i++) case_nclip(1);

    printf("equiv_libgte %s: InitGeom %ld, SetBackColor/SetGeomOffset/SetGeomScreen %ld, SquareRoot0 %ld, "
           "RotMatrix %ld, ratan2 %ld (+%ld the asm traps on), RotAverageNclip3 %ld, RotAverageNclip4 %ld "
           "cases; %ld differ\n",
           argv[1], n_init, n_set, n_sqrt, n_rot, n_atan, n_atan_trap, n_nclip3, n_nclip4, failures);
    return failures ? 1 : 0;
}
