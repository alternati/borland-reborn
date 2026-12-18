/* stmtcpp.c: from tc101/tcc/src/parser/STMTCPP.C (overlay ovr061): the statement parser of the
   C++ front end, which also parses C when CPP_MODE is clear (every C++-only step is guarded by
   it).  PARSE_FUNCTION_BODY is called for each function body (from
   COMPILE_FUNCTION_DEFINITION, FUNCDEF.C); PARSE_STATEMENT_CPP dispatches on the current token
   to PARSE_IF_STATEMENT, PARSE_WHILE and so on, which append flow blocks to the function's
   code as they go.  Declarations may appear among statements: a type start is checked with
   IS_DECLARATION_AHEAD and parsed by PARSE_DECLARATION.

   State kept while parsing: CODE_UNREACHABLE (set after a jump, cleared by labels),
   CURRENT_SWITCH (17 bytes at DS:5EEC: depth, cases, default label, scope, break label, outer,
   kind words; active, has_default, no_fall bytes) and LOOP_CONTEXT (9 bytes at DS:5EFD: scope,
   break label, break scope, continue label words; continued byte) for the innermost switch and
   loop, saved and restored whole around nested ones, ENCLOSING_STATEMENT_KIND (1 switch, 2
   loop) for break, LOOP_NEST_FACTOR (tripled in each loop; 1 means "not in a loop"), and
   CONSTANT_TRUTH_VALUE results (0 always false, 1 always true, 2 must be tested).  C++
   destructors: each scope keeps a list of objects to destroy (SCOPE_TEMPS); leaving a scope
   normally calls them (RELEASE_SCOPE_OBJECTS); break, continue, return and goto first emit the
   destructor calls for everything between here and their target.  DECL_INIT_SERIAL counts
   initialised declarations so that a goto or case label that jumps past an initialisation can
   be reported.

   A source position (struct C77Record6: file, line, word3) is passed by value as its three
   words, the last first (README, structure arguments).

   Carried from bc20/port/src/parser/stmtcpp.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): COPY_NODE_LIST, RELEASE_SCOPE_OBJECTS, REVERSE_LIST_TO_COMMA (the
   source the same); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   CHECK_UNDEFINED_LABELS, RESOLVE_PENDING_GOTOS, CHECK_CASE_BYPASS, PARSE_STATEMENT_LIST,
   REPORT_MISPLACED_ELSE, REPORT_UNREACHABLE_CODE (the source the same);
   IS_DECLARATION_AHEAD, PARSE_CONTINUE, PARSE_DO, PARSE_EXPRESSION_STATEMENT, PARSE_LABEL,
   PARSE_WHILE (the same but for names and constants).

   1.01: the expected-token messages are 1.01's numbers (MSG_STATEMENT_MISSING,
   MSG_STATEMENT_MISSING_63, MSG_STATEMENT_MISSING_234, MSG_EXPECTED_AFTER), one less than
   the 2.0 numbers bc20/port wrote. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"

/* destructor calls for the objects registered in the current scope's SCOPE_TEMPS list
   down to marker (an earlier list head), as one comma expression; the entries are freed.
   Nothing is emitted when the point is unreachable */
void RELEASE_SCOPE_OBJECTS(u16 marker)
{
    while (SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS) != marker) {
        u16 cursor = SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS);
        SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS) = marker;
        u16 pending = 0;
        while (cursor != marker) {
            u16 node = cursor;
            if (!CODE_UNREACHABLE)
                pending = JOIN_COMMA_EXPR(pending, UNPACK_EXPR_TREE(TDTOR_W(node, TDTOR_EXPR)));
            cursor = TDTOR_W(node, TDTOR_NEXT);
            FREE_TEMP_ENTRY(node);
        }
        if (!CODE_UNREACHABLE)
            APPEND_ANALYZED_EXPRESSION(pending);
    }
}

/* unpacks a packed list of expressions (built in reverse order) and joins them in source
   order into one comma expression */
