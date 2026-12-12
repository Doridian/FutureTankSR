/* Psy-Q's C library (LIBC/LIBC2's objects linked here), as the game uses
   it: our own declarations of the standard functions.  rand() and srand()
   are the BIOS's (A0:0x2F, A0:0x30). */
#ifndef PSYQ_LIBC_H
#define PSYQ_LIBC_H

#include "common.h"

void *memcpy(void *dst, void *src, s32 n);
void *memset(void *dst, s32 c, s32 n);
void bzero(void *p, s32 n);
char *strcat(char *dst, char *src);
s32 strcmp(char *a, char *b);
s32 strncmp(char *a, char *b, s32 n);
/* ANSI's prototype: GCC then knows it as its built-in, and copies a
   literal (the game's "bu00:", 3370 and 4B16C) with loads and stores */
char *strcpy(char *dst, const char *src);
s32 strlen(char *s);
s32 rand(void);
void srand(u32 seed);
s32 printf(char *fmt, ...);
s32 puts(char *s);
s32 setjmp(s32 *env);

#endif /* PSYQ_LIBC_H */
