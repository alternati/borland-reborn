/* cdecl.c: from tc101/tcc/src/parser/CDECL.C (overlay ovr124): declarations in the C front end
   (COMPILE_C_SOURCE, for .c files).  BCC_STATEMENT_MAIN is the top of the C parse: it reads
   external declarations until the end of the input.  A declaration is specifiers
   (BCC_STMT_BUILD: storage class, type keywords, struct/union/enum bodies, typedef names,
   modifiers), then a list of declarators (BCC_STMT_PARSE_NEXT), each declared with
   DECLARE_SYMBOL and perhaps initialised (STINIT for static data written as bytes,
   BCC_STMT_FINISH_NEAR for locals initialised by code).  A function declarator followed by '{'
   is a definition (BCC_STMT_MEMBER_NEAR), whose body goes to PARSE_BLOCK_BODY (STMTC.C).
   Local declarations at the start of a block come through BCC_STMT_DECL_PARSE.

   Tokens come straight from the lexer (next_token, one token of push-back); names and constant
   values are in TOKEN_CONST_VALUE.  Symbols are C symbol records (CSYM_*) in the scopes
   C_GLOBAL_SCOPE, C_FUNCTION_SCOPE and the block scope C_DECL_SCOPE.  C symbol classes: 1
   global definition, 2 extern, 3 static, 4 static in a block, 5 auto, 6 parameter, 7
   pseudo-register, 8 typedef, 9 enumerator, 10 intrinsic, 11 tag, 13 register.  Types use the
   C layout of the type pool (TYPE_C_* fields).

   The original keeps values in register pseudo-variables (SI the symbol, DI the type or the
   flag word passed to DECLARE_SYMBOL); here they are ordinary locals.  Kept on purpose: a
   bitfield of width 16 is stored as width 0, so its static initializer is masked to 0
   (BCC_STMT_BITFIELD_NEAR).

   Carried from bc20/port/src/parser/cdecl.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BCC_STMT_OUTPUT_NEAR, STBEGIN (the source the same);
   BCC_STMT_DECL_PARSE (the source the same but for names and constants); REPORT_AND_SKIP
   (1.01's source reading tokens through FRONTEND.H's C_NEXT_TOKEN where 2.0's has a NEXT of
   its own: the same macro, LEX_NEXT_TOKEN unless a token is pushed back); the file's other
   functions are not translated yet.  Stage 10b left REPORT_AND_SKIP out, its replay having
   met LEX_NEWLINE where the translation calls LEX_NEXT_TOKEN: the recorder did not stop at
   LEX_NEXT_TOKEN, since the call graph (tools/ready.py) did not see the call inside the
   macro, and recorded the lexer's own calls instead.  ready.py now reads through
   function-like macros.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   BCC_STMT_CHECK_NEAR (the source the same); BCC_STMT_ADD_FIELD, BCC_STMT_BIND_FIELD,
   BCC_STMT_CONVERT_NEAR, BCC_STMT_COUNT_NEAR, BCC_STMT_FINISH_NEAR, BCC_STMT_FLUSH_NEAR,
   BCC_STMT_LOOKUP, BCC_STMT_SPECIAL_CHECK, TOKEN_STARTS_TYPE (the same but for names and
   constants).

   1.01: the C type record's kind byte is TYPE_C_KIND (0), its array element TYPE_C_ELEMENT,
   its size TYPE_C_SIZE and member list TYPE_C_MEMBERS, as 1.01's source names them;
   bc20/port's TYPE_KIND, TYPE_TARGET, TYPE_MEMBER_CLASS and TYPE_TAG_BODY are other fields
   in 1.01's fields.h (BCC_STMT_ADD_FIELD, BCC_STMT_BIND_FIELD, BCC_STMT_COUNT_NEAR,
   BCC_STMT_FINISH_NEAR, BCC_STMT_LOOKUP). BCC_STMT_LOOKUP reports MSG_ENUM_SYNTAX_ERROR (39
   in 1.01; bc20/port wrote 2.0's 40).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   BCC_STMT_BITFIELD_NEAR, BCC_STMT_FUNCTION_NEAR (the same but for names and constants).

   1.01: BCC_STMT_FUNCTION_NEAR clears 0Ah bytes at BCC_TREE_SPECIAL (2.0: 9).

   Stage 10c part 5 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   BCC_STMT_END_NEAR (1.01: the C layout's TYPE_C_KIND), BCC_STATEMENT_MAIN (1.01: no "file
   must contain at least one declaration" check). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "protos.h"
#include "variadic.h"
#include "calls.h"
#include "fields.h"
#include "token.h"
#include "exprop.h"

#define TOKEN_TYPE W(TOKEN_TYPE_P)

static void stream(u16 segment) { CALL_FAR(STREAM_HOOK, A16(segment)); }

static void byte_out(u8 value) { CALL_FAR(BYTE_HOOK, A16(value)); }

/* one local declaration (no storage class means auto) */
void BCC_STMT_DECL_PARSE(void)
{
    u16 node = BCC_STMT_BUILD();
    if (node) {
        if (C_DECL_STORAGE_CLASS == 0)
            C_DECL_STORAGE_CLASS = 5;
        if (TOKEN_TYPE != 7)
            BCC_STMT_PARSE_NEXT(C_DECL_STORAGE_CLASS, node, 0);
    }
}

