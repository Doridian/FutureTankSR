/* 53738: a timing meter (include/53738.h). */
#include "common.h"
#include "psyq/libapi.h"
#include "psyq/libgpu.h"
#include "53738.h"

s32 D_801DF804[6] = { 0 };     /* each slot's start: root counter 1 */
s32 D_801DF81C[6] = { 0 };     /* each slot's last span */
s32 D_801DF834[6] = { 0 };     /* each slot's longest span */
POLY_G4 D_801DF84C[6] = { 0 }; /* each slot's bar: as long as the last span */
POLY_F3 D_801DF924[8] = { 0 }; /* marks along the top, 64 pixels apart */
LINE_F2 D_801DF9C4[6] = { 0 }; /* each slot's mark at the longest span */

s32 func_80062F38(s32 slot) {
    return D_801DF81C[slot];
}

s32 func_80062F50(s32 slot) {
    return D_801DF834[slot];
}

void func_80062F68(void) {
    POLY_F3 *mark;
    POLY_G4 *bar;
    LINE_F2 *top;
    s32 i;
    s32 y;

    for (i = 0; i < 8; i++) {
        mark = &D_801DF924[i];
        SetPolyF3(mark);
        setRGB0(mark, 0xDE, 0, 0);
        mark->x0 = i * 64 + 17;
        mark->y0 = 20;
        mark->x1 = i * 64 + 24;
        mark->y1 = 20;
        mark->x2 = i * 64 + 20;
        mark->y2 = 30;
    }
    for (i = 0; i < 6; i++) {
        bar = &D_801DF84C[i];
        y = i * 8 + 30;
        SetPolyG4(bar);
        setRGB0(bar, 0, 0, 0xFF);
        setRGB1(bar, 0xFF, 0, 0);
        setRGB2(bar, 0xFF, 0, 0);
        setRGB3(bar, 0, 0, 0xFF);
        D_801DF81C[i] = 0;
        D_801DF834[i] = 0;
        top = &D_801DF9C4[i];
        SetLineF2(top);
        setRGB0(top, 0, 0xDE, 0xDE);
        D_801DF9C4[i].y0 = y - 1;
        D_801DF9C4[i].y1 = y + 6;
        bar->y2 = y + 5;
        bar->y3 = y + 5;
        bar->x0 = 20;
        bar->y0 = y;
        bar->x1 = 20;
        bar->y1 = y;
        bar->x2 = 20;
        bar->x3 = 20;
    }
}

void func_80063150(void) {
    EnterCriticalSection();
    SetRCnt(RCntCNT1, 0xFFFF, RCntMdNOINTR);
    StartRCnt(RCntCNT1);
    ExitCriticalSection();
    func_80062F68();
}

void func_800631A0(OT_TAG *ot) {
    s32 i;

    for (i = 0; i < 8; i++) {
        addPrim(ot, &D_801DF924[i]);
    }
    for (i = 0; i < 6; i++) {
        if (D_801DF81C[i] != 0) {
            D_801DF84C[i].x1 = D_801DF84C[i].x3 = (D_801DF81C[i] >> 2) + 20;
            addPrim(ot, &D_801DF84C[i]);
            D_801DF9C4[i].x0 = D_801DF9C4[i].x1 = (D_801DF834[i] >> 2) + 20;
            addPrim(ot, &D_801DF9C4[i]);
        }
    }
}

void func_800632F8(s32 slot) {
    EnterCriticalSection();
    D_801DF804[slot] = GetRCnt(RCntCNT1);
    ExitCriticalSection();
}

void func_80063344(s32 slot) {
    s32 now;
    s32 start;

    EnterCriticalSection();
    now = GetRCnt(RCntCNT1);
    ExitCriticalSection();
    D_801DF81C[slot] = now - D_801DF804[slot];
    if (D_801DF81C[slot] < 0) {
        /* the counter wrapped at 0x10000 */
        start = D_801DF804[slot] - 0x10000;
        D_801DF81C[slot] = now - start;
    }
    if (D_801DF81C[slot] > D_801DF834[slot]) {
        D_801DF834[slot] = D_801DF81C[slot];
    }
}
