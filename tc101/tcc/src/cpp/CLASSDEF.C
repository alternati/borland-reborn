/* target: ovr117_C201UNIT */
/* Role: C++ classes: parses class definitions: base-class lists, access specifiers, member,
   friend and virtual function declarations, pure specifiers, member type finishing. Entry
   points: PARSE_STATE_CHECK, BCC_TYPE_RESOLVE_NAME. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: the C++ part of parsing a class definition. CLSMEMB.C runs the loop over
   the member declarations of a class body; for C++ it calls into this file through
   far entry stubs whose names differ from the functions here. Matching the dispatch
   codes, the stubs are probably: TYPE_BASE_FAR TYPE_BASE (the base clause),
   TYPE_CLASSIFY_FAR TYPE_CLASSIFY (kind of member declaration), TYPE_SCOPE_FAR
   TYPE_SCOPE (public:/private:/protected:), TYPE_DECLARE_FAR TYPE_DECLARE (access
   declaration Base::m;), TYPE_RELINK_FAR TYPE_RELINK (anonymous union member),
   TYPE_FINALIZE_FAR TYPE_FINALIZE (friend), TYPE_ENUM_FAR TYPE_ENUM (constructor
   declaration), TYPE_DEFER_FAR TYPE_DEFER (end of the member list),
   BCC_TYPE_FINISH_FAR TYPE_DISPATCH (one declarator), and BCC_DECL_CASE0/2/3/4 for
   TYPE_APPLY (typedef), TYPE_ARRAY (friend with a declarator), TYPE_RECORD (member
   function) and TYPE_VIRTUAL (static data member); also TYPE_PATH_FAR,
   TYPE_OPERATOR_FAR, TYPE_OFFSET_FAR and TYPE_ATTACH_FAR. Several names (TYPE_ENUM,
   TYPE_ARRAY, TYPE_VIRTUAL, TYPE_RECORD) do not say what the function does.
   State: STRUCT_BODY_TYPE is the class, ACTIVE_LIST its tag symbol, CLASS_KEY_TOKEN
   its keyword (0x68 class, 0x43 union), SCOPE_STATE the current access (0 public, 1
   protected, 2 private, 4 for hidden members), CLASS_VTABLE_SIZE the bytes of virtual
   table entries so far. A member declaration is described by TYPE_EXPR,
   CURRENT_DECLARATOR_NAME, STORAGE_CLASS_TOKEN (0x82 none, 0x35 static, 0x6B inline,
   0x37 typedef), SPECIAL_MEMBER_KIND (0 plain, 1 operator, 2 conversion, 3
   constructor, 4 destructor), MEMBER_QUALIFIER_CLASS (the X of X::name),
   MEMBER_DECL_FRIEND, PARSE_FLAG2 (the virtual keyword), NO_THIS_PARAMETER (static
   member function, operator new/delete), RETURN_TYPE_OMITTED and, for dynamically
   dispatched (DDVT) functions declared "= [n]", DISPATCH_NUMBER and
   DISPATCH_NUMBER_GIVEN.
   Virtual functions get SYM_VIRTUAL_INDEX = their entry's byte offset in the table
   plus 1 (TYPE_OFFSET); a function overriding one in the base that shares the table
   pointer (BASE_USED) reuses its slot. Friend information is kept in two places: a
   friend class F of class A gets A on the list at word 0x0A of F's tag body, and a
   friend function gets A on its CACHE_HEAD entry (CACHE_ADD); IS_FRIEND in ACCESS.C
   reads both. Many functions use register pseudo-variables and raw offsets (tag body
   2 members, 6 tag symbol, 10 friend list, 12 bases, 16 vtable size, 24 class flags;
   word-indexed reads such as ((unsigned int far *)p)[2] are byte offset 4, SYM_TYPE
   for a symbol) as the original did; do-nothing statements such as _AX=_AX are kept
   for byte matching. */
/* Original CO03F (ovr_1cd3_883b) as one source. */
/* opts: -mm -G -O -Z -p -Y -rd -a -y */
/* 1.01: -rd (only declared register variables): without it TCC 1.01 puts CACHE_ADD's
   key in DI, which TCC.EXE reads from [bp+6].
   1.01: Turbo C++ 1.01 has no DDVT ("= [n]" dispatch numbers: TYPE_SETUP and
   TYPE_INHERIT are not in TCC.EXE, nor DISPATCH_NUMBER_GIVEN or class flags
   0x400/0x800), no huge classes (class flag 0x100), no local-class checks
   (FUNCTION_BODY_DEPTH, MSG_CANNOT_HAVE_LOCAL) and no tag body: a class's body is in
   its own type record, so the tag fields are read straight from the type (TAG_W(t,x),
   not through TYPE_TAG_BODY): 8 members, 0x0E tag symbol, 0x12 friend list (2.0
   0x0A), 0x14 bases, 0x16 access declarations, 0x18 vtable size, 0x1C this type, 0x1E
   own size, 0x20 class flags (a byte). TOK_NONE is 0x81 (bc20 0x82). */
#include <dos.h>
#include "RTL.H"
#include "DATA.H"
#include "MSG.H"
#include "TOKEN.H"
#include "POOL.H"
#include "STRUCTS.H"
#include "FRONTEND.H"
#include "SYMKIND.H"
extern unsigned long CURRENT_TOKEN_VALUE;

extern char far pascal BCC_PARSE_BEGIN(unsigned int);
extern void far pascal BCC_PARSE_PUSH(unsigned int);
extern char far pascal BCC_PARSE_QUERY(void);
extern void far pascal BCC_PARSE_POP(unsigned int);

/* ---- PSTATE (listing ovr_1cd3_883b:83B0) ---- */
/* PARSE_STATE_CHECK: after "X(" inside class X: a trial parse (BCC_PARSE_BEGIN ...
   BCC_PARSE_POP) that answers whether the parenthesis starts a constructor's
   parameter list (nonzero, probably) rather than a declarator of a member of type X. */
unsigned char far pascal PARSE_STATE_CHECK(void)
{
    char result=0;
    if(BCC_PARSE_BEGIN(1)) {
        BCC_PARSE_PUSH(1);
        if(CURRENT_TOKEN==TOK_LPAREN) result=BCC_PARSE_QUERY();
        BCC_PARSE_POP(1);
    }
    return result;
}

extern unsigned int far pascal BCC_TYPE_PRIMARY(unsigned int);
extern unsigned int far pascal LOOKUP_NAME(unsigned int);
extern void far pascal REPORT_CURRENT_TOKEN(int);
extern void far pascal REPORT_NAME_DIAGNOSTIC(unsigned int,unsigned int);

/* ---- TNAME (listing ovr_1cd3_883b:83EE) ---- */
/* BCC_TYPE_RESOLVE_NAME: the class type named by the current identifier (CURRENT_TOKEN_VALUE),
   as used before '::': a tag or typedef (storage class 11 or 8) of a class type, else
   MSG_TYPE_QUALIFIER_MUST (or MSG_UNDEFINED_SYMBOL) and 0. Does not advance. */
unsigned int far pascal BCC_TYPE_RESOLVE_NAME(void)
{
    register unsigned int result=0;
    register unsigned int node;
    node=BCC_TYPE_PRIMARY(CURRENT_TOKEN_VALUE);
    if (!node) node=LOOKUP_NAME(CURRENT_TOKEN_VALUE);
    if (!node) REPORT_CURRENT_TOKEN(MSG_UNDEFINED_SYMBOL);
    else {
        if ((SYM_B(node,SYM_STORAGE_CLASS)>>3)==SC_TAG || (SYM_B(node,SYM_STORAGE_CLASS)>>3)==SC_TYPEDEF) {
            if (SYM_W(node,SYM_TYPE)) {
                /* 1.01: the kind word is at TYPE_KIND (+2), not at 0 */
                if (EXPR_FLAGS[TYPE_W(SYM_W(node,SYM_TYPE),TYPE_KIND)]&KF_STRUCT) {
                    result=SYM_W(node,SYM_TYPE);
                    goto done;
                }
            }
        }
        REPORT_NAME_DIAGNOSTIC(MSG_TYPE_QUALIFIER_MUST,SYM_W(node,SYM_NAME));
    }
done:
    return result;
}

/* ---- TPATH (listing ovr_1cd3_883b:8482) ---- */
struct DeclarationFlags { unsigned char first,second,third; };
extern struct DeclarationFlags EXPR_TEMP2;
extern unsigned int TOKEN_TYPE;

extern void far pascal ADVANCE_TOKEN(void);
extern struct DeclarationFlags far pascal PARSE_TYPE_MODIFIERS(struct DeclarationFlags);
extern unsigned int far pascal PARSE_POINTER_DECLARATOR(unsigned int,struct DeclarationFlags);
extern unsigned int far pascal COPY_TYPE_RECORD(unsigned int);
extern void far pascal PEEK_TOKEN(void);
/* TYPE_PATH: the pointer part of a C++ declarator: any sequence of '*', '&' and
   X::*, with type modifiers, applied to type initial. X::* makes a pointer to member
   (the member class goes into a copy of the type, pointer mode 0x0B); a qualifier X::
   left over in front of the name is returned in *result (0 if none). mode 0 also
   accepts "X:" (reported as MSG_FOUND_INSTEAD). text receives the modifier set.
   Returns the type built; _SI holds it and _DI the pending qualifier class.
   1.01: no scratch parameter and no temporary set: the modifiers are kept in *text
   (TCC.EXE: retf 0Ch, a 2-byte frame, every modifier store through [bp+6]). */
