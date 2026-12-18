/* declspec.c: from tc101/tcc/src/parser/DECLSPEC.C (overlay ovr069): declaration specifiers and declarators for
   the C++ front end (also used for C when CPP_MODE is clear).  PARSE_DECL_SPECIFIERS reads
   the specifiers of a declaration (storage class, friend, virtual, inline, type keywords, a
   typedef name, a struct/union/class/enum specifier) and gives the base type;
   PARSE_DECLARATOR then reads one declarator and gives the full type and the declared
   name.  Unlike the C front end (CDECLR.C), declarators are built directly as type
   records: pointer, array and function types are made from the outside in with the
   innermost slot left open, and ATTACH_DECLARATOR_BASE fills it with the base type.

   Modifiers travel in a three-byte struct C16Spec: calling convention (cdecl 1, pascal 2,
   interrupt 4), distance or segment (_es 1, _cs 2, _ss 3, _ds 4, _seg 7, near 8, far 9,
   huge 10, 11 a member pointer's), and _loadds 2, _saveregs 10h, _export 80h.  It is
   passed by value as two words, the high one (third and a pad byte) first, and
   PARSE_TYPE_MODIFIERS returns it through a buffer whose address the caller passes; the
   type-word record of BUILD_BASIC_TYPE goes as its four words, last first (README,
   structure arguments).  The locals whose addresses are passed on live in the scratch
   area in the original frame's layout.

   Type record offsets: 0 kind (0Dh near pointer, 0Eh _seg pointer, 0Fh far pointer, 10h
   huge pointer, 11h array, 12h function, 13h struct or class, 14h union, 15h enum), 2
   attributes (1 const, 2 volatile, 20h reference or runtime array bound, 40h old-style
   function or far array, 80h distance given explicitly), 3 member class, 5 struct body, 7
   target or result, 9 parameter list or array count, 11 calling convention or member
   pointer class, 12 function flags, 13 pointer segment mode (80h = not yet attached).  CL
   reads the class body record, whose word 24 holds the class flags.

   Carried from bc20/port/src/parser/declspec.c, TCC.EXE's code being close to BCC.EXE's
   (carry.tsv: similar; tools/carrylist.py): MORE_TYPE_WORDS, PARSE_OLD_STYLE_PARAMS (the
   same but for names and constants); the file's other functions are not translated yet.

   1.01: MORE_TYPE_WORDS' "no token" is TOK_NONE, 81h (2.0: 82h). */
#include <string.h>
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"
#include "variadic.h"
#define A(n, o) FORMAL_W((n), (o))
#define TOKEN_TYPE W(TOKEN_TYPE_P)
#define CURRENT_TOKEN_VALUE D(CURRENT_TOKEN_VALUE_P)

static u16 peek_kind(void)
{
    PEEK_TOKEN();
    return TOKEN_TYPE;
}

/* an old-style identifier list "f(a, b, c)" up to ')' as FORMAL records with names only
   (types come later, in PARSE_KR_PARAMETERS).  A repeated name is reported */
u16 PARSE_OLD_STYLE_PARAMS(void)
{
    u16 tail = 0, head = 0;
    while (CURRENT_TOKEN == TOK_IDENT) {
        u16 next = ALLOC_FORMAL_RECORD();
        A(next, 4) = (u16)CURRENT_TOKEN_VALUE;
        if (!tail)
            head = next;
        else
            A(tail, 0) = next;
        tail = next;
        u16 node = head;
        while (A(node, 4) != (u16)CURRENT_TOKEN_VALUE)
            node = A(node, 0);
        if (node != tail)
            REPORT_DIAGNOSTIC(MSG_MULTIPLE_DECLARATION, (i32)NAME_TEXT_COPY(A(node, 4)), 0);
        ADVANCE_TOKEN();
        if (CURRENT_TOKEN != TOK_RPAREN) {
            if (CURRENT_TOKEN == TOK_COMMA) {
                while (CURRENT_TOKEN == TOK_COMMA) {
                    ADVANCE_TOKEN();
                    if (CURRENT_TOKEN == TOK_RPAREN || CURRENT_TOKEN == TOK_COMMA)
                        REPORT_CURRENT_TOKEN(MSG_IDENTIFIER_EXPECTED);
                }
            } else {
                REPORT_CURRENT_TOKEN(MSG_EXPECTED_202);
                IN_ERROR_RECOVERY = 1;
            }
        }
    }
    if (CURRENT_TOKEN != TOK_RPAREN) {
        REPORT_CURRENT_TOKEN(MSG_EXPECTED_233);
        IN_ERROR_RECOVERY = 1;
        SKIP_TO_SYNC_TOKEN(TOK_RPAREN);
    }
    if (CURRENT_TOKEN == TOK_RPAREN)
        ADVANCE_TOKEN();
    return head;
}

/* nonzero while the current token can continue the specifiers: a type start that is not
   '~', and an identifier only if no type has been seen yet (in C++ also not when followed
   by '::', a qualified name) */
u8 MORE_TYPE_WORDS(u16 primary)
{
    return TOKEN_IS_TYPE_START_BODY(CURRENT_TOKEN_RECORD_P) && CURRENT_TOKEN != TOK_TILDE &&
           (CURRENT_TOKEN != TOK_IDENT || primary == TOK_NONE) &&
           (!CPP_MODE || CURRENT_TOKEN != TOK_IDENT ||
            (peek_kind() != 0x67 &&
             (primary == TOK_NONE || primary == 0x45 || primary == 0x3A || primary == 0x3C || primary == 0x40 || primary == 0x41)));
}