u16 REVERSE_LIST_TO_COMMA(u16 list)
{
    u16 node = UNPACK_EXPR_TREE(list), result = 0;
    while (node) {
        result = JOIN_COMMA_EXPR(EXPR_W(node, EXPR_RIGHT), result);
        u16 previous = node;
        node = EXPR_W(node, EXPR_LEFT);
        FREE_EXPR_NODE(previous);
    }
    return result;
}

/* a copy, in the same order, of a list of destructor entries (TEMP_ENTRY_POOL_SEG records,
   six bytes), so a label or goto can remember which objects were alive at that point */
u16 COPY_NODE_LIST(u16 list)
{
    u16 reversed = 0, node, result = 0;
    while (list != 0) {
        node = ALLOC_TEMP_ENTRY();
        for (int i = 0; i < 6; i += 2)
            TDTOR_W(node, i) = TDTOR_W(list, i);
        list = TDTOR_W(list, TDTOR_NEXT);
        TDTOR_W(node, TDTOR_NEXT) = reversed;
        reversed = node;
    }
    while (reversed) {
        node = reversed;
        reversed = TDTOR_W(reversed, TDTOR_NEXT);
        TDTOR_W(node, TDTOR_NEXT) = result;
        result = node;
    }
    return result;
}


#define TOKEN_TYPE W(TOKEN_TYPE_P)
#define CURRENT_TOKEN_VALUE W(CURRENT_TOKEN_VALUE_P)
/* LOOP_CONTEXT's fields */
#define LOOP_P(o) fp_add(LOOP_CONTEXT_P, (o))
#define LOOP_SCOPE W(LOOP_P(0))
#define LOOP_BREAK W(LOOP_P(2))
#define LOOP_CONTINUE W(LOOP_P(6))
#define LOOP_CONTINUED B(LOOP_P(8))
#define LOOP_SIZE 9

struct Where { u16 first, second, third; };

static struct Where here(void)
{
    struct Where w = { CURRENT_TOKEN_FILE, CURRENT_TOKEN_LINE, CURRENT_TOKEN_LOC_WORD3 };
    return w;
}

static struct Where nowhere(void)
{
    struct Where w = { W(NO_SOURCE_LOCATION_P), W(fp_add(NO_SOURCE_LOCATION_P, 2)), W(fp_add(NO_SOURCE_LOCATION_P, 4)) };
    return w;
}

static void save_bytes(u8 *to, farptr from, int n)
{
    for (int i = 0; i < n; i++)
        to[i] = B(fp_add(from, i));
}

static void restore_bytes(farptr to, const u8 *from, int n)
{
    for (int i = 0; i < n; i++)
        B(fp_add(to, i)) = from[i];
}

static void jump_block(u16 target, struct Where w) { APPEND_JUMP_BLOCK(target, w.third, w.second, w.first); }
static void expression_block(u16 node, struct Where w) { APPEND_EXPRESSION_BLOCK(node, w.third, w.second, w.first); }

/* the token context, else the message first with the text as its far pointer argument */
static void expect_token(u16 context, u16 first, farptr text)
{
    TREE_INVOKE(context, first, FP_SEG(text), FP_OFF(text));
}

static u16 peek_kind(void)
{
    PEEK_TOKEN();
    return TOKEN_TYPE;
}

/* nonzero if the statement starting here is a declaration.  Storage classes, struct and
   similar keywords, const and volatile decide at once; otherwise the tokens are scanned
   with the look-ahead functions of LOOKAHD.C inside a recording on replay stream 2, then
   rewound */
u8 IS_DECLARATION_AHEAD(void)
{
    if (CURRENT_TOKEN == TOK_IDENT && peek_kind() == 0x67)
        return 0;
    if ((TYPE_FLAGS_AT(CURRENT_TOKEN) & 1) || CURRENT_TOKEN == TOK_STRUCT || CURRENT_TOKEN == TOK_UNION ||
        CURRENT_TOKEN == TOK_CLASS || CURRENT_TOKEN == TOK_ENUM || CURRENT_TOKEN == TOK_CONST || CURRENT_TOKEN == TOK_VOLATILE)
        return 1;
    if (!BCC_PARSE_BEGIN(2))
        return 0;
    BCC_PARSE_PUSH(2);
    u8 valid = SCAN_TYPE_SPECIFIERS();
    if (valid)
        valid = SCAN_DECLARATOR(0);
    BCC_PARSE_POP(2);
    return valid;
}

