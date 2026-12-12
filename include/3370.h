/* What 3370 (us 0x80012B70-0x80018634, the game's first object) defines
   that other objects use, and the structs it shows best, by address
   (docs/DECOMPILING.md, "Headers").  3370 starts and stops the machine
   (func_8001420C, func_80014254, func_8001428C), keeps the frame count,
   shows the CD-wait blinker (func_80014398, func_800144E8), reads the
   memory card (func_80017300 on) and the pads (func_80017C34 on). */
#ifndef OBJ_3370_H
#define OBJ_3370_H

#include "common.h"
#include "game/globals.h"
#include "game/pad.h"
#include "game/stack.h"
#include "psyq/libapi.h"
#include "game/camera.h"
#include "1CCE8.h"

/* the words of game/stack.h's second stack (D_80085C50; main sets it up) */
extern s32 D_80085448[0x200];

/* indexed by D_801F8580 (34B68's func_80053FF4: non-zero, with two
   players, shows only the first message) */
extern s32 D_80085CA0[];

/* A level being played (D_8008527C, in 3370's .data; func_80012D50 sets it
   up, func_800130C8 runs it): the players' cameras, the view and their
   controls. */
typedef struct UnkStruct_8008527C {
    /* 0x000 */ UnkStruct_80043310 unk0[2];   /* the players' cameras */
    /* 0x088 */ UnkStruct_8002C4E8 unk88;     /* the view (func_8002C4E8) */
    /* 0x0B4 */ UnkStruct_8002D324 unkB4[2];  /* the players' controls */
    /* 0x174 */ s32 unk174;
    /* 0x178 */ s32 unk178;
    /* 0x17C */ s32 unk17C;
    /* 0x180 */ s32 unk180;  /* (D_801F8544 when unk17C is set) */
} UnkStruct_8008527C;
SIZE_CHECK(UnkStruct_8008527C, 0x184);

extern UnkStruct_8008527C D_8008527C;

void func_80012B70(void);
/* reads \STEEL\L0\CF_DVLC.BIN into D_801E7D08 (48A24): non-zero when it did */
s32 func_80012BE8(void);
void func_80012C20(void);
void func_80012C48(s32 movie);
void func_80012D48(s32 *arg0);
void func_80012D50(UnkStruct_8008527C *game);
void func_800130C8(UnkStruct_8008527C *game);
void func_800141C8(void);
void func_800141DC(void);
void func_8001420C(void);
void func_80014254(void);
/* sets up the pads, the memory card's files, the heap, the word stack and
   the VSync callback */
void func_8001428C(void);
void func_80014360(void);
/* shows the CD-wait squares */
void func_80014398(void);
/* polled while a CD read is waiting (48A24): non-zero gives up on it */
s32 func_800144E8(void);
void func_800145CC(void);
/* loads a TIM file into both display buffers: 1 when it did */
s32 func_80014688(char *name);
void func_8001482C(s32 level);
void func_80014A0C(void);
s32 func_80014C30(s32 player);
s32 func_80014E70(s32 player);
s32 func_800150BC(s32 player);
s32 func_8001524C(s32 level, s32 show);
s32 func_80016ED0(void);
s32 func_800170CC(void);
void func_80017204(void);
s32 func_800172F4(void);
s32 func_80017300(void);
/* the memory card's free blocks (of 15), or -1 without a card */
s32 func_80017500(void);
/* deletes a memory card file ("bu00:" + name) */
void func_800175A8(char *name);
/* lists the card's files (name: a pattern after "bu00:", or NULL) into
   dirs, 15 at most: how many, or -1 without a card */
s32 func_800175F0(struct DIRENTRY *dirs, char *name);
s32 func_800176E4(void);
s32 func_80017720(void);
s32 func_800177A0(void);
void func_80017850(void);
s32 func_800178A8(void);
void func_8001791C(void);
void func_80017964(void);
/* reads a memory card file ("bu00:" + name): 1 when it did, -1 when not */
s8 func_800179AC(char *name, void *buf, s32 size);
/* an ASCII character's Shift-JIS code, or 0 */
s32 func_80017A8C(u8 c);
/* a Shift-JIS code's ASCII character, or ' ' */
u8 func_80017B98(u32 code);
s32 main(void);
void func_80017C34(UnkStruct_80018284 *pad);
void func_80017C84(UnkStruct_8008E6AC *pads);
/* the pad's kind: 0 digital, 1 and 2 analog, 3 none */
s32 func_80017D0C(UnkStruct_8008E6AC *pads, s32 i);
/* pad i has something new: a button pressed, or a stick pushed */
s32 func_80017D6C(UnkStruct_8008E6AC *pads, s32 i);
void func_800181AC(UnkStruct_8008E6AC *pads);
/* Looks the last buttons pressed up in a list of sequences (each its
   buttons, 0 and what it gives; a 0 ends the list): what it gives, or -1. */
s32 func_800181CC(UnkStruct_8008E6AC *pads, s32 *seq);
/* a byte of pad i's buffer */
s32 func_80018284(UnkStruct_8008E6AC *pads, s32 i, s32 byte);
/* an analog axis (a byte of the pad's buffer), -0x1000..0x1000 */
s32 func_800182AC(UnkStruct_8008E6AC *pads, s32 i, s32 byte);
/* pad i's analog calibration (func_80014E70's steps): bytes 6 and 7 (one
   stick) then 4 and 5 (the other), each's low end, low dead zone, high
   end, high dead zone from the stick as it is */
void func_800183C0(UnkStruct_8008E6AC *pads, s32 i);
void func_800183EC(UnkStruct_8008E6AC *pads, s32 i);
void func_80018420(UnkStruct_8008E6AC *pads, s32 i);
void func_8001844C(UnkStruct_8008E6AC *pads, s32 i);
void func_80018480(UnkStruct_8008E6AC *pads, s32 i);
void func_800184AC(UnkStruct_8008E6AC *pads, s32 i);
void func_800184E0(UnkStruct_8008E6AC *pads, s32 i);
void func_8001850C(UnkStruct_8008E6AC *pads, s32 i);
/* resets pad i's calibration */
void func_80018540(UnkStruct_8008E6AC *pads, s32 i);
/* checks pad i's calibration, resetting an axis too narrow to use */
void func_80018590(UnkStruct_8008E6AC *pads, s32 i);

#endif /* OBJ_3370_H */
