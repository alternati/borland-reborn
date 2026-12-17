#ifndef EXPRDISP_H
#define EXPRDISP_H
#include "DATA.H"
#include "OVL.H"

/* The first word of a pool descriptor, its segment. */
extern unsigned int EXPR_POOL_SEG;
/* match: the second argument is pushed as a word; the functions installed here use its low
   byte. */
extern long (far pascal *TOKEN_CONVERT)(long,int);

extern void cdecl REPORT_FATAL(unsigned int,...);


#endif
