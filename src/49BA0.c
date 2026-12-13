/* 49BA0: the sound and CD audio manager, and the messages (include/49BA0.h). */
#include "common.h"
#include "psyq/libcd.h"
#include "psyq/libc.h"
#include "psyq/libetc.h"
#include "psyq/libsnd.h"
#include "game/heap.h"
#include "48A24.h"
#include "49BA0.h"

/* the VAB's base name (func_80059970) and two sequences' files (no code
   refers to them) */
char *D_801F890C = "\\STEEL\\VAB\\BATT";
char *D_801F8910 = "\\STEEL\\VAB\\MISSION.SEQ;1";
char *D_801F8914 = "\\STEEL\\VAB\\PRESSON.SEQ;1";

/* The strings the tables point at, named: our GCC 2.7.2 emits an
   initializer's literals last to first, the original's first to last
   (docs/DECOMPILING.md, "Pitfalls").  Those of 8 bytes or less are .sdata. */
static const char D_80011628[] = "Shield Failure";
static const char D_80011638[] = "Shield Restored";
static const char D_80011648[] = "Shields at Max";
static const char D_80011658[] = "Weapon Bay Full";
static const char D_80011668[] = "Missile Bay Full";
static const char D_8001167C[] = "Cannot load weapon";
static const char D_80011690[] = "Mine Field Detected";
static const char D_800116A4[] = "Game Over";
static const char D_800116B0[] = "Phoenix Missiles";
static const char D_800116C4[] = "Guided Missiles";
static const char D_800116D4[] = "Ion Cannon";
static const char D_800116E0[] = "Plasma Cannon";
static const char D_800116F0[] = "Cannon Shells";
static const char D_80011700[] = "Mark 1 Laser";
static const char D_80011710[] = "Mark 2 Laser";
static const char D_80011720[] = "Chain Gun";
static const char D_8001172C[] = "Cannon : ";
static const char D_80011738[] = "Phoenix Missiles : ";
static const char D_8001174C[] = "Guided Missiles : ";
static const char D_80011760[] = "Special : ";
static const char D_8001176C[] = "Mines : ";
static const char D_80011778[] = "Objective Targeted";
static const char D_8001178C[] = "Objective Destroyed";
static const char D_800117A0[] = "Objectives Remain";
static const char D_800117B4[] = "Follow Red Arrow";
static const char D_800117C8[] = "Follow White Arrow";
static const char D_800117DC[] = "Winner/Score:";
static const char D_800117EC[] = "Convoy not destroyed in time";
static const char D_8001180C[] = "Level Complete";
static const char D_8001181C[] = "Loser/Score:";
static const char D_8001182C[] = "Venom Acquired";
static const char D_8001183C[] = "Viper Acquired";
static const char D_8001184C[] = "Cobra Acquired";
static const char D_8001185C[] = "Rattler Acquired";
static const char D_80011870[] = "Fang Acquired";
static const char D_80011880[] = "Death Adder Acquired";
static const char D_80011898[] = "Python Acquired";
static const char D_800118A8[] = "Desert King Acquired";
static const char D_800118C0[] = "No Controller";
static const char D_800118D0[] = "BFXLevel0";
static const char D_800118DC[] = "BFXLevel1";
static const char D_800118E8[] = "BFXLevel2";
static const char D_800118F4[] = "BFXLevel3";
static const char D_80011900[] = "BFXLevel4";
static const char D_8001190C[] = "BFXLevel5";
static const char D_80011918[] = "BFXLevel6";
static const char D_80011924[] = "BFXLevel7";
static const char D_80011930[] = "BFXLevel8";
static const char D_8001193C[] = "BFXLevel9";
static const char D_80011948[] = "BFXLevel10";
static const char D_80011954[] = "BFXLevel11";
static const char D_80011960[] = "BFXLevel12";
static const char D_8001196C[] = "BFSMachineGun";
static const char D_8001197C[] = "BFSLaser1";
static const char D_80011988[] = "BFSLaser2";
static const char D_80011994[] = "BFSLaser3";
static const char D_800119A0[] = "BFSMissile";
static const char D_800119AC[] = "BFSHelicopter";
static const char D_800119BC[] = "BFSTankStart";
static const char D_800119CC[] = "BFSTankForward";
static const char D_800119DC[] = "BFSTankIdle";
static const char D_800119E8[] = "BFSTankBackward";
static const char D_800119F8[] = "BFSTankTurn";
static const char D_80011A04[] = "BFSHoverForward";
static const char D_80011A14[] = "BFSHoverIdle";
static const char D_80011A24[] = "BFSHoverBackward";
static const char D_80011A38[] = "BFSHoverTurn";
static const char D_80011A48[] = "BFSHoverSlide";
static const char D_80011A58[] = "BFSRiver";
static const char D_80011A64[] = "BFSBoulder";
static const char D_80011A70[] = "BFSPlasma";
static const char D_80011A7C[] = "BFSCannon";
static const char D_80011A88[] = "BFSGunShot";
static const char D_80011A94[] = "BFSNoWeapon";
static const char D_80011AA0[] = "BFSMineRelease";
static const char D_80011AB0[] = "BFSMineLanding";
static const char D_80011AC0[] = "BFSExplosion";
static const char D_80011AD0[] = "BFSBlastTank";
static const char D_80011AE0[] = "BFSSoldierScream";
static const char D_80011AF4[] = "BFSSoldierScream2";
static const char D_80011B08[] = "BFSSoldierScreamWoman";
static const char D_80011B20[] = "BFSHumanSquish";
static const char D_80011B30[] = "BFSHitWall";
static const char D_80011B3C[] = "BFSHitTank";
static const char D_80011B48[] = "BFSHitTree";
static const char D_80011B54[] = "BFSHitTree2";
static const char D_80011B60[] = "BFSHitChainLink";
static const char D_80011B70[] = "BFSHitWood";
static const char D_80011B7C[] = "BFSHitBush";
static const char D_80011B88[] = "BFSHitPole";
static const char D_80011B94[] = "BFSHitFence";
static const char D_80011BA0[] = "BFSCrushCar";
static const char D_80011BAC[] = "BFSSplash";
static const char D_80011BB8[] = "BFSMenuEnter";
static const char D_80011BC8[] = "BFSMenuSelect";
static const char D_80011BD8[] = "BFSMenuUpDown";
static const char D_80011BE8[] = "BFSMenuLeftRight";
static const char D_80011BFC[] = "BFSMenuWrongKey";
static const char D_80011C0C[] = "BFSPowerup";
static const char D_801F8918[] = "Special";
static const char D_801F8920[] = "Mines";
static const char D_801F8928[] = "Sinking";
static const char D_801F8930[] = "Demo";
static const char D_801F8938[] = "BFSJet";
static const char D_801F8940[] = "BFSIon";
static const char D_801F8948[] = "BFSAir";

