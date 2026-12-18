/* inlinexp.c: from tc101/tcc/src/expr/INLINEXP.C (overlay ovr090): the expansion of calls to
   C++ inline functions (and compiler-made special members) into the calling expression.
   EXPAND_INLINE_CALL is reached from CHECK_CALL_ARGUMENTS.  The body was saved as tokens;
   REPLAY_FUNCTION_BODY seeks the token stream to it and parses it again with a statement
   parser that makes one expression of it: an expression statement becomes (void)e, a block a
   comma list, a declaration its initialisation, "return e" a cast of e to the return type (&e
   for a reference) after which the path is dead, "if" cond ? a : b (when only one branch
   returns, the statements after the if go into the other).  Then BIND_INLINE_PARAMETERS puts
   the call's arguments in for the parameters, directly (a copy) when used at most once or
   trivial, else through a temporary.  Constructors and destructors get extra work.
   INLINE_FUNCTION_STACK lists the functions being expanded, so that a recursive call stays a
   call.

   The statement context is a 6-byte structure passed by pointer (+0 returned: a return was
   seen on this path; +1 the return type; +3 returns a reference; +4 the conditionals that
   still need the code after them), and the binding table a 9Fh-byte one (17 entries of 9
   bytes: +0 name, +2 type, +4 value, +6 temporary, +8 by reference; +99h count, +9Bh setup
   list, +9Dh result), both in the scratch area.  The flags the PARSE_INLINE_* functions give
   mean "this part contains a return".

   PARSE_INLINE_STATEMENT returns an unset register for a stray "else" or a token that cannot
   start a statement; the port returns 0 there (README, decisions for the native build).
   SUBSTITUTE_PARAMETERS' "out of memory" stack check is STACK_CHECK (stack.h).

   Carried from bc20/port/src/expr/inlinexp.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): MAKE_RVALUE (the source the same); FIND_LVALUE_SYMBOL,
   FINISH_CONSTRUCTOR_BODY, SAVE_THIS_ARG_IN_TEMP (the source the same but for names and
   constants); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   ASSIGNS_TO_THIS, EXPAND_FUNCTION_BODY, EXPAND_SPECIAL_MEMBER_BODY,
   PARSE_INLINE_STATEMENTS, SUBSTITUTE_PARAMETERS (the same but for names and constants).

   1.01: EXPAND_FUNCTION_BODY's "{ expected" is MSG_EXPECTED_216 (215 in 1.01; bc20/port
   wrote 2.0's D8h). SUBSTITUTE_PARAMETERS' stack check is TCC's (892Ch, stack.h).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   IS_TRIVIAL_ARGUMENT, REPLAY_FUNCTION_BODY (the same but for names and constants);
   PARSE_INLINE_BLOCK (the source the same).

   1.01: REPLAY_FUNCTION_BODY: TOK_NONE 81h, the token record 20 bytes; the parameter map's
   entries (struct C25Entry) are 10 bytes under -a and its count, list and result at AAh,
   ACh, AEh (2.0: 9; 99h, 9Bh, 9Dh).

   Stage 10c part 4 carries SUBSTITUTE_PARAMETER and SUBSTITUTE_LVALUE_PARAM (set aside in
   part 3), and param_index, 1.01's static EXPR_REGISTER_NEED (ovr090:04AB): the parameter's
   index in the map, a call where bc20/port's C has the lookup inline; the recorder runs
   through it (record.py RUN_THROUGH), its name being another function's in protos.h.

   Stage 10c part 5 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   BIND_INLINE_PARAMETERS, CHECK_RECURSIVE_EXPANSION, EXPAND_CONSTRUCTOR_BODY,
   EXPAND_DESTRUCTOR_BODY, EXPAND_INLINE_CALL, PARSE_INLINE_STATEMENT, with
   1.01's statics COUNT_SYMBOL_USES and PARSE_INLINE_IF (no TCC.EXE symbol, so the recorder
   runs through them; here the statics count_symbol_uses and parse_inline_if).
   1.01: the context is 6 bytes (no temporaries field), the map B0h; an if goes to
   PARSE_INLINE_IF and does not set *flag. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "token.h"
#include "msg.h"
#include "protos.h"
#include "variadic.h"
#include "stack.h"
#include "fields.h"

#define OP(n) EXPR_W((n), EXPR_OP)
#define LEFT(n) EXPR_W((n), EXPR_LEFT)
#define RIGHT(n) EXPR_W((n), EXPR_RIGHT)
#define TYPE_OF(n) EXPR_W((n), EXPR_TYPE)

/* the symbol under an lvalue (the right side of commas, the left of everything else) */
u16 FIND_LVALUE_SYMBOL(u16 node)
{
    while (OP(node) != 1)
        node = OP(node) == EOP_COMMA ? RIGHT(node) : LEFT(node);
    return LEFT(node);
}

/* for a constructor that assigns to this: the call's object argument stored in a new
   temporary (CTOR_THIS_SYMBOL) and *(temp = arg, &this) passed instead, so that the caller
   sees the assignment */
u16 SAVE_THIS_ARG_IN_TEMP(u16 node)
{
    u16 type = TYPE_OF(RIGHT(RIGHT(node)));
    CTOR_THIS_SYMBOL = CREATE_LOCAL_TEMP(TYPE_OF(RIGHT(RIGHT(node))));
    u16 list = MAKE_BINARY_NODE(5, MAKE_SYMBOL_NODE(CTOR_THIS_SYMBOL), RIGHT(RIGHT(node)));
    list = JOIN_COMMA_EXPR(list, MAKE_ADDRESS_OF(BUILD_THIS_NODE(CTOR_THIS_SYMBOL)));
    u16 object = ANALYZE_AND_DECAY(MAKE_UNARY_NODE(0x18, list), 0);
    RIGHT(RIGHT(node)) = object;
    EXPR_W(RIGHT(RIGHT(node)), EXPR_TYPE) = type;
    return node;
}

