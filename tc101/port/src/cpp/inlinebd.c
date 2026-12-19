/* inlinebd.c: from tc101/tcc/src/cpp/INLINEBD.C (overlay ovr079): inline function bodies are
   not compiled where they appear.  When the parser meets the body of an inline function
   (FUNCDEF.C) or of a member function defined inside its class (CLASSDEF.C),
   RECORD_INLINE_BODY copies the body's tokens into the token stream TOKEN_STREAM_HANDLE and
   remembers where they start in the symbol (SYM_INLINE_POS).  COMPILE_INLINE_BODY later
   replays those tokens through INLINE_TOKEN_STREAM as if they were source text and runs the
   function-definition compiler on them, saving and restoring the parser state around it:
   with enabled 0 to check the body without generating code, with enabled 1 from CPPFINAL.C
   at the end of the file to emit an out-of-line copy.  While recording, the function loses
   its inline-expansion flag (function flag 4) if it has an ellipsis, more than 16
   parameters, or a statement keyword TYPE_FLAGS marks with 80h; asm statements are an
   error.  The token records (20 bytes in 1.01) and the 52h-byte function state
   BCC_TREE_SPECIAL are saved in host buffers (the original copies them with F_SCOPY@).

   Stage 10c part 7 writes from 1.01's source, bc20/port's C read beside it:
   RECORD_INLINE_BODY, COMPILE_INLINE_BODY (1.01's differences in the comment above each). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"
#include "fields.h"

#define TOKEN_STREAM_POS W(TOKEN_STREAM_POS_P)
#define FUNCTION_BODY_DEPTH B(FUNCTION_BODY_DEPTH_P)
#define FUNCTION_NAME_TEXT D(FUNCTION_NAME_TEXT_P)
#define ERROR_COUNT W(ERROR_COUNT_P)
#define TOKEN_RECORD_SIZE 0x14      /* 1.01 (2.0: 19) */
#define CONTEXT_SIZE 0x52           /* 1.01 (2.0: 80) */
#define TOK_EOF_101 0

/* records the tokens from the current token (a ':' starting a constructor's
   mem-initializer list, or the '{') to the matching '}' and leaves the parser after the
   body.  symbol is the function (0 to just skip and record a body): it is marked inline
   kind 1, defined, storage class 3, and eligible for inline expansion unless the checks
   fail.  The mem-initializer list is skipped crudely: tokens are taken while TYPE_FLAGS has
   800h or they are commas, which stops at the '{'.  1.01: the function flags a byte; a
   do-while on nesting, end of file clearing it (and skipping ADVANCE_TOKEN); the closing
   '}' taken by the loop's ADVANCE_TOKEN, before the stream is closed */
void RECORD_INLINE_BODY(u16 symbol)
{
    u8 eligible = 0, warned = 0;
    if (symbol) {
        SYM_B(symbol, SYM_INLINE_ACCESS) = (SYM_B(symbol, SYM_INLINE_ACCESS) & 0xFC) | 1;
        SYM_W(symbol, SYM_INLINE_POS) = TOKEN_STREAM_POS;
        SYM_B(symbol, SYM_FLAGS) |= 3;
        SYM_B(symbol, SYM_STORAGE_CLASS) = (SYM_B(symbol, SYM_STORAGE_CLASS) & 7) | 0x18;
        SYM_B(symbol, SYM_FUNC_FLAGS) |= 4;
        if (!(TYPE_B(SYM_W(symbol, SYM_TYPE), TYPE_FUNC_FLAGS) & 4)) {
            i16 count = 0;
            for (u16 parameter = TYPE_W(SYM_W(symbol, SYM_TYPE), TYPE_PARAMS); parameter; parameter = FORMAL_W(parameter, FORMAL_NEXT))
                ++count;
            eligible = count <= 16;
        }
    }
    TOKEN_RECORD_STREAM = TOKEN_STREAM_HANDLE;
    STREAM_SEEK(TOKEN_STREAM_HANDLE, (i16)TOKEN_STREAM_POS);
    STREAM_PUT_TOKEN(TOKEN_STREAM_HANDLE, CURRENT_TOKEN_RECORD_P);
    RECORDING_TOKENS = 1;
    if (CURRENT_TOKEN == TOK_COLON) {
        ADVANCE_TOKEN();
        while ((TYPE_FLAGS_AT(CURRENT_TOKEN) & 0x800) || CURRENT_TOKEN == TOK_COMMA)
            ADVANCE_TOKEN();
    }
    if (CURRENT_TOKEN == TOK_LBRACE) {
        i16 nesting = 0;
        do {
            if (CURRENT_TOKEN == TOK_EOF_101) {
                nesting = 0;
                REPORT_CURRENT_TOKEN(MSG_COMPOUND_STATEMENT);
                continue;
            }
            if (CURRENT_TOKEN == TOK_LBRACE)
                ++nesting;
            else if (CURRENT_TOKEN == TOK_RBRACE)
                --nesting;
            else if (TYPE_FLAGS_AT(CURRENT_TOKEN) & 0x80) {
                if (CURRENT_TOKEN == TOK_ASM) {
                    if (!warned) {
                        REPORT_CURRENT_TOKEN(MSG_INLINE_ASSEMBLY_NOT_214);
                        warned = 1;
                    }
                    BCC_LEX_SKIP();
                } else
                    REPORT_DIAGNOSTIC(MSG_FUNCTIONS_CONTAINING, (i32)NAME_TEXT_COPY(TOKEN_NAMES_AT(CURRENT_TOKEN)), 0);
                eligible = 0;
            }
            ADVANCE_TOKEN();
        } while (nesting);
    }
    if (symbol && !eligible)
        SYM_B(symbol, SYM_FUNC_FLAGS) &= ~4;
    STREAM_PUT_TOKEN(TOKEN_STREAM_HANDLE, CURRENT_TOKEN_RECORD_P);
    STREAM_PUT_END(TOKEN_STREAM_HANDLE);
    TOKEN_STREAM_POS = (u16)STREAM_TELL(TOKEN_STREAM_HANDLE);
}