/* the looping sound effects, ended by unk0 == 0x29 */
UnkStruct_801DE73C D_801DE73C[20] = {
    { 5, 0x3C, 0xFF, -1, 0, 0, 0x7F, 0x7F, 0 },
    { 0xC, 0x3C, 0xFF, -1, 0, 0, 0x20, 0x10, 0 },
    { 0xC, 0x50, 0xFF, -1, 0, 0, 0x20, 0x10, 0 },
    { 0x25, 0x3C, 0xFF, -1, 0, 0, 0x20, 0x10, 0 },
    { 0x11, 0x1E, 0xFF, -1, 0, 0, 0x20, 0x20, 0 },
    { 0xD, 0x3C, 0xFF, -1, 0, 0, 0x7F, 1, 0 },
    { 4, 0x3C, 0xFF, -1, 0, 0, 0x7F, 1, 0 },
    { 0x1E, 0x3C, 0xFF, -1, 0, 0, 0x7F, 0x7F, 0 },
    { 8, 0x3C, 0xC0, -1, 0, 0, 0x10, 0x10, 0 },
    { 7, 0x30, 0xC0, -1, 0, 0, 0x10, 0x7F, 0 },
    { 8, 0x3C, 0xC0, -1, 0, 0, 0x10, 0x10, 0 },
    { 8, 0x3C, 0xC0, -1, 0, 0, 0x10, 0x10, 0 },
    { 0x19, 0x3C, 0xC0, -1, 0, 0, 0x10, 0x10, 0 },
    { 0x19, 0x30, 0xC0, -1, 0, 0, 0x10, 0x7F, 0 },
    { 0x19, 0x3C, 0xC0, -1, 0, 0, 0x10, 0x10, 0 },
    { 0x19, 0x3C, 0xC0, -1, 0, 0, 0x10, 0x10, 0 },
    { 0x19, 0x3C, 0xC0, -1, 0, 0, 0x10, 0x10, 0 },
    { 0xE, 0x3C, 0xFF, -1, 0, 0, 0x40, 2, 0 },
    { 0x26, 0x3C, 0xFF, -1, 0, 0, 0x40, 2, 0 },
    { 0x29, 0, 0, -1, 0, 0, 0, 0, 0 },
};