/* an expanded constructor body *list completed: when the object argument is a null
   pointer (construct on the heap) the body runs only if BUILD_THIS_ALLOCATION succeeds;
   member initialisers go in front; the value of the whole is "this".  flag: the class
   probably assigns to this (TAG_CLASS_FLAGS 2) */
void FINISH_CONSTRUCTOR_BODY(u8 flag, farptr list, farptr call)
{
    u16 mark = scratch_mark();
    farptr changed = scratch_alloc(2);
    B(changed) = 0;
    u16 node = RIGHT(RIGHT(W(call)));
    if (OP(node) == 0x35) {
        u16 left = CHECK_NULL_CONSTANT(LEFT(node), changed);
        LEFT(node) = left;
    } else if (OP(node) == EOP_ADDR && OP(LEFT(node)) == EOP_DEREF) {
        u16 left = CHECK_NULL_CONSTANT(LEFT(LEFT(node)), changed);
        LEFT(LEFT(node)) = left;
    }
    u8 null_object = B(changed);
    scratch_release(mark);
    if (flag && ASSIGNS_TO_THIS(W(list)))
        W(call) = SAVE_THIS_ARG_IN_TEMP(W(call));
    else {
        if (null_object) {
            node = BUILD_THIS_ALLOCATION(CTOR_THIS_SYMBOL, CURRENT_CLASS_TYPE);
            W(list) = JOIN_COMMA_EXPR(MEMBER_INIT_EXPR, W(list));
            W(list) = MAKE_CONDITIONAL_NODE(0x6B, node, W(list), MAKE_INT_CONSTANT(INT_TYPE, 0));
        } else {
            W(list) = JOIN_COMMA_EXPR(MEMBER_INIT_EXPR, W(list));
            if (flag && ASSIGNS_TO_THIS(MEMBER_INIT_EXPR))
                W(call) = SAVE_THIS_ARG_IN_TEMP(W(call));
        }
        MEMBER_INIT_EXPR = 0;
    }
    W(list) = JOIN_COMMA_EXPR(W(list), BUILD_THIS_NODE(CTOR_THIS_SYMBOL));
}

/* the expanded body made no lvalue ("0," in front), so that the call cannot be assigned */
u16 MAKE_RVALUE(u16 list)
{
    if (IS_LVALUE(list))
        list = JOIN_COMMA_EXPR(MAKE_INT_CONSTANT(INT_TYPE, 0), list);
    return list;
}

#define LOOKAHEAD_KIND W(TOKEN_TYPE_P)

static u16 peek_kind(void)
{
    PEEK_TOKEN();
    return LOOKAHEAD_KIND;
}

/* statements and declarations up to the end of the block (while the token can start
   one, TYPE_FLAGS 108h) joined with commas; *flag set when one of them returns */
u16 PARSE_INLINE_STATEMENTS(farptr flag, farptr context)
{
    u16 list = 0;
    B(flag) = 0;
    while (TYPE_FLAGS_AT(CURRENT_TOKEN) & 0x108) {
        u16 item;
        if (TOKEN_IS_TYPE_START_BODY(CURRENT_TOKEN_RECORD_P) && peek_kind() != 0x67 && peek_kind() != 1) {
            IN_ERROR_RECOVERY = 0;
            item = PARSE_DECLARATION(1);
        } else {
            u16 mark = scratch_mark();
            farptr sub = scratch_alloc(2);
            item = PARSE_INLINE_STATEMENT(sub, context);
            if (B(sub))
                B(flag) = 1;
            scratch_release(mark);
        }
        list = JOIN_COMMA_EXPR(list, item);
    }
    return list;
}

/* every parameter use in the body substituted; the targets of assignments, ++, -- and &
   through SUBSTITUTE_LVALUE_PARAM */
u16 SUBSTITUTE_PARAMETERS(u16 node, farptr map)
{
    STACK_CHECK(SUBSTITUTE_PARAMETERS);     /* if(_SP<0x892C) REPORT_FATAL(MSG_OUT_MEMORY): stack.h */
    if (!node || OP(node) == 0)
        return node;
    if (OP(node) == 1)
        return SUBSTITUTE_PARAMETER(node, map);
    if (EXPR_OP_FLAGS_AT(OP(node)) & 4)
        return node;
    u16 operand;
    if (OP(node) == EOP_INC || OP(node) == EOP_DEC ||
        (EXPR_I(node, EXPR_OP) >= EOP_ASSIGN && EXPR_I(node, EXPR_OP) <= EOP_XOR_ASSIGN))
        operand = SUBSTITUTE_LVALUE_PARAM(LEFT(node), map, 1);
    else if (OP(node) == EOP_ADDR && OP(LEFT(node)) == 1)
        operand = SUBSTITUTE_LVALUE_PARAM(LEFT(node), map, 0);
    else
        operand = SUBSTITUTE_PARAMETERS(LEFT(node), map);
    LEFT(node) = operand;
    operand = SUBSTITUTE_PARAMETERS(RIGHT(node), map);
    RIGHT(node) = operand;
    return node;
}

/* the statements of a body in braces, with a flag slot of their own */
static u16 body_statements(farptr context)
{
    u16 mark = scratch_mark();
    farptr sub = scratch_alloc(2);
    u16 body = PARSE_INLINE_STATEMENTS(sub, context);
    scratch_release(mark);
    return body;
}