static unsigned int far pascal TYPE_PATH(unsigned int initial,unsigned int mode,unsigned int far *result,struct DeclarationFlags far *text)
{
    unsigned char changed;
    register unsigned int type;
    register unsigned int qualifier;
    type=initial;qualifier=0;changed=0;
    *result=0;
    while(CURRENT_TOKEN==TOK_SCOPE) {REPORT_CURRENT_TOKEN(MSG_REQUIRES_PRECEEDING);ADVANCE_TOKEN();}
    *text=PARSE_TYPE_MODIFIERS(*text);
    /* 1.01: the '*'/'&' arm jumps back here (goto loop_entry) and shares the
       PARSE_TYPE_MODIFIERS call and store above (TCC.EXE 01A2: jmp 010Ch). The
       no-effect statement under the label leaves an op in the block that holds the
       loop's jmp to its test, so jump optimisation neither threads the arm's goto
       through that jmp nor hands the jmp to the block above, and cross-jumping
       (under -G only against the block that falls through) merges the two tails.
       A bare label or an empty statement does not: the arm then jumps to the test. */
loop_entry:
    (void)0;
    while(CURRENT_TOKEN==TOK_STAR || CURRENT_TOKEN==TOK_AMPERSAND ||
          CURRENT_TOKEN==TOK_IDENT && ((PEEK_TOKEN(),TOKEN_TYPE)==TOK_SCOPE ||
          (PEEK_TOKEN(),TOKEN_TYPE)==TOK_DOT || mode==0 && (PEEK_TOKEN(),TOKEN_TYPE)==TOK_COLON)) {
        if(CURRENT_TOKEN==TOK_STAR && qualifier!=0) {
            if(type!=0) {
                type=COPY_TYPE_RECORD(type);
                if(TYPE_W(type,TYPE_MEMBER_CLASS)==0) TYPE_W(type,TYPE_MEMBER_CLASS)=qualifier;
                else REPORT_CURRENT_TOKEN(MSG_MULTIPLE_SCOPE);
                qualifier=0;
            }
            if(text->second!=0) REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
            text->second=0x0B;
        }
        if(CURRENT_TOKEN==TOK_STAR || CURRENT_TOKEN==TOK_AMPERSAND) {
            changed=1;
            type=PARSE_POINTER_DECLARATOR(type,*text);
            TYPE_W(type,TYPE_CALL_CONV)=qualifier;
            qualifier=0;
            *text=PARSE_TYPE_MODIFIERS(EXPR_TEMP2);
            goto loop_entry;
        } else {
            if(qualifier!=0) REPORT_CURRENT_TOKEN(MSG_MULTIPLE_SCOPE);
            qualifier=BCC_TYPE_RESOLVE_NAME();
            changed=0;
            ADVANCE_TOKEN();
            if(CURRENT_TOKEN==TOK_DOT) REPORT_CURRENT_TOKEN(MSG_OBSOLETE_SYNTAX_USE);
            else if(CURRENT_TOKEN==TOK_COLON) REPORT_CURRENT_TOKEN(MSG_FOUND_INSTEAD);
            ADVANCE_TOKEN();
        }
    }
    if(!changed) *result=qualifier;
    return type;
}

extern unsigned int CURRENT_TOKEN_RECORD;
extern unsigned int TOKEN_TYPE;
extern unsigned char far TOKEN_IS_TYPE_START(void far *value);
extern void far pascal PARSE_DECL_SPECIFIERS(unsigned int,unsigned int far *,unsigned char far *,unsigned char far *,unsigned int far *,struct C16Spec far *,unsigned char far *);
extern char far * far pascal NAME_TEXT_COPY(unsigned int);
extern void far pascal REPORT_DIAGNOSTIC();

/* ---- TOPER (listing ovr_1cd3_883b:8697) ---- */
/* 1.01: PARSE_DECLARATOR has one pointer less (no last C16Spec result; TCC.EXE pushes
   seven arguments in TYPE_OPERATOR and TYPE_DISPATCH). */
extern void far pascal PARSE_DECLARATOR(unsigned int,unsigned int,unsigned int far *,unsigned int far *,unsigned int far *,unsigned int far *,struct C16Spec far *);

extern void far REQUIRE_TOKEN_ELSE_ERROR(int first, int second);

/* TYPE_OPERATOR: the name part "operator op", "operator type" or "~X" of a
   declarator. *name gets the member name (TOKEN_NAMES of the operator token, of 0x37
   for conversion functions, or the destructor name DTOR_NAME) and *kind 1
   operator, 2 conversion, 4 destructor. For a conversion function the declared type
   is returned (a written return type is MSG_BAD_RETURN_TYPE_TYPE inside a class),
   otherwise fallback. ~X must name class scope (or the class being defined). */
static unsigned int far pascal TYPE_OPERATOR(unsigned int fallback,
    unsigned int scope, unsigned int far *name, unsigned int far *kind)
{
    unsigned char first;
    unsigned char second;
    unsigned int code;
    unsigned int a;
    unsigned int b;
    unsigned int declared;
    struct C16Spec spec;
    unsigned char third;
    unsigned int value;
    register unsigned int token;
    register unsigned int node;

    token = TOK_NONE;
    if (CURRENT_TOKEN == TOK_OPERATOR) {
        ADVANCE_TOKEN();
        token = CURRENT_TOKEN;
        if (CURRENT_TOKEN != TOK_TILDE && TOKEN_IS_TYPE_START((void far *)&CURRENT_TOKEN_RECORD) != 0) {
            PEEK_TOKEN();
            if (TOKEN_TYPE != TOK_SCOPE) {
                token = TOK_CONVERSION;
                value = INT_TYPE;
                PARSE_DECL_SPECIFIERS(6, (void far *)&code, (void far *)&first,
                    (void far *)&second, (void far *)&value,
                    (void far *)&spec, (void far *)&third);
                if (code != TOK_NONE || first != 0 || second != 0) {
                    REPORT_DIAGNOSTIC(MSG_STORAGE_CLASS_NOT_258,first ? (char far *)STR_FRIEND_4 :
                        second ? (char far *)STR_VIRTUAL_4 : NAME_TEXT_COPY(TOKEN_NAMES[code]),0L);
                }
                PARSE_DECLARATOR(value, 6, (void far *)&value, (void far *)&declared,
                    (void far *)&a, (void far *)&b, (void far *)&spec);
                if (BCC_TREE_FLAG != 0) {
                    if (!RETURN_TYPE_OMITTED)
                        REPORT_CURRENT_TOKEN(MSG_BAD_RETURN_TYPE_TYPE);
                }
                *kind = 2;
                *name = TOKEN_NAMES[token];
                return value;
            }
        }
        *kind = 1;
        *name = TOKEN_NAMES[token];
        if ((TYPE_FLAGS[CURRENT_TOKEN] & 0x400) == 0)
            REPORT_CURRENT_TOKEN(MSG_OVERLOADABLE_OPERATOR);
        ADVANCE_TOKEN();
        if (token == TOK_LPAREN) {
            REQUIRE_TOKEN_ELSE_ERROR(TOK_RPAREN, MSG_EXPECTED_233);  /* 1.01: 2.0's 0xE9 */
            return fallback;
        }
        if (token == TOK_LBRACKET) {
            if (CURRENT_TOKEN == TOK_RBRACKET)
                ADVANCE_TOKEN();
            else
                REPORT_DIAGNOSTIC(MSG_MISSING, (char far *)STR_OPERATOR_5, 0L);
        }
        return fallback;
    }
    if (CURRENT_TOKEN != TOK_TILDE)
        goto finish;
    ADVANCE_TOKEN();
    *name = DTOR_NAME;
    *kind = 4;
    if (CURRENT_TOKEN != TOK_IDENT)
        goto finish;
    if (scope == 0 && BCC_TREE_FLAG != 0)
        scope = STRUCT_BODY_TYPE;
    node = LOOKUP_NAME(CURRENT_TOKEN_VALUE);
    if (((int)((unsigned char far *)MK_FP(SYMBOL_POOL_SEG, node))[7] >> 3) == SC_TAG) {
        if (*(unsigned int far *)MK_FP(SYMBOL_POOL_SEG, node + SYM_TYPE) != scope) {
            REPORT_CURRENT_TOKEN(MSG_DESTRUCTOR_NAME_MUST);
            /* 1.01: -y on the opts line (a line-number op) keeps this call apart;
               2.0's no-op _AX=_AX is not needed. */
        }
    } else {
        REPORT_CURRENT_TOKEN(MSG_TYPE_NAME_EXPECTED);
    }
    ADVANCE_TOKEN();
finish:
    return fallback;
}

/* ---- LFIND (listing ovr_1cd3_883b:88B1) ---- */

/* LIST_FIND: searches list (a base list) and, recursively, the bases of its entries
   for another entry of the same class as base entry target where at least one of the
   two is non-virtual. Returns the entry found or 0. Used to warn about a base that is
   also reached through another base (MSG_INACCESSIBLE_BECAUSE).
   1.01: the two base types are compared themselves (not their tag bodies). */
static int near pascal LIST_FIND(register unsigned int target,
                                 register unsigned int list)
{
    while (list != 0) {
        if (list != target &&
            ((unsigned int far *)MK_FP(BASE_LIST_SEG, target))[1] ==
            ((unsigned int far *)MK_FP(BASE_LIST_SEG, list))[1] &&
            (((unsigned char far *)MK_FP(BASE_LIST_SEG, target))[7] == 0 ||
             ((unsigned char far *)MK_FP(BASE_LIST_SEG, list))[7] == 0))
            break;
        if (LIST_FIND(target,
                TAG_W(((unsigned int far *)MK_FP(BASE_LIST_SEG, list))[1], TAG_BASES)))
            break;
        list = ((unsigned int far *)MK_FP(BASE_LIST_SEG, list))[0];
    }
    return list;
}

extern unsigned int far pascal SKIP_TO_SYNC_TOKEN(unsigned int);
extern unsigned int far TYPE_LOOKUP_FAR(unsigned int name);
extern long far TYPE_SIZE(unsigned int node);
extern char far * far pascal FORMAT_TYPE(unsigned int);

/* ---- LPARSE (listing ovr_1cd3_883b:892B) ---- */
/* LIST_PARSE: parses the base-specifier list after ':' up to '{': each entry is
   [virtual] [public|private] Name (protected is not allowed, MSG_BASE_CLASS_CANNOT;
   the default access is public for struct, private for class). A base must be a
   complete class, not a union (MSG_MUST_PREVIOUSLY). Entries are collected with
   ADD_UNIQUE_PARAM (duplicates are MSG_BASE_CLASS_INCLUDED), put in declaration
   order, and checked with LIST_FIND. Returns the BASE list. */