/* when label block key is defined: removes the forward gotos to it from PENDING_GOTO_LIST,
   reporting any that jump past an initialisation.  In C++ a goto that had objects to
   destroy jumped to its own label (GOTO_TARGET); for each, a stub is placed here that
   destroys those objects and jumps on to the label, with a jump around the stubs */
void RESOLVE_PENDING_GOTOS(u16 key, i16 limit)
{
    u8 differing = 0;
    u16 removed = 0, previous = 0, node = PENDING_GOTO_LIST, current;
    while (node) {
        if (LABEL_W(node, LABEL_BLOCK) == key) {
            if (LABEL_I(node, GOTO_INIT_SERIAL) > limit || LABEL_I(node, GOTO_INIT_SERIAL) < (i16)DECL_INIT_SERIAL)
                REPORT_CURRENT_TOKEN(CPP_MODE ? MSG_GOTO_BYPASSES : MSG_GOTO_BYPASSES_358);
            current = node;
            node = LABEL_W(node, GOTO_NEXT);
            if (previous == 0)
                PENDING_GOTO_LIST = node;
            else
                LABEL_W(previous, GOTO_NEXT) = node;
            LABEL_W(current, GOTO_NEXT) = removed;
            removed = current;
            differing = differing || LABEL_W(current, GOTO_TARGET) != key;
        } else {
            previous = node;
            node = LABEL_W(node, GOTO_NEXT);
        }
    }
    if (CPP_MODE) {
        if (differing) {
            jump_block(key, nowhere());
            for (node = removed; node; node = LABEL_W(node, GOTO_NEXT))
                if (LABEL_W(node, GOTO_TARGET) != key) {
                    APPEND_BLOCK_IF_NONZERO(LABEL_W(node, GOTO_TARGET));
                    u16 temporary = BUILD_TEMP_DESTRUCTORS(LABEL_W(node, GOTO_TEMPS), SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS));
                    APPEND_ANALYZED_EXPRESSION(temporary);
                    jump_block(key, nowhere());
                }
        }
        while (removed) {
            current = removed;
            removed = LABEL_W(current, GOTO_NEXT);
            while (LABEL_W(current, GOTO_TEMPS)) {
                u16 link = LABEL_W(current, GOTO_TEMPS);
                LABEL_W(current, GOTO_TEMPS) = TDTOR_W(link, TDTOR_NEXT);
                FREE_TEMP_ENTRY(link);
            }
        }
    }
}

/* at the end of a function body: labels used but never defined, and the leftover goto
   records freed */
void CHECK_UNDEFINED_LABELS(void)
{
    for (u16 label = LABEL_LIST_HEAD; label; label = LABEL_W(label, LABEL_NEXT))
        if (!LABEL_B(label, LABEL_DEFINED))
            REPORT_DIAGNOSTIC(MSG_UNDEFINED_LABEL, (i32)NAME_TEXT_COPY(LABEL_W(label, LABEL_NAME)), 0);
    if (CPP_MODE) {
        while (PENDING_GOTO_LIST) {
            while (LABEL_W(PENDING_GOTO_LIST, GOTO_TEMPS)) {
                u16 item = LABEL_W(PENDING_GOTO_LIST, GOTO_TEMPS);
                LABEL_W(PENDING_GOTO_LIST, GOTO_TEMPS) = TDTOR_W(item, TDTOR_NEXT);
                FREE_TEMP_ENTRY(item);
            }
            PENDING_GOTO_LIST = LABEL_W(PENDING_GOTO_LIST, GOTO_NEXT);
        }
    }
}

/* finds a label by name (the record at offset 0 holds the name as the search's end) */
static u16 find_label(void)
{
    LABEL_W(0, 2) = CURRENT_TOKEN_VALUE;
    u16 label = LABEL_LIST_HEAD;
    while (LABEL_W(label, LABEL_NAME) != CURRENT_TOKEN_VALUE)
        label = LABEL_W(label, LABEL_NEXT);
    return label;
}