/* an ordinary inline function's body ({ expected), with the call's arguments bound */
u16 EXPAND_FUNCTION_BODY(u16 call, farptr context)
{
    IN_ERROR_RECOVERY = 0;
    TREE_INVOKE(5, MSG_EXPECTED_216, 0, 0);
    BLOCK_NEST_LEVEL++;
    u16 body = body_statements(context);
    if (!body)
        body = MAKE_INT_CONSTANT(INT_TYPE, 0);
    return BIND_INLINE_PARAMETERS(call, body);
}

/* 1 when the tree assigns to the "this" symbol (CTOR_THIS_SYMBOL), the old C++ way for a
   constructor to choose its own storage */
u8 ASSIGNS_TO_THIS(u16 node)
{
    if (!node || OP(node) == 0 || (EXPR_OP_FLAGS_AT(OP(node)) & 4))
        return 0;
    if ((OP(node) == EOP_ASSIGN || OP(node) == 5) && LEFT(node) && OP(LEFT(node)) == 1 &&
        (EXPR_B(LEFT(node), EXPR_NODE_FLAGS) & 1))
        return LEFT(LEFT(node)) == CTOR_THIS_SYMBOL;
    return ASSIGNS_TO_THIS(LEFT(node)) || ASSIGNS_TO_THIS(RIGHT(node));
}

/* FINISH_CONSTRUCTOR_BODY with the body and call in slots of their own */
static void finish_constructor(u8 flag, u16 *body, u16 *call)
{
    u16 mark = scratch_mark();
    farptr slots = scratch_alloc(4);
    W(slots) = *body;
    W(fp_add(slots, 2)) = *call;
    FINISH_CONSTRUCTOR_BODY(flag, slots, fp_add(slots, 2));
    *body = W(slots);
    *call = W(fp_add(slots, 2));
    scratch_release(mark);
}

/* a compiler-made special member expanded (its body from BUILD_SPECIAL_MEMBER_BODY, not
   from saved tokens) */
u16 EXPAND_SPECIAL_MEMBER_BODY(u16 call)
{
    u16 body = BUILD_SPECIAL_MEMBER_BODY(LEFT(LEFT(call)));
    if (SYM_W(LEFT(LEFT(call)), SYM_FUNC_KIND) == 3)
        finish_constructor(0, &body, &call);
    body = ANALYZE_AND_DECAY(BIND_INLINE_PARAMETERS(call, body), 0);
    POP_SCOPE(1);
    return body;
}

/* 1 for arguments cheap enough to repeat: symbols, constants, member pointer constants
   (48h) and &symbol */
u8 IS_TRIVIAL_ARGUMENT(u16 node)
{
    switch (OP(node)) {
    case 1: case EOP_CONST: case 3: case 0x48:
        return 1;
    case EOP_ADDR:
        return OP(LEFT(node)) == 1;
    default:
        return 0;
    }
}

/* { ... } as a comma list, the block's scope closed */
u16 PARSE_INLINE_BLOCK(farptr flag, farptr context)
{
    if (CURRENT_TOKEN == TOK_LBRACE)
        ADVANCE_TOKEN();
    BLOCK_NEST_LEVEL++;
    u16 result = PARSE_INLINE_STATEMENTS(flag, context);
    if (SCOPE_W(CURRENT_SCOPE, SCOPE_NEST_LEVEL) == BLOCK_NEST_LEVEL)
        POP_SCOPE(1);
    if (CURRENT_TOKEN == TOK_RBRACE)
        ADVANCE_TOKEN();
    BLOCK_NEST_LEVEL--;
    return result;
}

/* the statement context */
#define CTX_RETURNED(c) B(c)

#define TOKEN_RECORD_SIZE 20    /* 1.01: 20 bytes (2.0: 19) */

#define BCC_TREE_SPECIAL W(BCC_TREE_SPECIAL_P)     /* the function being expanded */

#define CURRENT_RECORD_KIND W(CURRENT_TOKEN_RECORD_P)

static void copy_record(farptr to, farptr from)
{
    for (int i = 0; i < TOKEN_RECORD_SIZE; i++)
        B(fp_add(to, i)) = B(fp_add(from, i));
}

/* the lexer state saved, pointed at the saved tokens of the called function's body, the
   body parsed and expanded (constructor, destructor or ordinary function), the lexer put
   back, the result analysed against CURRENT_FUNCTION_TYPE and packed trees made meanwhile
   freed.  A constructor's member initialisers are analysed and kept packed in
   PACKED_INIT_EXPR */