/* gives every old-style parameter that was never declared the type int */
void STBEGIN(u16 node)
{
    while (node != 0) {
        if (CPARM_W(node, CPARM_TYPE) == 0)
            CPARM_W(node, CPARM_TYPE) = PLAIN_INT_TYPE;
        node = CPARM_W(node, CPARM_NEXT);
    }
}

/* one byte of initialised data to the data segment */
void BCC_STMT_OUTPUT_NEAR(u8 value)
{
    stream(DATA_SEGMENT_ID);
    byte_out(value);
}

/* the next token: the pushed-back one, or a new one from the lexer */
static u16 next_token(void)
{
    if (TOKEN_PUSHED_BACK) {
        TOKEN_PUSHED_BACK = 0;
        return TOKEN_TYPE;
    }
    return (u16)LEX_NEXT_TOKEN();
}

/* reports error (with text) and recovers: skips tokens up to ';' or a '}' (left pushed
   back), stepping over whole brace groups and draining the characters of string literals.
   In MACRO_MODE (inside #if) it skips to the end of the line instead */
void REPORT_AND_SKIP(u16 error, farptr text)
{
    i16 token, depth;
    LOGICAL_LINE = CURRENT_LINE;
    token = TOKEN_TYPE;
    REPORT_ERROR((i16)error, text);
    if (MACRO_MODE) {
        while (token && token != 10)
            token = next_token();
    } else {
        if (token == 6)
            TOKEN_PUSHED_BACK = 1;
        else {
            while (token && token != 7 && token != 6) {
                if (token == 5) {
                    depth = 1;
                    for (;;) {
                        token = next_token();
                        LOGICAL_LINE = CURRENT_LINE;
                        if (!token)
                            return;
                        if (token == 6) {
                            depth--;
                            if (depth <= 0)
                                break;
                        } else if (token == 5)
                            depth++;
                        else if (token == 52)
                            BCC_LEX_RESTORE(0);
                    }
                } else if (token == 52)
                    BCC_LEX_RESTORE(0);
                token = next_token();
                LOGICAL_LINE = CURRENT_LINE;
            }
            if (token == 6)
                TOKEN_PUSHED_BACK = 1;
        }
    }
}

#define TOKEN_CONST_VALUE SD(TOKEN_CONST_VALUE_P)
#define BCC_PACK_FLAG SB(BCC_PACK_FLAG_P)
#define OPTION_SOURCE_DEBUG B(OPTION_SOURCE_DEBUG_P)
#define OPTION_ENUMS_AS_INT SB(OPTION_ENUMS_AS_INT_P)
#define BCC_ENUM_LIMIT_LO SD(BCC_ENUM_LIMIT_LO_P)
#define DIAG_NAME_BUFFER W(DIAG_NAME_BUFFER_P)
#define BCC_TREE_SPECIAL W(BCC_TREE_SPECIAL_P)
#define LOOP_BLOCK_WEIGHT W(LOOP_BLOCK_WEIGHT_P)
#define MODS(i) B(fp_add(C_DECL_MODIFIERS_P, (i)))

