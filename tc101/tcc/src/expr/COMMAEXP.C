/* target: ovr057_C4FLAT */
/* opts: -mm -G -O -Z -p -Y -a */
/* Role: expressions: analyses a comma expression, setting the comma node's type from its
   right operand. Entry points: ANALYZE_COMMA_EXPR. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: semantic analysis of comma expressions, called from RESOLVE_SYMBOL_REFERENCE
   (expr/EXPRDISP.C) when the analyser meets an EOP_COMMA node. The left operand of the
   comma is analysed for its side effects only (expected type VOID_TYPE); the right
   operand gives the comma's value and type. In C++ mode (CPP_MODE) the comma may be an
   overloaded operator call (TRY_BINARY_OPERATOR_CALL).
   1.01: this is the plain form, one node at a time: a comma in an operand is analysed by
   the recursive ANALYZE_EXPRESSION. 2.0 replaced it with an iterative walk that threads an
   explicit stack through the tree (left_chain / right_chain, node flag 0x80), so that long
   comma chains do not recurse deeply, and added the 'mode' parameter; TCC.EXE's
   ANALYZE_COMMA_EXPR (ovr057:1940, 0x71 bytes, retf 4) has neither. */
#include <dos.h>
#include "EXPRF4.H"
#include "POOL.H"
extern unsigned int far pascal ANALYZE_EXPRESSION(unsigned int,unsigned int,unsigned int);
extern unsigned int far pascal DECAY_TO_POINTER(unsigned int);
extern unsigned char far pascal TRY_BINARY_OPERATOR_CALL(unsigned int far *,unsigned int); /* 1.01: no mode */

/* ANALYZE_COMMA_EXPR: node is the comma node; type is the expected-value mode for its right
   operand. Returns the analysed tree (the node may be replaced by an operator call). */
unsigned int far pascal ANALYZE_COMMA_EXPR(unsigned int node,unsigned int type)
{
    EXPR_W(node,EXPR_LEFT)=ANALYZE_EXPRESSION(EXPR_W(node,EXPR_LEFT),VOID_TYPE,0);
    EXPR_W(node,EXPR_RIGHT)=DECAY_TO_POINTER(ANALYZE_EXPRESSION(EXPR_W(node,EXPR_RIGHT),type,0));
    /* The comma takes its right operand's type. */
    EXPR_W(node,EXPR_TYPE)=EXPR_W(EXPR_W(node,EXPR_RIGHT),EXPR_TYPE);
    /* 1.01: the call's result is tested and dropped (or al,al before the return). */
    if(CPP_MODE && TRY_BINARY_OPERATOR_CALL(&node,0))
        ;
    return node;
}