u16 REPLAY_FUNCTION_BODY(u16 call, farptr context)
{
    u16 smark = scratch_mark();
    farptr saved_token = scratch_alloc(TOKEN_RECORD_SIZE), saved_lookahead = scratch_alloc(TOKEN_RECORD_SIZE);
    copy_record(saved_token, CURRENT_TOKEN_RECORD_P);
    copy_record(saved_lookahead, TOKEN_TYPE_P);
    u16 saved_input = CURRENT_FILE_NAME;
    u16 saved_depth = SCOPE_STACK_DEPTH;
    C26_SCOPE_STACK_AT(SCOPE_STACK_DEPTH) = TOKEN_STREAM_HANDLE;
    ++SCOPE_STACK_DEPTH;
    STREAM_SEEK(TOKEN_STREAM_HANDLE, (i16)SYM_W(LEFT(LEFT(call)), SYM_INLINE_POS));
    STREAM_GET_TOKEN(TOKEN_STREAM_HANDLE, CURRENT_TOKEN_RECORD_P);
    CURRENT_TOKEN = CURRENT_RECORD_KIND;
    LOOKAHEAD_KIND = TOK_NONE;
    CTX_RETURNED(context) = 0;
    u16 mark = EXPR_BANK_MARK();
    u16 result = SYM_W(BCC_TREE_SPECIAL, SYM_FUNC_KIND) == 3 ? EXPAND_CONSTRUCTOR_BODY(call, context)
               : SYM_W(BCC_TREE_SPECIAL, SYM_FUNC_KIND) == 4 ? EXPAND_DESTRUCTOR_BODY(call, context)
               : EXPAND_FUNCTION_BODY(call, context);
    if (CURRENT_TOKEN == TOK_RBRACE)
        ADVANCE_TOKEN();
    SCOPE_STACK_DEPTH = saved_depth;
    copy_record(CURRENT_TOKEN_RECORD_P, saved_token);
    CURRENT_TOKEN = CURRENT_RECORD_KIND;
    copy_record(TOKEN_TYPE_P, saved_lookahead);
    CURRENT_FILE_NAME = saved_input;
    scratch_release(smark);
    if (SYM_W(BCC_TREE_SPECIAL, SYM_FUNC_KIND) == 3) {
        MEMBER_INIT_EXPR = ANALYZE_AND_DECAY(MEMBER_INIT_EXPR, VOID_TYPE);
        PACKED_INIT_EXPR = PACK_EXPR_TREE(MEMBER_INIT_EXPR);
        FREE_EXPR_TREE(MEMBER_INIT_EXPR);
    }
    result = ANALYZE_AND_DECAY(result, CURRENT_FUNCTION_TYPE);
    EXPR_BANK_RESET(mark);
    POP_SCOPE(1);
    BLOCK_NEST_LEVEL--;
    return result;
}

/* the binding table */
#define ENTRY(m, i) fp_add((m), (i) * 10)  /* 1.01: struct C25Entry is 10 bytes under -a (2.0: 9) */

#define E_NAME(e) W(e)

#define E_TYPE(e) W(fp_add((e), 2))

#define E_VALUE(e) W(fp_add((e), 4))

#define E_TEMP(e) W(fp_add((e), 6))

#define E_BY_REF(e) B(fp_add((e), 8))

#define MAP_COUNT(m) SW(fp_add((m), 0xAA))   /* 1.01: after 17 10-byte entries (2.0: 99h) */

#define MAP_LIST(m) W(fp_add((m), 0xAC))     /* 1.01 (2.0: 9Bh) */

#define MAP_RESULT(m) W(fp_add((m), 0xAE))   /* 1.01 (2.0: 9Dh) */
#define FLAGS(t) EXPR_FLAGS_AT(TYPE_W((t), TYPE_KIND))

/* the index of the parameter symbol name in the binding table, or -1.  1.01's static far
   EXPR_REGISTER_NEED (ovr090:04AB), renamed in the port: protos.h gives that name to
   FLOWBLK.C's near one (one argument), and the recorder runs through this one
   (tools/record.py, RUN_THROUGH); bc20/port's binding_index, inline in 2.0 */
static i16 param_index(u16 name, farptr map)
{
    i16 index;
    for (index = 0; index < MAP_COUNT(map) && E_NAME(ENTRY(map, index)) != name; index++)
        ;
    if (MAP_COUNT(map) == index)
        index = -1;
    return index;
}

/* a parameter used as an lvalue (assigned, incremented, its address taken): a reference
   parameter or a named object argument is put in directly; otherwise the argument is copied
   once into a temporary that is used instead, since the function may change its copy.  For
   "this" (index 0 in a member function) the temporary becomes the map's result and
   CTOR_THIS_ASSIGNED records flag */
u16 SUBSTITUTE_LVALUE_PARAM(u16 node, farptr map, u8 flag)
{
    if (OP(node) == EOP_DOT) {
        u16 left = SUBSTITUTE_LVALUE_PARAM(LEFT(node), map, flag);
        LEFT(node) = left;
    } else if (OP(node) == EOP_SYMBOL) {
        i16 index = param_index(LEFT(node), map);
        if (index != -1) {
            farptr entry = ENTRY(map, index);
            if ((E_BY_REF(entry) || IS_NAMED_OBJECT_EXPR(E_VALUE(entry))) &&
                (!(EXPR_B(node, EXPR_NODE_FLAGS) & 1) || index || !CURRENT_CLASS_TYPE)) {  /* ENF_ANALYZED */
                if (E_TEMP(entry))
                    LEFT(node) = E_TEMP(entry);
                else {
                    FREE_EXPR_NODE(node);
                    node = COPY_EXPR_TREE(E_VALUE(entry));
                    if (E_BY_REF(entry))
                        EXPR_W(node, EXPR_TYPE) = E_TYPE(entry);
                }
            } else {
                if (!E_TEMP(entry)) {
                    u16 type = E_TYPE(entry);
                    E_TEMP(entry) = CREATE_LOCAL_TEMP(type);
                    u16 symbol = MAKE_SYMBOL_NODE(E_TEMP(entry));
                    u16 copy = COPY_EXPR_TREE(E_VALUE(entry));
                    u16 declaration = MAKE_BINARY_NODE(TOK_OP_INIT, symbol, copy);
                    MAP_LIST(map) = JOIN_COMMA_EXPR(MAP_LIST(map), declaration);
                }
                if (index == 0 && CURRENT_CLASS_TYPE) {
                    MAP_RESULT(map) = E_TEMP(entry);
                    CTOR_THIS_ASSIGNED = flag;
                }
                LEFT(node) = E_TEMP(entry);
            }
        }
    } else
        node = SUBSTITUTE_PARAMETERS(node, map);
    return node;
}

/* one use (a symbol leaf) of a parameter: its temporary, or a copy of the argument.  "this"
   used as an object in a member function is made an address again */