static unsigned int near pascal LIST_PARSE(void)
{
    unsigned char qualifier;
    unsigned char scope;
    unsigned char seen;
    unsigned int head;
    struct ParameterItem item;
    unsigned int duplicate;
    unsigned char status;
    register unsigned int node;

    ADVANCE_TOKEN();
    if (CURRENT_TOKEN == TOK_LBRACE)
        REPORT_CURRENT_TOKEN(MSG_TYPE_NAME_EXPECTED);
    scope = SCOPE_STATE == 0;
    seen = 0;
    head = 0;
    goto outer_test;

outer_body:
    qualifier = 0;
    goto qualifier_test;

qualifier_body:
    if (CURRENT_TOKEN == TOK_VIRTUAL) {
        if (qualifier != 0)
            REPORT_CURRENT_TOKEN(MSG_VIRTUAL_SPECIFIED_MORE);
        qualifier = 1;
    } else {
        if (seen != 0)
            REPORT_CURRENT_TOKEN(MSG_SPECIFIES_MULTIPLE);
        if (CURRENT_TOKEN == TOK_PROTECTED) {
            REPORT_CURRENT_TOKEN(MSG_BASE_CLASS_CANNOT);
        } else {
            scope = CURRENT_TOKEN == TOK_PUBLIC;
        }
        seen = 1;
    }
    ADVANCE_TOKEN();

qualifier_test:
    if (CURRENT_TOKEN == TOK_PUBLIC || CURRENT_TOKEN == TOK_PRIVATE ||
        CURRENT_TOKEN == TOK_PROTECTED || CURRENT_TOKEN == TOK_VIRTUAL)
        goto qualifier_body;
    if (CURRENT_TOKEN != TOK_IDENT) {
        REPORT_CURRENT_TOKEN(MSG_IDENTIFIER_EXPECTED);
        if (CURRENT_TOKEN == TOK_COMMA)
            ADVANCE_TOKEN();
        if (CURRENT_TOKEN == TOK_IDENT)
            goto item_done;
        SKIP_TO_SYNC_TOKEN(TOK_LBRACE);
        goto item_done;
    }
    node = TYPE_LOOKUP_FAR(CURRENT_TOKEN_VALUE);
    if (node == 0) {
        REPORT_CURRENT_TOKEN(MSG_TYPE_NAME_EXPECTED);
        goto item_done;
    }
    _ES=TYPE_POOL;_BX=ES_W(node,TYPE_KIND);
    if(!((unsigned int)EXPR_FLAGS[_BX]&KF_STRUCT)) goto invalid_item;
    if(ES_W(node,TYPE_KIND)==TK_UNION) goto invalid_item;
    if (TYPE_SIZE(node) != 0)
        goto accepted_item;
invalid_item:
    REPORT_NAME_DIAGNOSTIC(MSG_MUST_PREVIOUSLY,SYM_W(TAG_W(node,TAG_SYMBOL),SYM_NAME));
    goto item_done;
accepted_item:
    {
        item.type=node;
        item.offset=0;
        item.scope=scope;
        item.qualifier=qualifier;
        item.used=0;
        ADD_UNIQUE_PARAM(&head,item,&status);
        if (status != 0)
            REPORT_NAME_DIAGNOSTIC(MSG_BASE_CLASS_INCLUDED,SYM_W(TAG_W(node,TAG_SYMBOL),SYM_NAME));
        qualifier = 0;
        scope = 0;
        seen = 0;
    }

item_done:
    ADVANCE_TOKEN();
    if (CURRENT_TOKEN == TOK_COMMA) {
        ADVANCE_TOKEN();
        goto outer_test;
    }
    if (CURRENT_TOKEN != TOK_LBRACE)
        REPORT_CURRENT_TOKEN(MSG_EXPECTED_202);

outer_test:
    if (CURRENT_TOKEN == TOK_PUBLIC || CURRENT_TOKEN == TOK_PRIVATE ||
        CURRENT_TOKEN == TOK_PROTECTED || CURRENT_TOKEN == TOK_VIRTUAL ||
        CURRENT_TOKEN == TOK_IDENT)
        goto outer_body;
    if (CURRENT_TOKEN != TOK_LBRACE) {
        REPORT_CURRENT_TOKEN(MSG_EXPECTED_216);
        SKIP_TO_SYNC_TOKEN(TOK_LBRACE);
    }
    _SI=0;
    while(head!=0) {
        duplicate=head;
        _ES=BASE_LIST_SEG;_BX=duplicate;
        head=*(unsigned int far *)MK_FP(_ES,_BX);
        *(unsigned int far *)MK_FP(_ES,_BX)=_SI;
        _SI=duplicate;
    }
    head=_SI;
    _SI=head;
    while(_SI) {
        if((duplicate=LIST_FIND(_SI,head))!=0) {
            REPORT_DIAGNOSTIC(MSG_INACCESSIBLE_BECAUSE,FORMAT_TYPE(*(unsigned int far *)MK_FP(BASE_LIST_SEG,_SI+BASE_TYPE)),
                FORMAT_TYPE(*(unsigned int far *)MK_FP(BASE_LIST_SEG,duplicate+BASE_TYPE)));
        }
        _ES=BASE_LIST_SEG;_SI=*(unsigned int far *)MK_FP(_ES,_SI);
    }
    return head;
}

extern unsigned long TYPE_SIZE_LOW;
extern char far * far pascal FORMAT_TYPE(unsigned int);

/* ---- LFIN (listing ovr_1cd3_883b:8BBE) ---- */
/* LIST_FINISH: lays out the bases of STRUCT_BODY_TYPE: each non-virtual base at the
   next offset (TAG_OWN_SIZE of each), a virtual base taking only room for its virtual
   base pointer (the size of its TAG_THIS_TYPE). The first non-virtual base with a
   vtable at offset 0 shares its table pointer with the class (BASE_USED) and its
   vtable size is the start of CLASS_VTABLE_SIZE. Each base gets class flag 1 (used as
   a base), and flag 4 is set when there are virtual bases. The class's memory model
   (8 far, 0x10 near) must agree with its bases' (messages 0xA3, 0xA4); without any,
   MODEL_FAR_DATA makes it far, else near. Stores TAG_BASES and sets TYPE_SIZE_LOW to
   the bases' size.
   1.01: no huge classes (flag 0x100, third, OPTION_FLAG) and no DDVT or 0x400 flags
   passed on from the bases. */
static void near pascal LIST_FINISH(unsigned int list)
{
    unsigned long total;
    unsigned int current;
    unsigned char size_flag,first,second;
    register unsigned int context;
    context=STRUCT_BODY_TYPE;
    first=(TYPE_B(context,TAG_CLASS_FLAGS)&TAGF_FAR_CLASS)!=0;
    second=(TYPE_B(context,TAG_CLASS_FLAGS)&TAGF_NEAR_CLASS)!=0;
    total=0;
    _SI=list;CLASS_VTABLE_SIZE=0;size_flag=0;
    while(_SI) {
        _ES=BASE_LIST_SEG;ES_W(_SI,BASE_OFFSET)=(unsigned int)total;current=ES_W(_SI,BASE_TYPE);
        TYPE_B(current,TAG_CLASS_FLAGS)|=1;
        if((TYPE_B(current,TAG_CLASS_FLAGS)&TAGF_FAR_CLASS)!=0) {
            if(second!=0) {
                _AX=MSG_NEAR_CLASS_FAR_BASE;   /* 1.01: 2.0's 0xA5 */
raise:
                REPORT_DIAGNOSTIC(_AX,FORMAT_TYPE(current),0L);goto flags_done;
            }
            first=1;goto flags_done;
        }
        if(first!=0) {_AX=MSG_FAR_CLASS_NEAR_BASE;goto raise;}   /* 1.01: 2.0's 0xA4 */
        second=1;
flags_done:
        _ES=BASE_LIST_SEG;
        if(ES_B(_SI,BASE_VIRTUAL)!=0) {
            total+=TYPE_SIZE(TAG_W(ES_W(_SI,BASE_TYPE),TAG_THIS_TYPE));
            size_flag=1;
        } else {
            size_flag=size_flag!=0 || (TYPE_B(BASE_W(_SI,BASE_TYPE),TAG_CLASS_FLAGS)&TAGF_VIRTUAL_BASES)!=0;
            if(CLASS_VTABLE_SIZE==0 && total==0L) {
                CLASS_VTABLE_SIZE=TAG_W(BASE_W(_SI,BASE_TYPE),TAG_VTABLE_SIZE);
                if(CLASS_VTABLE_SIZE!=0) {_ES=BASE_LIST_SEG;ES_B(_SI,BASE_USED)=1;}
            }
            total+=TAG_W(BASE_W(_SI,BASE_TYPE),TAG_OWN_SIZE);
        }
        _ES=BASE_LIST_SEG;_SI=ES_W(_SI,BASE_NEXT);
    }
    TAG_W(context,TAG_BASES)=list;
    if(size_flag!=0) TYPE_B(context,TAG_CLASS_FLAGS)|=TAGF_VIRTUAL_BASES;
    if(!first && !second) first=MODEL_FAR_DATA;
    TYPE_B(context,TAG_CLASS_FLAGS)|=first!=0?8:0x10;
    TYPE_SIZE_LOW=total;
}

extern int far POOL_ALLOC(void far *pool, int size);
extern int far LIST_CONS(unsigned int cached, unsigned int value);

/* ---- CADD (listing ovr_1cd3_883b:8EB0) ---- */
/* CACHE_ADD: adds class value to the friend list of function key in the CACHE_HEAD
   records (6 bytes: next, function, CONS list of classes), creating the record.
   1.01: key is not a register variable (TCC.EXE compares with [bp+6]). */
static void near pascal CACHE_ADD(unsigned int key, unsigned int value)
{
    register unsigned int node;

    node = CACHE_HEAD;
    while (node != 0) {
        if (((unsigned int far *)MK_FP(CACHE_POOL, node))[1] == key)
            break;
        node = ((unsigned int far *)MK_FP(CACHE_POOL, node))[0];
    }
    if (node == 0) {
        node = POOL_ALLOC(&CACHE_POOL, 6);
        ((unsigned int far *)MK_FP(CACHE_POOL, node))[0] = CACHE_HEAD;
        ((unsigned int far *)MK_FP(CACHE_POOL, node))[1] = key;
        ((unsigned int far *)MK_FP(CACHE_POOL, node))[2] = 0;
        CACHE_HEAD = node;
    }
    ((unsigned int far *)MK_FP(CACHE_POOL, node))[2] =
        LIST_CONS(((unsigned int far *)MK_FP(CACHE_POOL, node))[2], value);
}

/* ---- TFIN (listing ovr_1cd3_883b:8F1F) ---- */

extern unsigned int far DECLARE_TAG(unsigned int name);
extern void far ADD_HIDDEN_PARAMETER(unsigned int node, unsigned int kind);
extern unsigned int far MAKE_POINTER_TYPE(unsigned int type, unsigned int value,
                                 unsigned char kind);
extern unsigned int far TYPE_BUILD(unsigned int first, unsigned int second,
                                unsigned int third, unsigned int fourth);
extern void far DECLARE_FUNCTION(unsigned int first, unsigned int second,
                        unsigned int third, unsigned int fourth,
                        unsigned int far *result, unsigned char far *extra);
extern unsigned int far NEW_RECORD_TYPE(unsigned int first, unsigned int second);

/* TYPE_FINALIZE: a friend declaration in the class body. "friend class F;" adds the
   current class to F's friend list (type word 0x12). A friend function is declared or
   found (X::f through TYPE_BUILD, others through DECLARE_FUNCTION; a constructor name
   becomes CTOR_NAME, operator new/delete are static) and gets the class on its
   CACHE_HEAD list. "friend F;" with F not yet declared declares a new class tag F
   (storage class 11) with the current class on its list. Friends that are data are
   MSG_FRIENDS_MUST_FUNCTIONS. Returns the function symbol, or 0. */
