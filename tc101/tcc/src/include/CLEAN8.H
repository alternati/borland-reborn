#ifndef CLEAN8_H
#define CLEAN8_H
#include "DATA.H"
extern unsigned int SCOPE_POOL_SEG;
/* Functions of other modules. */
extern unsigned int far pascal UNPACK_EXPR_TREE(unsigned int);
extern unsigned int far pascal JOIN_COMMA_EXPR(unsigned int,unsigned int);
/* The caller does not use the results of these two. */
extern void far pascal FREE_TEMP_ENTRY(unsigned int);
extern void far pascal APPEND_ANALYZED_EXPRESSION(unsigned int);
#endif
