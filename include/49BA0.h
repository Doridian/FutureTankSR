/* 49BA0: the sound and CD audio manager, and the on-screen messages' slots.
   One instance, D_8008EBD0 (in .data, the 3370 piece: not C yet), which
   every caller passes as the first argument:
   - sound effects: a VAB opened from the CD (func_800596F4: name + ".VH;1"
     and ".VB;1", D_801F8950/D_801F8958), keyed on with SsVoKeyOn; looping
     ones in D_801DE73C (keyed on once, their volume eased towards a
     target each frame by func_80059A14), one-shots in D_801DE8CC;
   - a sequence (SsSeqPlay) per slot of unk1C;
   - CD-DA tracks (CdGetToc, CdlPlay) and the XA file "\STEEL\XA\LEVELS.XA;1";
   - four message slots per player (unk34/unk54/unk74), whose text is
     D_801DEA58's, with a number after it when one is given. */
#ifndef OBJ_49BA0_H
#define OBJ_49BA0_H

#include "common.h"
#include "psyq/libcd.h"

/* the manager (D_8008EBD0) */
typedef struct UnkStruct_8008EBD0 {
    /* 0x000 */ u8 unk0;           /* 1 once the VAB is loaded (func_800596F4) */
    /* 0x001 */ u8 unk1;           /* 1 once the VAB is open and transferred */
    /* 0x002 */ s16 unk2;          /* the sound effects' volume (0x40 at first) */
    /* 0x004 */ s16 unk4;          /* the sequences' volume (SsSeqSetVol) */
    /* 0x006 */ s16 unk6;          /* the CD's volume (SsSetSerialVol) */
    /* 0x008 */ u32 *unk8;         /* the VAB's header (SsVabOpenHead) */
    /* 0x00C */ s16 unkC;          /* the VAB's id */
    /* 0x00E */ s16 unkE;
    /* 0x010 */ s16 unk10;         /* how often the track was restarted (func_80059A14, up to 5) */
    /* 0x012 */ s16 unk12;         /* non-zero: func_80059A14 only polls CdReady */
    /* 0x014 */ s32 unk14;         /* LEVELS.XA's first sector (func_8005A39C), 0 if not found */
    /* 0x018 */ s32 unk18;         /* LEVELS.XA's end sector */
    /* 0x01C */ s16 unk1C[2];      /* each slot's sequence (func_80059C6C) */
    /* 0x020 */ s32 unk20[2];
    /* 0x028 */ s16 unk28;         /* the sequence playing, -1 for none */
    /* 0x02A */ s16 unk2A;
    /* 0x02C */ s32 unk2C[2];      /* per player (D_801F857C): the last func_8005A500's argument */
    /* 0x034 */ s32 unk34[4][2];   /* per message slot and player: the message (D_801DEA58's index) */
    /* 0x054 */ s32 unk54[4][2];   /* the number shown after it, -1 for none */
    /* 0x074 */ u32 unk74[4][2];   /* until when it shows (D_801F8538's time) */
    /* 0x094 */ char unk94[0x28];  /* func_8005A740's text */
    /* 0x0BC */ s16 unkBC;         /* the disc's tracks (CdGetToc) */
    /* 0x0BE */ s16 unkBE;         /* the track playing, -1 for none */
    /* 0x0C0 */ s16 unkC0;         /* added to the track numbers asked for */
    /* 0x0C2 */ s16 unkC2;
    /* 0x0C4 */ CdlLOC unkC4[100]; /* the tracks' positions (CdGetToc) */
    /* 0x254 */ s32 unk254;        /* 1 while the track is paused (func_80059EB4) */
    /* 0x258 */ u32 unk258;        /* when func_80059A14 checks the track next (D_801F853C's time) */
} UnkStruct_8008EBD0;
SIZE_CHECK(UnkStruct_8008EBD0, 0x25C);

/* a looping sound effect (D_801DE73C, ended by unk0 == 0x29) */
typedef struct UnkStruct_801DE73C {
    /* 0x00 */ s32 unk0;  /* the program in the VAB */
    /* 0x04 */ s16 unk4;  /* the note */
    /* 0x06 */ s16 unk6;  /* the volume func_8005A280's scale is applied to */
    /* 0x08 */ s16 unk8;  /* the voice it plays on, -1 for none */
    /* 0x0A */ s16 unkA;  /* the volume it eases to */
    /* 0x0C */ s16 unkC;  /* the volume now */
    /* 0x0E */ s16 unkE;  /* how fast it rises */
    /* 0x10 */ s16 unk10; /* how fast it falls */
    /* 0x12 */ s16 unk12;
} UnkStruct_801DE73C;
SIZE_CHECK(UnkStruct_801DE73C, 0x14);

/* a one-shot sound effect (D_801DE8CC) */
typedef struct UnkStruct_801DE8CC {
    /* 0x0 */ s16 unk0; /* the program in the VAB */
    /* 0x2 */ s16 unk2;
    /* 0x4 */ s16 unk4; /* the note */
    /* 0x6 */ s16 unk6; /* the volume, of 0x100 */
    /* 0x8 */ u32 unk8; /* not again before this time (func_8005A14C, D_801F8538's) */
} UnkStruct_801DE8CC;
SIZE_CHECK(UnkStruct_801DE8CC, 0xC);

