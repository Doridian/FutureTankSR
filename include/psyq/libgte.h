/* Psy-Q's geometry library (LIBGTE), as the game uses it: our own
   declarations, from the documented interface.  The game mostly drives
   the GTE with inline coprocessor instructions (mtc2/ctc2/cop2), which
   need macros of their own once a function using them is C. */
#ifndef PSYQ_LIBGTE_H
#define PSYQ_LIBGTE_H

#include "common.h"

/* a rotation (4096 = 1.0) and a translation */
typedef struct MATRIX {
    s16 m[3][3];
    s32 t[3];
} MATRIX;

typedef struct VECTOR {
    s32 vx, vy, vz;
    s32 pad;
} VECTOR;

typedef struct SVECTOR {
    s16 vx, vy, vz;
    s16 pad;
} SVECTOR;

typedef struct CVECTOR {
    u8 r, g, b, cd;
} CVECTOR;

typedef struct DVECTOR {
    s16 vx, vy;
} DVECTOR;

void InitGeom(void);
s32 SquareRoot0(s32 a);
void SetBackColor(s32 rbk, s32 gbk, s32 bbk);
void SetGeomOffset(s32 ofx, s32 ofy);
void SetGeomScreen(s32 h);
s32 RotAverageNclip3(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, s32 *sxy0, s32 *sxy1, s32 *sxy2,
                     s32 *p, s32 *otz, s32 *flag);
s32 RotAverageNclip4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, s32 *sxy0, s32 *sxy1,
                     s32 *sxy2, s32 *sxy3, s32 *p, s32 *otz, s32 *flag);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
s32 ratan2(s32 y, s32 x);

#endif /* PSYQ_LIBGTE_H */