/* defines the label "name:", records the objects alive here (C++), resolves forward gotos
   and places the label block */
void PARSE_LABEL(void)
{
    STMT_NO_GOTO_OR_LABEL_FLAG = 0;
    u16 label = find_label();
    if (!label) {
        label = ALLOC_LABEL_RECORD();
        LABEL_W(label, LABEL_NAME) = CURRENT_TOKEN_VALUE;
        u16 block = NEW_LABEL_IF_ENABLED();
        LABEL_W(label, LABEL_BLOCK) = block;
    } else if (LABEL_B(label, LABEL_DEFINED) != 0)
        REPORT_CURRENT_TOKEN(MSG_MULTIPLE_DECLARATION);
    LABEL_B(label, LABEL_DEFINED) = 1;
    LABEL_W(label, LABEL_SERIAL_HIGH) = 0x7FFF;
    if (CPP_MODE) {
        u16 temps = COPY_NODE_LIST(SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS));
        LABEL_W(label, LABEL_TEMPS) = temps;
    }
    RESOLVE_PENDING_GOTOS(LABEL_W(label, LABEL_BLOCK), (i16)LABEL_W(label, LABEL_SERIAL_HIGH));
    LABEL_W(label, LABEL_SERIAL_LOW) = DECL_INIT_SERIAL;
    APPEND_BLOCK_IF_NONZERO(LABEL_W(label, LABEL_BLOCK));
    ADVANCE_TOKEN();
    REQUIRE_TOKEN_BODY(TOK_COLON, MSG_EXPECTED_AFTER);
}

/* an expression statement: "code has no effect" when the value is unused and the
   expression has no side effects; then appended */
void PARSE_EXPRESSION_STATEMENT(void)
{
    IN_ERROR_RECOVERY = 0;
    struct Where where = here();
    u16 expr = ANALYZE_AND_DECAY(PARSE_COMMA_EXPRESSION(7), VOID_TYPE);
    if (expr && IS_SIDE_EFFECT_FREE(expr) && EXPR_W(expr, EXPR_TYPE) != VOID_TYPE)
        REPORT_CURRENT_TOKEN(MSG_CODE_HAS_NO_EFFECT);
    expr = SIMPLIFY_EXPRESSION(expr, 1);
    expression_block(expr, where);
    REQUIRE_TOKEN_BODY(TOK_SEMICOLON, MSG_STATEMENT_MISSING_234);
}

/* while (condition) statement: a jump to the test (unless always true), top: body,
   continue label: the test as a branch back to top (or a plain jump if always true), break
   label.  An always-false loop body is unreachable */
void PARSE_WHILE(void)
{
    u8 saved[LOOP_SIZE];
    u16 scope = 0;
    IN_ERROR_RECOVERY = 0;
    ++STATEMENT_NEST_DEPTH;
    struct Where location = here();
    LOOP_NEST_FACTOR *= 3;
    u16 saved_enclosing_kind = ENCLOSING_STATEMENT_KIND;
    ENCLOSING_STATEMENT_KIND = 2;
    save_bytes(saved, LOOP_CONTEXT_P, LOOP_SIZE);
    LOOP_BREAK = NEW_LABEL_IF_ENABLED();
    LOOP_CONTINUE = NEW_LABEL_IF_ENABLED();
    LOOP_CONTINUED = 0;
    u16 top = NEW_LABEL_IF_ENABLED();
    ADVANCE_TOKEN();
    expect_token(TOK_LPAREN, MSG_STATEMENT_MISSING, STR_WHILE_P);
    if (CPP_MODE)
        scope = SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS);
    u16 expr = CHECK_CONDITION_EXPR(PARSE_COMMA_EXPRESSION(2));
    if (CPP_MODE) {
        expr = APPEND_TEMP_DESTRUCTORS(expr, scope);
        LOOP_BREAK_SCOPE = SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS);
        LOOP_SCOPE = SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS);
    }
    u16 kind = CONSTANT_TRUTH_VALUE(expr);
    u16 exit_jump = kind == 2 ? MAKE_JUMP_IF_TRUE_BLOCK(expr, top, location.third, location.second, location.first) : 0;
    if (kind != 1)
        jump_block(LOOP_CONTINUE, nowhere());
    if (kind)
        APPEND_BLOCK_AND_MARK(top);
    expect_token(TOK_RPAREN, MSG_STATEMENT_MISSING_63, STR_WHILE_P);
    if (!kind)
        CODE_UNREACHABLE = 1;
    PARSE_STATEMENT_CPP(0);
    CODE_UNREACHABLE = 0;
    if (CPP_MODE)
        RELEASE_SCOPE_OBJECTS(LOOP_BREAK_SCOPE);
    APPEND_BLOCK_IF_NONZERO(LOOP_CONTINUE);
    switch (kind) {
    case 1:
        jump_block(top, location);
        CODE_UNREACHABLE = !LOOP_CONTINUED;
        break;
    case 2:
        APPEND_BLOCK_IF_NONZERO(exit_jump);
        break;
    }
    APPEND_BLOCK_IF_NONZERO(LOOP_BREAK);
    restore_bytes(LOOP_CONTEXT_P, saved, LOOP_SIZE);
    ENCLOSING_STATEMENT_KIND = saved_enclosing_kind;
    LOOP_NEST_FACTOR /= 3;
    --STATEMENT_NEST_DEPTH;
}