static int far pascal TYPE_FINALIZE(void)
{
    unsigned char extra;
    unsigned int result;
    register unsigned int node;

    if (PARSE_FLAG2 != 0 && MEMBER_QUALIFIER_CLASS == 0)
        REPORT_DIAGNOSTIC(MSG_STORAGE_CLASS_NOT_258, (char far *)STR_VIRTUAL_4, 0L);
    if (EXPR_FLAGS[TYPE_W(TYPE_EXPR, TYPE_KIND)] & KF_STRUCT) {
        if (CURRENT_DECLARATOR_NAME != 0)
            REPORT_CURRENT_TOKEN(MSG_FRIENDS_MUST_FUNCTIONS);
        /* 1.01: the friend list is the type's word 0x12 (2.0: tag body word 0x0A) */
        TAG_W(TYPE_EXPR, 0x12) = LIST_CONS(TAG_W(TYPE_EXPR, 0x12), ACTIVE_LIST);
        goto return_zero;
    }
    if (TYPE_W(TYPE_EXPR, TYPE_KIND) != TK_FUNCTION)
        goto check_other;
    if (SPECIAL_MEMBER_KIND == 0) {
        node = LOOKUP_NAME(CURRENT_DECLARATOR_NAME);
        if (node != 0 &&
            ((int)((unsigned char far *)MK_FP(SYMBOL_POOL_SEG, node))[7] >> 3) == SC_TAG &&
            ((unsigned int far *)MK_FP(SYMBOL_POOL_SEG, node))[2] == MEMBER_QUALIFIER_CLASS) {
            SPECIAL_MEMBER_KIND = FK_CTOR;
            if (!RETURN_TYPE_OMITTED)
                REPORT_NAME_DIAGNOSTIC(MSG_CONSTRUCTOR_CANNOT, CURRENT_DECLARATOR_NAME);
            CURRENT_DECLARATOR_NAME = CTOR_NAME;
        }
    }
    if (SPECIAL_MEMBER_KIND == FK_OPERATOR) {
        if (DECLARATOR_NAME_TOKEN != TOK_NEW && DECLARATOR_NAME_TOKEN != TOK_DELETE)
            goto build_result;
        if (STORAGE_CLASS_TOKEN != TOK_INLINE && STORAGE_CLASS_TOKEN != TOK_NONE)
            REPORT_NAME_DIAGNOSTIC(MSG_MEMBER_FUNCTIONS_CAN, CURRENT_DECLARATOR_NAME);
        NO_THIS_PARAMETER = 1;
        goto build_result;
    }
    if (SPECIAL_MEMBER_KIND == FK_CTOR) {
        if ((TYPE_B(MEMBER_QUALIFIER_CLASS, TAG_CLASS_FLAGS) & TAGF_VIRTUAL_BASES) != 0)
            ADD_HIDDEN_PARAMETER(TYPE_EXPR, TOK_VIRTUAL);
        *(unsigned int far *)MK_FP(TYPE_POOL,TYPE_EXPR+TYPE_TARGET)=MAKE_POINTER_TYPE(MEMBER_QUALIFIER_CLASS,0,0);
        goto build_result;
    }
    if (SPECIAL_MEMBER_KIND != FK_DTOR)
        goto build_result;
    ADD_HIDDEN_PARAMETER(TYPE_EXPR, TOK_DELETE);
    *(unsigned int far *)MK_FP(TYPE_POOL,TYPE_EXPR+TYPE_TARGET)=VOID_TYPE;

build_result:
    if (MEMBER_QUALIFIER_CLASS != 0) {
        result = TYPE_BUILD(MEMBER_QUALIFIER_CLASS, TYPE_EXPR, CURRENT_DECLARATOR_NAME, SPECIAL_MEMBER_KIND);
    } else {
        DECLARE_FUNCTION(TYPE_EXPR, CURRENT_DECLARATOR_NAME, SPECIAL_MEMBER_KIND, TOK_NONE,
                (unsigned int far *)&result, (unsigned char far *)&extra);
    }
    CACHE_ADD(result, ACTIVE_LIST);
    return result;

check_other:
    if (TYPE_EXPR != INT_TYPE)
        goto other_error;
    if (CURRENT_DECLARATOR_NAME == 0)
        goto other_error;
    if (MEMBER_QUALIFIER_CLASS != 0) {
other_scope_error:
        _AX=MSG_FRIEND_SIGNATURE;  /* 1.01: 2.0's 0x114 */
        goto other_raise;
    }
    result = LOOKUP_NAME(CURRENT_DECLARATOR_NAME);
    if(result!=0) {_AX=_AX;goto other_scope_error;}
other_check_new:
    if (MEMBER_QUALIFIER_CLASS != 0 || SPECIAL_MEMBER_KIND != 0)
        goto other_invalid;
    node = DECLARE_TAG(CURRENT_DECLARATOR_NAME);
    ((unsigned char far *)MK_FP(SYMBOL_POOL_SEG, node))[7] =
        (((unsigned char far *)MK_FP(SYMBOL_POOL_SEG, node))[7] & 7) | 0x58;
    ((unsigned int far *)MK_FP(SYMBOL_POOL_SEG, node))[2] = NEW_RECORD_TYPE(TOK_STRUCT, TOK_NONE);
    TAG_W(((unsigned int far *)MK_FP(SYMBOL_POOL_SEG, node))[2], TAG_SYMBOL) = node;
    TAG_W(((unsigned int far *)MK_FP(SYMBOL_POOL_SEG, node))[2], 0x12) =
        LIST_CONS(0, ACTIVE_LIST);
    goto return_zero;

other_invalid:
    REPORT_CURRENT_TOKEN(MSG_FRIENDS_MUST_FUNCTIONS);
    _AX=_AX;
    goto return_zero;

other_error:
    _AX=MSG_FRIENDS_MUST_FUNCTIONS;   /* 1.01: 2.0's 0xD2 */
other_raise:
    REPORT_CURRENT_TOKEN(_AX);

return_zero:
    return 0;
}

/* ---- TDECL (listing ovr_1cd3_883b:91C3) ---- */

extern char far * far pascal NAME_TEXT_COPY(unsigned int);
extern char far * far pascal FORMAT_TYPE(unsigned int);
extern void far pascal ADVANCE_TOKEN(void);
extern unsigned int far pascal FIND_MEMBER_REPORT(unsigned int,unsigned int);
extern unsigned int far pascal LIST_CONS_ALT(unsigned int,unsigned int);
/* TYPE_DECLARE: an access declaration "Base::name;" (or Base::operator op): Base must
   be a direct base (MSG_NOT_BASE_CLASS); not allowed in a private section; the member's
   access (and, for functions, every overload's) must equal the current section
   (MSG_ACCESS_DECLARATIONS, 0x68). The member is added to TAG_ACCESS_DECLS, which
   ACCESS_MODE_VIA_BASES consults.
   1.01: TYPE_OPERATOR's result is stored (type, [bp-4]) and the bases are compared by
   type. */
static void far pascal TYPE_DECLARE(void)
{
    unsigned int result,type,name,kind,inherit;
    result=TYPE_LOOKUP_FAR(CURRENT_TOKEN_VALUE);
    if(SCOPE_STATE==2) {
        _AX=MSG_ACCESS_PUBLIC_PROTECTED;  /* 1.01: 2.0's 0x104 */
raise_initial:
        REPORT_CURRENT_TOKEN(_AX);goto after_initial;
    }
    if(result==0) {_AX=MSG_TYPE_NAME_EXPECTED;goto raise_initial;}   /* 1.01: 2.0's 0xF7 */
    _BX=STRUCT_BODY_TYPE;_ES=TYPE_POOL;_SI=ES_W(_BX,TAG_BASES);
    _ES=BASE_LIST_SEG;ES_W(0,BASE_TYPE)=result;
    while(BASE_W(_SI,BASE_TYPE)!=result) {_ES=BASE_LIST_SEG;_SI=ES_W(_SI,BASE_NEXT);}
    if(_SI==0) {
        REPORT_DIAGNOSTIC(MSG_NOT_BASE_CLASS,NAME_TEXT_COPY(SYM_W(TAG_W(result,TAG_SYMBOL),SYM_NAME)),FORMAT_TYPE(STRUCT_BODY_TYPE));
    }
after_initial:
    ADVANCE_TOKEN();ADVANCE_TOKEN();
    if(CURRENT_TOKEN==TOK_OPERATOR) {
        type=TYPE_OPERATOR(0,0,&name,&kind);
        if(kind==2) {
            _AX=MSG_OVERLOADABLE_OPERATOR;   /* 1.01: 2.0's 0x9F */
raise_operator:
            REPORT_CURRENT_TOKEN(_AX);SKIP_TO_SYNC_TOKEN(TOK_SEMICOLON);return;
        }
    } else if(CURRENT_TOKEN==TOK_IDENT) {name=CURRENT_TOKEN_VALUE;kind=0;ADVANCE_TOKEN();}
    else {_AX=MSG_IDENTIFIER_EXPECTED;goto raise_operator;}   /* 1.01: 2.0's 0xD4 */
    if(result==0) return;
    _DI=FIND_MEMBER_REPORT(name,result);
    if(_DI==0) {
        _AX=MSG_FIELD_IDENTIFIER;   /* 1.01: 2.0's 0xD0 */
raise_member:
        REPORT_CURRENT_TOKEN(_AX);goto after_member;
    }
    _ES=MEMBER_SEGMENT;
    if(((ES_B(_DI,MEMB_FLAGS)>>2)&7)!=SCOPE_STATE) {_AX=MSG_ACCESS_DECLARATIONS;goto raise_member;}   /* 1.01: 2.0's 0x69 */
    _ES=MEMBER_SEGMENT;
    if((ES_B(_DI,MEMB_FLAGS)&MBF_KIND)==MBK_FUNCTION) {
        inherit=ES_W(_DI,MEMB_VALUE);
        while(inherit!=0) {
            _BX=inherit;_ES=SYMBOL_POOL_SEG;
            if((ES_B(_BX,SYM_INLINE_ACCESS)>>2)!=SCOPE_STATE) {REPORT_CURRENT_TOKEN(MSG_ACCESS_DECLARATIONS);_DI=0;goto after_member;}
            _BX=inherit;_ES=SYMBOL_POOL_SEG;inherit=ES_W(_BX,SYM_NEXT_OVERLOAD);
        }
    }
after_member:
    if(_DI!=0) {
        TAG_W(STRUCT_BODY_TYPE,TAG_ACCESS_DECLS)=LIST_CONS_ALT(TAG_W(STRUCT_BODY_TYPE,TAG_ACCESS_DECLS),_DI);
    }
}

extern void far ADD_HIDDEN_PARAMETER(unsigned int node, unsigned int kind);
extern unsigned int far MAKE_POINTER_TYPE(unsigned int type, unsigned int value,
                                 unsigned char kind);
extern void far ADD_THIS_PARAMETER(unsigned int context, unsigned int expr);