u16 SUBSTITUTE_PARAMETER(u16 node, farptr map)
{
    i16 index = param_index(LEFT(node), map);
    if (index == -1)
        return node;
    SYM_B(LEFT(node), SYM_FLAGS) |= 4;                              /* SYF_USED */
    u8 convert = (EXPR_B(node, EXPR_NODE_FLAGS) & 1) && index == 0 && CURRENT_CLASS_TYPE &&
                 (!(FLAGS(TYPE_OF(node)) & KF_PTR_OR_SEG) || !(TYPE_B(TYPE_OF(node), TYPE_ATTRS) & 0x20));  /* TA_REFERENCE */
    farptr entry = ENTRY(map, index);
    if (E_TEMP(entry)) {
        LEFT(node) = E_TEMP(entry);
        return node;
    }
    FREE_EXPR_NODE(node);
    node = COPY_EXPR_TREE(E_VALUE(entry));
    if (E_BY_REF(entry) && !convert)
        EXPR_W(node, EXPR_TYPE) = E_TYPE(entry);
    if (convert)
        node = MAKE_ADDRESS_OF(CONVERT_TO_RVALUE(node));
    return node;
}

/* ---- stage 10c part 5: the rest of the file's similar functions ---- */
/* 1.01 statics with no TCC.EXE symbol: the recorder runs through them, and the port
   keeps them static under lowercase names (as inlinexp.c's param_index) */
static u16 count_symbol_uses(u16 name, u16 node);
static void parse_inline_if(farptr result, farptr rest, farptr context);


/* struct C25Context in 1.01 (-a): returned at 0, type at 2, by_ref at 4, no temps list
   (2.0: type at 1, by_ref at 3, temps at 4) */
#define CTX_TYPE(c) W(fp_add((c), 2))
#define CTX_BY_REF(c) B(fp_add((c), 4))
#define CTX_SIZE 6
#define MAP_SIZE 0xB0                /* 1.01 (2.0: 9Fh) */
#define RETURN_FORM_SEEN W(RETURN_FORM_SEEN_P)
#define TA_REFERENCE 0x20            /* ../tcc/src/include/SYMKIND.H */
#define TA_CTOR 4
#define SYF_MEMBER 0x10

/* one statement of an inline body as an expression; labels ("name :" and a stray ":")
   are skipped.  0 for dead code (after a return).  1.01: an if gives its result through
   PARSE_INLINE_IF's first pointer (a second one takes the statements it pulled in) and
   does not set *flag */
u16 PARSE_INLINE_STATEMENT(farptr flag, farptr context)
{
    u16 result = 0;     /* unset in the original for "else" and bad tokens */
    u8 saved = CTX_RETURNED(context);
    while ((CURRENT_TOKEN == TOK_IDENT && peek_kind() == TOK_COLON) || CURRENT_TOKEN == TOK_COLON) {
        if (CURRENT_TOKEN != TOK_COLON)
            ADVANCE_TOKEN();
        ADVANCE_TOKEN();
    }
    B(flag) = 0;
    switch (CURRENT_TOKEN) {
    case TOK_SEMICOLON:
        ADVANCE_TOKEN();
        result = MAKE_INT_CONSTANT(INT_TYPE, 0);
        break;
    case TOK_LBRACE:
        result = PARSE_INLINE_BLOCK(flag, context);
        break;
    case TOK_IF: {
        u16 mark = scratch_mark();
        farptr out = scratch_alloc(4);
        W(out) = result;
        parse_inline_if(out, fp_add(out, 2), context);
        result = W(out);
        scratch_release(mark);
        break;
    }
    case TOK_ELSE:
        ADVANCE_TOKEN();
        break;
    case TOK_RETURN:
        if (TYPE_FLAGS_AT(peek_kind()) & EXPR_START_FLAG_MASK) {
            ADVANCE_TOKEN();
            result = PARSE_COMMA_EXPRESSION(TOK_SEMICOLON);
        } else {
            result = MAKE_INT_CONSTANT(INT_TYPE, 0);
            ADVANCE_TOKEN();
        }
        REQUIRE_TOKEN_BODY(TOK_SEMICOLON, MSG_STATEMENT_MISSING_234);
        if (!CTX_RETURNED(context)) {
            result = CTX_BY_REF(context) ? MAKE_UNARY_NODE(TOK_OP_ADDRESS, result) : MAKE_CAST_NODE(CTX_TYPE(context), result);
            B(flag) = 1;
            CTX_RETURNED(context) = 1;
        }
        break;
    case TOK_LPAREN: case TOK_PLUS: case TOK_MINUS: case TOK_STAR: case TOK_AMPERSAND: case TOK_COLON:
    case TOK_NOT: case TOK_TILDE: case TOK_SIZEOF: case TOK_INC: case TOK_DEC:
    case TOK_IDENT: case TOK_INT_CONST: case TOK_FLOAT_CONST: case TOK_STRING:
    case TOK_CHAR_CONST: case TOK_SCOPE: case TOK_DELETE: case TOK_NEW: case TOK_OPERATOR: case TOK_THIS:
        result = MAKE_CAST_NODE(VOID_TYPE, PARSE_COMMA_EXPRESSION(TOK_SEMICOLON));
        REQUIRE_TOKEN_BODY(TOK_SEMICOLON, MSG_STATEMENT_MISSING_234);
        break;
    default:
        SKIP_TO_SYNC_TOKEN(TOK_SEMICOLON);
    }
    if (saved) {
        FREE_EXPR_TREE(result);
        return 0;
    }
    return result;
}

