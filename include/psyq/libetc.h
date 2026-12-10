/* Psy-Q's LIBETC (vertical sync, callbacks, the standard pad driver), as
   the game uses it: our own declarations, from the documented interface. */
#ifndef PSYQ_LIBETC_H
#define PSYQ_LIBETC_H

#include "common.h"

#define MODE_NTSC 0
#define MODE_PAL  1

s32 VSync(s32 mode);
s32 VSyncCallback(void (*func)(void));
s32 VSyncCallbacks(s32 ch, void (*func)(void));
s32 ResetCallback(void);
s32 StopCallback(void);
s32 RestartCallback(void);
s32 CheckCallback(void);
void *InterruptCallback(s32 irq, void (*func)(void));
void *DMACallback(s32 dma, void (*func)(void));
s32 GetIntrMask(void);
s32 SetIntrMask(s32 mask);
void PadInit(s32 mode);
u32 PadRead(s32 id);
void PadStop(void);

#endif /* PSYQ_LIBETC_H */