/* ---- TCOMMIT (listing ovr_1cd3_883b:938E) ---- */
/* TYPE_COMMIT: completes a member function's type before it is declared: operator new
   and delete are static (NO_THIS_PARAMETER; only inline allowed as storage); a
   constructor gets the hidden virtual-base flag (0x73) when the class has virtual bases
   and returns X *; a destructor gets the hidden flags parameter (0x69) and returns
   void; non-static functions get the this parameter. */
static void near pascal TYPE_COMMIT(void)
{
    if (SPECIAL_MEMBER_KIND == FK_OPERATOR) {
        if (DECLARATOR_NAME_TOKEN != TOK_NEW && DECLARATOR_NAME_TOKEN != TOK_DELETE)
            goto finish;
        if (STORAGE_CLASS_TOKEN != TOK_INLINE && STORAGE_CLASS_TOKEN != TOK_NONE)
            REPORT_NAME_DIAGNOSTIC(MSG_MEMBER_FUNCTIONS_CAN, CURRENT_DECLARATOR_NAME);
        NO_THIS_PARAMETER = 1;
        goto finish;
    }
    if (SPECIAL_MEMBER_KIND == FK_CTOR) {
        if ((TYPE_B(STRUCT_BODY_TYPE, TAG_CLASS_FLAGS) & TAGF_VIRTUAL_BASES) != 0)
            ADD_HIDDEN_PARAMETER(TYPE_EXPR, TOK_VIRTUAL);
        *(unsigned int far *)MK_FP(TYPE_POOL,TYPE_EXPR+TYPE_TARGET)=MAKE_POINTER_TYPE(STRUCT_BODY_TYPE,0,0);
        goto finish;
    }
    if (SPECIAL_MEMBER_KIND != FK_DTOR)
        goto finish;
    ADD_HIDDEN_PARAMETER(TYPE_EXPR, TOK_DELETE);
    *(unsigned int far *)MK_FP(TYPE_POOL,TYPE_EXPR+TYPE_TARGET)=VOID_TYPE;

finish:
    if (!NO_THIS_PARAMETER)
        ADD_THIS_PARAMETER(STRUCT_BODY_TYPE, TYPE_EXPR);
}

extern unsigned int far pascal FIND_MEMBER_BY_NAME(unsigned int,unsigned int);
extern unsigned char far pascal TYPES_COMPATIBLE(unsigned int,unsigned int,unsigned int);
extern unsigned char far pascal SAME_SIGNATURE(unsigned int,unsigned int);
extern char far * far pascal FORMAT_SYMBOL(unsigned int);

/* ---- TRESOLV (listing ovr_1cd3_883b:944E) ---- */
/* TYPE_RESOLVE: looks in class expr and its bases (only the bases sharing the table
   pointer, BASE_USED, when flag is set) for a virtual function that function symbol
   type would override: same name and signature (a conversion function: same result
   type). Warns MSG_VIRTUAL_FUNCTION when the result types differ. Returns the virtual
   slot (SYM_VIRTUAL_INDEX) of the function found or 0; symbol record 0 is the search
   sentinel.
   1.01: returns the slot, not the symbol (TCC.EXE: mov ax,[es:di+14h] before the
   return), and has no DDVT functions to look for. */
static unsigned int near pascal TYPE_RESOLVE(unsigned int expr,unsigned int type,unsigned char flag)
{
    unsigned int member,result,base;
    _BX=expr;_ES=TYPE_POOL;_SI=ES_W(_BX,TAG_BASES);
    _BX=type;_ES=SYMBOL_POOL_SEG;base=ES_W(_BX,SYM_TYPE);
    member=FIND_MEMBER_BY_NAME(ES_W(_BX,SYM_NAME),expr);
    _BX=member;_ES=MEMBER_SEGMENT;
    if((ES_B(_BX,MEMB_FLAGS)&MBF_KIND)==MBK_FUNCTION) {
        _DI=ES_W(_BX,MEMB_VALUE);
        _ES=SYMBOL_POOL_SEG;ES_W(0,SYM_TYPE)=base;
        if(ES_W(_DI,SYM_FUNC_KIND)==FK_CONVERSION) {
            while(!TYPES_COMPATIBLE(TYPE_W(SYM_W(_DI,SYM_TYPE),TYPE_TARGET),TYPE_W(base,TYPE_TARGET),0)) _DI=SYM_W(_DI,SYM_NEXT_OVERLOAD);
        } else {
            while(!SAME_SIGNATURE(SYM_W(_DI,SYM_TYPE),base)) _DI=SYM_W(_DI,SYM_NEXT_OVERLOAD);
        }
        /* 1.01: nested ifs rather than gotos to the base loop: the test of the slot
           is a short je in TCC.EXE (a goto gives jne/jmp and an ES reload) */
        if(_DI!=0) {
            if(SYM_W(_DI,SYM_VIRTUAL_INDEX)!=0) {
                if(!TYPES_COMPATIBLE(TYPE_W(SYM_W(_DI,SYM_TYPE),TYPE_TARGET),TYPE_W(base,TYPE_TARGET),0)) REPORT_DIAGNOSTIC(MSG_VIRTUAL_FUNCTION,FORMAT_SYMBOL(type),FORMAT_SYMBOL(_DI));
                return SYM_W(_DI,SYM_VIRTUAL_INDEX);
            }
        }
    }
    for(;_SI;_ES=BASE_LIST_SEG,_SI=ES_W(_SI,BASE_NEXT)) {
        _ES=BASE_LIST_SEG;
        if(ES_B(_SI,BASE_USED)!=0 || !flag) {
            result=TYPE_RESOLVE(BASE_W(_SI,BASE_TYPE),type,flag);
            if(result!=0) return result;
        }
    }
    return 0;
}

/* ---- TOFFSET (listing ovr_1cd3_883b:95A9) ---- */
/* TYPE_OFFSET: the SYM_VIRTUAL_INDEX for member function node: the slot of the
   function it overrides in the table-sharing base chain; else, when it is declared
   virtual (flag) or overrides a virtual function of some other base, a new slot at the
   end of the class's table (CLASS_VTABLE_SIZE grows by a near or far function pointer)
   and the result is the old size plus 1; else 0 (not virtual). Also used by IMPLMEMB.C
   (TYPE_OFFSET_FAR) for implicit destructors and operator=. */
static unsigned int far pascal TYPE_OFFSET(unsigned char flag,register unsigned int current)
{
    unsigned int previous;
    register unsigned int result;
    /* 1.01: the symbol is a register parameter (DI), the slot found in SI */
    result=TYPE_RESOLVE(STRUCT_BODY_TYPE,current,1);
    if(result>0) return result;     /* 1.01: TYPE_RESOLVE gives the slot itself */
    if(!flag && TYPE_RESOLVE(STRUCT_BODY_TYPE,current,0)==0) return 0;
    previous=CLASS_VTABLE_SIZE;
    CLASS_VTABLE_SIZE+=(unsigned int)TYPE_SIZE((*(unsigned char far *)MK_FP(TYPE_POOL,*(unsigned int far *)MK_FP(SYMBOL_POOL_SEG,current+SYM_TYPE)+TYPE_FUNC_FLAGS)&FF_FAR)?INT_FAR_FUNC_PTR_TYPE:INT_NEAR_FUNC_PTR_TYPE);
    return previous+1;
}

extern unsigned int TOKEN_TYPE;

/* ---- TDEFINE (listing ovr_1cd3_883b:983B) ---- */
extern void far pascal PEEK_TOKEN(void);
extern void far pascal ADVANCE_TOKEN(void);
extern void far pascal SKIP_BRACE_GROUP(void);
extern unsigned int far pascal FIND_MEMBER_BY_NAME(unsigned int,unsigned int);
extern void far pascal REPORT_NAME_DIAGNOSTIC(unsigned int,unsigned int);
extern unsigned char far pascal TYPES_COMPATIBLE(unsigned int,unsigned int,unsigned int);
extern char far * far pascal FORMAT_SYMBOL(unsigned int);
extern unsigned int far pascal ALLOC_SYMBOL_ENTRY(unsigned int,unsigned int);
extern unsigned int far pascal DECLARE_MEMBER(unsigned int,unsigned int);
/* TYPE_DEFINE: declares member function CURRENT_DECLARATOR_NAME of type TYPE_EXPR in
   the class: checks storage (only inline) and misplaced virtual (constructor, static),
   completes the type (TYPE_COMMIT), rejects a second declaration with the same type,
   creates the symbol (member, owner ACTIVE_LIST, access, SYM_FUNC_FLAGS 0x10 for
   constructors, 0x40 for static members), merges it with an earlier declaration
   (MERGE_FUNCTION_DECLARATION), assigns its virtual slot, links it into the member's
   overload chain and handles a pure specifier "= 0" (token 0x32 with value 0:
   SYM_FUNC_FLAGS 0x20 and class flag 0x80; only for virtual functions,
   MSG_NON_VIRTUAL_FUNCTION). A virtual pascal function is MSG_CONFLICTING_TYPE.
   Returns the symbol.
   1.01: no dispatch number, no DDVT, no MEMBER_FLAG_200_SWITCH; the function flags
   are a byte (or al,n). */
