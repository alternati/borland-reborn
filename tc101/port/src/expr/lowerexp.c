/* lowerexp.c: from tc101/tcc/src/expr/LOWEREXP.C (overlay ovr095).

   Carried from bc20/port/src/expr/lowerexp.c; the file's other functions are not translated
   yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   MAKE_STEP_CONSTANT (the same but for names and constants).

   Stage 10c part 5 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   LOWER_EXPR_TREE, LOWER_EXPRESSION, LOWER_OP48_TO_TEMP_SYMBOL (1.01: an enum's base type
   in its type record).  REAL_ONE_P was BCC.EXE's address (DS:09B7); TCC.EXE's 1.0 is at
   DS:0960. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"
#include "stack.h"
#include "fields.h"
#include "token.h"

#define REAL_ONE_P DSPTR(0x0960)      /* the 10-byte real 1.0: TCC.EXE DS:0960 (../tcc/symbols.tsv; bc20/port had BCC.EXE 09B7) */

/* what ++ and -- add: 1.0 for floating types, the target's size for pointers (a long for
   huge pointers), 1 otherwise */
u16 MAKE_STEP_CONSTANT(u16 type)
{
    if (EXPR_FLAGS_AT(TYPE_W(type, TYPE_KIND)) & 2)
        return MAKE_REAL_CONSTANT(type, REAL_ONE_P);
    if (EXPR_FLAGS_AT(TYPE_W(type, TYPE_KIND)) & 0x14)
        return MAKE_INT_CONSTANT(TYPE_W(type, TYPE_KIND) == TK_HUGE_PTR ? LONG_TYPE : INT_TYPE,
                                 TYPE_SIZE(TYPE_W(type, TYPE_TARGET)));
    return MAKE_INT_CONSTANT(type, 1);
}

/* ---- stage 10c part 5: the rest of the file ---- */

#define ENF_ANALYZED 1               /* ../tcc/src/include/SYMKIND.H */
#define ENF_POSTFIX 2
#define FF_NEAR 0x40
#define SC_LOCAL_STATIC 4
#define SYF_USED 4
#define PTM_MEMBER 0x0B

/* a member pointer constant becomes a new static temporary (storage class SC_LOCAL_STATIC),
   with an initialiser record (MINIT_NEXT, MINIT_TARGET the symbol, MINIT_EXPR the packed
   value list) queued on PENDING_INIT_LIST.  The values: the member offset, the virtual
   function index, then the vtable slot data (virtual) or the function's address (after a 0
   for an FF_NEAR function type); a null member pointer is two long zeros */
void LOWER_OP48_TO_TEMP_SYMBOL(u16 expression)
{
    u16 record = POOL_ALLOC_REUSE(INIT_RECORD_POOL_SEG_P, MINIT_RECSIZE);
    MINIT_W(record, MINIT_NEXT) = PENDING_INIT_LIST;
    PENDING_INIT_LIST = record;
    u16 temp = CREATE_TEMP_SYMBOL(MEMBER_PTR_CLASS_TYPE, 1);
    MINIT_W(record, MINIT_TARGET) = temp;
    u16 tsym = MINIT_W(record, MINIT_TARGET);
    SYM_B(tsym, SYM_STORAGE_CLASS) = (SYM_B(tsym, SYM_STORAGE_CLASS) & 7) | (SC_LOCAL_STATIC << 3);
    u16 arguments = 0;
    u16 symbol = EXPR_W(expression, EXPR_SCOPE_CLASS);
    u16 type = SYM_W(symbol, SYM_TYPE);
#define PUSH(value) arguments = MAKE_LIST_NODE((value), arguments)
#define DONE() EXPR_B(arguments, EXPR_NODE_FLAGS) |= ENF_ANALYZED
    if (!symbol) {
        PUSH(MAKE_INT_CONSTANT(LONG_TYPE, 0));
        DONE();
        PUSH(MAKE_INT_CONSTANT(LONG_TYPE, 0));
        DONE();
    } else {
        if (SYM_W(symbol, SYM_VIRTUAL_INDEX)) {
            PUSH(MAKE_INT_CONSTANT(INT_TYPE, 0));
            DONE();
            PUSH(MAKE_INT_CONSTANT(INT_TYPE, (i16)EXPR_W(expression, EXPR_RIGHT)));
        } else {
            if (TYPE_B(type, TYPE_FUNC_FLAGS) & FF_NEAR) {
                PUSH(MAKE_INT_CONSTANT(INT_TYPE, 0));
                DONE();
            }
            PUSH(BUILD_SYMBOL_EXPR(symbol));
        }
        DONE();
        PUSH(MAKE_INT_CONSTANT(INT_TYPE, (i32)SYM_W(symbol, SYM_VIRTUAL_INDEX)));
        DONE();
        PUSH(MAKE_INT_CONSTANT(INT_TYPE, (i16)EXPR_W(expression, EXPR_LEFT)));
        DONE();
    }
#undef PUSH
#undef DONE
    EXPR_W(expression, EXPR_OP) = EOP_SYMBOL;
    EXPR_W(expression, EXPR_LEFT) = MINIT_W(record, MINIT_TARGET);
    EXPR_W(expression, EXPR_SCOPE_CLASS) = 0;
    EXPR_W(expression, EXPR_RIGHT) = 0;
    EXPR_W(expression, EXPR_TYPE) = MEMBER_PTR_CLASS_TYPE;
    u16 packed = PACK_EXPR_TREE(arguments);
    MINIT_W(record, MINIT_EXPR) = packed;
    C0MARK(1);
}