/* the one-shot sound effects, by number (func_8005A14C), ended by unk0 == 0x29 */
UnkStruct_801DE8CC D_801DE8CC[33] = {
    { 0x15, 0, 0x3C, 0xFF, 0 },
    { 0x16, 0, 0x3C, 0xFF, 0 },
    { 2, 0, 0x3C, 0xFF, 0 },
    { 3, 0, 0x3C, 0xFF, 0 },
    { 0x13, 0, 0x3C, 0xFF, 0 },
    { 3, 0, 0x50, 0x80, 0 },
    { 6, 0, 0x3C, 0x80, 0 },
    { 0x17, 0, 0x3C, 0xFF, 0 },
    { 0, 0, 0x3C, 0xFF, 0 },
    { 1, 0, 0x3C, 0xFF, 0 },
    { 0x14, 0, 0x3C, 0xFF, 0 },
    { 0x12, 0, 0x3C, 0xFF, 0 },
    { 0x1F, 0, 0x3C, 0xFF, 0 },
    { 0x20, 0, 0x3C, 0xFF, 0 },
    { 0x27, 0, 0x3C, 0xFF, 0 },
    { 9, 0, 0x3C, 0xFF, 0 },
    { 0x14, 0, 0x3C, 0xFF, 0 },
    { 0x17, 0, 0x3C, 0xFF, 0 },
    { 0x28, 0, 0x3C, 0xFF, 0 },
    { 0x10, 0, 0x3C, 0xFF, 0 },
    { 0xF, 0, 0x3C, 0xFF, 0 },
    { 0x17, 0, 0x3C, 0xFF, 0 },
    { 0x1D, 0, 0x3C, 0xFF, 0 },
    { 0x10, 0, 0x3C, 0xFF, 0 },
    { 0xA, 0, 0x3C, 0xFF, 0 },
    { 0xB, 0, 0x3C, 0xFF, 0 },
    { 0, 0, 0x1E, 0xFF, 0 },
    { 6, 0, 0x4B, 0x80, 0 },
    { 6, 0, 0x3C, 0x80, 0 },
    { 6, 0, 0x44, 0x80, 0 },
    { 3, 0, 0x50, 0x80, 0 },
    { 0x24, 0, 0x3C, 0xFF, 0 },
    { 0x29, 0, 0, 0, 0 },
};

/* the messages, by number (func_8005A740) */
char *D_801DEA58[46] = {
    NULL, (char *) D_80011628, (char *) D_80011638, (char *) D_80011648,
    (char *) D_80011658, (char *) D_80011668, (char *) D_8001167C, (char *) D_80011690,
    (char *) D_800116A4, (char *) D_800116B0, (char *) D_800116C4, (char *) D_800116D4,
    (char *) D_800116E0, (char *) D_800116F0, (char *) D_80011700, (char *) D_80011710,
    (char *) D_801F8918, (char *) D_801F8920, (char *) D_80011720, (char *) D_8001172C,
    (char *) D_80011738, (char *) D_8001174C, (char *) D_80011760, (char *) D_8001176C,
    (char *) D_80011778, (char *) D_8001178C, (char *) D_800117A0, (char *) D_800117B4,
    (char *) D_800117C8, (char *) D_800117DC, (char *) D_801F8928, (char *) D_800117EC,
    (char *) D_8001180C, (char *) D_8001181C, (char *) D_8001180C, (char *) D_8001182C,
    (char *) D_8001183C, (char *) D_8001184C, (char *) D_8001185C, (char *) D_80011870,
    (char *) D_80011880, (char *) D_80011898, (char *) D_800118A8, (char *) D_801F8930,
    (char *) D_800118C0, NULL,
};

/* the sound effects' names, for the debug menu ("Test Sounds", 8E34's
   tables point at these): the level's, the VAB's, more of the VAB's */