static unsigned int far pascal TYPE_DEFINE(void)
{
    unsigned int result,search;
    unsigned char flag;
    if(STORAGE_CLASS_TOKEN!=TOK_INLINE && STORAGE_CLASS_TOKEN!=TOK_NONE) REPORT_CURRENT_TOKEN(MSG_MEMBER_FUNCTIONS_CAN);
    if(PARSE_FLAG2!=0 && (SPECIAL_MEMBER_KIND==FK_CTOR || NO_THIS_PARAMETER!=0)) REPORT_DIAGNOSTIC(MSG_STORAGE_CLASS_NOT_258,(char far *)STR_VIRTUAL_4,0L);
    TYPE_COMMIT();
    _SI=FIND_MEMBER_BY_NAME(CURRENT_DECLARATOR_NAME,STRUCT_BODY_TYPE);
    if(_SI!=0) {
        _ES=MEMBER_SEGMENT;
        if((ES_B(_SI,MEMB_FLAGS)&MBF_KIND)==MBK_FUNCTION) {_DI=ES_W(_SI,MEMB_VALUE);goto member_done;}
    }
    if(_SI!=0) REPORT_NAME_DIAGNOSTIC(MSG_MULTIPLE_DECLARATION,CURRENT_DECLARATOR_NAME);
    _SI=0;_DI=0;
member_done:
    search=0;
    if(_DI!=0) {
        _ES=SYMBOL_POOL_SEG;
        if(ES_W(_DI,SYM_FUNC_KIND)!=FK_CONVERSION) ES_B(_DI,SYM_FUNC_FLAGS)|=1;
        search=_DI;
        _ES=SYMBOL_POOL_SEG;ES_W(0,SYM_TYPE)=TYPE_EXPR;
        while(!TYPES_COMPATIBLE(SYM_W(search,SYM_TYPE),TYPE_EXPR,0)) {
            _BX=search;_ES=SYMBOL_POOL_SEG;search=ES_W(_BX,SYM_NEXT_OVERLOAD);
        }
    }
    if(search!=0) {
        _BX=search;_ES=SYMBOL_POOL_SEG;
        if(ES_W(_BX,SYM_FUNC_KIND)!=FK_CONVERSION) goto duplicate;
        _BX=TYPE_EXPR;_ES=TYPE_POOL;
        if(ES_W(_BX,TYPE_TARGET)!=0) {
duplicate:
            REPORT_DIAGNOSTIC(MSG_MULTIPLE_DECLARATION,FORMAT_SYMBOL(search),0L);return 0;
        }
    }
    result=ALLOC_SYMBOL_ENTRY(CURRENT_DECLARATOR_NAME,6);
    _BX=result;_ES=SYMBOL_POOL_SEG;ES_W(_BX,SYM_FUNC_KIND)=SPECIAL_MEMBER_KIND;
    ES_B(_BX,SYM_FLAGS)|=SYF_MEMBER;
    ES_W(_BX,SYM_NEXT)=ACTIVE_LIST;
    MERGE_FUNCTION_DECLARATION(SPECIAL_MEMBER_KIND,TYPE_EXPR,&result,_DI,STORAGE_CLASS_TOKEN,&flag);
    _BX=result;_ES=SYMBOL_POOL_SEG;
    ES_B(_BX,SYM_INLINE_ACCESS)=(ES_B(_BX,SYM_INLINE_ACCESS)&0xE3)|(((unsigned char)SCOPE_STATE&7)<<2);
    if(_DI!=0 && SPECIAL_MEMBER_KIND!=FK_CONVERSION) ES_B(_BX,SYM_FUNC_FLAGS)|=1;
    if(SPECIAL_MEMBER_KIND==FK_CTOR) {_BX=result;_ES=SYMBOL_POOL_SEG;ES_B(_BX,SYM_FUNC_FLAGS)|=SYMF_CTOR_ASSIGNS_THIS;}
    if(NO_THIS_PARAMETER!=0) {_BX=result;_ES=SYMBOL_POOL_SEG;ES_B(_BX,SYM_FUNC_FLAGS)|=SYMF_STATIC_MEMBER;}
    SYM_W(result,SYM_VIRTUAL_INDEX)=TYPE_OFFSET(PARSE_FLAG2,result);
    SYM_W(result,SYM_LINKAGE)=1;
    _BX=TYPE_EXPR;_ES=TYPE_POOL;
    if(ES_B(_BX,TYPE_CALL_CONV)==CC_PASCAL) {_BX=result;_ES=SYMBOL_POOL_SEG;if(ES_W(_BX,SYM_VIRTUAL_INDEX)!=0) REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);}
    if(_SI==0) _SI=DECLARE_MEMBER(CURRENT_DECLARATOR_NAME,3);
    if(flag!=0 || _DI==0) {
        SYM_W(result,SYM_NEXT_OVERLOAD)=MEMBER_W(_SI,MEMB_VALUE);
        _ES=MEMBER_SEGMENT;ES_W(_SI,MEMB_VALUE)=result;
    }
    if(CURRENT_TOKEN==TOK_ASSIGN) {
        ADVANCE_TOKEN();
        if(CURRENT_TOKEN==TOK_INT_CONST && CURRENT_TOKEN_VALUE==0L) {
            _BX=result;_ES=SYMBOL_POOL_SEG;
            if(ES_W(_BX,SYM_VIRTUAL_INDEX)==0) REPORT_DIAGNOSTIC(MSG_NON_VIRTUAL_FUNCTION,FORMAT_SYMBOL(result),0L);
            else {
                _BX=result;_ES=SYMBOL_POOL_SEG;ES_B(_BX,SYM_FUNC_FLAGS)|=SYMF_PURE_VIRTUAL;
                _BX=STRUCT_BODY_TYPE;_ES=TYPE_POOL;ES_B(_BX,TAG_CLASS_FLAGS)|=TAGF_ABSTRACT;
            }
            ADVANCE_TOKEN();
        } else {REPORT_CURRENT_TOKEN(MSG_BAD_SYNTAX_PURE);SKIP_BRACE_GROUP();}
    }
    return result;
}

extern unsigned int far pascal DECLARE_MEMBER(unsigned int,unsigned int);
extern unsigned int far pascal ALLOC_SYMBOL_ENTRY(unsigned int,unsigned int);
extern unsigned int far pascal PREPARE_SYMBOL(unsigned int);
extern void far pascal SET_PREPARED_FLAGS(unsigned int,unsigned int);
extern unsigned int far pascal DEFINE_FAR_SEGMENT(void);
extern void (far pascal *SET_SYMBOL_SEGMENT_HOOK)(unsigned int,unsigned int);

/* ---- TVIRT (listing ovr_1cd3_883b:9B4F) ---- */
/* TYPE_VIRTUAL: despite its name, declares a static data member: a member of kind 2
   whose value is an extern (storage class 2) member symbol, far when the class is far
   (unless declared near, PARSE_CLASS 8), when declared far (PARSE_CLASS 9), or for a
   far array. Its definition comes later outside the class (DEFINE_STATIC_DATA_MEMBER
   in FUNCDECL.C).
   1.01: no local-class check; the prepared symbol is put in its segment here (a far
   segment of its own, or BSS) and its flags get 0x80; no MEMBER_FLAG_200_SWITCH. */
static void far pascal TYPE_VIRTUAL(void)
{
    unsigned int member;
    unsigned char special;
    register unsigned int node;
    register unsigned int result;
    special=((TYPE_B(STRUCT_BODY_TYPE,TAG_CLASS_FLAGS)&TAGF_FAR_CLASS)!=0 && PARSE_CLASS!=MOD_NEAR) ||
        PARSE_CLASS==MOD_FAR || (TYPE_W(TYPE_EXPR,TYPE_KIND)==TK_ARRAY && (TYPE_B(TYPE_EXPR,TYPE_ATTRS)&TA_FAR_ARRAY));
    member=DECLARE_MEMBER(CURRENT_DECLARATOR_NAME,2);
    MEMBER_W(member,MEMB_VALUE)=node=ALLOC_SYMBOL_ENTRY(CURRENT_DECLARATOR_NAME,5);
    SYM_W(node,SYM_TYPE)=TYPE_EXPR;
    SYM_W(node,SYM_NEXT)=ACTIVE_LIST;
    SYM_B(node,SYM_STORAGE_CLASS)=(SYM_B(node,SYM_STORAGE_CLASS)&7)|(SC_EXTERN<<3);
    SYM_B(node,SYM_FLAGS)|=0x12 | (special?0x80:0);
    SYM_W(node,SYM_STORAGE)=0;
    result=PREPARE_SYMBOL(node);
    (*SET_SYMBOL_SEGMENT_HOOK)(result,special?DEFINE_FAR_SEGMENT():BSS_SEGMENT_ID);
    SET_PREPARED_FLAGS(result,0x80|(special?0x10:4));
}

/* ---- TRELINK (listing ovr_1cd3_883b:9C51) ---- */

extern unsigned int far pascal FIND_MEMBER_BY_NAME(unsigned int,unsigned int);
extern void far pascal REPORT_NAME_DIAGNOSTIC(unsigned int,unsigned int);
/* TYPE_RELINK: an anonymous union inside a class: declares a hidden data member of
   the union type (named EXPR_CURRENT2, flags 0xA0) and copies each of the union's
   data members into the class as a member at the union's offset (flag 0x20), so they
   can be named directly. Other members are not allowed (MSG_CANNOT_DECLARED).
   1.01: no member lookup cache (CACHE_MEMBER_LOOKUP). */
static void far pascal TYPE_RELINK(void)
{
    unsigned int inherited;
    register unsigned int member;
    register unsigned int created;
    if(TYPE_SIZE(TYPE_EXPR)==0L) REPORT_CURRENT_TOKEN(MSG_SIZE_TYPE_UNKNOWN_ZERO);
    CURRENT_DECLARATOR_NAME=EXPR_CURRENT2;
    ADD_DATA_MEMBER();
    member=FIND_MEMBER_BY_NAME(CURRENT_DECLARATOR_NAME,STRUCT_BODY_TYPE);
    MEMBER_B(member,MEMB_FLAGS)|=0xA0;
    inherited=MEMBER_W(member,MEMB_VALUE);
    member=TAG_W(TYPE_EXPR,TAG_MEMBERS);
    while(member) {
        if((MEMBER_B(member,MEMB_FLAGS)&MBF_KIND)==MBK_FIELD) {
            created=COPY_MEMBER_RECORD(member,inherited,TAG_W(STRUCT_BODY_TYPE,TAG_MEMBERS),SCOPE_STATE);
            TAG_W(STRUCT_BODY_TYPE,TAG_MEMBERS)=created;
            MEMBER_W(created,MEMB_CLASS)=STRUCT_BODY_TYPE;
            MEMBER_B(created,MEMB_FLAGS)|=0x20;
        } else REPORT_NAME_DIAGNOSTIC(MSG_CANNOT_DECLARED,MEMBER_W(member,MEMB_NAME));
        member=MEMBER_W(member,MEMB_NEXT);
    }
}

/* ---- TBASE (listing ovr_1cd3_883b:9D39) ---- */

extern unsigned int far pascal MAKE_POINTER_TYPE(unsigned int,unsigned int,unsigned char);
/* TYPE_BASE: start of a class body: sets the default access (private for class),
   resets CLASS_VTABLE_SIZE, parses an optional base clause (not allowed for a union),
   lays out the bases (LIST_FINISH) and makes TAG_THIS_TYPE, the type of this
   parameters, with MAKE_POINTER_TYPE(class, 0, 1) (the reference form; uses of this
   get a plain pointer type from BUILD_THIS_NODE). */
static void far pascal TYPE_BASE(void)
{
    register unsigned int list=0;
    SCOPE_STATE=CLASS_KEY_TOKEN==TOK_CLASS?2:0;
    CLASS_VTABLE_SIZE=0;
    EXPR_OFFSET2=0;
    if(CURRENT_TOKEN==TOK_COLON) {
        if(CLASS_KEY_TOKEN==TOK_UNION) REPORT_CURRENT_TOKEN(MSG_UNION_CANNOT_HAVE_BASE);
        list=LIST_PARSE();
        if(CURRENT_TOKEN!=TOK_LBRACE) REPORT_CURRENT_TOKEN(MSG_CANNOT_SPECIFY_BASE);
    }
    LIST_FINISH(list);
    TAG_W(STRUCT_BODY_TYPE,TAG_THIS_TYPE)=MAKE_POINTER_TYPE(STRUCT_BODY_TYPE,0,1);
}

extern unsigned int TOKEN_TYPE;