/* the hooks */
static u16 mode_type(u16 kind) { return (u16)CALL_FAR(MODE_HOOK, A16(kind)); }
static u16 size_of(u16 type) { return (u16)CALL_FAR(SIZE_OF_TYPE_CHECKED_HOOK, A16(type)); }
static u16 alignment_of(u16 type) { return (u16)CALL_FAR(TYPE_ALIGNMENT_HOOK, A16(type)); }
static void align_output(u16 alignment) { CALL_FAR(ALIGN_OUTPUT_HOOK, A16(alignment)); }
static void define_here(u16 symbol) { CALL_FAR(DEFINE_SYMBOL_HERE_HOOK, A16(symbol)); }
static u16 symbol_node(u16 op, u16 type, u16 symbol, u16 fourth, u16 fifth)
{
    return (u16)CALL_FAR(NEW_SYMBOL_NODE_HOOK, A16(op), A16(type), A16(symbol), A16(fourth), A16(fifth));
}
static u16 expr_node(u16 op, u16 type, u16 left, u16 right)
{
    return (u16)CALL_FAR(NEW_EXPR_NODE_HOOK, A16(op), A16(type), A16(left), A16(right));
}

static void append(u16 block)
{
    APPEND_BLOCK_CHAIN(BCC_TREE_SPECIAL, block, LOOP_BLOCK_WEIGHT);
}

/* nonzero if token kind can start declaration specifiers: a keyword with flag 30h in
   TOKEN_START_FLAGS, or an identifier naming a typedef */
i16 TOKEN_STARTS_TYPE(u16 kind)
{
    if (TOKEN_START_FLAGS_AT(kind) & 0x30)
        return 1;
    if (kind == 0x31 && BCC_STMT_SPECIAL_CHECK((u16)TOKEN_CONST_VALUE))
        return 1;
    return 0;
}

/* if name is a typedef in scope, its type (a typedef declared with far data, flag 10h,
   also sets the far modifier); else 0 */
u16 BCC_STMT_SPECIAL_CHECK(u16 name)
{
    u16 record = LOOKUP_SYMBOL(name, C_DECL_SCOPE, 0);
    if (record && CSYM_B(record, CSYM_CLASS) == 8) {
        if (CSYM_W(record, CSYM_FLAGS) & 0x10) {
            if (MODS(1))
                REPORT_ERROR(MSG_CONFLICTING_TYPE);
            MODS(1) = 9;
        }
        return CSYM_W(record, CSYM_TYPE);
    }
    return 0;
}

/* an enum specifier after its keyword; returns the type.  Each enumerator becomes a class
   9 symbol holding its value; values count up from the previous one unless given.  An enum
   whose values fit in a signed char is marked byte-sized (TYPE_C_SIZE 1) unless -b.
   With debug information the enumerators are also kept as a field list (TYPE_C_MEMBERS) */