char *D_801DEB10[14] = {
    (char *) D_800118D0, (char *) D_800118DC, (char *) D_800118E8, (char *) D_800118F4,
    (char *) D_80011900, (char *) D_8001190C, (char *) D_80011918, (char *) D_80011924,
    (char *) D_80011930, (char *) D_8001193C, (char *) D_80011948, (char *) D_80011954,
    (char *) D_80011960, NULL,
};
char *D_801DEB48[20] = {
    (char *) D_8001196C, (char *) D_8001197C, (char *) D_80011988, (char *) D_80011994,
    (char *) D_800119A0, (char *) D_801F8938, (char *) D_800119AC, (char *) D_800119BC,
    (char *) D_800119CC, (char *) D_800119DC, (char *) D_800119E8, (char *) D_800119F8,
    (char *) D_80011A04, (char *) D_80011A14, (char *) D_80011A24, (char *) D_80011A38,
    (char *) D_80011A48, (char *) D_80011A58, (char *) D_80011A64, NULL,
};
char *D_801DEB98[33] = {
    (char *) D_80011A70, (char *) D_801F8940, (char *) D_80011A7C, (char *) D_80011A88,
    (char *) D_800119A0, (char *) D_80011A94, (char *) D_80011AA0, (char *) D_80011AB0,
    (char *) D_801F8948, (char *) D_80011AC0, (char *) D_80011AD0, (char *) D_80011AE0,
    (char *) D_80011AF4, (char *) D_80011B08, (char *) D_80011B20, (char *) D_80011B30,
    (char *) D_80011B3C, (char *) D_80011B48, (char *) D_80011B54, (char *) D_80011B60,
    (char *) D_80011B70, (char *) D_80011B7C, (char *) D_80011B88, (char *) D_80011B94,
    (char *) D_80011BA0, (char *) D_80011BAC, (char *) D_80011BB8, (char *) D_80011BC8,
    (char *) D_80011BD8, (char *) D_80011BE8, (char *) D_80011BFC, (char *) D_80011C0C,
    NULL,
};

/* offsets into LEVELS.XA, in sectors: D_801DEC1C isn't used, D_801DEC30 is
   (func_8005A500) */
s32 D_801DEC1C[5] = { 0, 0x140, 0x260, 0x4C0, 0x640 };
s32 D_801DEC30[5] = { 0, 0x180, 0x2A0, 0x540, 0x6C0 };

/* the XA channels, by number (func_8005A500) */
UnkStruct_801DEC44 D_801DEC44[76] = {
    { 0, 0 }, { 0, 1 }, { 0, 2 }, { 0, 3 }, { 0, 4 }, { 0, 5 }, { 0, 6 }, { 0, 7 },
    { 0, 8 }, { 0, 9 }, { 0, 0xA }, { 0, 0xB }, { 0, 0xC }, { 0, 0xD }, { 0, 0xE }, { 1, 0 },
    { 1, 1 }, { 1, 2 }, { 1, 3 }, { 1, 4 }, { 1, 5 }, { 1, 6 }, { 1, 7 }, { 1, 8 },
    { 1, 9 }, { 1, 0xA }, { 1, 0xB }, { 1, 0xC }, { 1, 0xD }, { 1, 0xE }, { 2, 0 }, { 2, 1 },
    { 2, 2 }, { 2, 3 }, { 2, 4 }, { 2, 5 }, { 2, 6 }, { 2, 7 }, { 2, 8 }, { 2, 9 },
    { 2, 0xA }, { 2, 0xB }, { 2, 0xC }, { 2, 0xD }, { 2, 0xE }, { 3, 0 }, { 3, 1 }, { 3, 2 },
    { 3, 3 }, { 3, 4 }, { 3, 5 }, { 3, 6 }, { 3, 7 }, { 3, 8 }, { 3, 9 }, { 3, 0xA },
    { 3, 0xB }, { 3, 0xC }, { 3, 0xD }, { 3, 0xE }, { 4, 0 }, { 4, 1 }, { 4, 2 }, { 4, 3 },
    { 4, 4 }, { 4, 5 }, { 4, 6 }, { 4, 7 }, { 4, 8 }, { 4, 9 }, { 4, 0xA }, { 4, 0xB },
    { 4, 0xC }, { 4, 0xD }, { 4, 0xE }, { 0, 0 },
};


/* Copies the next block of a stream (a word with its size, up to 80 bytes,
   then the bytes) into words taken off the heap's bottom. */
void func_800593A0(UnkStruct_800593A0 *stream, void **dst) {
    u8 *p;
    u32 size;

    p = stream->unk4;
    stream->unk4 = p + 4;
#ifdef TARGET_PC
    size = p[0] | p[1] << 8 | p[2] << 16 | (u32) p[3] << 24; /* (the disc's order) */
#else
    size = *(u32 *) p;
#endif
    if (size <= 80 && size != 0) {
        *dst = heap_alloc_bottom(&D_8010304C, size);
        memcpy(*dst, stream->unk4, size);
        stream->unk4 += size;
        return;
    }
    *dst = NULL;
}

void func_8005947C(UnkStruct_8008EBD0 *snd) {
    s32 i;

    if (snd->unk0 != 0) {
        if (snd->unk1 != 0) {
            for (i = 0; D_801DE73C[i].unk0 != 0x29; i++) {
                if (D_801DE73C[i].unk8 >= 0) {
                    SsUtKeyOffV(D_801DE73C[i].unk8);
                    D_801DE73C[i].unk8 = -1;
                }
            }
            for (i = 0; i < 32; i++) {
                func_8005A230(snd, i);
            }
            if (snd->unk1 != 0) {
                SsVabClose(snd->unkC);
            }
        }
        SsUtAllKeyOff(0);
        func_80072BB4();
    }
}