/* ---- TSCOPE (listing ovr_1cd3_883b:9DB2) ---- */
/* TYPE_SCOPE: an access specifier followed by ':' sets SCOPE_STATE (not allowed in a
   union). */
static void far pascal TYPE_SCOPE(void)
{
    if (CLASS_KEY_TOKEN == TOK_UNION)
        REPORT_CURRENT_TOKEN(MSG_ACCESS_SPECIFIER_FOUND);
    if (CURRENT_TOKEN == TOK_PRIVATE)
        SCOPE_STATE = 2;
    else if (CURRENT_TOKEN == TOK_PROTECTED)
        SCOPE_STATE = 1;
    else
        SCOPE_STATE = 0;
    PEEK_TOKEN();
    if (TOKEN_TYPE != TOK_COLON)
        REPORT_CURRENT_TOKEN(MSG_EXPECTED_AFTER);
    else
        ADVANCE_TOKEN();
    ADVANCE_TOKEN();
}

/* ---- TENUM (listing ovr_1cd3_883b:9E0C) ---- */

extern struct DeclarationFlags MEMBER_DECL_ATTRIBUTES;
extern unsigned int TOKEN_TYPE;
extern unsigned int far MAKE_POINTER_TYPE(unsigned int type, unsigned int value,
                                 unsigned char kind);
extern unsigned int far pascal PARSE_FUNCTION_DECLARATOR(unsigned int,struct DeclarationFlags);
extern void far RECORD_INLINE_BODY(unsigned int value);

/* TYPE_ENUM: despite its name, a constructor declaration "X(...)" inside class X:
   parses the parameter list (result type X *), makes it inline when a body or
   mem-initializer list follows, declares it (TYPE_DEFINE) and records the body
   (RECORD_INLINE_BODY). Returns 1 when a body was recorded (no ';' expected).
   1.01: result is a register variable (SI); no local-class check. */
static unsigned char far pascal TYPE_ENUM(void)
{
    register unsigned int result;

    TYPE_EXPR = PARSE_FUNCTION_DECLARATOR(MAKE_POINTER_TYPE(STRUCT_BODY_TYPE, 0, 0),MEMBER_DECL_ATTRIBUTES);
    if (STORAGE_CLASS_TOKEN == TOK_NONE &&
        (CURRENT_TOKEN == TOK_LBRACE || CURRENT_TOKEN == TOK_COLON))
        STORAGE_CLASS_TOKEN = TOK_INLINE;
    SPECIAL_MEMBER_KIND = FK_CTOR;
    CURRENT_DECLARATOR_NAME = CTOR_NAME;
    result = TYPE_DEFINE();
    if (CURRENT_TOKEN == TOK_SEMICOLON) {
        PEEK_TOKEN();
        if (TOKEN_TYPE == TOK_LBRACE) {
            REPORT_CURRENT_TOKEN(MSG_DECLARATION_TERMINATED);
            ADVANCE_TOKEN();
        }
    }
    if (CURRENT_TOKEN == TOK_LBRACE || CURRENT_TOKEN == TOK_COLON) {
        RECORD_INLINE_BODY(result);
        if (CURRENT_TOKEN == TOK_SEMICOLON)
            ADVANCE_TOKEN();
        return 1;
    }
    return 0;
}

/* ---- TDEFER (listing ovr_1cd3_883b:9ECD) ---- */

/* TYPE_DEFER: at the end of the member list of a class that has virtual functions:
   stores TAG_VTABLE_SIZE and, unless a base already provides the table pointer (some
   base has BASE_USED; record 0 is made a sentinel), adds the hidden table pointer
   member named VTABLE_PTR_NAME (TYPE_LOCAL), access 4, member flag 0x80.
   1.01: no class flags 0xC00 and no huge class. */
static void far pascal TYPE_DEFER(void)
{
    register unsigned int cursor;
    register unsigned int member;

    if (CLASS_VTABLE_SIZE == 0)
        return;
    TAG_W(STRUCT_BODY_TYPE, TAG_VTABLE_SIZE) = CLASS_VTABLE_SIZE;
    cursor = TAG_W(STRUCT_BODY_TYPE, TAG_BASES);
    *(unsigned char far *)MK_FP(BASE_LIST_SEG, 8) = 1;
    while (!*(unsigned char far *)MK_FP(BASE_LIST_SEG, cursor + BASE_USED))
        cursor = *(unsigned int far *)MK_FP(BASE_LIST_SEG, cursor);
    if (cursor != 0)
        return;
    CURRENT_DECLARATOR_NAME = VTABLE_PTR_NAME;
    TYPE_EXPR = TYPE_LOCAL;
    SCOPE_STATE = 4;
    ADD_DATA_MEMBER();
    member = FIND_MEMBER_BY_NAME(CURRENT_DECLARATOR_NAME, STRUCT_BODY_TYPE);
    *(unsigned char far *)MK_FP(MEMBER_SEGMENT, member + MEMB_FLAGS) |= 0x80;
}

/* ---- TASSIGN (listing ovr_1cd3_883b:9F94) ---- */

extern struct DeclarationFlags MEMBER_DECL_ATTRIBUTES;
extern void far pascal DECLARE_TYPEDEF(unsigned int,struct DeclarationFlags,unsigned int);

/* TYPE_APPLY: a typedef inside the class body (DECLARE_TYPEDEF); special names are
   MSG_NEED_IDENTIFIER. */
static void far pascal TYPE_APPLY(void)
{
    if (SPECIAL_MEMBER_KIND != 0) {
        REPORT_CURRENT_TOKEN(MSG_NEED_IDENTIFIER);
        return;
    }
    DECLARE_TYPEDEF(TYPE_EXPR,MEMBER_DECL_ATTRIBUTES,CURRENT_DECLARATOR_NAME);
}

extern unsigned int TOKEN_TYPE;
extern void far RECORD_INLINE_BODY(unsigned int value);

/* ---- TARRAY (listing ovr_1cd3_883b:9FC5) ---- */
/* TYPE_ARRAY: despite its name, a friend declaration with a declarator: declares it
   with TYPE_FINALIZE and, when a function body follows, records it as an inline
   function (storage class 3) queued on INLINE_BODY_QUEUE, to be compiled when the
   class is complete. depth > 1 (not the first declarator) cannot have a body. Returns 1
   when a body was recorded. 1.01: no local-class check. */
static unsigned char far pascal TYPE_ARRAY(unsigned int depth)
{
    register unsigned int node;

    node = TYPE_FINALIZE();
    if (CURRENT_TOKEN == TOK_SEMICOLON) {
        PEEK_TOKEN();
        if (TOKEN_TYPE == TOK_LBRACE) {
            REPORT_CURRENT_TOKEN(MSG_DECLARATION_TERMINATED);
            ADVANCE_TOKEN();
        }
    }
    if (CURRENT_TOKEN == TOK_LBRACE &&
        TYPE_W(*(unsigned int far *)MK_FP(SYMBOL_POOL_SEG, node + SYM_TYPE), TYPE_KIND) == TK_FUNCTION) {
        if (depth > 1)
            REPORT_CURRENT_TOKEN(MSG_OTHER_OBJECTS_CANNOT);
        RECORD_INLINE_BODY(node);
        INLINE_BODY_QUEUE = LIST_CONS(INLINE_BODY_QUEUE, node);
        *(unsigned char far *)MK_FP(SYMBOL_POOL_SEG, node + SYM_STORAGE_CLASS) =
            (*(unsigned char far *)MK_FP(SYMBOL_POOL_SEG, node + SYM_STORAGE_CLASS) & 7) | (SC_STATIC<<3);
        if (CURRENT_TOKEN == TOK_SEMICOLON)
            ADVANCE_TOKEN();
        return 1;
    }
    return 0;
}

extern unsigned int TOKEN_TYPE;
extern unsigned int far TOKEN_FROM_NAME(unsigned int name);
extern long far FORMAT_MEMBER_NAME();
extern void far RECORD_INLINE_BODY(unsigned int value);

/* ---- TRECORD (listing ovr_1cd3_883b:A06D) ---- */
/* TYPE_RECORD: a member function declaration (depth is the declarator's position):
   recognizes a constructor by its name, notes the operator token
   (DECLARATOR_NAME_TOKEN), makes a function with a body inline and a static one
   static (constructors and the like cannot be static, MSG_FUNCTION_CANNOT_STATIC),
   declares it (TYPE_DEFINE) and records an inline body. Returns 1 when a body was
   recorded. 1.01: result is a register variable (DI); no local-class check. */
static unsigned char far pascal TYPE_RECORD(unsigned int depth)
{
    register unsigned int node;
    register unsigned int result;

    if (SPECIAL_MEMBER_KIND == 0) {
        node = LOOKUP_NAME(CURRENT_DECLARATOR_NAME);
        if (node != 0 &&
            ((int)*(unsigned char far *)MK_FP(SYMBOL_POOL_SEG, node + SYM_STORAGE_CLASS) >> 3) == SC_TAG &&
            *(unsigned int far *)MK_FP(SYMBOL_POOL_SEG, node + SYM_TYPE) == STRUCT_BODY_TYPE) {
            SPECIAL_MEMBER_KIND = FK_CTOR;
            _AX = RETURN_TYPE_OMITTED;
            if (_AX == 0)
                REPORT_NAME_DIAGNOSTIC(MSG_CONSTRUCTOR_CANNOT, CURRENT_DECLARATOR_NAME);
            CURRENT_DECLARATOR_NAME = CTOR_NAME;
        }
    }
    DECLARATOR_NAME_TOKEN = TOKEN_FROM_NAME(CURRENT_DECLARATOR_NAME);
    NO_THIS_PARAMETER = 0;
    if (MEMBER_QUALIFIER_CLASS != 0 && MEMBER_QUALIFIER_CLASS != STRUCT_BODY_TYPE)
        REPORT_NAME_DIAGNOSTIC(MSG_IDENTIFIER_CANNOT_HAVE, CURRENT_DECLARATOR_NAME);
    if (STORAGE_CLASS_TOKEN == TOK_NONE &&
        (CURRENT_TOKEN == TOK_LBRACE || (CURRENT_TOKEN == TOK_COLON && SPECIAL_MEMBER_KIND == FK_CTOR)))
        STORAGE_CLASS_TOKEN = TOK_INLINE;
    if (STORAGE_CLASS_TOKEN == TOK_STATIC) {
        if (SPECIAL_MEMBER_KIND != 0 && DECLARATOR_NAME_TOKEN != TOK_NEW && DECLARATOR_NAME_TOKEN != TOK_DELETE)
            REPORT_DIAGNOSTIC(MSG_FUNCTION_CANNOT_STATIC, CURRENT_DECLARATOR_NAME,
                FORMAT_MEMBER_NAME(SPECIAL_MEMBER_KIND, TYPE_EXPR, STRUCT_BODY_TYPE), 0L);
        else
            NO_THIS_PARAMETER = 1;
        STORAGE_CLASS_TOKEN = TOK_NONE;
    }
    result = TYPE_DEFINE();
    if (CURRENT_TOKEN == TOK_SEMICOLON) {
        PEEK_TOKEN();
        if (TOKEN_TYPE == TOK_LBRACE) {
            REPORT_CURRENT_TOKEN(MSG_DECLARATION_TERMINATED);
            ADVANCE_TOKEN();
        }
    }
    if ((CURRENT_TOKEN == TOK_LBRACE || (CURRENT_TOKEN == TOK_COLON && SPECIAL_MEMBER_KIND == FK_CTOR))) {
        if (depth > 1)
            REPORT_CURRENT_TOKEN(MSG_OTHER_OBJECTS_CANNOT);
        RECORD_INLINE_BODY(result);
        if (CURRENT_TOKEN == TOK_SEMICOLON)
            ADVANCE_TOKEN();
        return 1;
    }
    return 0;
}

