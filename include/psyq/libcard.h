/* Psy-Q's memory card library (LIBCARD), as the game uses it: our own
   declarations, from the documented interface. */
#ifndef PSYQ_LIBCARD_H
#define PSYQ_LIBCARD_H

#include "common.h"

void InitCARD(s32 val);
s32 StartCARD(void);
s32 StopCARD(void);
void _bu_init(void);
s32 _card_info(s32 chan);
s32 _card_load(s32 chan);
s32 _card_write(s32 chan, s32 block, u8 *buf);
s32 _card_read(s32 chan, s32 block, u8 *buf);
s32 _card_clear(s32 chan);
void _new_card(void);
s32 _card_status(s32 drv);
s32 _card_format(s32 chan);

#endif /* PSYQ_LIBCARD_H */
