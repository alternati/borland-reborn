/* target: ovr146_C221UNIT */
/* Role: code generation: the data byte pool: appends bytes and merges a byte string with an
   earlier identical copy (probably string literals). Entry points: BYTE_POOL_LENGTH,
   EMIT_VALUE, MERGE_DUPLICATE_BYTES. Map of all sources: docs/SOURCE-MAP.md. */
/* Original CO05A (ovr_1d64_a3bb) as one source. */
/* opts: -mm -G -O -Z -p -Y -y -a */
/* 1.01: no -B -TjNOSMART -Tm2: MERGE_DUPLICATE_BYTES is plain C in 1.01 (TCC.EXE 2B-AE is
   compiled code with far-pointer compares, no repne scasb), so the file has no asm.
   -G as in the other 1.01 files (MERGE_DUPLICATE_BYTES's register choice needs it); -y and
   -a are neutral here. */
/* Overview: the data byte pool, a far pool (DATA_BYTE_POOL_SEG, its length in
   DATA_BYTE_POOL_LENGTH) that collects data bytes one at a time. EMIT_VALUE appends a byte
   (INITDATA.C uses it for initialisers in 'direct' mode); after a byte string has been
   appended, MERGE_DUPLICATE_BYTES looks for an identical earlier copy in the pool and, if
   there is one, drops the new copy and returns the old offset, so identical strings are
   stored once. The callers are the string-literal code (lexer/STRLIT.C, only with the
   merge-duplicate-strings option -d) and expr/EXPRPARS.C. */
#include <dos.h>
#include "DATA.H"



/* ---- STAOV068 (listing ovr_1d64_a3bb:3BB0) ---- */

/* BYTE_POOL_LENGTH: returns the number of bytes in the data byte pool, which is also the
   offset the next byte will get. */
unsigned int far pascal BYTE_POOL_LENGTH(void)
{
    return DATA_BYTE_POOL_LENGTH;
}

extern unsigned int far POOL_ALLOC(unsigned int far *pool, unsigned int size);
extern unsigned int DATA_BYTE_POOL_SEG;

/* ---- STAOV069 (listing ovr_1d64_a3bb:3BB8) ---- */
/* EMIT_VALUE: appends one byte to the data byte pool. */
void far pascal EMIT_VALUE(char value)
{
    register unsigned int position;

    position = POOL_ALLOC(&DATA_BYTE_POOL_SEG, 1);
    *(char far *)MK_FP(DATA_BYTE_POOL_SEG, position) = value;
}

extern unsigned int DATA_BYTE_POOL_SEG;

/* ---- STAOV06A (listing ovr_1d64_a3bb:3BDB) ---- */
/* Look the byte string at offset `value` in segment DATA_BYTE_POOL_SEG up among the
   bytes before it (it ends at DATA_BYTE_POOL_LENGTH).  If an earlier copy exists, the
   pool is cut back to `value` (DATA_BYTE_POOL_LENGTH = value, DATA_BYTE_POOL_WORD6 = 0) and the
   copy's offset is returned; otherwise `value` is returned.

   1.01: plain C.  2.0 replaced this with an inline-asm search (repne scasb for the first
   byte, repe cmpsb for the rest, with DS pointing at the pool) and added the test for an
   empty string; 1.01 tries every start position in turn and compares the whole string
   through two far pointers (TCC.EXE ovr146:2B-AE).  count is an int: an unsigned one
   gives `dec di; mov ax,di; or ax,ax` where TCC.EXE has `dec si; jne`.  -G puts count in
   SI, start in DI and value in CX; without it start takes SI. */
unsigned int far pascal MERGE_DUPLICATE_BYTES(unsigned int value)
{
    unsigned int length;
    unsigned int old;
    unsigned int new;
    char far *p;
    char far *q;
    register unsigned int start;
    register int count;

    length = DATA_BYTE_POOL_LENGTH - value;
    old = 0;
    new = value;
    start = 0;
    if (value < length) return value;
    for (;;) {
        if (value - length < start) break;
        p = MK_FP(DATA_BYTE_POOL_SEG, new);
        q = MK_FP(DATA_BYTE_POOL_SEG, old);
        count = length;
        while (*p++ == *q++) {
            if (--count == 0) {
                DATA_BYTE_POOL_WORD6 = 0;
                DATA_BYTE_POOL_LENGTH = value;
                return start;
            }
        }
        start++;
        old++;
    }
    return value;
}