extern unsigned int TOKEN_TYPE;

/* ---- TCLASS (listing ovr_1cd3_883b:A1F2) ---- */
extern struct DeclarationFlags MEMBER_DECL_ATTRIBUTES,EXPR_TEMP2;
extern unsigned int far TYPE_LOOKUP_FAR(unsigned int name);
extern unsigned char far TOKEN_IS_TYPE_START(void far *value);

/* TYPE_CLASSIFY: reads the start of a member declaration and returns its kind for
   TYPE_CLOSE: 2 access specifier, 3 access declaration (Base::...), 6 constructor
   declaration (X followed by '(' that PARSE_STATE_CHECK accepts), 1 declarators follow,
   5 friend without declarator, 4 anonymous union, 0 a type alone (it must name a tag
   or be an enum). Reads the declaration specifiers (storage only none, static, inline
   or typedef). The table at DS:09CA read through a near pointer is EXPR_FLAGS. */
static unsigned int far pascal TYPE_CLASSIFY(void)
{
    if (CURRENT_TOKEN == TOK_PRIVATE || CURRENT_TOKEN == TOK_PUBLIC || CURRENT_TOKEN == TOK_PROTECTED)
        return 2;
    if (CURRENT_TOKEN == TOK_IDENT) {
        PEEK_TOKEN();
        if (TOKEN_TYPE == TOK_SCOPE && TYPE_LOOKUP_FAR(CURRENT_TOKEN_VALUE) != STRUCT_BODY_TYPE)
            return 3;
    }
    STORAGE_CLASS_TOKEN = TOK_NONE;
    _AL = 0;
    PARSE_FLAG2 = _AL;
    MEMBER_DECL_FRIEND = _AL;
    TYPE_EXPR = 0;
    MEMBER_DECL_TYPE_NAMED = 0;
    CURRENT_DECLARATOR_NAME = 0;
    NO_THIS_PARAMETER = 0;
    MEMBER_DECL_ATTRIBUTES = EXPR_TEMP2;
    MEMBER_QUALIFIER_CLASS = 0;
    if (TOKEN_IS_TYPE_START((void far *)&CURRENT_TOKEN_RECORD) != 0) {
        if (CURRENT_TOKEN == TOK_INLINE) {
            ADVANCE_TOKEN();
            STORAGE_CLASS_TOKEN = TOK_INLINE;
        }
        PARSE_DECL_SPECIFIERS(2, (void far *)&STORAGE_CLASS_TOKEN, (void far *)&MEMBER_DECL_FRIEND,
            (void far *)&PARSE_FLAG2, (void far *)&TYPE_EXPR,
            (void far *)&MEMBER_DECL_ATTRIBUTES, (void far *)&MEMBER_DECL_TYPE_NAMED);
        if (STORAGE_CLASS_TOKEN != TOK_NONE && STORAGE_CLASS_TOKEN != TOK_STATIC &&
            STORAGE_CLASS_TOKEN != TOK_INLINE && STORAGE_CLASS_TOKEN != TOK_TYPEDEF) {
            REPORT_NAME_DIAGNOSTIC(MSG_STORAGE_CLASS_NOT, TOKEN_NAMES[STORAGE_CLASS_TOKEN]);
            STORAGE_CLASS_TOKEN = TOK_NONE;
        }
    }
    if (TYPE_EXPR == STRUCT_BODY_TYPE && CURRENT_TOKEN == TOK_LPAREN) {
        if (PARSE_STATE_CHECK() != 0)
            return 6;
    }
    if ((TYPE_FLAGS[CURRENT_TOKEN] & 0x10) != 0 ||
        CURRENT_TOKEN == TOK_COLON || CURRENT_TOKEN == TOK_TILDE)
        return 1;
    if (MEMBER_DECL_FRIEND != 0)
        return 5;
    if (TYPE_EXPR != 0 &&
        TYPE_W(TYPE_EXPR, TYPE_KIND) == TK_UNION &&
        SYM_W(TAG_W(TYPE_EXPR, TAG_SYMBOL), SYM_NAME) == 0)
        return 4;
    if (TYPE_W(TYPE_EXPR, TYPE_KIND) != TK_ENUM) {
        _AX = *(unsigned char near *)(TYPE_W(TYPE_EXPR, TYPE_KIND) +
            (unsigned)EXPR_FLAGS);
        if ((_AX & 0x40) == 0 ||
            SYM_W(TAG_W(TYPE_EXPR, TAG_SYMBOL), SYM_NAME) == 0)
            REPORT_CURRENT_TOKEN(MSG_DECLARATION_DOES_NOT);
    }
    return 0;
}

extern unsigned int CURRENT_TOKEN_RECORD;

/* ---- TDISPAT (listing ovr_1cd3_883b:A3B7) ---- */
/* TYPE_DISPATCH: parses one member declarator and returns its kind for TYPE_LOOP_FAR:
   4 typedef, 5 friend, 6 member function, 7 static data member, 2 bit field (':'), 3
   data member. A missing type means int (void for a destructor) and is only accepted
   for functions; storage classes, type modifiers and special names that do not fit
   are reported.
   1.01: no declarator name is made up after MSG_IDENTIFIER_EXPECTED; a data member
   with type modifiers (MEMBER_DECL_ATTRIBUTES) is MSG_CONFLICTING_TYPE. */
static unsigned int far pascal TYPE_DISPATCH(void)
{
    register unsigned int previous;

    previous = TYPE_EXPR;
    RETURN_TYPE_OMITTED = 0;
    MEMBER_QUALIFIER_CLASS = 0;
    if (previous == 0) {
        if (CURRENT_TOKEN == TOK_TILDE)
            TYPE_EXPR = VOID_TYPE;
        else
            TYPE_EXPR = INT_TYPE;
        RETURN_TYPE_OMITTED = 1;
    } else if (CURRENT_TOKEN == TOK_TILDE)
        REPORT_CURRENT_TOKEN(MSG_DESTRUCTOR_CANNOT_HAVE);
    PARSE_DECLARATOR(TYPE_EXPR, 2, (void far *)&TYPE_EXPR, (void far *)&CURRENT_DECLARATOR_NAME,
        (void far *)&SPECIAL_MEMBER_KIND, (void far *)&MEMBER_QUALIFIER_CLASS,
        (void far *)&MEMBER_DECL_ATTRIBUTES);
    if (CURRENT_DECLARATOR_NAME == 0) {
        if (CURRENT_TOKEN == TOK_COLON) {
return_two:
            return 2;
        }
        REPORT_CURRENT_TOKEN(MSG_IDENTIFIER_EXPECTED);
        goto classify;
    }
    if (RETURN_TYPE_OMITTED != 0 &&
        TYPE_W(TYPE_EXPR, TYPE_KIND) != TK_FUNCTION) {
        if (!MEMBER_DECL_FRIEND) {
            if ((*(unsigned char near *)(TYPE_W(TYPE_EXPR, TYPE_KIND) + (unsigned)EXPR_FLAGS) & 0x14) == 0 ||
                TYPE_W(TYPE_W(TYPE_EXPR, TYPE_TARGET), TYPE_KIND) != TK_FUNCTION) {
                if (STORAGE_CLASS_TOKEN == TOK_NONE)
                    REPORT_CURRENT_TOKEN(MSG_TYPE_NAME_EXPECTED);
            }
        }
    }
classify:
    if (STORAGE_CLASS_TOKEN == TOK_TYPEDEF)
        return 4;
    if (MEMBER_DECL_FRIEND != 0)
        return 5;
    if (TYPE_W(TYPE_EXPR, TYPE_KIND) == TK_FUNCTION) {
        if (previous == TYPE_EXPR && MEMBER_DECL_TYPE_NAMED != 0)
            REPORT_CURRENT_TOKEN(MSG_FUNCTION_DEFINITION);
        return 6;
    }
    if (STORAGE_CLASS_TOKEN == TOK_STATIC) {
        if (CURRENT_TOKEN == TOK_COLON) {
            REPORT_CURRENT_TOKEN(MSG_BIT_FIELD_CANNOT);
            goto finish;
        }
        if (CLASS_KEY_TOKEN != TOK_UNION)
            goto return_seven;
        REPORT_DIAGNOSTIC(MSG_STORAGE_CLASS_NOT, (char far *)STR_STATIC_2, 0L);
        goto finish;
    }
    goto finish;
return_seven:
    return 7;
finish:
    if (STORAGE_CLASS_TOKEN != TOK_NONE)
        REPORT_NAME_DIAGNOSTIC(MSG_STORAGE_CLASS_NOT, TOKEN_NAMES[STORAGE_CLASS_TOKEN]);
    if (MEMBER_DECL_ATTRIBUTES.first != 0 || MEMBER_DECL_ATTRIBUTES.third != 0 ||
        MEMBER_DECL_ATTRIBUTES.second != 0)
        REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
    if (SPECIAL_MEMBER_KIND != 0)
        REPORT_CURRENT_TOKEN(MSG_IDENTIFIER_EXPECTED);
    if (CURRENT_TOKEN == TOK_COLON)
        goto return_two;
    return 3;
}

/* ---- TATTACH (listing ovr_1cd3_883b:A553) ---- */

/* TYPE_ATTACH: an enumerator of enum source declared inside a class becomes a member
   of kind 1 named type with value value (the long value is passed as two words:
   context is its high word, unused). The first one is also stored as the enum's
   TAG_MEMBERS. */
static void far pascal TYPE_ATTACH(register unsigned int source, unsigned int type,
    unsigned int context, unsigned int value)
{
    register unsigned int member;
    member = DECLARE_MEMBER(type, 1);
    MEMBER_W(member, MEMB_TYPE) = source;
    MEMBER_W(member, MEMB_VALUE) = value;
    MEMBER_W(member, MEMB_CLASS) = STRUCT_BODY_TYPE;
    if (TAG_W(source, TAG_MEMBERS) == 0)
        TAG_W(source, TAG_MEMBERS) = member;
}