/* the binding table built from the parameters of the function being expanded
   (BCC_TREE_SPECIAL) and the call's arguments, and the body's parameter uses substituted.
   A reference parameter binds the argument as it is; an argument by value that needs
   construction (TA_CTOR) is taken by address.  An argument used more than once and not
   trivial is evaluated first into a temporary (or, a named object, evaluated for its side
   effects and then reused).  Returns (setup, body); MEMBER_INIT_EXPR is substituted too
   when the constructor assigned to "this".  1.01's table entries are 10 bytes (ENTRY) */
u16 BIND_INLINE_PARAMETERS(u16 call, u16 body)
{
    u16 mark = scratch_mark();
    farptr map = scratch_alloc(MAP_SIZE);
    MAP_LIST(map) = 0;
    u16 argument = RIGHT(call);
    MAP_COUNT(map) = 0;
    MAP_RESULT(map) = 0;
    CTOR_THIS_ASSIGNED = 0;
    for (u16 parameter = TYPE_W(SYM_W(BCC_TREE_SPECIAL, SYM_TYPE), TYPE_PARAMS); parameter;
         parameter = FORMAL_W(parameter, FORMAL_NEXT)) {
        farptr entry = ENTRY(map, MAP_COUNT(map));
        MAP_COUNT(map)++;
        E_NAME(entry) = FIND_NAME_IN_LIST(FORMAL_W(parameter, FORMAL_NAME), SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES));
        E_TYPE(entry) = FORMAL_W(parameter, FORMAL_TYPE);
        E_BY_REF(entry) = (FLAGS(E_TYPE(entry)) & KF_PTR_OR_SEG) && (TYPE_B(E_TYPE(entry), TYPE_ATTRS) & TA_REFERENCE);
        u8 reference = (FLAGS(E_TYPE(entry)) & KF_STRUCT) && (TYPE_B(E_TYPE(entry), TYPE_ATTRS) & TA_CTOR);
        if (reference) {
            u16 by_address = ANALYZE_AND_DECAY(MAKE_UNARY_NODE(TOK_STAR, RIGHT(argument)), 0);
            RIGHT(argument) = by_address;
        }
        u16 simplified = SIMPLIFY_EXPRESSION(RIGHT(argument), 0);
        RIGHT(argument) = simplified;
        E_VALUE(entry) = RIGHT(argument);
        if (count_symbol_uses(E_NAME(entry), body) > 1 && !IS_TRIVIAL_ARGUMENT(E_VALUE(entry))) {
            if (IS_NAMED_OBJECT_EXPR(E_VALUE(entry))) {
                E_TEMP(entry) = FIND_LVALUE_SYMBOL(E_VALUE(entry));
                MAP_LIST(map) = JOIN_COMMA_EXPR(MAP_LIST(map), COPY_EXPR_TREE(E_VALUE(entry)));
            } else {
                E_TEMP(entry) = CREATE_LOCAL_TEMP(E_TYPE(entry));
                u16 symbol = MAKE_SYMBOL_NODE(E_TEMP(entry));
                u16 copy = COPY_EXPR_TREE(E_VALUE(entry));
                MAP_LIST(map) = JOIN_COMMA_EXPR(MAP_LIST(map), MAKE_BINARY_NODE(TOK_OP_INIT, symbol, copy));
            }
        } else
            E_TEMP(entry) = 0;
        argument = LEFT(argument);
    }
    if (body)
        body = SUBSTITUTE_PARAMETERS(body, map);
    u16 result = JOIN_COMMA_EXPR(MAP_LIST(map), body);
    if (CTOR_THIS_ASSIGNED && MEMBER_INIT_EXPR) {
        MAP_LIST(map) = 0;
        MEMBER_INIT_EXPR = SUBSTITUTE_PARAMETERS(MEMBER_INIT_EXPR, map);
    }
    scratch_release(mark);
    return result;
}

/* an inline constructor's member initialiser list and body, with the arguments bound.
   1.01 reads the class flags byte in the class's own type record (TAG_CLASS_FLAGS; 2.0
   through TYPE_TAG_BODY) */
u16 EXPAND_CONSTRUCTOR_BODY(u16 call, farptr context)
{
    CTOR_DTOR_MODE = 1;
    IN_ERROR_RECOVERY = 0;
    CTOR_THIS_SYMBOL = FIND_NAME_IN_LIST(THIS_NAME, SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES));
    u8 member = (TYPE_B(CURRENT_CLASS_TYPE, TAG_CLASS_FLAGS) & TAGF_SIMPLE_BASES) != 0;
    u16 name = FIND_NAME_IN_LIST(VTABLE_PTR_NAME, SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES));
    MEMBER_INIT_EXPR = PARSE_MEMBER_INITIALIZERS(member, name);
    TREE_INVOKE(TOK_LBRACE, MSG_EXPECTED_216, 0, 0);
    BLOCK_NEST_LEVEL++;
    u16 body = body_statements(context);
    CTOR_THIS_ASSIGNED = 0;
    CTOR_CHECK_THIS_ASSIGN = member;
    finish_constructor(member, &body, &call);
    return BIND_INLINE_PARAMETERS(call, body);
}

/* an inline destructor's body with the member and base destructor calls appended (the
   delete flag parameter passed on), all guarded by "this != 0" */