/* do statement while (condition);  top: body, continue label: the test branching back to
   top, break label */
void PARSE_DO(void)
{
    u8 saved[LOOP_SIZE];
    u16 scope = 0;
    IN_ERROR_RECOVERY = 0;
    ++STATEMENT_NEST_DEPTH;
    u16 saved_enclosing_kind = ENCLOSING_STATEMENT_KIND;
    ENCLOSING_STATEMENT_KIND = 2;
    LOOP_NEST_FACTOR *= 3;
    save_bytes(saved, LOOP_CONTEXT_P, LOOP_SIZE);
    LOOP_BREAK = NEW_LABEL_IF_ENABLED();
    LOOP_CONTINUE = NEW_LABEL_IF_ENABLED();
    LOOP_CONTINUED = 0;
    if (CPP_MODE) {
        LOOP_BREAK_SCOPE = SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS);
        LOOP_SCOPE = SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS);
    }
    u16 top = NEW_LABEL_IF_ENABLED();
    APPEND_BLOCK_AND_MARK(top);
    ADVANCE_TOKEN();
    PARSE_STATEMENT_CPP(0);
    APPEND_BLOCK_IF_NONZERO(LOOP_CONTINUE);
    if (CPP_MODE)
        RELEASE_SCOPE_OBJECTS(LOOP_BREAK_SCOPE);
    if (CURRENT_TOKEN == TOK_WHILE) {
        struct Where location = here();
        ADVANCE_TOKEN();
        expect_token(TOK_LPAREN, MSG_STATEMENT_MISSING, STR_DO_WHILE_P);
        if (CPP_MODE)
            scope = SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS);
        u16 expr = CHECK_CONDITION_EXPR(PARSE_COMMA_EXPRESSION(2));
        if (CPP_MODE)
            expr = APPEND_TEMP_DESTRUCTORS(expr, scope);
        switch (CONSTANT_TRUTH_VALUE(expr)) {
        case 1:
            jump_block(top, location);
            CODE_UNREACHABLE = !LOOP_CONTINUED;
            break;
        case 2:
            APPEND_JUMP_IF_TRUE_BLOCK(expr, top, location.third, location.second, location.first);
            break;
        }
        expect_token(TOK_RPAREN, MSG_STATEMENT_MISSING_63, STR_DO_WHILE_P);
    } else {
        REPORT_CURRENT_TOKEN(MSG_DO_STATEMENT_MUST_HAVE);
        IN_ERROR_RECOVERY = 1;
    }
    APPEND_BLOCK_IF_NONZERO(LOOP_BREAK);
    if (CURRENT_TOKEN == TOK_SEMICOLON)
        ADVANCE_TOKEN();
    else
        REPORT_DIAGNOSTIC(MSG_STATEMENT_MISSING_64, (i32)STR_DO_WHILE_P, 0);
    restore_bytes(LOOP_CONTEXT_P, saved, LOOP_SIZE);
    LOOP_NEST_FACTOR /= 3;
    ENCLOSING_STATEMENT_KIND = saved_enclosing_kind;
    --STATEMENT_NEST_DEPTH;
}

