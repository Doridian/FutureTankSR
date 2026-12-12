/*
 * PCSX-ReARMed's GTE (build/tools/gte_oracles/pcsx/libpcsxcore/gte.c and
 * gte_divider.c, from tools/get_gte_oracles.sh) with a C interface for
 * tools/src/gte_oracle.c: the commands dispatched as its interpreter's
 * table does (psxinterpreter.c, psxCP2[]), cfc2 as its interpreter reads
 * the control registers.  A test tool only.
 */
#include "gte.h"
#include "gte_divider.h"

psxRegisters psxRegs;

static void (*const ops[64])(struct psxCP2Regs *regs) = {
    [0x01] = gteRTPS, [0x06] = gteNCLIP, [0x0C] = gteOP,   [0x10] = gteDPCS, [0x11] = gteINTPL,
    [0x12] = gteMVMVA, [0x13] = gteNCDS, [0x14] = gteCDP,  [0x16] = gteNCDT, [0x1B] = gteNCCS,
    [0x1C] = gteCC,   [0x1E] = gteNCS,   [0x20] = gteNCT,  [0x28] = gteSQR,  [0x29] = gteDCPL,
    [0x2A] = gteDPCT, [0x2D] = gteAVSZ3, [0x2E] = gteAVSZ4, [0x30] = gteRTPT, [0x3D] = gteGPF,
    [0x3E] = gteGPL,  [0x3F] = gteNCCT,
};

void pcsx_gte_init(void) {
    memset(&psxRegs, 0, sizeof(psxRegs));
}

uint32_t pcsx_gte_read_data(unsigned r) {
    return MFC2(&psxRegs.CP2, r);
}

void pcsx_gte_write_data(unsigned r, uint32_t v) {
    MTC2(&psxRegs.CP2, v, r);
}

uint32_t pcsx_gte_read_ctrl(unsigned r) {
    return psxRegs.CP2C.r[r];
}

void pcsx_gte_write_ctrl(unsigned r, uint32_t v) {
    CTC2(&psxRegs.CP2, v, r);
}

/* 1 when PCSX has the command, 0 when its table has none (gteNULL) */
int pcsx_gte_op(uint32_t cmd) {
    void (*op)(struct psxCP2Regs *) = ops[cmd & 0x3F];
    psxRegs.code = 0x4A000000u | (cmd & 0x1FFFFFFu);
    if (op == NULL) {
        return 0;
    }
    op(&psxRegs.CP2);
    return 1;
}

uint32_t pcsx_gte_divide(uint16_t h, uint16_t sz) {
    return DIVIDE(h, sz);
}