u16 EXPAND_DESTRUCTOR_BODY(u16 call, farptr context)
{
    CTOR_DTOR_MODE = 2;
    u16 name = FIND_NAME_IN_LIST(THIS_NAME, SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES));
    u16 alias = FIND_NAME_IN_LIST(OPERATOR_DELETE_NAME, SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES));
    IN_ERROR_RECOVERY = 0;
    TREE_INVOKE(TOK_LBRACE, MSG_EXPECTED_216, 0, 0);
    BLOCK_NEST_LEVEL++;
    u16 body = body_statements(context);
    body = JOIN_COMMA_EXPR(body, BUILD_DESTRUCTOR_BODY(CURRENT_CLASS_TYPE, name, ASSIGNS_TO_THIS(body), alias));
    u16 value = BUILD_THIS_NODE(name);
    u16 result = MAKE_CONDITIONAL_NODE(TOK_OP_SELECT, value, body, MAKE_INT_CONSTANT(VOID_TYPE, 0));
    CTOR_CHECK_THIS_ASSIGN = (TYPE_B(CURRENT_CLASS_TYPE, TAG_CLASS_FLAGS) & TAGF_SIMPLE_BASES) != 0;
    return BIND_INLINE_PARAMETERS(call, result);
}

/* 1 when symbol is already being expanded; else pushed on INLINE_FUNCTION_STACK */
u8 CHECK_RECURSIVE_EXPANSION(u16 symbol)
{
    if (LIST_CONTAINS_VALUE(symbol, INLINE_FUNCTION_STACK))
        return 1;
    INLINE_FUNCTION_STACK = LIST_CONS(INLINE_FUNCTION_STACK, symbol);
    return 0;
}

/* the call node replaced by the expanded body of the called inline function, analysed.
   A recursive call stays a call: the function is queued for normal compilation and loses
   its "expand" flag (SYMF_INLINE_ACTIVE; 1.01's SYM_FUNC_FLAGS is a byte).  Otherwise the
   current function's context is saved, a scope with the callee's parameters opened, the
   body expanded, and all put back */
u16 EXPAND_INLINE_CALL(u16 node)
{
    u16 function = LEFT(LEFT(node));
    if (CHECK_RECURSIVE_EXPANSION(function)) {
        QUEUE_DEFERRED_SYMBOL(function);
        SYM_B(function, SYM_FUNC_FLAGS) &= (u8)~SYMF_INLINE_ACTIVE;
        node = ANALYZE_AND_DECAY(node, TYPE_W(SYM_W(function, SYM_TYPE), TYPE_TARGET));
        if (OP(node) == EOP_CALL)
            SYM_B(LEFT(LEFT(node)), SYM_FUNC_FLAGS) |= SYMF_INLINE_ACTIVE;
        return node;
    }
    INLINE_EXPANSION_DEPTH++;
    u16 saved_class_type = CURRENT_CLASS_TYPE;
    function = BCC_TREE_SPECIAL;
    u16 saved_root = CURRENT_FUNCTION_TYPE;
    u16 saved_ctor_mode = CTOR_DTOR_MODE;
    u16 saved_this_symbol = CTOR_THIS_SYMBOL;
    u8 saved_this_assigned = CTOR_THIS_ASSIGNED;
    u8 saved_check_this = CTOR_CHECK_THIS_ASSIGN;
    u16 saved_packed_init = PACKED_INIT_EXPR;
    PUSH_SCOPE(1);
    SCOPE_W(CURRENT_SCOPE, SCOPE_ENTER_BLOCK) = SCOPE_W(SCOPE_W(CURRENT_SCOPE, SCOPE_PARENT), SCOPE_ENTER_BLOCK);
    BCC_TREE_SPECIAL = LEFT(LEFT(node));
    u8 is_inline = (SYM_B(BCC_TREE_SPECIAL, SYM_INLINE_ACCESS) & 3) == 2;
    CURRENT_CLASS_TYPE = (SYM_B(BCC_TREE_SPECIAL, SYM_FLAGS) & SYF_MEMBER) ? SYM_W(SYM_W(BCC_TREE_SPECIAL, SYM_OWNER_CLASS), SYM_TYPE) : 0;
    CURRENT_FUNCTION_TYPE = SYM_W(BCC_TREE_SPECIAL, SYM_TYPE);
    CTOR_DTOR_MODE = 0;
    CTOR_THIS_ASSIGNED = 0;
    CTOR_CHECK_THIS_ASSIGN = 0;
    PACKED_INIT_EXPR = 0;
    for (u16 cache = CACHE_HEAD; cache; cache = FNCACHE_W(cache, FNCACHE_NEXT))
        if (FNCACHE_W(cache, FNCACHE_FUNCTION) == BCC_TREE_SPECIAL) {
            RETURN_FORM_SEEN = FNCACHE_W(cache, FNCACHE_LIST);
            break;
        }
    u16 mark = scratch_mark();
    farptr context = scratch_alloc(CTX_SIZE);
    CTX_TYPE(context) = TYPE_W(CURRENT_FUNCTION_TYPE, TYPE_TARGET);
    u16 function_type = TYPE_W(CURRENT_FUNCTION_TYPE, TYPE_PARAMS);
    if (EXPR_FLAGS_AT(TYPE_W(TYPE_W(CURRENT_FUNCTION_TYPE, TYPE_TARGET), TYPE_KIND)) & KF_STRUCT)
        DECLARE_HIDDEN_RETURN_PARAM(CURRENT_FUNCTION_TYPE, 1);
    DECLARE_PARAMETERS(function_type, 1);
    CTOR_THIS_SYMBOL = LOOKUP_NAME(THIS_NAME);
    CTX_BY_REF(context) = (FLAGS(CTX_TYPE(context)) & KF_PTR_OR_SEG) && (TYPE_B(CTX_TYPE(context), TYPE_ATTRS) & TA_REFERENCE);
    if (CTX_BY_REF(context))
        CTX_TYPE(context) = TYPE_W(CTX_TYPE(context), TYPE_TARGET);
    u16 body;
    if (is_inline)
        body = EXPAND_SPECIAL_MEMBER_BODY(node);
    else {
        SCOPE_W(CURRENT_SCOPE, SCOPE_NEST_LEVEL)++;
        body = REPLAY_FUNCTION_BODY(node, context);
    }
    FREE_EXPR_TREE(node);
    body = CTX_BY_REF(context) ? MAKE_UNARY_NODE(TOK_STAR, body) : MAKE_RVALUE(body);
    scratch_release(mark);
    node = ANALYZE_AND_DECAY(body, 0);
    CURRENT_CLASS_TYPE = saved_class_type;
    BCC_TREE_SPECIAL = function;
    CURRENT_FUNCTION_TYPE = saved_root;
    CTOR_DTOR_MODE = saved_ctor_mode;
    CTOR_THIS_SYMBOL = saved_this_symbol;
    CTOR_THIS_ASSIGNED = saved_this_assigned;
    CTOR_CHECK_THIS_ASSIGN = saved_check_this;
    PACKED_INIT_EXPR = saved_packed_init;
    INLINE_EXPANSION_DEPTH--;
    u16 pending = INLINE_FUNCTION_STACK;
    INLINE_FUNCTION_STACK = CONS_W(INLINE_FUNCTION_STACK, CONS_NEXT);
    LIST_CELL_FREE(pending);
    return node;
}

