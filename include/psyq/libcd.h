/* Psy-Q's CD-ROM library (LIBCD), as the game uses it: our own
   declarations, from the library's documented interface (the names are
   the ones tools/libmatch.py found in the executable). */
#ifndef PSYQ_LIBCD_H
#define PSYQ_LIBCD_H

#include "common.h"

/* A position on the disc: minute, second, sector (BCD), track. */
typedef struct CdlLOC {
    u8 minute;
    u8 second;
    u8 sector;
    u8 track;
} CdlLOC;

/* A file found by CdSearchFile(): where it starts, its size in bytes, its
   name. */
typedef struct CdlFILE {
    CdlLOC pos;
    u32 size;
    char name[16];
} CdlFILE;

typedef void (*CdlCB)(u8 intr, u8 *result);

/* CdControl()'s commands */
#define CdlNop       0x01
#define CdlSetloc    0x02
#define CdlPlay      0x03
#define CdlForward   0x04
#define CdlBackward  0x05
#define CdlReadN     0x06
#define CdlStandby   0x07
#define CdlStop      0x08
#define CdlPause     0x09
#define CdlMute      0x0B
#define CdlDemute    0x0C
#define CdlSetfilter 0x0D
#define CdlSetmode   0x0E
#define CdlGetparam  0x0F
#define CdlGetlocL   0x10
#define CdlGetlocP   0x11
#define CdlGetTN     0x13
#define CdlGetTD     0x14
#define CdlSeekL     0x15
#define CdlSeekP     0x16
#define CdlReadS     0x1B

/* CdlSetmode's bits, and CdRead()'s mode */
#define CdlModeDA    0x01
#define CdlModeAP    0x02
#define CdlModeRept  0x04
#define CdlModeSF    0x08
#define CdlModeSize0 0x10
#define CdlModeSize1 0x20
#define CdlModeRT    0x40
#define CdlModeSpeed 0x80

/* CdSync()'s and CdReady()'s results */
#define CdlNoIntr    0x00
#define CdlDataReady 0x01
#define CdlComplete  0x02
#define CdlAcknowledge 0x03
#define CdlDataEnd   0x04
#define CdlDiskError 0x05

/* the status byte */
#define CdlStatPlay      0x80
#define CdlStatSeek      0x40
#define CdlStatRead      0x20
#define CdlStatShellOpen 0x10
#define CdlStatSeekError 0x04
#define CdlStatStandby   0x02
#define CdlStatError     0x01

s32 CdInit(void);
s32 CdReset(s32 mode);
void CdFlush(void);
s32 CdSetDebug(s32 level);
char *CdComstr(u8 com);
char *CdIntstr(u8 intr);
s32 CdStatus(void);
s32 CdMode(void);
s32 CdLastCom(void);
CdlLOC *CdLastPos(void);
s32 CdSync(s32 mode, u8 *result);
s32 CdReady(s32 mode, u8 *result);
CdlCB CdSyncCallback(CdlCB func);
CdlCB CdReadyCallback(CdlCB func);
s32 CdControl(u8 com, u8 *param, u8 *result);
s32 CdControlF(u8 com, u8 *param);
s32 CdControlB(u8 com, u8 *param, u8 *result);
s32 CdMix(void *vol);
s32 CdGetSector(void *madr, s32 size);
void (*CdDataCallback(void (*func)(void)))(void);
s32 CdDataSync(s32 mode);
CdlLOC *CdIntToPos(s32 i, CdlLOC *p);
s32 CdPosToInt(CdlLOC *p);
s32 CdGetToc(CdlLOC *loc);
s32 CdGetToc2(s32 sess, CdlLOC *loc);
CdlFILE *CdSearchFile(CdlFILE *fp, char *name);
s32 CdRead(s32 sectors, u32 *buf, s32 mode);
s32 CdReadSync(s32 mode, u8 *result);
CdlCB CdReadCallback(CdlCB func);
s32 CdRead2(s32 mode);

/* streaming (libcd's St* functions) */
void StSetRing(u32 *ring_addr, u32 ring_size);
void StClearRing(void);
void StUnSetRing(void);
void StSetStream(u32 mode, u32 start_frame, u32 end_frame, void (*func1)(void), void (*func2)(void));
u32 StFreeRing(u32 *base);
u32 StGetNext(u32 **addr, u32 **header);
void StSetMask(u32 mask, u32 start, u32 end);

/* CdRead2()'s mode bit for streaming (StSetRing), with CdlMode* */
#define CdlModeStream 0x100

/* CdlSetfilter's parameter: the ADPCM sectors to play, by file and
   channel */
typedef struct CdlFILTER {
    u8 file;
    u8 chan;
    u16 pad;
} CdlFILTER;

/* BCD to binary and back */
#define btoi(b) ((b) / 16 * 10 + (b) % 16)
#define itob(i) ((i) / 10 * 16 + (i) % 10)

#endif /* PSYQ_LIBCD_H */
