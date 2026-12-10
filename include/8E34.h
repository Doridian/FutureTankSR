/* 8E34: the pads as the menus read them (a direction held or pressed, a
   button pressed), and the menus: lists of items (UnkStruct_8001AED4),
   each a number or one of some strings, drawn with game/text.h's text. */
#ifndef OBJ_8E34_H
#define OBJ_8E34_H

#include "common.h"
#include "game/pad.h"

/* pad i's direction held: up, down, left, right */
s32 func_80018634(UnkStruct_8008E6AC *pads, s32 i);
s32 func_80018710(UnkStruct_8008E6AC *pads, s32 i);
s32 func_800187F0(UnkStruct_8008E6AC *pads, s32 i);
s32 func_800188CC(UnkStruct_8008E6AC *pads, s32 i);
/* pad i's direction pressed (since the last call): up, down, left, right */
s32 func_800189AC(UnkStruct_8008E6AC *pads, s32 i);
s32 func_80018B1C(UnkStruct_8008E6AC *pads, s32 i);
s32 func_80018C8C(UnkStruct_8008E6AC *pads, s32 i);
s32 func_80018DFC(UnkStruct_8008E6AC *pads, s32 i);
/* func_80018F6C (cross or start pressed): game/pad.h */
/* triangle pressed */
s32 func_8001906C(UnkStruct_8008E6AC *pads, s32 i);

#endif /* OBJ_8E34_H */
