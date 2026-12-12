/* 53738: a timing meter.  Six slots time spans in horizontal syncs (root
   counter 1), keep the last span and the longest, and draw them as bars. */
#ifndef OBJ_53738_H
#define OBJ_53738_H

#include "common.h"

/* in slot order (80062F38..80063344) */
s32 func_80062F38(s32 slot);      /* the last span */
s32 func_80062F50(s32 slot);      /* the longest span */
void func_80062F68(void);         /* sets the bars' primitives up */
void func_80063150(void);         /* starts root counter 1, then func_80062F68 */
void func_800631A0(OT_TAG *ot);      /* adds the bars to an ordering table entry */
void func_800632F8(s32 slot);     /* a span starts */
void func_80063344(s32 slot);     /* a span ends */

#endif /* OBJ_53738_H */
