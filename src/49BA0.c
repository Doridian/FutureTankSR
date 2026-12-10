/* 49BA0: the sound and CD audio manager, and the messages (include/49BA0.h). */
#include "common.h"
#include "psyq/libcd.h"
#include "psyq/libc.h"
#include "psyq/libetc.h"
#include "psyq/libsnd.h"
#include "game/heap.h"
#include "48A24.h"
#include "49BA0.h"

/* the VAB's base name: .sdata, defined elsewhere ("\STEEL\VAB\BATT"); a
   tentative definition, so that it is reached through $gp */
char *D_801F890C;

/* Takes size bytes, in words, off the heap's bottom. */
static inline void *heap_alloc_low(UnkStruct_8010304C *heap, s32 size) {
    u32 words = (u32) (size + 3) >> 2;

    if ((u32) (heap->unk0 - heap->unk4) < words) {
        D_801DE738 = 1;
        return NULL;
    }
    heap->unk4 += words;
    return &heap->unk8[heap->unk4] - words;
}

/* The heap's top: where it goes back to. */
static inline s32 heap_mark(UnkStruct_8010304C *heap) {
    return heap->unk0;
}

/* Takes size bytes, in words, off the heap's top. */
static inline void *heap_alloc_high(UnkStruct_8010304C *heap, s32 size) {
    u32 words = (u32) (size + 3) >> 2;

    if ((u32) (heap->unk0 - heap->unk4) < words) {
        D_801DE738 = 1;
        return NULL;
    }
    heap->unk0 -= words;
    return &heap->unk8[heap->unk0];
}

/* Copies the next block of a stream (a word with its size, up to 80 bytes,
   then the bytes) into words taken off the heap's bottom. */
void func_800593A0(UnkStruct_800593A0 *stream, void **dst) {
    u8 *p;
    u32 size;

    p = stream->unk4;
    stream->unk4 = p + 4;
    size = *(u32 *) p;
    if (size <= 80 && size != 0) {
        *dst = heap_alloc_low(&D_8010304C, size);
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
    table = heap_alloc_low(&D_8010304C, 0x158);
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

/* Loads and opens the VAB name.VH;1 and name.VB;1. */
#ifdef NON_MATCHING
/* 89 differing words (us 89, eu 89): one copy short (the words' count), so the rest is shifted; the words' shift is scheduled after the heap's loads, with no copy for the inline's parameter */
void func_800596F4(UnkStruct_8008EBD0 *snd, char *name) {
    char vh[40];
    char vb[40];
    s32 n;
    s32 i;
    s32 j;
    char *vhx = D_801F8950;
    char *vbx = D_801F8958;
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
    snd->unk8 = heap_alloc_low(&D_8010304C, (func_80058244(&D_801F88F0, vh) + 0x7FF) & 0xFF80);
    top = heap_mark(&D_8010304C);
    body = heap_alloc_high(&D_8010304C, 0x80000);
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
#else
INCLUDE_ASM("asm/nonmatchings/49BA0", func_800596F4);
#endif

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
#ifdef NON_MATCHING
/* 23 differing words (us 23, eu 23): snd and the pointer to the volumes swap $s2 and $s3 */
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
    if (snd->unk254 == 0 && snd->unkBE >= 0 && snd->unk10 < 5 && snd->unk258 < D_801F853C) {
        snd->unk258 = D_801F853C + 60;
        CdControl(CdlNop, NULL, result);
        if (!(result[0] & (CdlStatPlay | CdlStatSeek | CdlStatShellOpen)) || CdReady(1, result) == CdlDiskError) {
            func_80059D40(snd, snd->unkBE, 0, 0);
            snd->unk10++;
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/49BA0", func_80059A14);
#endif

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

#ifdef NON_MATCHING
/* 0 differing words (us 0, eu 0): matches, but its string is in .rdata, which waits for the object's data to be C */
void func_8005A39C(UnkStruct_8008EBD0 *snd) {
    CdlFILE file;

    if (CdSearchFile(&file, "\\STEEL\\XA\\LEVELS.XA;1") != NULL) {
        snd->unk14 = func_800564E0(&file);
        snd->unk18 = snd->unk14 + file.size / 2340;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/49BA0", func_8005A39C);
#endif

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

/* Shows message `msg` with `number` in a slot for 1.5 seconds (`player`
   counts from 1). */
void func_8005A5E0(UnkStruct_8008EBD0 *snd, s32 msg, s32 player, s32 slot, s32 number) {
    func_8005A644(snd, msg, player, slot);
    snd->unk54[slot][player - 1] = number;
}

void func_8005A644(UnkStruct_8008EBD0 *snd, s32 msg, s32 player, s32 slot) {
    snd->unk74[slot][player - 1] = D_801F8538 + 90;
    snd->unk34[slot][player - 1] = msg;
    snd->unk54[slot][player - 1] = -1;
}

void func_8005A688(UnkStruct_8008EBD0 *snd, s32 msg, s32 player, s32 slot) {
    if (snd->unk34[slot][player - 1] == msg) {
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