u16 BCC_STMT_LOOKUP(void)
{
    u16 type, record, head = 0, field, name;
    i16 minimum, maximum, value;
    if (next_token() == 49) {
        name = (u16)TOKEN_CONST_VALUE;
        next_token();
    } else
        name = 0;
    if (TOKEN_TYPE == 5) {
        if (name) {
            record = BCC_STMT_FIND2(name, C_DECL_SCOPE, 2);
            if (!record) {
                type = MAKE_ENUM_TYPE(0);
                DECLARE_SYMBOL(name, C_DECL_SCOPE, 2, 11, type, 0, 0);
            } else {
                type = CSYM_W(record, CSYM_TYPE);
                if (TYPE_W(type, TYPE_C_MEMBERS))
                    BCC_STMT_CHECK_NEAR(name);
            }
        } else
            type = MAKE_ENUM_TYPE(0);
        value = -1;
        minimum = 0;
        maximum = 0;
        while (next_token() != 6) {
            if (TOKEN_TYPE != 49)
                break;
            name = (u16)TOKEN_CONST_VALUE;
            next_token();
            if (TOKEN_TYPE == 11) {
                next_token();
                PARSE_CONSTANT_EXPR(4);
                value = (i16)TOKEN_CONST_VALUE;
            } else {
                if (value == BCC_ENUM_LIMIT_LO)
                    REPORT_ERROR(MSG_NUMERIC_CONSTANT_TOO);
                value++;
            }
            record = DECLARE_SYMBOL(name, C_DECL_SCOPE, 0, 9, type, 0, 0);
            if (OPTION_SOURCE_DEBUG) {
                field = ADD_STRUCT_MEMBER(name, head, PLAIN_INT_TYPE, (u16)value, 0, 0, 0);
                if (!head)
                    head = field;
            }
            if (value < minimum)
                minimum = value;
            if (value > maximum)
                maximum = value;
            CSYM_W(record, CSYM_OFFSET) = (u16)value;
            if (TOKEN_TYPE != 8)
                break;
        }
        if (TOKEN_TYPE != 6) {
            REPORT_AND_SKIP(MSG_ENUM_SYNTAX_ERROR, 0);
            return 0;
        }
        next_token();
        if (OPTION_ENUMS_AS_INT == 0 && minimum >= -128 && maximum <= 127)
            TYPE_W(type, TYPE_C_SIZE) = 1;
        TYPE_W(type, TYPE_C_MEMBERS) = head;
    } else {
        if (name) {
            record = LOOKUP_SYMBOL(name, C_DECL_SCOPE, 2);
            if (!record) {
                if (!OPTION_ENUMS_AS_INT)
                    REPORT_ERROR(MSG_MUST_PREVIOUSLY_206);
                type = MAKE_ENUM_TYPE(0);
                DECLARE_SYMBOL(name, C_DECL_SCOPE, 2, 11, type, 0, 0);
            } else
                type = CSYM_W(record, CSYM_TYPE);
        } else {
            REPORT_AND_SKIP(MSG_ENUM_SYNTAX_ERROR, 0);
            return 0;
        }
    }
    TYPE_POOL_LENGTH_MARK = TYPE_POOL_LENGTH;
    return type;
}

/* sets the type of parameter name in the old-style list field (arrays and functions become
   pointers; flag 8, register, marks it FEh).  A name not in the list, or declared twice, is
   an error */
void BCC_STMT_BIND_FIELD(u16 field, u16 name, u16 flags, u16 type)
{
    u16 di = type, si = field;
    while (si) {
        if (CPARM_W(si, CPARM_NAME) == name) {
            if (CPARM_W(si, CPARM_TYPE)) {
                BCC_STMT_CHECK_NEAR(name);
                return;
            }
            if (di) {
                if (TYPE_B(di, TYPE_C_KIND) == 0x11)
                    di = PTR_TYPE_FOR_MODIFIER(TYPE_W(di, TYPE_C_ELEMENT), 0, 0, 0);
                else if (TYPE_B(di, TYPE_C_KIND) == 0x12)
                    di = PTR_TYPE_FOR_MODIFIER(di, 0, 0, 0);
            }
            CPARM_W(si, CPARM_TYPE) = di;
            if (flags & 8)
                CPARM_B(si, CPARM_REG_MARK) = 0xFE;
            return;
        }
        si = CPARM_W(si, CPARM_NEXT);
    }
    DIAG_NAME_BUFFER = 0;
    REPORT_ERROR(MSG_NOT_PARAMETER, NAME_TEXT_COPY(name));
}

/* appends a parameter (name, type adjusted as for BCC_STMT_BIND_FIELD, register mark FEh
   if flags has 8, else FFh) to the C_PARAM_POOL_SEG list head and returns the list.  A
   repeated name is reported */
