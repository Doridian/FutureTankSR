/* 48EB4: the movie player: a .STR file streamed from the CD (StSetRing,
   CdRead2) and decoded by the MDEC (DecDCTvlc, DecDCTin, DecDCTout) into
   the frame buffer, a slice at a time (LoadImage), with the screen's two
   buffers of D_80102EE4.  func_80058ECC plays one of seven movies. */
#ifndef OBJ_48EB4_H
#define OBJ_48EB4_H

#include "common.h"
#include "psyq/libcd.h"
#include "psyq/libgpu.h"

/* The decoder's state: as Sony's movie sample's DECENV (two VLC buffers,
   the image buffer, the two rectangles decoded into, the slice), with
   halfwords for the indices and the flag. */
typedef struct UnkStruct_801F8C5C {
    /* 0x00 */ u32 *unk0[2]; /* the run-level buffers, one decoded while the other is read */
    /* 0x08 */ s16 unk8;     /* which of unk0 DecDCTvlc writes */
    /* 0x0C */ u32 *unkC;    /* the decoded slice's pixels */
    /* 0x10 */ RECT unk10[2]; /* the frame's place in each screen buffer */
    /* 0x20 */ RECT unk20;   /* the slice LoadImage sends: a column 16 pixels wide */
    /* 0x28 */ s16 unk28;    /* which of unk10 is decoded into */
    /* 0x2A */ s16 unk2A;    /* set when the whole frame is decoded */
} UnkStruct_801F8C5C;
SIZE_CHECK(UnkStruct_801F8C5C, 0x2C);

/* The player's state, 48EB4's .bss. */
typedef struct UnkStruct_801F8C28 {
    /* 0x00 */ s32 unk0;        /* the movie's frames: done at the last */
    /* 0x04 */ s16 unk4;
    /* 0x06 */ s16 unk6;        /* non-zero: func_80058800 restarts the stream at the end */
    /* 0x08 */ s16 unk8;        /* set when the movie is done */
    /* 0x0A */ s16 unkA;
    /* 0x0C */ u16 unkC;        /* given back to the screen buffers' disp.w at the end */
    /* 0x0E */ u16 unkE;
    /* 0x10 */ CdlLOC unk10;    /* where the stream starts reading (unk14.pos) */
    /* 0x14 */ CdlFILE unk14;   /* the .STR file */
    /* 0x2C */ u8 unk2C[8];     /* CdControlB's parameter */
    /* 0x34 */ UnkStruct_801F8C5C unk34;
    /* 0x60 */ s32 unk60;       /* the frame's width, from the sector headers */
    /* 0x64 */ s32 unk64;       /* the frame's height */
    /* 0x68 */ u32 *unk68;      /* the run-level buffers, image buffer and ring, carved from D_801F8904 */
    /* 0x6C */ u32 *unk6C;
    /* 0x70 */ u32 *unk70;
    /* 0x74 */ u32 *unk74;
    /* 0x78 */ u8 unk78[8];
} UnkStruct_801F8C28;
SIZE_CHECK(UnkStruct_801F8C28, 0x80);

/* A streamed sector's header, as StGetNext gives it. */
typedef struct UnkStruct_80058BC0 {
    /* 0x00 */ u16 unk0;
    /* 0x02 */ u16 unk2;
    /* 0x04 */ u16 unk4;
    /* 0x06 */ u16 unk6;
    /* 0x08 */ u32 unk8;  /* the frame's number */
    /* 0x0C */ u32 unkC;
    /* 0x10 */ u16 unk10; /* the frame's width */
    /* 0x12 */ u16 unk12; /* the frame's height */
} UnkStruct_80058BC0;
SIZE_CHECK(UnkStruct_80058BC0, 0x14);

/* The screen's two buffers (.data, the 3370 piece; used by other objects
   too, probably the game's own drawing): what to draw with, what to show,
   and an ordering table. */
typedef struct UnkStruct_80102EE4 {
    /* 0x00 */ DRAWENV unk0;
    /* 0x5C */ DISPENV unk5C;
    /* 0x70 */ u8 unk70[0x10];
    /* 0x80 */ u32 unk80[4];
} UnkStruct_80102EE4;
SIZE_CHECK(UnkStruct_80102EE4, 0x90);

extern UnkStruct_80102EE4 D_80102EE4[2];

/* the seven movies' file names and frame counts (.data, the 3370 piece) */
extern char *D_80102EAC[7];
extern s32 D_80102EC8[7];
/* the file name being played (.data, the 3370 piece) */
extern char D_80103004[];

/* The pad's state (.data, the 3370 piece): read by func_80017EEC. */
typedef struct UnkStruct_8008E6AC {
    /* 0x0 */ u32 unk0; /* buttons held: 0x40 skips the movie */
} UnkStruct_8008E6AC;
SIZE_CHECK(UnkStruct_8008E6AC, 0x4);
extern UnkStruct_8008E6AC D_8008E6AC;
/* a sound (.data), played by func_8005A1CC when the movie is skipped */
extern struct UnkStruct_8008EBD0 D_8008EBD0;

/* Other objects' functions (not C yet). */
void func_80017EEC(UnkStruct_8008E6AC *pad);           /* 3370: reads the pad */
s32 func_80018F6C(UnkStruct_8008E6AC *pad, s32 arg1);  /* 8E34: a button pressed */
void func_8005A1CC(struct UnkStruct_8008EBD0 *sound, s32 arg1, s32 arg2, s32 arg3); /* 49BA0 */

s32 func_800586B4(char *name, s32 frames, s16 arg2, s16 arg3);
void func_80058784(void);
void func_80058800(void);
void func_800588EC(s16 x, s16 y, s16 arg2, s16 arg3);
void func_800589AC(void (*callback)(void));
void func_80058A10(void);
s32 func_80058B14(void);
u32 *func_80058BC0(void);
void func_80058CB0(void);
void func_80058D58(void);
void func_80058DA4(void);
void func_80058E04(void);
void func_80058ECC(s32 movie);
void func_80059160(void);
void func_800591E0(void);
void func_80059398(void);

#endif /* OBJ_48EB4_H */
