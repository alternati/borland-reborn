/* cppifexp.c: from tc101/tcc/src/preproc/CPPIFEXP.C (overlay ovr077).

   Carried from bc20/port/src/preproc/cppifexp.c; the file's other functions are not translated
   yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   EVAL_CONSTANT_CONDITION, FIND_NAMED_FUNCTION_PREPARED (the same but for names and
   constants).

   1.01: the token record is 20 bytes (2.0: 19); TOK_NONE 81h; TOK_EOL by name;
   FIND_NAMED_FUNCTION_PREPARED reads TYPE_KIND at 2 and TYPE_PARAMS at 0Ah. */
#include "port.h"
#include "pool.h"
#include "fields.h"
#include "token.h"
#include "kind.h"
#include "exprop.h"
#include "data.h"
#include "msg.h"
#include "protos.h"
#include "variadic.h"

#define TOKEN_SIZE 20     /* 1.01: a token record is 20 bytes (2.0: 19) */

#define TOKEN_CONST_VALUE SD(TOKEN_CONST_VALUE_P)

/* 1 with the value in TOKEN_CONST_VALUE if the expression, converted to long, folds to a
   constant (an EOP_CONST node, its long value at offset 10); else "constant expression
   required" and 0.  Token recording is off while the directive is read, so its tokens
   never enter a token stream. */
i16 EVAL_CONSTANT_CONDITION(void)
{
    u8 saved[TOKEN_SIZE];
    u8 saved_mode = RECORDING_TOKENS;
    MACRO_MODE = 1;
    LEX_NEXT_TOKEN();
    for (int i = 0; i < TOKEN_SIZE; i++) {
        saved[i] = B(fp_add(CURRENT_TOKEN_RECORD_P, i));
        B(fp_add(CURRENT_TOKEN_RECORD_P, i)) = B(fp_add(TOKEN_TYPE_P, i));
    }
    RECORDING_TOKENS = 0;
    CURRENT_TOKEN = W(CURRENT_TOKEN_RECORD_P);
    W(TOKEN_TYPE_P) = TOK_NONE;
    u16 expression = SIMPLIFY_EXPRESSION(ANALYZE_AND_DECAY(PARSE_ASSIGNMENT_EXPR(TOK_EOL), LONG_TYPE), 0);
    MACRO_MODE = 0;
    for (int i = 0; i < TOKEN_SIZE; i++)
        B(fp_add(CURRENT_TOKEN_RECORD_P, i)) = saved[i];
    CURRENT_TOKEN = W(CURRENT_TOKEN_RECORD_P);
    RECORDING_TOKENS = saved_mode;
    if (EXPR_W(expression, EXPR_OP) == EOP_CONST) {
        TOKEN_CONST_VALUE = EXPR_L(expression, EXPR_VALUE);
        FREE_EXPR_TREE(expression);
        return 1;
    }
    REPORT_ERROR(MSG_CONSTANT_EXPRESSION);
    FREE_EXPR_TREE(expression);
    return 0;
}

/* the name in NAME_BUFFER: FFFFh if undefined (reported), the prepared symbol if it is a
   function (TK_FUNCTION) taking no parameters (any function with allow_parameters), else 0 */
u16 FIND_NAMED_FUNCTION_PREPARED(u16 allow_parameters)
{
    u16 symbol = LOOKUP_NAME(BCC_SYMBOL_CREATE(NAME_BUFFER_P, 0));
    if (!symbol) {
        REPORT_PRAGMA_ERROR(MSG_UNDEFINED_SYMBOL, NAME_BUFFER_P);
        return 0xFFFF;
    }
    u16 type = SYM_W(symbol, SYM_TYPE);
    if (TYPE_W(type, TYPE_KIND) == TK_FUNCTION && (allow_parameters || !TYPE_W(type, TYPE_PARAMS)))
        return PREPARE_SYMBOL(symbol);
    return 0;
}
