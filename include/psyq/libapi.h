/* Psy-Q's kernel interface library (LIBAPI), as the game uses it: our own
   declarations, from the library's documented interface. */
#ifndef PSYQ_LIBAPI_H
#define PSYQ_LIBAPI_H

#include "common.h"

/* the root counters: GetRCnt() and friends take one of these */
#define RCntCNT0 0xF2000000 /* pixel clock */
#define RCntCNT1 0xF2000001 /* horizontal sync */
#define RCntCNT2 0xF2000002 /* system clock / 8 */
#define RCntCNT3 0xF2000003 /* vertical sync */

/* SetRCnt()'s modes */
#define RCntMdINTR   0x1000
#define RCntMdNOINTR 0x2000
#define RCntMdSC     0x0001
#define RCntMdSP     0x0000
#define RCntMdFR     0x0000
#define RCntMdGATE   0x0010

/* events: descriptors, specs, modes */
#define EvSpIOE   0x0004
#define EvSpERROR 0x8000
#define EvSpTIMOUT 0x0100
#define EvSpNEW   0x2000
#define EvMdINTR  0x1000
#define EvMdNOINTR 0x2000
#define SwCARD    0xF4000001
#define HwCARD    0xF0000011

#ifdef TARGET_PC
/* the kernel's, the port's (port/psyq/libapi.c), not Windows' function of
   the same name (kernel32's) */
#define EnterCriticalSection port_bios_EnterCriticalSection
#define ExitCriticalSection port_bios_ExitCriticalSection
#endif
void EnterCriticalSection(void);
void ExitCriticalSection(void);

s32 SetRCnt(u32 spec, u16 target, s32 mode);
s32 GetRCnt(u32 spec);
s32 StartRCnt(u32 spec);
s32 StopRCnt(u32 spec);
s32 ResetRCnt(u32 spec);

s32 OpenEvent(u32 desc, s32 spec, s32 mode, s32 (*func)(void));
s32 CloseEvent(s32 event);
s32 WaitEvent(s32 event);
s32 TestEvent(s32 event);
s32 EnableEvent(s32 event);
s32 DisableEvent(s32 event);
void DeliverEvent(u32 ev1, u32 ev2);
void UnDeliverEvent(u32 ev1, u32 ev2);

/* files (the BIOS's: the memory cards are "bu00:"...) */
/* a file as firstfile2()/nextfile() describe it (the BIOS's) */
struct DIRENTRY {
    char name[20];
    s32 attr;
    s32 size;
    struct DIRENTRY *next;
    s32 head;
    char system[4];
};
/* open()'s flags (sys/file.h); FCREAT takes the blocks in the top half */
#define FREAD   0x0001
#define FWRITE  0x0002
#define FNBLOCK 0x0004
#define FCREAT  0x0200
#define FASYNC  0x8000
#ifdef TARGET_PC
/* the BIOS's file functions are the port's (port/psyq/libapi.c: the memory
   cards' files), not the host's of the same names */
#define open port_bios_open
#define close port_bios_close
#define read port_bios_read
#define write port_bios_write
#define erase port_bios_erase
#define firstfile2 port_bios_firstfile2
#define nextfile port_bios_nextfile
#endif
s32 open(char *devname, s32 flag);
s32 close(s32 fd);
s32 read(s32 fd, void *buf, s32 n);
s32 write(s32 fd, void *buf, s32 n);
s32 erase(char *name);
struct DIRENTRY *firstfile2(char *name, struct DIRENTRY *dir);
struct DIRENTRY *nextfile(struct DIRENTRY *dir);

/* the controllers (LIBAPI's pad functions) */
s32 InitPAD(char *bufA, s32 lenA, char *bufB, s32 lenB);
s32 StartPAD(void);
void StopPAD(void);
void ChangeClearPAD(s32 val);
void EnablePAD(void);
void DisablePAD(void);

void FlushCache(void);
void SetMem(s32 size);
void InitHeap(u32 *head, u32 size);

#endif /* PSYQ_LIBAPI_H */