/* continue;  destroys the objects of the scopes being left (C++) and jumps to the loop's
   continue label; outside a loop it is an error */
void PARSE_CONTINUE(void)
{
    if (LOOP_NEST_FACTOR == 1)
        REPORT_CURRENT_TOKEN(MSG_MISPLACED_CONTINUE);
    else
        IN_ERROR_RECOVERY = 0;
    if (CPP_MODE & !CODE_UNREACHABLE)
        APPEND_ANALYZED_EXPRESSION(BUILD_TEMP_DESTRUCTORS(SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS), LOOP_BREAK_SCOPE));
    jump_block(LOOP_CONTINUE, nowhere());
    CODE_UNREACHABLE = 1;
    ADVANCE_TOKEN();
    REQUIRE_TOKEN_BODY(TOK_SEMICOLON, MSG_STATEMENT_MISSING_234);
}


/* CURRENT_SWITCH's fields */
#define SW_P(o) fp_add(CURRENT_SWITCH_P, (o))
#define SWITCH_SCOPE W(SW_P(6))
#define SWITCH_OUTER W(SW_P(0x0A))
#define SWITCH_HAS_DEFAULT B(SW_P(0x0F))

/* at a case or default label: a jump into the switch body past an initialisation (or, in
   C++, past the construction of an object still alive) is reported, and the objects of the
   previous case section are destroyed */
void CHECK_CASE_BYPASS(void)
{
    if (!CODE_UNREACHABLE && SWITCH_OUTER != DECL_INIT_SERIAL)
        REPORT_CURRENT_TOKEN(CPP_MODE ? MSG_CASE_BYPASSES : MSG_CASE_BYPASSES_382);
    else if (CPP_MODE && !CODE_UNREACHABLE && SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS) != SWITCH_SCOPE)
        REPORT_CURRENT_TOKEN(MSG_CASE_BYPASSES);
    if (CPP_MODE)
        RELEASE_SCOPE_OBJECTS(SWITCH_SCOPE);
    SWITCH_OUTER = DECL_INIT_SERIAL;
    SWITCH_HAS_DEFAULT = 0;
}

/* an else without an if: reported, and the statement after it parsed */
void REPORT_MISPLACED_ELSE(void)
{
    REPORT_CURRENT_TOKEN(MSG_MISPLACED_ELSE_127);
    ADVANCE_TOKEN();
    PARSE_STATEMENT_CPP(0);
}

/* warns once if the statement about to be parsed cannot be reached */
void REPORT_UNREACHABLE_CODE(void)
{
    if (CODE_UNREACHABLE) {
        REPORT_CURRENT_TOKEN(MSG_UNREACHABLE_CODE);
        CODE_UNREACHABLE = 0;
    }
}

/* statements up to the '}' of the current block (TYPE_FLAGS bits 100h and 8 mark tokens
   that can start a statement or declaration) */
void PARSE_STATEMENT_LIST(void)
{
    u16 saved = SWITCH_OUTER;
    do {
        while ((TYPE_FLAGS_AT(CURRENT_TOKEN) & 0x100) || (TYPE_FLAGS_AT(CURRENT_TOKEN) & 8))
            PARSE_STATEMENT_CPP(1);
        if (TYPE_FLAGS_AT(CURRENT_TOKEN) & 0x10) {
            REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
            IN_ERROR_RECOVERY = 1;
            SKIP_TO_SYNC_TOKEN(TOK_SEMICOLON);
        } else if (CURRENT_TOKEN != TOK_RBRACE) {
            REPORT_CURRENT_TOKEN(MSG_COMPOUND_STATEMENT);
            IN_ERROR_RECOVERY = 1;
            SKIP_TO_SYNC_TOKEN(TOK_RBRACE);
        }
    } while ((TYPE_FLAGS_AT(CURRENT_TOKEN) & 0x100) || (TYPE_FLAGS_AT(CURRENT_TOKEN) & 8));
    SWITCH_OUTER = saved;
}