void func_80059588(UnkStruct_8008EBD0 *snd) {
    char *table;
    s32 i;

    snd->unk2 = 0x40;
    snd->unk4 = 0x60;
    snd->unk6 = 0x60;
    snd->unkE = 0;
    snd->unk10 = 0;
    func_8005A57C(snd);
    snd->unk12 = 0;
    table = heap_alloc_bottom(&D_8010304C, 0x158);
    snd->unk1 = 0;
    snd->unk0 = 0;
    snd->unk8 = NULL;
    func_80071CC8();
    SsSetMVol(0, 0);
    SsSetTableSize(table, 2, 1);
    SsSetTickMode(1);
    SsSetSerialAttr(0, 0, 1);
    SsSetSerialVol(0, 0, 0);
    snd->unk2A = 0;
    for (i = 0; i < 2; i++) {
        snd->unk1C[i] = -1;
        snd->unk20[i] = 0;
        snd->unk28 = -1;
    }
    snd->unk14 = 0;
    snd->unk18 = 0;
    func_8005A39C(snd);
    snd->unkBC = 0;
    snd->unkBE = -1;
    snd->unkC0 = 0;
    snd->unkBC = CdGetToc(snd->unkC4);
    snd->unk254 = 0;
    snd->unk258 = 0;
    func_80059970(snd);
    SsStart();
}

/* Takes size bytes, in words, off the heap's bottom: game/heap.h's
   heap_alloc_bottom through heap_alloc_bottom_words (the words' count is
   the inner inline's parameter, a copy of its own). */
static inline void *heap_alloc_bottom_bytes(UnkStruct_8010304C *heap, s32 size) {
    return heap_alloc_bottom_words(heap, (u32) (size + 3) >> 2);
}

/* Loads and opens the VAB name.VH;1 and name.VB;1. */
void func_800596F4(UnkStruct_8008EBD0 *snd, char *name) {
    char vh[40];
    char vb[40];
    s32 n;
    s32 i;
    s32 j;
    char *vhx = ".VH;1";
    char *vbx = ".VB;1";
    u32 *body;
    s32 top;

    for (n = 0; name[n] != 0; n++) {
        vh[n] = name[n];
        vb[n] = name[n];
    }
    i = n;
    for (j = 0; vhx[j] != 0; j++) {
        vh[i++] = vhx[j];
    }
    vh[i] = 0;
    i = n;
    for (j = 0; vbx[j] != 0; j++) {
        vb[i++] = vbx[j];
    }
    vb[i] = 0;
    snd->unk8 = heap_alloc_bottom_bytes(&D_8010304C, (func_80058244(&D_801F88F0, vh) + 0x7FF) & 0xFF80);
    top = heap_mark(&D_8010304C);
    body = heap_alloc_top(&D_8010304C, 0x80000);
    if (func_800583C4(&D_801F88F0, vh, snd->unk8) && func_800583C4(&D_801F88F0, vb, body)) {
        snd->unkC = SsVabOpenHead((u8 *) snd->unk8, -1);
        if (snd->unkC >= 0 && SsVabTransBody((u8 *) body, snd->unkC) == snd->unkC) {
            snd->unk1 = 1;
            SsVabTransCompleted(1);
            SsSetMVol(0, 0);
            snd->unk0 = 1;
        }
    }
    D_8010304C.unk0 = top;
}

void func_80059970(UnkStruct_8008EBD0 *snd) {
    func_800596F4(snd, D_801F890C);
    if (snd->unk0 != 0) {
        snd->unk2A = 0;
    }
}

void func_800599B0(UnkStruct_8008EBD0 *snd) {
    SsSetMVol(0x7F, 0x7F);
    SsSetSerialVol(0, snd->unk6, snd->unk6);
}

void func_800599F0(UnkStruct_8008EBD0 *snd) {
    u8 result[8];

    CdReady(1, result);
}

/* Each frame: eases the looping sounds' volumes, and restarts the CD
   track when the drive has stopped playing it. */
