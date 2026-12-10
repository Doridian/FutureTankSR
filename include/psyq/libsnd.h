/* Psy-Q's sound libraries (LIBSND, and the LIBSPU functions the game calls
   directly), as the game uses them: our own declarations, from the
   documented interface. */
#ifndef PSYQ_LIBSND_H
#define PSYQ_LIBSND_H

#include "common.h"

void SsInit(void);
void SsStart(void);
void SsStart2(void);
void SsSetTableSize(char *table, s16 s_max, s16 t_max);
void SsSetTickMode(s32 tick_mode);
void SsSeqCalledTbyT(void);
s16 SsVabOpenHead(u8 *addr, s16 vabid);
s16 SsVabOpenHeadSticky(u8 *addr, s16 vabid, u32 sbaddr);
s16 SsVabTransBody(u8 *addr, s16 vabid);
s16 SsVabTransCompleted(s16 immediate_flag);
void SsVabClose(s16 vabid);
void SsSetMVol(s16 voll, s16 volr);
void SsSetSerialAttr(char s_num, char attr, char mode);
void SsSetSerialVol(char s_num, s16 voll, s16 volr);
void SsSeqPlay(s16 seq_access_num, char play_mode, s16 l_count);
void SsSeqStop(s16 seq_access_num);
void SsSeqSetVol(s16 seq_access_num, s16 voll, s16 volr);
void SsSeqGetVol(s16 access_num, s16 seq_num, s16 *voll, s16 *volr);
void SsSepPlay(s16 sep_access_num, s16 seq_num, char play_mode, s16 l_count);
void SsSepStop(s16 sep_access_num, s16 seq_num);
void SsSepSetVol(s16 sep_access_num, s16 seq_num, s16 voll, s16 volr);
s16 SsUtKeyOnV(s16 voice, s16 vabId, s16 prog, s16 tone, s16 note, s16 fine, s16 voll, s16 volr);
s16 SsUtKeyOffV(s16 voice);
void SsUtAllKeyOff(s16 mode);
s16 SsUtGetVVol(s16 vc, s16 *voll, s16 *volr);
s16 SsUtSetVVol(s16 vc, s16 voll, s16 volr);
s16 SsUtGetDetVVol(s16 vc, s16 *detvoll, s16 *detvolr);
s16 SsUtSetDetVVol(s16 vc, s16 detvoll, s16 detvolr);

void SpuInit(void);
void SpuQuit(void);
void SpuSetNoiseVoice(s32 on_off, u32 voice_bit);
u32 SpuMalloc(s32 size);
void SpuFree(u32 addr);
s32 SpuInitMalloc(s32 num, char *top);
u32 SpuSetTransferStartAddr(u32 addr);
s32 SpuSetTransferMode(s32 mode);
s32 SpuIsTransferCompleted(s32 flag);

/* the voice functions: vab_pro is (VAB id << 8) | program, pitch is
   (note << 8) | fine; SsVoKeyOn returns the voices it keyed on, a bit each */
s32 SsVoKeyOn(s32 vab_pro, s32 pitch, u16 voll, u16 volr);
s32 SsVoKeyOff(s32 vab_pro, s32 pitch);

#endif /* PSYQ_LIBSND_H */