u16 BCC_STMT_ADD_FIELD(u16 head, u16 name, u16 type, u16 flags)
{
    u16 si;
    if (name) {
        for (si = head; si; si = CPARM_W(si, CPARM_NEXT))
            if (CPARM_W(si, CPARM_NAME) == name) {
                BCC_STMT_CHECK_NEAR(name);
                return si;
            }
    }
    si = POOL_ALLOC_REUSE(C_PARAM_POOL_SEG_P, 8);
    if (head) {
        u16 di = head;
        while (CPARM_W(di, CPARM_NEXT))
            di = CPARM_W(di, CPARM_NEXT);
        CPARM_W(di, CPARM_NEXT) = si;
    } else
        head = si;
    CPARM_B(si, CPARM_REG_MARK) = (flags & 8) ? 0xFE : 0xFF;
    CPARM_B(si, CPARM_BYTE1) = 0xFF;
    CPARM_W(si, CPARM_NEXT) = 0;
    CPARM_W(si, CPARM_NAME) = name;
    if (type) {
        if (TYPE_B(type, TYPE_C_KIND) == 0x11)
            type = PTR_TYPE_FOR_MODIFIER(TYPE_W(type, TYPE_C_ELEMENT), 0, 0, 0);
        else if (TYPE_B(type, TYPE_C_KIND) == 0x12)
            type = PTR_TYPE_FOR_MODIFIER(type, 0, 0, 0);
    }
    CPARM_W(si, CPARM_TYPE) = type;
    return head;
}

/* declares the parameters in list item as class 6 symbols of the current function (flag
   64, plus 8 for register) with their variable entries, and returns their count.  A
   function returning a struct not of size 1, 2 or 4 first gets the hidden parameter
   STRUCT_RETURN_PARAM, a far pointer to the result.  A parameter without a name is an
   error */
u16 BCC_STMT_COUNT_NEAR(u16 item)
{
    i16 count;
    if (TYPE_B(CURRENT_FUNCTION_TYPE, TYPE_C_KIND) == 19) {
        count = (i16)TYPE_W(CURRENT_FUNCTION_TYPE, TYPE_C_SIZE);
        if (count != 1 && count != 2 && count != 4) {
            u16 type = NEW_POINTER_TYPE(CURRENT_FUNCTION_TYPE, 15, 0, 0, 0);
            STRUCT_RETURN_PARAM = DECLARE_SYMBOL(0, C_DECL_SCOPE, 0, 6, type, 0, 64);
            u16 entry = FIND_OR_ADD_VARIABLE(STRUCT_RETURN_PARAM, 15, 0);
            CSYM_W(STRUCT_RETURN_PARAM, CSYM_VAR_ENTRY) = entry;
        }
    }
    count = 1;
    while (item) {
        if (!CPARM_W(item, CPARM_NAME))
            REPORT_ERROR(MSG_PARAMETER_D_MISSING, (long)count);
        u16 record = DECLARE_SYMBOL(CPARM_W(item, CPARM_NAME), C_DECL_SCOPE, 0, 6, CPARM_W(item, CPARM_TYPE), 0,
                                    CPARM_B(item, CPARM_REG_MARK) == 254 ? 72 : 64);
        u16 entry = FIND_OR_ADD_VARIABLE(record, TYPE_B(CSYM_W(record, CSYM_TYPE), TYPE_C_KIND), CSYM_B(record, CSYM_FLAGS));
        CSYM_W(record, CSYM_VAR_ENTRY) = entry;
        item = CPARM_W(item, CPARM_NEXT);
        count++;
    }
    return (u16)(count - 1);
}

/* at the end of a function: every label used by goto but never defined (labels are
   name-space 1 in C_FUNCTION_SCOPE; flag 40h = defined) */
void BCC_STMT_FLUSH_NEAR(void)
{
    for (u16 record = SCOPE_W(C_FUNCTION_SCOPE, SCOPE_C_SYMBOLS); record; record = CSYM_W(record, CSYM_NEXT))
        if (CSYM_B(record, CSYM_NAMESPACE) == 1 && !(CSYM_W(record, CSYM_FLAGS) & 0x40)) {
            DIAG_NAME_BUFFER = 0;
            REPORT_ERROR(MSG_UNDEFINED_LABEL, NAME_TEXT_COPY(CSYM_W(record, CSYM_NAME)));
        }
}

