#ifndef CPPFINAL_H
#define CPPFINAL_H

extern unsigned int EXPR_POOL_SEG;
extern unsigned int CODE_SEGMENT_ID;

extern long FUNCTION_DEF_POSITION;   /* 1.01: one long */

/* A pool descriptor. */
struct C13Bank { unsigned int segment,spare,used,limit; };
extern struct C13Bank C13_BIND_BANK;
/* match: six bytes, copied whole (F_SCOPY@). */
struct C13Slot { unsigned int key,symbol,offset; };
/* match: the six-byte source location is passed by value (F_SPUSH@). */
#include "BCCREC6.H"
#include "RTL.H"
#include "DATA.H"
#include "OVL.H"
extern struct C77Record6 NO_SOURCE_LOCATION;

/* Output hooks. */
extern void (far pascal *SET_SYMBOL_SEGMENT_HOOK)(unsigned int,unsigned int);
extern int (far pascal *GET_SYMBOL_SEGMENT_HOOK)(unsigned int);
extern void (far pascal *SET_SYMBOL_OFFSET_HOOK)(unsigned int,unsigned int);
extern void (far pascal *EMIT_THIS_ADJUST_THUNK_HOOK)(unsigned int,unsigned int,unsigned int,int);

extern void far pascal APPEND_RETURN_JUMP_BLOCK(unsigned int,struct C77Record6);
extern unsigned int far pascal POOL_INIT(unsigned int far *,unsigned int);

/* Functions of other modules. */


#endif