/* an XA channel (D_801DEC44): which of D_801DEC30's offsets, which channel */
typedef struct UnkStruct_801DEC44 {
    /* 0x0 */ u8 unk0;
    /* 0x1 */ u8 unk1;
} UnkStruct_801DEC44;
SIZE_CHECK(UnkStruct_801DEC44, 0x2);

/* a stream of words read by func_800593A0 */
typedef struct UnkStruct_800593A0 {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u8 *unk4; /* the next word */
} UnkStruct_800593A0;
SIZE_CHECK(UnkStruct_800593A0, 0x8);

/* The pad (game/pad.h), as this file's original saw it: a type GCC can't
   size, so it isn't taken for small data (func_8005A458 keeps its address
   in a register). */
struct UnkStruct_8008E6AC;
extern struct UnkStruct_8008E6AC D_8008E6AC;
void func_80017EEC(struct UnkStruct_8008E6AC *pad);
s32 func_80018F6C(struct UnkStruct_8008E6AC *pad, s32 button);

/* The data, all in .data and .sdata of the 3370 piece (not C yet). */
extern UnkStruct_8008EBD0 D_8008EBD0;
extern UnkStruct_801DE73C D_801DE73C[];
extern UnkStruct_801DE8CC D_801DE8CC[];
extern char *D_801DEA58[];  /* the messages ("Shield Failure", ...) */
extern s32 D_801DEC30[];    /* offsets into LEVELS.XA, in sectors */
extern UnkStruct_801DEC44 D_801DEC44[];
extern u32 D_801F8538;      /* a frame counter: the messages' and the one-shots' time */
extern u32 D_801F853C;      /* a frame counter: the CD track's time */
extern s32 D_801F857C;      /* the player whose messages are shown */
extern char D_801F8950[];   /* ".VH;1" */
extern char D_801F8958[];   /* ".VB;1" */

/* What other objects define that 49BA0 calls (not C yet). */
void func_80056278(void);
void func_800562FC(void);
void func_80056360(s32 sector, s32 arg1, s32 channel, s32 arg3);
s32 func_800564C8(void);
s32 func_800564E0(CdlFILE *file);
void func_80071CC8(void); /* LIBSND's SsInit or SsInitHot: the same code */
void func_80072BB4(void); /* one of several library functions with this code */

void func_800593A0(UnkStruct_800593A0 *stream, void **dst);
void func_8005947C(UnkStruct_8008EBD0 *snd);
void func_80059588(UnkStruct_8008EBD0 *snd);
void func_800596F4(UnkStruct_8008EBD0 *snd, char *name);
void func_80059970(UnkStruct_8008EBD0 *snd);
void func_800599B0(UnkStruct_8008EBD0 *snd);
void func_800599F0(UnkStruct_8008EBD0 *snd);
void func_80059A14(UnkStruct_8008EBD0 *snd);
void func_80059C6C(UnkStruct_8008EBD0 *snd, s32 slot);
void func_80059CFC(UnkStruct_8008EBD0 *snd);
void func_80059D40(UnkStruct_8008EBD0 *snd, s32 track, s32 reset, s32 wait);
void func_80059E24(UnkStruct_8008EBD0 *snd);
void func_80059EB4(UnkStruct_8008EBD0 *snd);
void func_80059EFC(UnkStruct_8008EBD0 *snd);
void func_80059F64(UnkStruct_8008EBD0 *snd);
void func_80059FE8(UnkStruct_8008EBD0 *snd, s16 prog);
void func_8005A01C(UnkStruct_8008EBD0 *snd, s16 prog, s16 note);
void func_8005A054(UnkStruct_8008EBD0 *snd, s16 prog, s16 note, s16 vol);
void func_8005A08C(UnkStruct_8008EBD0 *snd, s16 prog, s16 note, s16 voll, s16 volr);
void func_8005A108(UnkStruct_8008EBD0 *snd, s16 prog, s16 note);
void func_8005A14C(UnkStruct_8008EBD0 *snd, s32 sfx, s32 delay);
void func_8005A1CC(UnkStruct_8008EBD0 *snd, s32 sfx, s32 arg2, s32 arg3);
void func_8005A230(UnkStruct_8008EBD0 *snd, s32 sfx);
void func_8005A280(UnkStruct_8008EBD0 *snd, s32 sfx, s16 vol);
void func_8005A39C(UnkStruct_8008EBD0 *snd);
void func_8005A408(UnkStruct_8008EBD0 *snd);
void func_8005A438(UnkStruct_8008EBD0 *snd);
void func_8005A458(UnkStruct_8008EBD0 *snd, s32 skippable, s32 time);
void func_8005A500(UnkStruct_8008EBD0 *snd, s32 channel, s32 arg2);
void func_8005A57C(UnkStruct_8008EBD0 *snd);
void func_8005A5E0(UnkStruct_8008EBD0 *snd, s32 msg, s32 player, s32 slot, s32 number);
void func_8005A644(UnkStruct_8008EBD0 *snd, s32 msg, s32 player, s32 slot);
void func_8005A688(UnkStruct_8008EBD0 *snd, s32 msg, s32 player, s32 slot);
s32 func_8005A6C8(UnkStruct_8008EBD0 *snd, s32 slot);
char *func_8005A740(UnkStruct_8008EBD0 *snd, s32 slot, s32 number);
char *func_8005A8AC(UnkStruct_8008EBD0 *snd, s32 slot);

#endif /* OBJ_49BA0_H */