/* initialises the local (auto or register) variable record.  An array or struct with a
   brace or string initializer is built as an unnamed static copy in the data segment and
   copied in at run time ("record = copy", with a size for arrays); anything else becomes
   the assignment "record = value".  Either way an expression block is appended */
void BCC_STMT_FINISH_NEAR(u16 record)
{
    u16 node, result, di;
    TYPE_POOL_LENGTH_MARK = TYPE_POOL_LENGTH;
    u16 si = CSYM_W(record, CSYM_TYPE);
    u16 oldlow = TOKEN_FILE_NODE, oldhigh = TOKEN_LINE;
    if ((TOKEN_TYPE == 5 || TOKEN_TYPE == 0x34) && (TYPE_B(si, TYPE_C_KIND) == 0x11 || TYPE_B(si, TYPE_C_KIND) == 0x13)) {
        stream(DATA_SEGMENT_ID);
        if (BCC_PACK_FLAG)
            align_output(alignment_of(si));
        u16 temporary = DECLARE_SYMBOL(0, C_FUNCTION_SCOPE, 0, 4, si, 0, 0);
        define_here(temporary);
        si = STINIT(si, 1, 1);
        if (si)
            CSYM_W(record, CSYM_TYPE) = si;
        else
            si = CSYM_W(record, CSYM_TYPE);
        CSYM_W(record, CSYM_FLAGS) |= 0x260;
        di = symbol_node(1, si, temporary, 0, 0);
        node = symbol_node(5, si, record, 0, 0);
        di = expr_node(0x12, si, node, di);
        if (TYPE_B(si, TYPE_C_KIND) == 0x11) {
            u16 size = size_of(si);
            node = (u16)CALL_FAR(NEW_CONST_NODE_HOOK, A16(PLAIN_INT_TYPE), A32((u32)size));
            di = expr_node(0x34, si, di, node);
        }
        result = NEW_EXPRESSION_BLOCK(di, 0, 0, 0, 0);
    } else {
        if (TOKEN_TYPE == 5) {
            next_token();
            di = PARSE_EXPRESSION(0, 2);
            if (TOKEN_TYPE != 6)
                REPORT_AND_SKIP(MSG_EXPECTED_230, 0);
            else
                next_token();
        } else
            di = PARSE_EXPRESSION(0, 2);
        if (TYPE_B(si, TYPE_C_KIND) == 0x15)
            si = TYPE_W(si, TYPE_C_SIZE) == 1 ? mode_type(1) : PLAIN_INT_TYPE;
        node = symbol_node(5, si, record, 0, CSYM_W(record, CSYM_FLAGS));
        di = FOLD_EXPRESSION(di);
        di = BCC_STMT_CONVERT_NEAR(node, di);
        MARK_SYMBOLS_REFERENCED(di);
        result = NEW_EXPRESSION_BLOCK(di, oldlow, oldhigh, TOKEN_FILE_NODE, TOKEN_LINE);
    }
    append(result);
    TYPE_POOL_WORD6 = 0;
    TYPE_POOL_LENGTH = TYPE_POOL_LENGTH_MARK;
}

/* the assignment node "left = right" for an initialisation, converting right to left's
   type (STASSIGN); struct values must have compatible types.  Error nodes (kind
   TK_UNDEFINED) pass through */
u16 BCC_STMT_CONVERT_NEAR(u16 left, u16 right)
{
    if (EXPR_W(left, EXPR_KIND) == TK_UNDEFINED)
        return left;
    if (right && EXPR_W(right, EXPR_KIND) == TK_UNDEFINED)
        return right;
    if (EXPR_W(left, EXPR_KIND) == TK_STRUCT || EXPR_W(right, EXPR_KIND) == TK_STRUCT) {
        if (!TYPE_RECORDS_COMPATIBLE(EXPR_W(left, EXPR_TYPE), EXPR_W(right, EXPR_TYPE), 2)) {
            REPORT_ERROR(MSG_ILLEGAL_STRUCTURE);
            return STCVT8();
        }
        return expr_node(0x12, EXPR_W(left, EXPR_TYPE), left, right);
    }
    right = STASSIGN(right, EXPR_W(left, EXPR_TYPE));
    return expr_node(0x12, EXPR_W(left, EXPR_TYPE), left, right);
}


