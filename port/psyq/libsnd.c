/* FutureTankSR: LIBSND and the LIBSPU functions the game calls, for the
   port: stubs, from the documented interface (include/psyq/libsnd.h),
   until the SPU is written (docs/ROADMAP.md, phase 6).  Silent: a VAB
   opens (its id handed back), a sequence plays nothing, no voice keys on. */
#include "common.h"
#include "psyq/libsnd.h"
#include "port.h"

void SsInit(void) {
    PORT_STUB();
}

void SsStart(void) {
    PORT_STUB();
}

void SsStart2(void) {
    PORT_STUB();
}

void SsSetTableSize(char *table, s16 s_max, s16 t_max) {
    (void) table;
    (void) s_max;
    (void) t_max;
    PORT_STUB();
}

void SsSetTickMode(s32 tick_mode) {
    (void) tick_mode;
    PORT_STUB();
}

void SsSeqCalledTbyT(void) {
}

static s16 next_vab;

s16 SsVabOpenHead(u8 *addr, s16 vabid) {
    (void) addr;
    PORT_STUB();
    return vabid >= 0 ? vabid : next_vab++;
}

s16 SsVabOpenHeadSticky(u8 *addr, s16 vabid, u32 sbaddr) {
    (void) sbaddr;
    return SsVabOpenHead(addr, vabid);
}

s16 SsVabTransBody(u8 *addr, s16 vabid) {
    (void) addr;
    PORT_STUB();
    return vabid;
}

/* 1: the transfer is over */
s16 SsVabTransCompleted(s16 immediate_flag) {
    (void) immediate_flag;
    return 1;
}

void SsVabClose(s16 vabid) {
    (void) vabid;
}

void SsSetMVol(s16 voll, s16 volr) {
    (void) voll;
    (void) volr;
}

void SsSetSerialAttr(char s_num, char attr, char mode) {
    (void) s_num;
    (void) attr;
    (void) mode;
}

void SsSetSerialVol(char s_num, s16 voll, s16 volr) {
    (void) s_num;
    (void) voll;
    (void) volr;
}

void SsSeqPlay(s16 seq_access_num, char play_mode, s16 l_count) {
    (void) seq_access_num;
    (void) play_mode;
    (void) l_count;
    PORT_STUB();
}

void SsSeqStop(s16 seq_access_num) {
    (void) seq_access_num;
}

void SsSeqSetVol(s16 seq_access_num, s16 voll, s16 volr) {
    (void) seq_access_num;
    (void) voll;
    (void) volr;
}

void SsSeqGetVol(s16 access_num, s16 seq_num, s16 *voll, s16 *volr) {
    (void) access_num;
    (void) seq_num;
    *voll = 0;
    *volr = 0;
}

void SsSepPlay(s16 sep_access_num, s16 seq_num, char play_mode, s16 l_count) {
    (void) sep_access_num;
    (void) seq_num;
    (void) play_mode;
    (void) l_count;
    PORT_STUB();
}

void SsSepStop(s16 sep_access_num, s16 seq_num) {
    (void) sep_access_num;
    (void) seq_num;
}

void SsSepSetVol(s16 sep_access_num, s16 seq_num, s16 voll, s16 volr) {
    (void) sep_access_num;
    (void) seq_num;
    (void) voll;
    (void) volr;
}

s16 SsUtKeyOnV(s16 voice, s16 vabId, s16 prog, s16 tone, s16 note, s16 fine, s16 voll, s16 volr) {
    (void) voice;
    (void) vabId;
    (void) prog;
    (void) tone;
    (void) note;
    (void) fine;
    (void) voll;
    (void) volr;
    PORT_STUB();
    return -1;
}

s16 SsUtKeyOffV(s16 voice) {
    (void) voice;
    return 0;
}

void SsUtAllKeyOff(s16 mode) {
    (void) mode;
}

s16 SsUtGetVVol(s16 vc, s16 *voll, s16 *volr) {
    (void) vc;
    *voll = 0;
    *volr = 0;
    return 0;
}

s16 SsUtSetVVol(s16 vc, s16 voll, s16 volr) {
    (void) vc;
    (void) voll;
    (void) volr;
    return 0;
}

s16 SsUtGetDetVVol(s16 vc, s16 *detvoll, s16 *detvolr) {
    (void) vc;
    *detvoll = 0;
    *detvolr = 0;
    return 0;
}

s16 SsUtSetDetVVol(s16 vc, s16 detvoll, s16 detvolr) {
    (void) vc;
    (void) detvoll;
    (void) detvolr;
    return 0;
}

/* no voice keyed on: none of the 24 bits */
s32 SsVoKeyOn(s32 vab_pro, s32 pitch, u16 voll, u16 volr) {
    (void) vab_pro;
    (void) pitch;
    (void) voll;
    (void) volr;
    PORT_STUB();
    return 0;
}

s32 SsVoKeyOff(s32 vab_pro, s32 pitch) {
    (void) vab_pro;
    (void) pitch;
    return 0;
}

void SpuInit(void) {
    PORT_STUB();
}

void SpuQuit(void) {
}

void SpuSetNoiseVoice(s32 on_off, u32 voice_bit) {
    (void) on_off;
    (void) voice_bit;
}

u32 SpuMalloc(s32 size) {
    (void) size;
    PORT_STUB();
    return 0x1010;
}

void SpuFree(u32 addr) {
    (void) addr;
}

s32 SpuInitMalloc(s32 num, char *top) {
    (void) top;
    return num;
}

u32 SpuSetTransferStartAddr(u32 addr) {
    return addr;
}

s32 SpuSetTransferMode(s32 mode) {
    return mode;
}

s32 SpuIsTransferCompleted(s32 flag) {
    (void) flag;
    return 1;
}