void func_80059A14(UnkStruct_8008EBD0 *snd) {
    u8 result[8];
    s32 i;
    s32 target;
    s32 vol;
    s32 cur;
    s32 over;

    if (snd->unk12 != 0) {
        CdReady(1, result);
        return;
    }
    if (snd->unk1 != 0) {
        i = 0;
        while (1) {
            if (D_801DE73C[i].unk0 == 0x29) {
                break;
            }
            if (D_801DE73C[i].unk8 >= 0) {
                target = D_801DE73C[i].unkA;
                cur = D_801DE73C[i].unkC;
                if (target >= 0x80) {
                    target = 0x7F;
                    D_801DE73C[i].unkA = 0x7F;
                }
                if (target < 0) {
                    target = 0;
                    D_801DE73C[i].unkA = 0;
                }
                if (cur != target) {
                    if (target < cur) {
                        cur -= D_801DE73C[i].unk10;
                        over = cur < target;
                    } else {
                        cur += D_801DE73C[i].unkE;
                        over = target < cur;
                    }
                    if (over) {
                        cur = target;
                    }
                    vol = (cur * snd->unk2) >> 7;
                    if (cur == 0) {
                        SsUtKeyOffV(D_801DE73C[i].unk8);
                        D_801DE73C[i].unk8 = -1;
                    } else {
                        SsUtSetVVol(D_801DE73C[i].unk8, vol, vol);
                    }
                    D_801DE73C[i].unkC = cur;
                }
            }
            i++;
        }
    }
    if (snd->unk254 == 0 && snd->unkBE >= 0 && snd->unk10 < 5 && D_801F853C > snd->unk258) {
        snd->unk258 = D_801F853C + 60;
        CdControl(CdlNop, NULL, result);
        if (!(result[0] & (CdlStatPlay | CdlStatSeek | CdlStatShellOpen)) || CdReady(1, result) == CdlDiskError) {
            func_80059D40(snd, snd->unkBE, 0, 0);
            /* a do-while (a macro's, perhaps): its loop notes count snd's
               uses twice, which gives snd $s2 before the loop's pointer */
            do {
                snd->unk10++;
            } while (0);
        }
    }
}

void func_80059C6C(UnkStruct_8008EBD0 *snd, s32 slot) {
    s16 seq;

    if (snd->unk2A != 0) {
        seq = snd->unk1C[slot];
        if (seq != snd->unk28) {
            if (snd->unk28 >= 0) {
                func_80059CFC(snd);
            }
            snd->unk28 = seq;
            SsSeqSetVol(seq, snd->unk4, snd->unk4);
            SsSeqPlay(snd->unk28, 1, 0);
        }
    }
}

void func_80059CFC(UnkStruct_8008EBD0 *snd) {
    if (snd->unk28 >= 0) {
        SsSeqStop(snd->unk28);
        snd->unk28 = -1;
    }
}

/* Plays CD track `track` (plus unkC0). */
void func_80059D40(UnkStruct_8008EBD0 *snd, s32 track, s32 reset, s32 wait) {
    u8 param[8];
    u8 result[8];
    s32 n;

    n = track + snd->unkC0;
    if (reset) {
        snd->unk10 = 0;
    }
    if (n <= snd->unkBC) {
        snd->unkBE = n;
        snd->unk254 = 0;
        param[0] = CdlModeSpeed;
        CdControl(CdlSetmode, param, NULL);
        if (wait) {
            VSync(3);
        }
        param[0] = CdlModeDA | CdlModeAP | CdlModeRept;
        CdControl(CdlSetmode, param, NULL);
        CdControl(CdlNop, NULL, result);
        CdControl(CdlPlay, (u8 *) &snd->unkC4[n], NULL);
        snd->unk258 = D_801F853C + 120;
    }
    func_800599B0(snd);
}

/* Fades the CD track out and pauses it. */
void func_80059E24(UnkStruct_8008EBD0 *snd) {
    s32 vol;

    if (snd->unkBE >= 0) {
        snd->unkBE = -1;
        for (vol = snd->unk6; vol >= 0; vol -= 2) {
            SsSetSerialVol(0, vol, vol);
            VSync(0);
            func_80059A14(snd);
        }
        snd->unk254 = 0;
        CdControl(CdlPause, NULL, NULL);
    }
}

void func_80059EB4(UnkStruct_8008EBD0 *snd) {
    if (snd->unkBE >= 0) {
        CdControl(CdlPause, NULL, NULL);
        snd->unk254 = 1;
    }
}

void func_80059EFC(UnkStruct_8008EBD0 *snd) {
    if (snd->unk254 != 0) {
        snd->unk254 = 0;
        CdControl(CdlPlay, NULL, NULL);
        SsSetSerialVol(0, snd->unk6, snd->unk6);
        snd->unk258 = D_801F853C + 120;
    }
}

void func_80059F64(UnkStruct_8008EBD0 *snd) {
    s32 i;

    for (i = 0; D_801DE73C[i].unk0 != 0x29; i++) {
        func_8005A280(snd, i, 0);
    }
}

