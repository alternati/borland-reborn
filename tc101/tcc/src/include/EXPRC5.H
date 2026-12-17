#ifndef EXPRC5_H
#define EXPRC5_H
#include "DATA.H"
extern unsigned int EXPR_POOL_SEG;
extern char far * far pascal FORMAT_SYMBOL(unsigned int);
/* Functions of other modules. */
extern void far pascal REPORT_DIAGNOSTIC_AT(unsigned int,char far *,long,unsigned int,unsigned int);
extern void far pascal LOWER_VIRTUAL_CALL(unsigned int,unsigned int far *);
extern void far pascal QUEUE_DEFERRED_SYMBOL(unsigned int);
extern unsigned int far pascal MAKE_DEREFERENCE(unsigned int);
#endif