/* "multiple declaration" of name */
void BCC_STMT_CHECK_NEAR(u16 name)
{
    DIAG_NAME_BUFFER = 0;
    REPORT_ERROR(MSG_MULTIPLE_DECLARATION, NAME_TEXT_COPY(name));
}

/* the constant value of bitfield member, masked to its width and shifted to its bit
   position, added into BITFIELD_INIT_BITS (its byte offset goes to BITFIELD_INIT_OFFSET).
   A width of 16 is stored as 0, so such a field's value is masked to 0 (kept) */
u16 BCC_STMT_BITFIELD_NEAR(u16 member)
{
    u16 si = member, braces;
    if (TOKEN_TYPE == 5) {
        braces = 1;
        next_token();
    } else
        braces = 0;
    u16 di = PARSE_EXPRESSION(0, 2);
    if (di == 0)
        return 0;
    di = FOLD_EXPRESSION(STASSIGN(di, MEMBER_W(si, MEMB_C_TYPE)));
    if (BITFIELD_INIT_PENDING == 0)
        BITFIELD_INIT_BITS = 0;
    BITFIELD_INIT_PENDING = 1;
    if (EXPR_W(di, EXPR_OP) != 2)
        REPORT_ERROR(MSG_ILLEGAL_INITIALIZATION);
    u16 value = (u16)((1u << (MEMBER_B(si, MEMB_C_BIT_WIDTH) & 31)) - 1) & EXPR_W(di, EXPR_LEFT);
    BITFIELD_INIT_BITS += (u16)(value << (MEMBER_B(si, MEMB_VALUE) & 31));
    BITFIELD_INIT_OFFSET = MEMBER_W(si, MEMB_FLAGS);
    if (braces) {
        if (TOKEN_TYPE != 6) {
            REPORT_AND_SKIP(MSG_EXPECTED_230, 0);
            return 0;
        }
        next_token();
    }
    return 1;
}

/* begins a function's parameter scope: clears the per-function state and makes
   C_FUNCTION_SCOPE (emptied) the current scope.  An old-style parameter list inside a block
   is an error */
void BCC_STMT_FUNCTION_NEAR(void)
{
    if (C_DECL_SCOPE != C_GLOBAL_SCOPE)
        REPORT_ERROR(MSG_PARAMETER_NAMES_ARE);
    else {
        RTL_MEMSET(BCC_TREE_SPECIAL_P, 0, 0xA /* 1.01 (2.0: 9h) */);
        C_FUNC_START_CLEARED_WORD = 0;
        C_DECL_SCOPE = C_FUNCTION_SCOPE;
        CURRENT_SCOPE = C_FUNCTION_SCOPE;
        RTL_MEMSET(MK_FP(SCOPE_POOL_SEG, C_FUNCTION_SCOPE), 0, 8);
        C_OLD_STYLE_PARAM_LIST = 0;
    }
}

/* ---- stage 10c part 5 ---- */

#define LANGUAGE_MODE B(LANGUAGE_MODE_P)
#define LANG_ANSI 1
#define FF_ELLIPSIS 4
#define TOKEN_POSITION D(TOKEN_POSITION_P)
#define SC_GLOBAL 1
#define SC_AUTO 5
#define SC_REGISTER 13

/* checks old-style parameter types left (after the default promotions: float to double,
   small integers by INTEGRAL_PROMOTION_KIND) against the prototype parameter list right of
   function record, then the counts: when the prototype ends in "..." only leftover
   prototype parameters are an error, otherwise any difference is */