void func_80059FE8(UnkStruct_8008EBD0 *snd, s16 prog) {
    func_8005A08C(snd, prog, 0x3C, 0x7F, 0x7F);
}

void func_8005A01C(UnkStruct_8008EBD0 *snd, s16 prog, s16 note) {
    func_8005A08C(snd, prog, note, 0x7F, 0x7F);
}

void func_8005A054(UnkStruct_8008EBD0 *snd, s16 prog, s16 note, s16 vol) {
    func_8005A08C(snd, prog, note, vol, vol);
}

void func_8005A08C(UnkStruct_8008EBD0 *snd, s16 prog, s16 note, s16 voll, s16 volr) {
    s32 l;
    s32 r;

    if (snd->unk1 != 0) {
        l = (voll * snd->unk2) >> 7;
        r = (volr * snd->unk2) >> 7;
        SsVoKeyOn((snd->unkC << 8) | prog, note << 8, l, r);
    }
}

void func_8005A108(UnkStruct_8008EBD0 *snd, s16 prog, s16 note) {
    if (snd->unk1 != 0) {
        SsVoKeyOff((snd->unkC << 8) | prog, note << 8);
    }
}

/* Plays one-shot `sfx` unless it played less than `delay` ago. */
void func_8005A14C(UnkStruct_8008EBD0 *snd, s32 sfx, s32 delay) {
#ifdef TARGET_PC
    port_timing_mark("func_8005A14C"); /* (the time below: the frame's work took time the port's doesn't) */
#endif
    if (D_801F8538 > D_801DE8CC[sfx].unk8) {
        func_8005A1CC(snd, sfx, 0xFF, 0xFF);
        D_801DE8CC[sfx].unk8 = D_801F8538 + delay;
    }
}

void func_8005A1CC(UnkStruct_8008EBD0 *snd, s32 sfx, s32 arg2, s32 arg3) {
    if (snd->unk0 != 0) {
        func_8005A054(snd, D_801DE8CC[sfx].unk0, D_801DE8CC[sfx].unk4, (D_801DE8CC[sfx].unk6 * 0x7F) >> 8);
    }
}

void func_8005A230(UnkStruct_8008EBD0 *snd, s32 sfx) {
    if (snd->unk0 != 0) {
        func_8005A108(snd, D_801DE8CC[sfx].unk0, D_801DE8CC[sfx].unk4);
    }
}

/* Sets looping sound `sfx`'s volume, keying it on first if it isn't. */
void func_8005A280(UnkStruct_8008EBD0 *snd, s32 sfx, s16 vol) {
    s32 voices;
    s32 bit;
    s32 voice;
    s32 i;

    if (snd->unk1 != 0) {
        i = sfx;
        if (D_801DE73C[i].unk8 < 0 && vol != 0) {
            voices = SsVoKeyOn((snd->unkC << 8) | D_801DE73C[i].unk0, D_801DE73C[i].unk4 << 8, 8, 8);
            bit = 1;
            for (voice = 0; voice < 23; voice++) {
                if (voices & bit) {
                    break;
                }
                bit <<= 1;
            }
            D_801DE73C[i].unk8 = voice;
            D_801DE73C[i].unkC = 0;
        }
        D_801DE73C[i].unkA = (vol * D_801DE73C[i].unk6) >> 8;
    }
}

void func_8005A39C(UnkStruct_8008EBD0 *snd) {
    CdlFILE file;

    if (CdSearchFile(&file, "\\STEEL\\XA\\LEVELS.XA;1") != NULL) {
        snd->unk14 = func_800564E0(&file.pos);
        snd->unk18 = snd->unk14 + file.size / 2340;
    }
}

void func_8005A408(UnkStruct_8008EBD0 *snd) {
    func_80056278();
    func_800599B0(snd);
}

void func_8005A438(UnkStruct_8008EBD0 *snd) {
    func_800562FC();
}

/* Waits while func_800564C8 says so, for `time` frames at most; with
   `skippable`, a press of the pad ends it (with one-shot 0x1B). */
void func_8005A458(UnkStruct_8008EBD0 *snd, s32 skippable, s32 time) {
    u32 end;

    end = D_801F8538 + time;
    while (func_800564C8() && D_801F8538 < end) {
        if (skippable) {
            func_80017EEC(&D_8008E6AC);
            if (func_80018F6C(&D_8008E6AC, 0)) {
                func_8005A1CC(&D_8008EBD0, 0x1B, 0xFF, 0xFF);
                return;
            }
        }
#ifdef TARGET_PC
        /* (D_801F8538: the vertical blank's count; after the pad's poll,
           which the PlayStation's loop makes at once, in the frame it
           comes in: a press's edge needs a poll that saw it up) */
        port_idle();
#endif
    }
}