/* ---- the two helpers with no TCC.EXE symbol (checked through their callers) ---- */

/* the number of leaves in the tree naming symbol name (not below EXPR_OP_FLAGS 4
   operators) */
static u16 count_symbol_uses(u16 name, u16 node)
{
    if (!node || OP(node) == EOP_ERROR)
        return 0;
    if (OP(node) == EOP_SYMBOL)
        return LEFT(node) == name;
    if (EXPR_OP_FLAGS_AT(OP(node)) & 4)
        return 0;
    return count_symbol_uses(name, LEFT(node)) + count_symbol_uses(name, RIGHT(node));
}

/* "if (cond) stmt [else stmt]" as cond ? then : else (missing arms 0) in *result.  If only
   the else arm returns the arms are swapped and the condition negated.  When the then arm
   returns and the else arm does not, the statements after the if are parsed into the else
   arm and also given in *rest, so that an enclosing if can append a copy of them to its
   other arm.  A dead if (after a return) is parsed and dropped.  1.01's whole handling of
   pending statements (2.0's PARSE_INLINE_IF, APPEND_EXPR_CHAIN, APPEND_TAIL_TO_BRANCHES and
   the context's temps list differ); its locals whose addresses are passed are in the
   scratch area */
static void parse_inline_if(farptr result, farptr rest, farptr context)
{
    u16 mark = scratch_mark();
    farptr then_part = scratch_alloc(2), else_part = scratch_alloc(2);
    farptr then_rest = scratch_alloc(2), else_rest = scratch_alloc(2);
    farptr then_flag = scratch_alloc(1), else_flag = scratch_alloc(1);
    W(rest) = 0;
    u8 saved = CTX_RETURNED(context);
    B(then_flag) = 0;
    B(else_flag) = 0;
    W(then_rest) = 0;
    W(else_rest) = 0;
    IN_ERROR_RECOVERY = 0;
    ADVANCE_TOKEN();
    TREE_INVOKE(TOK_LPAREN, MSG_STATEMENT_MISSING, FP_SEG(STR_IF_2_P), FP_OFF(STR_IF_2_P));
    u16 condition = PARSE_COMMA_EXPRESSION(TOK_RPAREN);
    TREE_INVOKE(TOK_RPAREN, MSG_STATEMENT_MISSING_63, FP_SEG(STR_IF_2_P), FP_OFF(STR_IF_2_P));
    if (CURRENT_TOKEN == TOK_IF)
        parse_inline_if(then_part, then_rest, context);
    else
        W(then_part) = PARSE_INLINE_STATEMENT(then_flag, context);
    CTX_RETURNED(context) = saved;
    W(else_part) = 0;
    if (CURRENT_TOKEN == TOK_ELSE) {
        ADVANCE_TOKEN();
        IN_ERROR_RECOVERY = 0;
        if (CURRENT_TOKEN == TOK_IF)
            parse_inline_if(else_part, else_rest, context);
        else
            W(else_part) = PARSE_INLINE_STATEMENT(else_flag, context);
        CTX_RETURNED(context) = saved;
    }
    if (B(else_flag) && !B(then_flag)) {
        u16 swap = W(then_part);
        W(then_part) = W(else_part);
        W(else_part) = swap;
        swap = W(then_rest);
        W(then_rest) = W(else_rest);
        W(else_rest) = swap;
        condition = MAKE_UNARY_NODE(TOK_NOT, condition);
        B(then_flag) = 1;
        B(else_flag) = 0;
    }
    W(then_part) = JOIN_COMMA_EXPR(W(then_part), COPY_EXPR_TREE(W(else_rest)));
    W(rest) = W(else_rest);
    if (B(then_flag)) {
        if (B(else_flag))
            CTX_RETURNED(context) = 1;
        else {
            W(rest) = PARSE_INLINE_STATEMENTS(else_flag, context);
            W(else_part) = JOIN_COMMA_EXPR(W(else_part), W(rest));
        }
    }
    if (saved) {
        W(result) = 0;
        FREE_EXPR_TREE(condition);
        scratch_release(mark);
        return;
    }
    if (!W(then_part))
        W(then_part) = MAKE_INT_CONSTANT(INT_TYPE, 0);
    if (!W(else_part))
        W(else_part) = MAKE_INT_CONSTANT(INT_TYPE, 0);
    W(result) = MAKE_CONDITIONAL_NODE(TOK_OP_SELECT, condition, W(then_part), W(else_part));
    scratch_release(mark);
}
