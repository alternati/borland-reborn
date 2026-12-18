/* cppinit.c: from tc101/tcc/src/cpp/CPPINIT.C (overlay ovr082): initializers of C++
   declarations.  Anything needing code at run time (constructor calls, non-constant values)
   is reserved as zero bytes and its initialisation expression is queued by QUEUE_INIT_EXPR:
   on FILE_INIT_EXPR_QUEUE at file scope, or on LOCAL_INIT_EXPR_LIST inside a function.

   Carried from bc20/port/src/cpp/cppinit.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): QUEUE_INIT_EXPR (1.01's source naming fields and constants that 2.0's
   wrote as offsets and numbers); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   PAD_TO_POSITION (the source the same).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   PARSE_CONST_INITIALIZER (the same but for names and constants). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"
#include "fields.h"
#include "kind.h"
#include "exprop.h"

#define FUNCTION_ROOT W(BCC_TREE_SPECIAL_P)            /* the function being compiled */

/* packs initialisation expression (consumed) into a PACKED_EXPR_POOL_SEG record and links
   it (word 10 of the record) in front of FILE_INIT_EXPR_QUEUE outside functions or
   LOCAL_INIT_EXPR_LIST inside one */
void QUEUE_INIT_EXPR(u16 expression)
{
    expression = MAKE_LIST_NODE(expression, 0);
    u16 record = PACK_EXPR_TREE(expression);
    FREE_EXPR_TREE(expression);
    if (!FUNCTION_ROOT) {
        W(MK_FP(PACKED_EXPR_POOL_SEG, record + 10)) = FILE_INIT_EXPR_QUEUE;
        FILE_INIT_EXPR_QUEUE = record;
    } else {
        W(MK_FP(PACKED_EXPR_POOL_SEG, record + 10)) = LOCAL_INIT_EXPR_LIST;
        LOCAL_INIT_EXPR_LIST = record;
    }
}


/* zero bytes until the data position *cursor reaches end */
void PAD_TO_POSITION(i32 end, farptr cursor)
{
    if (SD(cursor) < end) {
        EMIT_ZERO_BYTES((u16)(end - SD(cursor)));
        SD(cursor) = end;
    }
}

#define S(n, o) SYM_W((n), (o))

#define SL(n, o) SYM_L((n), (o))

#define E(n, o) EXPR_W((n), (o))

#define EL(n, o) EXPR_L((n), (o))

/* the initializer of a const scalar.  A value known at compile time is stored in the
   symbol itself (SYM_CONST_VALUE: a long, or the 10-byte real) so uses fold to the
   constant; otherwise the symbol becomes an ordinary initialised variable.  An
   incompatible or non-arithmetic constant is reported and the symbol's type cleared */
void PARSE_CONST_INITIALIZER(u16 symbol, u16 type)
{
    u16 expression = ANALYZE_AND_DECAY(PARSE_ASSIGNMENT_EXPR(8), type);
    if (!IS_LINK_TIME_CONSTANT(expression)) {
        DEFINE_SCALAR_INITIALIZER(symbol, type, expression);
        return;
    }
    expression = NULL_CONSTANT_TO_POINTER(type, expression);
    if (C7_TYPE_COMPAT(type, E(expression, EXPR_TYPE), NOT_ANSI_FLAG))
        expression = SIMPLIFY_EXPRESSION(CONVERT_EXPR_TO_TYPE(type, expression, 0), 0);
    else {
        i32 from = FORMAT_TYPE(E(expression, EXPR_TYPE));       /* pascal: left to right */
        i32 to = FORMAT_TYPE(type);
        expression = REPORT_EXPR_ERROR(MSG_CANNOT_INITIALIZE, (farptr)from, to, expression);
    }
    if (E(expression, EXPR_OP) == 2) {
        SL(symbol, SYM_CONST_VALUE) = EL(expression, EXPR_VALUE);
        S(symbol, SYM_TYPE) = type;
    } else if (E(expression, EXPR_OP) == 3) {
        RTL_MEMMOVE(MK_FP(SYMBOL_POOL_SEG, symbol + SYM_STORAGE), MK_FP(EXPR_POOL_SEG, expression + EXPR_LEFT), 10);
        S(symbol, SYM_TYPE) = type;
    } else {
        expression = REPORT_EXPR_ERROR_PLAIN(MSG_ILLEGAL_INITIALIZATION, expression);
        S(symbol, SYM_TYPE) = 0;
        SL(symbol, SYM_CONST_VALUE) = 0;
    }
    FREE_EXPR_TREE(expression);
}