void func_8005A500(UnkStruct_8008EBD0 *snd, s32 channel, s32 arg2) {
    snd->unk2C[D_801F857C] = channel;
    if (snd->unk14 != 0) {
        func_80056360(snd->unk14 + D_801DEC30[D_801DEC44[channel].unk0], 0, D_801DEC44[channel].unk1, arg2);
    }
}

void func_8005A57C(UnkStruct_8008EBD0 *snd) {
    s32 i;
    s32 j;

    i = 0;
    while (1) {
        if (i >= 4) {
            break;
        }
        for (j = 0; j < 2; j++) {
            snd->unk74[i][j] = D_801F8538 - 1;
            snd->unk34[i][j] = 0;
            snd->unk54[i][j] = -1;
        }
        i++;
    }
}

/* A slot's entry for `player`, counting from 1.  D924's func_80023388
   passes a unit's unk568, 0 for a unit no player drives: index -1, the
   entry before the slot's, which is the previous slot's second player's,
   or for slot 0 the field before the array (unk74[0][-1] is unk54[3][1],
   unk34[0][-1] unk2C[1], unk54[0][-1] unk34[3][1]: all s32, laid out on
   the host as on the PlayStation).  The port reads through a pointer, so that it
   writes there too and the array's bounds aren't broken. */
#ifdef TARGET_PC
#define SLOT_PLAYER(a, slot, player) ((&(a)[slot][0])[(player) - 1])
#else
#define SLOT_PLAYER(a, slot, player) ((a)[slot][(player) - 1])
#endif

/* Shows message `msg` with `number` in a slot for 1.5 seconds (`player`
   counts from 1). */
void func_8005A5E0(UnkStruct_8008EBD0 *snd, s32 msg, s32 player, s32 slot, s32 number) {
    func_8005A644(snd, msg, player, slot);
    SLOT_PLAYER(snd->unk54, slot, player) = number;
}

void func_8005A644(UnkStruct_8008EBD0 *snd, s32 msg, s32 player, s32 slot) {
    SLOT_PLAYER(snd->unk74, slot, player) = D_801F8538 + 90;
    SLOT_PLAYER(snd->unk34, slot, player) = msg;
    SLOT_PLAYER(snd->unk54, slot, player) = -1;
}

void func_8005A688(UnkStruct_8008EBD0 *snd, s32 msg, s32 player, s32 slot) {
    if (SLOT_PLAYER(snd->unk34, slot, player) == msg) {
        func_8005A644(snd, 0, player, slot);
    }
}

s32 func_8005A6C8(UnkStruct_8008EBD0 *snd, s32 slot) {
    if (D_801F8538 + 90 < snd->unk74[slot][D_801F857C]) {
        snd->unk74[slot][D_801F857C] = D_801F8538 + 90;
    }
    if (snd->unk74[slot][D_801F857C] < D_801F8538) {
        return 0;
    }
    return snd->unk34[slot][D_801F857C];
}

char *func_8005A740(UnkStruct_8008EBD0 *snd, s32 slot, s32 number) {
    char digits[16];
    s32 n;
    s32 len;

    if (D_801F8538 + 90 < snd->unk74[slot][D_801F857C]) {
        snd->unk74[slot][D_801F857C] = D_801F8538 + 90;
    }
    if (snd->unk74[slot][D_801F857C] < D_801F8538) {
        return NULL;
    }
    strcpy(snd->unk94, D_801DEA58[snd->unk34[slot][D_801F857C]]);
    n = 0;
    if (number == 0) {
        digits[0] = '0';
        n = 1;
    } else {
        while (number > 0) {
            digits[n++] = number % 10 + '0';
            number /= 10;
            digits[n] = 0;
        }
    }
    len = strlen(snd->unk94);
    for (n--; n >= 0; n--) {
        snd->unk94[len++] = digits[n];
    }
    snd->unk94[len] = 0;
    return snd->unk94;
}

char *func_8005A8AC(UnkStruct_8008EBD0 *snd, s32 slot) {
    if (D_801F8538 + 90 < snd->unk74[slot][D_801F857C]) {
        snd->unk74[slot][D_801F857C] = D_801F8538 + 90;
    }
    if (snd->unk74[slot][D_801F857C] < D_801F8538) {
        return NULL;
    }
    if (snd->unk54[slot][D_801F857C] >= 0) {
        return func_8005A740(snd, slot, snd->unk54[slot][D_801F857C]);
    }
    return D_801DEA58[snd->unk34[slot][D_801F857C]];
}
