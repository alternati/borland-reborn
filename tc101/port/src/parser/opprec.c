/* opprec.c: from tc101/tcc/src/parser/OPPREC.C (overlay ovr087): the expression parser of the
   C++ front end (which also parses C expressions, and #if expressions).  It is an
   operator-precedence parser: one loop (PARSE_EXPRESSION_PREC) reads tokens left to right,
   pushing operands on an operand stack and operators on an operator stack, and before pushing
   an operator it reduces (REDUCE_OPERATOR) every stacked operator that binds at least as
   tightly.  Smaller precedence numbers bind tighter: operands 2, prefix operators 0Ah, and 7Eh
   means "this token ends the expression" (tables BINARY_PRECEDENCE_BY_TOKEN and
   PREFIX_PRECEDENCE_BY_TOKEN for the incoming token, STACK_PRECEDENCE_BY_OP for the stacked
   one).  Stacked operators are token codes, plus pseudo-codes: 59h / 5Ah postfix ++ / --, 5Bh
   unary +, 5Ch address, 5Dh indirection, 5Eh unary -, 5Fh call, 60h the '[' of delete[], 61h
   cast, 63h ::delete.  The operator stack is 80h words in OPERATOR_STACK_POOL; the operand
   stack a chain of list nodes in the expression pool (EXPR_RIGHT the operand, EXPR_LEFT the
   next) from OPERAND_LIST_HEAD down to the sentinel OPERAND_LIST_BASE.  A nested expression
   saves and restores both stacks.  Errors set IN_ERROR_RECOVERY; the loop then stops and the
   caller's stop token is searched for.  Node flag 8 (EXPR_NODE_FLAGS) marks a parenthesised
   subexpression.

   The token records and locals whose addresses are passed on live in the scratch area, in the
   original frame's layout where several are passed.  PARSE_EXPRESSION_PREC's recovery reads
   its paren and bracket counts unset when the expression did not start with an expression
   token; here they are 0 (README, decisions).

   Carried from bc20/port/src/parser/opprec.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): END_EXPR_PARSER, INIT_EXPR_PARSER, PARSE_COMMA_EXPRESSION (the source
   the same); IS_CONSTRUCTOR_CALL_AHEAD, RESET_EXPR_PARSER (the source the same but for names
   and constants); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   PARSE_MEMBER_OPERATOR, POP_OPERAND (the source the same); PUSH_OPERATOR (the same but for
   names and constants). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"

#define TOKEN_TYPE W(TOKEN_TYPE_P)
#define CURRENT_TOKEN_VALUE D(CURRENT_TOKEN_VALUE_P)

/* a fresh pair of stacks: a new 100h-byte operator stack and an operand stack holding only
   a sentinel (an error node in a list node) */
void INIT_EXPR_PARSER(void)
{
    OPERATOR_STACK_DEPTH = 0;
    OPERATOR_STACK_OFFSET = POOL_ALLOC_REUSE(OPERATOR_STACK_POOL_P, 0x100);
    OPERAND_LIST_BASE = REPORT_EXPR_ERROR_PLAIN(0, 0);
    u16 base = MAKE_LIST_NODE(OPERAND_LIST_BASE, 0);
    OPERAND_LIST_BASE = base;
    OPERAND_LIST_HEAD = base;
}

/* releases the operator stack; 1 if both stacks were empty (the expression complete) */
u8 END_EXPR_PARSER(void)
{
    u8 empty = OPERATOR_STACK_DEPTH == 0 && OPERAND_LIST_HEAD == OPERAND_LIST_BASE;
    OPERATOR_STACK_DEPTH = 0;
    POOL_FREE_ITEM(OPERATOR_STACK_POOL_P, OPERATOR_STACK_OFFSET);
    return empty;
}

/* C++: nonzero if the current identifier names a type and is followed by '(', an explicit
   constructor call or functional cast "T(x)" */
u8 IS_CONSTRUCTOR_CALL_AHEAD(void)
{
    if (CPP_MODE && CURRENT_TOKEN == TOK_IDENT) {
        PEEK_TOKEN();
        if (TOKEN_TYPE == 1)
            return TYPE_LOOKUP((u16)CURRENT_TOKEN_VALUE) != 0;
    }
    return 0;
}

/* a full expression, comma operator included */
u16 PARSE_COMMA_EXPRESSION(u16 stop)
{
    return PARSE_EXPRESSION_PREC(1, stop);
}

/* resets the operator stack pool (a pool header: segment, step, unit, used) and both
   stacks for a new compile (called from INIT_PARSER) */
void RESET_EXPR_PARSER(void)
{
    W(fp_add(OPERATOR_STACK_POOL_P, 2)) = 0;          /* step */
    W(fp_add(OPERATOR_STACK_POOL_P, 4)) = 0;          /* unit */
    W(fp_add(OPERATOR_STACK_POOL_P, 6)) = 0;          /* used */
    POOL_INIT(OPERATOR_STACK_POOL_P, 0);
    OPERATOR_STACK_OFFSET = 0;
    OPERAND_LIST_HEAD = 0;
    OPERAND_LIST_BASE = 0;
}

#define STK(i) W(MK_FP(OPERATOR_STACK_POOL, OPERATOR_STACK_OFFSET + (i) * 2))

/* pops an operand; on an empty stack reports "operand expected" and gives an error node */
u16 POP_OPERAND(void)
{
    u16 node = OPERAND_LIST_HEAD, result;
    if (node == OPERAND_LIST_BASE) {
        result = REPORT_EXPR_ERROR_PLAIN(MSG_OPERAND_EXPECTED, 0);
        IN_ERROR_RECOVERY = 1;
    } else {
        result = EXPR_W(node, EXPR_RIGHT);
        OPERAND_LIST_HEAD = EXPR_W(node, EXPR_LEFT);
        FREE_EXPR_NODE(node);
    }
    return result;
}

/* pushes an operator code; more than 80h is "expression too complex" */
void PUSH_OPERATOR(u16 op)
{
    if (OPERATOR_STACK_DEPTH >= 0x80) {
        REPORT_CURRENT_TOKEN(MSG_EXPRESSION_TOO);
        IN_ERROR_RECOVERY = 1;
    } else {
        STK(OPERATOR_STACK_DEPTH) = op;
        OPERATOR_STACK_DEPTH++;
    }
}

/* '.' or '->' (the current token) after the operand on top of the stack: in C++ the
   member is parsed by PARSE_MEMBER_SELECTOR; in C it must be an identifier, kept as a
   member-name node */
u16 PARSE_MEMBER_OPERATOR(void)
{
    u16 node = POP_OPERAND(), type;
    node = MAKE_BINARY_NODE(CURRENT_TOKEN, node, 0);
    ADVANCE_TOKEN();
    if (CPP_MODE)
        return PARSE_MEMBER_SELECTOR(node);
    if (CURRENT_TOKEN == TOK_IDENT)
        type = MAKE_MEMBER_NAME_NODE((u16)CURRENT_TOKEN_VALUE, 0);
    else
        type = REPORT_EXPR_ERROR_PLAIN(MSG_FIELD_IDENTIFIER, 0);
    ADVANCE_TOKEN();
    EXPR_W(node, EXPR_RIGHT) = type;
    return node;
}