/* compiles the recorded body of the inline function symbol.  Saves the current and
   look-ahead tokens, file name, function name, parser flags and (inside a function body)
   the current function state; pushes symbol on INLINE_FUNCTION_STACK and the inline token
   stream on the input stack; seeks to the body and calls COMPILE_FUNCTION_DEFINITION with
   storage token 35h (static) and the owning class for a member function.  Code generation
   is on only if enabled (and stays off afterwards if errors occurred).  Bits 0-1 of the
   symbol's flags are cleared for the compile; with enabled 0 the saved flag byte is put
   back afterwards.  1.01: 20-byte token records with the location at 4 and 6; a 52h-byte
   function state; FUNCTION_DEF_POSITION one long */
void COMPILE_INLINE_BODY(u16 symbol, u8 enabled)
{
    u8 saved_context[CONTEXT_SIZE];
    u8 saved_token[TOKEN_RECORD_SIZE], saved_lookahead[TOKEN_RECORD_SIZE];
    for (int i = 0; i < TOKEN_RECORD_SIZE; i++)
        saved_token[i] = B(fp_add(CURRENT_TOKEN_RECORD_P, i));
    for (int i = 0; i < TOKEN_RECORD_SIZE; i++)
        saved_lookahead[i] = B(fp_add(TOKEN_TYPE_P, i));
    u16 saved_input = CURRENT_FILE_NAME;
    farptr saved_name = FUNCTION_NAME_TEXT;
    u16 saved_flags = SYM_B(symbol, SYM_FLAGS);
    u8 saved_parse = NO_ERRORS_YET;
    u8 saved_context_mode = FUNCTION_BODY_DEPTH;
    u16 saved_depth = SCOPE_STACK_DEPTH;
    u8 saved_permission = INLINE_OPTION_BLOCK_FLAG;
    if (saved_context_mode)
        for (int i = 0; i < CONTEXT_SIZE; i++)
            saved_context[i] = B(fp_add(BCC_TREE_SPECIAL_P, i));
    SYM_B(symbol, SYM_FLAGS) &= 0xFC;
    INLINE_FUNCTION_STACK = LIST_CONS(0, symbol);
    C26_SCOPE_STACK_AT(SCOPE_STACK_DEPTH) = INLINE_TOKEN_STREAM;
    ++SCOPE_STACK_DEPTH;
    STREAM_COPY_STATE(INLINE_TOKEN_STREAM, TOKEN_STREAM_HANDLE);
    STREAM_SEEK(INLINE_TOKEN_STREAM, (i16)SYM_W(symbol, SYM_INLINE_POS));
    STREAM_GET_TOKEN(INLINE_TOKEN_STREAM, CURRENT_TOKEN_RECORD_P);
    CURRENT_TOKEN = W(CURRENT_TOKEN_RECORD_P);
    STREAM_GET_TOKEN(INLINE_TOKEN_STREAM, TOKEN_TYPE_P);
    NO_ERRORS_YET = enabled;
    INLINE_OPTION_BLOCK_FLAG = INLINE_OPTION_BLOCK_FLAG && enabled;
    FUNCTION_DEF_LINE = W(fp_add(CURRENT_TOKEN_RECORD_P, 6));     /* location[1] */
    CURRENT_SOURCE_FILE = W(fp_add(CURRENT_TOKEN_RECORD_P, 4));   /* location[0] */
    W(FUNCTION_DEF_POSITION_P) = 0;
    W(fp_add(FUNCTION_DEF_POSITION_P, 2)) = 0;
    u16 owner = (SYM_B(symbol, SYM_FLAGS) & 0x10) ? SYM_W(SYM_W(symbol, SYM_OWNER_CLASS), SYM_TYPE) : 0;
    COMPILE_FUNCTION_DEFINITION(SYM_W(symbol, SYM_TYPE), owner, SYM_W(symbol, SYM_NAME), SYM_W(symbol, SYM_FUNC_KIND), TOK_STATIC, 0, 1);
    SCOPE_STACK_DEPTH = saved_depth;
    if (saved_context_mode)
        for (int i = 0; i < CONTEXT_SIZE; i++)
            B(fp_add(BCC_TREE_SPECIAL_P, i)) = saved_context[i];
    LIST_CELL_FREE(INLINE_FUNCTION_STACK);
    INLINE_FUNCTION_STACK = 0;
    CURRENT_FILE_NAME = saved_input;
    for (int i = 0; i < TOKEN_RECORD_SIZE; i++)
        B(fp_add(CURRENT_TOKEN_RECORD_P, i)) = saved_token[i];
    CURRENT_TOKEN = W(CURRENT_TOKEN_RECORD_P);
    for (int i = 0; i < TOKEN_RECORD_SIZE; i++)
        B(fp_add(TOKEN_TYPE_P, i)) = saved_lookahead[i];
    NO_ERRORS_YET = saved_parse && ERROR_COUNT == 0;
    FUNCTION_NAME_TEXT = saved_name;
    if (!enabled)
        SYM_B(symbol, SYM_FLAGS) = (u8)saved_flags;
    INLINE_OPTION_BLOCK_FLAG = saved_permission;
}