void BCC_STMT_END_NEAR(u16 record, u16 right, u16 left)
{
    while (left && right) {
        u16 type = CPARM_W(left, CPARM_TYPE), size;
        if (TYPE_B(type, TYPE_C_KIND) == TK_FLOAT)
            size = 10;
        else
            size = INTEGRAL_PROMOTION_KIND_AT(TYPE_B(type, TYPE_C_KIND));
        if (size) {
            u16 expected = mode_type(size);
            if (!TYPE_RECORDS_COMPATIBLE(expected, CPARM_W(right, CPARM_TYPE), 0)) {
                if (LANGUAGE_MODE == LANG_ANSI || TYPE_B(type, TYPE_C_KIND) == TK_FLOAT) {
                    DIAG_NAME_BUFFER = 0;
                    REPORT_ERROR(MSG_TYPE_MISMATCH_80, NAME_TEXT_COPY(CPARM_W(left, CPARM_NAME)));
                }
            }
        } else if (!TYPE_RECORDS_COMPATIBLE(type, CPARM_W(right, CPARM_TYPE), 0)) {
            DIAG_NAME_BUFFER = 0;
            REPORT_ERROR(MSG_TYPE_MISMATCH_80, NAME_TEXT_COPY(CPARM_W(left, CPARM_NAME)));
        }
        left = CPARM_W(left, CPARM_NEXT);
        right = CPARM_W(right, CPARM_NEXT);
    }
    if (TYPE_B(CSYM_W(record, CSYM_TYPE), TYPE_C_FUNC_FLAGS) & FF_ELLIPSIS) {
        if (right) {
            DIAG_NAME_BUFFER = 0;
            REPORT_ERROR(MSG_TYPE_MISMATCH, NAME_TEXT_COPY(CSYM_W(record, CSYM_NAME)));
        }
    } else if (left || right) {
        DIAG_NAME_BUFFER = 0;
        REPORT_ERROR(MSG_TYPE_MISMATCH, NAME_TEXT_COPY(CSYM_W(record, CSYM_NAME)));
    }
}

static farptr storage_class_name(u16 kind) { return DSPTR(STORAGE_CLASS_NAMES_AT(kind)); }

/* a whole C file: external declarations, file-level asm statements, stray '}' errors.  A
   declaration without storage class is a global definition; auto and register are not
   allowed here.  The expression pool is reset after each declaration.  The back end is
   started first, as functions are compiled as soon as they are parsed.  1.01 has no "file
   must contain at least one declaration" check (2.0's, under -A) */
void BCC_STATEMENT_MAIN(void)
{
    u16 statement;
    C_CURRENT_FUNCTION_SYMBOL = 0;
    next_token();
    CALL_FAR0(BEGIN_BACKEND_OUTPUT_HOOK);
    for (;;) {
        NESTING_CHECK();
        if (TOKEN_TYPE == TOK_EOF)
            break;
        LOGICAL_LINE = CURRENT_LINE;
        C_DECL_START_POSITION = TOKEN_POSITION;
        if (TOKEN_TYPE == TOK_ASM)
            PARSE_ASM_STATEMENT();
        else if (TOKEN_TYPE == TOK_RBRACE)
            REPORT_ERROR(MSG_UNEXPECTED);
        else {
            if (TOKEN_STARTS_TYPE(TOKEN_TYPE)) {
                statement = BCC_STMT_BUILD();
                if (statement == 0)
                    goto next;
                if (C_DECL_STORAGE_CLASS == 0)
                    C_DECL_STORAGE_CLASS = SC_GLOBAL;
                else if (C_DECL_STORAGE_CLASS == SC_AUTO || C_DECL_STORAGE_CLASS == SC_REGISTER) {
                    REPORT_ERROR(MSG_STORAGE_CLASS_NOT_258, storage_class_name(C_DECL_STORAGE_CLASS));
                    C_DECL_STORAGE_CLASS = SC_GLOBAL;
                }
            } else {
                C_DECL_STORAGE_CLASS = SC_GLOBAL;
                statement = 0;
            }
            if (TOKEN_TYPE != TOK_SEMICOLON) {
                C_OLD_STYLE_PARAM_LIST = 0;
                BCC_STMT_PARSE_NEXT(C_DECL_STORAGE_CLASS, statement, 1);
            }
        }
        CALL_FAR0(RESET_EXPR_POOL_HOOK);
next:
        next_token();
    }
}