/* the tree lowered for the back end (see the file's role in ../tcc).  1.01 reads an enum's
   base type in its own type record (TAG_ENUM_BASE; 2.0 through TYPE_TAG_BODY) */
u16 LOWER_EXPR_TREE(u16 expression)
{
    STACK_CHECK(LOWER_EXPR_TREE);     /* if(_SP<STACK_FLOOR) REPORT_FATAL(MSG_OUT_MEMORY) */
    u16 result = expression;
    if (!result)
        return result;
    EXPR_W(result, EXPR_QUAL_FLAGS) = 0;
    u16 type = EXPR_W(result, EXPR_TYPE);
    if (TYPE_W(type, TYPE_KIND) == TK_ENUM)
        EXPR_W(result, EXPR_TYPE) = TYPE_W(type, TAG_ENUM_BASE);
    else if (TYPE_W(type, TYPE_KIND) == TK_NEAR_PTR && TYPE_B(type, TYPE_PTR_MODE) == PTM_MEMBER &&
             TYPE_W(TYPE_W(type, TYPE_TARGET), TYPE_KIND) == TK_FUNCTION)
        EXPR_W(result, EXPR_TYPE) = MEMBER_PTR_CLASS_TYPE;
#define LOWER(field) do { u16 t_ = LOWER_EXPR_TREE(EXPR_W(expression, field)); EXPR_W(result, field) = t_; } while (0)
    switch (EXPR_W(result, EXPR_OP)) {
    case EOP_ERROR: case EOP_CONST: case EOP_REAL: case EOP_AUTO: case EOP_ELLIPSIS: case EOP_BITFIELD: case EOP_MEMBER:
        break;
    case EOP_ADDRESS_OF:
        EXPR_W(result, EXPR_OP) = EOP_DEREF;
        LOWER(EXPR_LEFT);
        break;
    case EOP_DOT: {
        u16 child = EXPR_W(expression, EXPR_RIGHT);
        u8 low = EXPR_B(child, EXPR_MEMB_BIT_SHIFT), high = EXPR_B(child, EXPR_MEMB_BIT_WIDTH);
        FREE_EXPR_NODE(child);
        EXPR_W(result, EXPR_OP) = EOP_BITFIELD;
        u16 left = LOWER_EXPRESSION(EXPR_W(expression, EXPR_LEFT));
        EXPR_W(result, EXPR_LEFT) = left;
        EXPR_B(result, EXPR_BIT_WIDTH) = high;
        EXPR_B(result, EXPR_BIT_SHIFT) = low;
        break;
    }
    case EOP_MEMBER_PTR:
        LOWER_OP48_TO_TEMP_SYMBOL(expression);
        /* it is now a symbol */
        /* fall through */
    case EOP_SYMBOL: {
        u16 sym = EXPR_W(expression, EXPR_LEFT);
        switch (SYM_B(sym, SYM_STORAGE_CLASS) >> 3) {
        case 5: case 6:             /* SC_AUTO, SC_PARAM */
            EXPR_W(result, EXPR_OP) = EOP_AUTO;
            break;
        case 1: case 2: case 3:     /* SC_GLOBAL, SC_EXTERN, SC_STATIC */
            SYM_B(sym, SYM_FLAGS) |= SYF_USED;
            break;
        case 7: {                   /* SC_PSEUDO_REG */
            EXPR_W(result, EXPR_OP) = EOP_REGISTER;
            u16 prepared = PREPARE_SYMBOL(EXPR_W(expression, EXPR_LEFT));
            u16 segment = (u16)CALL_FAR(GET_SYMBOL_SEGMENT_HOOK, A16(prepared));
            EXPR_W(result, EXPR_RIGHT) = segment;
            break;
        }
        }
        u16 prepared = PREPARE_SYMBOL(EXPR_W(expression, EXPR_LEFT));
        EXPR_W(result, EXPR_LEFT) = prepared;
        u16 flags = GET_PREPARED_FLAGS(EXPR_W(result, EXPR_LEFT));
        EXPR_W(result, EXPR_QUAL_FLAGS) = flags;
        break;
    }
    case EOP_CALL: {   /* a call: lower callee and arguments, then reverse the argument cells */
        LOWER(EXPR_LEFT);
        LOWER(EXPR_RIGHT);
        if (!EXPR_W(result, EXPR_RIGHT))
            break;
        u16 node = EXPR_W(result, EXPR_RIGHT), previous = EXPR_W(node, EXPR_LEFT);
        if (!previous)
            EXPR_W(result, EXPR_RIGHT) = EXPR_W(node, EXPR_RIGHT);
        else {
            u16 next = EXPR_W(previous, EXPR_LEFT);
            EXPR_W(previous, EXPR_LEFT) = EXPR_W(node, EXPR_RIGHT);
            node = previous;
            while (next) {
                previous = next;
                next = EXPR_W(previous, EXPR_LEFT);
                EXPR_W(previous, EXPR_LEFT) = node;
                node = previous;
            }
            EXPR_W(result, EXPR_RIGHT) = node;
        }
        break;
    }
    case EOP_ASSIGN:   /* an array assignment is a block copy: a struct assignment */
        LOWER(EXPR_RIGHT);
        LOWER(EXPR_LEFT);
        if (TYPE_W(EXPR_W(result, EXPR_TYPE), TYPE_KIND) == TK_ARRAY) {
            EXPR_W(result, EXPR_KIND) = TK_STRUCT;
            EXPR_W(EXPR_W(result, EXPR_RIGHT), EXPR_KIND) = TK_STRUCT;
            EXPR_W(EXPR_W(result, EXPR_LEFT), EXPR_KIND) = TK_STRUCT;
            EXPR_B(result, EXPR_NODE_FLAGS) = 0;
            EXPR_B(result, EXPR_NODE_FLAGS2) = 0;
            return result;
        }
        break;
    case EOP_INC:
    case EOP_DEC: {
        int inc = EXPR_W(result, EXPR_OP) == EOP_INC, post = EXPR_B(expression, EXPR_NODE_FLAGS) & ENF_POSTFIX;
        EXPR_W(result, EXPR_OP) = inc ? (post ? EOP_POSTINC : EOP_ADD_ASSIGN) : (post ? EOP_POSTDEC : EOP_SUB_ASSIGN);
        LOWER(EXPR_LEFT);
        u16 step = LOWER_EXPR_TREE(MAKE_STEP_CONSTANT(EXPR_W(EXPR_W(expression, EXPR_LEFT), EXPR_TYPE)));
        EXPR_W(result, EXPR_RIGHT) = step;
        break;
    }
    case EOP_CAST:
        LOWER(EXPR_LEFT);
        break;
    case EOP_SUB:   /* pointer - pointer */
        if ((EXPR_FLAGS_AT(TYPE_W(EXPR_W(EXPR_W(expression, EXPR_LEFT), EXPR_TYPE), TYPE_KIND)) & KF_PTR_OR_SEG) &&
            (EXPR_FLAGS_AT(TYPE_W(EXPR_W(EXPR_W(expression, EXPR_RIGHT), EXPR_TYPE), TYPE_KIND)) & KF_PTR_OR_SEG))
            EXPR_W(result, EXPR_OP) = EOP_PTR_DIFF;
        /* fall through */
    default:
        LOWER(EXPR_RIGHT);
        LOWER(EXPR_LEFT);
        break;
    }
#undef LOWER
    EXPR_B(result, EXPR_NODE_FLAGS) = 0;
    EXPR_B(result, EXPR_NODE_FLAGS2) = 0;
    if (EXPR_W(result, EXPR_OP))
        EXPR_W(result, EXPR_KIND) = TYPE_W(EXPR_W(result, EXPR_TYPE), TYPE_KIND);
    return result;
}

/* the entry: lower the expression for the back end */
u16 LOWER_EXPRESSION(u16 expression)
{
    return LOWER_EXPR_TREE(expression);
}
