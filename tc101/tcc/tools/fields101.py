#!/usr/bin/env python3
"""Turbo C++ 1.01's record field offsets, from Borland C++ 2.0's, under `-a` (word alignment).

    python3 tc101/tcc/tools/fields101.py [--write] [--records NAME,NAME|all|none]

The pool records of the compiler are reached through numbered offsets: FIELDS.H's
`#define NAME 0xNN`, read with POOL.H's accessors (TYPE_W(t, TYPE_TARGET)); RECORDS.H's
structs are documentation that no source includes. bc20/bcc's FIELDS.H has 2.0's offsets,
byte-packed. TCC.EXE was built with `-a` (docs/TOOLCHAIN.md), and every 1.01 field offset found
so far by hand is 2.0's with each field wider than a byte moved to an even offset.

Each record that `-a` changes is described below as 2.0 laid it out: a common head and its
variants (the layouts that share the pool record), each a list of fields in order with their
size (B byte, W word, L long, P far pointer; `_` an unnamed field). The tool lays each variant
out byte-packed, checks that this gives bc20/bcc's FIELDS.H value for every name, lays it out
again under `-a` as Turbo C++ 1.01 does (probe compiles, docs/TOOLCHAIN.md "-a and the record
offsets": a member that is not a char or char array goes to an even offset; the size is
rounded up to even), checks that a name shared by variants gets one offset, and checks the
result against every offset found by hand in TCC.EXE (EVIDENCE). Every other FIELDS.H name at
an odd offset must be a byte (ODD_BYTES), so `-a` moves nothing in those records. A field
whose width 1.01 has otherwise (`sizes101`, with its evidence) is laid out at 1.01's width; a
record whose fields 1.01 orders otherwise (`head101`: the same fields, 1.01's order) is laid
out in that order. A record 1.01 lays out otherwise altogether (`layout101`: the tag body,
which 1.01 keeps in the type record) gives 1.01's whole layout, which may hold other records'
names (`foreign101`, checked against their own 1.01 offsets) and a name another record moves
there (`moved101`: TYPE_TAG_BODY); a 2.0 field 1.01 lacks is `gone101` (its #define keeps
2.0's value). Where 1.01 needs a name bc20/bcc's FIELDS.H lacks (NEW101: the C type record's
kind, which 2.0 read through the C++ name, and the fields named in the readability pass; RECSIZES:
the record sizes), the name is laid out here and --write adds its #define; --write removes a
#define that is neither bc20/bcc's nor in NEW101 or RECSIZES.

It prints 2.0 and 1.01 offsets per record. --write rewrites src/include/FIELDS.H: the records
named by --records (default: all but those in KEEP_20) take 1.01's offsets, every other name
2.0's (bc20/bcc's value), so the file is a function of the arguments; names, comments, spacing
and line endings are kept, and the comments still describe 2.0 (the note at the head of the
file says what differs).
"""
import argparse, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TCC = os.path.dirname(HERE)
BC20_FIELDS = os.path.join(TCC, '..', '..', 'bc20', 'bcc', 'src', 'include', 'FIELDS.H')
TCC_FIELDS = os.path.join(TCC, 'src', 'include', 'FIELDS.H')
SIZES = {'B': 1, 'W': 2, 'L': 4, 'P': 4}

# 2.0's layouts. A field is NAME[|NAME...]:SIZE; names sharing a field are one field.
RECORDS = {
    'TYPE': {  # C++ type record (CPPSCOPE.C ALLOC_TYPE_RECORD)
        'head': 'TYPE_KIND:W TYPE_ATTRS:B TYPE_MEMBER_CLASS|TYPE_FREE_NEXT:W '
                'TYPE_TAG_BODY|TYPE_DEBUG_ID:W TYPE_TARGET:W',
        'variants': {
            'function': 'TYPE_PARAMS:W TYPE_CALL_CONV:B TYPE_FUNC_FLAGS:B',
            'pointer': 'TYPE_PTR_BASE:W TYPE_PTR_WORD_B:W TYPE_PTR_MODE:B',
            'array': 'TYPE_ARRAY_COUNT:L TYPE_DIM_EXPR:W',
        },
        # 1.01 puts the debug id first: TCC.EXE ovr098's type constructor (2.0 CREATE_TYPE)
        # allocates TYPE_RECORD_SIZE[kind][CPP_MODE] (DS:1454) bytes, zeroes them and stores
        # the kind word at +2 (`mov [es:si+2],ax`); COPY_TYPE_RECORD reads it there; the C++
        # debug record writer (ovr119, 2.0 DEBUGREC.C) tests and sets the debug id at +0 of
        # every type (`cmp word [es:si],0` ... `mov [es:si],ax` from its counter), where 2.0
        # calls GET/SET_TYPE_DEBUG_ID. TYPE_TAG_BODY, which 2.0 keeps in the head (sharing
        # the debug id's field), is in 1.01 a field of the struct/union/enum record, laid out
        # with the tag body below (TAG: moved101).
        'head101': 'TYPE_DEBUG_ID:W TYPE_KIND:W TYPE_ATTRS:B '
                   'TYPE_MEMBER_CLASS|TYPE_FREE_NEXT:W TYPE_TARGET:W',
        'moved101': {'TYPE_TAG_BODY': 'TAG'}},
    'TAG': {  # struct/union/enum tag body (2.0 CPPSCOPE.C ALLOC_STRUCT_LINK, TAG_BODY_POOL_SEG)
        # 2.0 keeps the body in a record of its own, reached through TYPE_TAG_BODY (5). 1.01
        # has no body pool and no ALLOC_STRUCT/ENUM_LINK: the body is in the type record of
        # the struct, union or enum (TYPE_POOL), after the head, and TYPE_TAG_BODY (0Ch) is a
        # word of that record naming the record that holds the body, itself when made
        # (TCC.EXE ovr062, ovr069, ovr118: `call` the type constructor with kind 13h/14h/15h,
        # then `mov [es:si+0Ch],si`). TYPE_SIZE (ovr063) reads a struct's size as
        # [[t+0Ch]+0Ah] (`mov bx,[es:si+0Ch]; mov ax,[es:bx+0Ah]; xor dx,dx`), the type
        # comparison compares two structs' +0Ch words, as 2.0 compares their TYPE_TAG_BODY.
        # So the TAG_ names are offsets in the type record, and 2.0's
        # TAG_W(TYPE_W(t,TYPE_TAG_BODY),TAG_x) reads the same field in 1.01 through TYPE_POOL
        # (POOL.H's TAG_W). 1.01's order is 2.0's body order with the debug id in the head
        # and the body word after the size; the class flags are a byte (TCC.EXE `test byte
        # [es:bx+20h],...`), and there is no DDVT count (gone101). The record is 22h bytes in
        # C++ mode (DS:1454, kinds 13h/14h); an enum's (10h) and a C-mode struct's (10h) end
        # after TAG_SYMBOL. The unnamed word (2.0 +0Ah, 1.01 +12h) is the friend list (2.0
        # ACCESS.C, TCC.EXE IS_FRIEND `mov si,[es:bx+12h]`).
        'head': 'TAG_DEBUG_ID:W TAG_MEMBERS:W TAG_SIZE|TAG_ENUM_BASE:W TAG_SYMBOL:W '
                'TAG_DEBUG_CLASS_INDEX:W _:W TAG_BASES:W TAG_ACCESS_DECLS:W TAG_VTABLE_SIZE:W '
                'TAG_VTABLE_SYMBOL:W TAG_THIS_TYPE:W TAG_OWN_SIZE:W TAG_CLASS_FLAGS:W '
                'TAG_DDVT_COUNT:W',
        'variants': {},
        'layout101': 'TAG_DEBUG_ID|TYPE_DEBUG_ID:W TYPE_KIND:W TYPE_ATTRS:B TYPE_MEMBER_CLASS:W '
                     'TAG_MEMBERS:W TAG_SIZE|TAG_ENUM_BASE:W TYPE_TAG_BODY:W TAG_SYMBOL:W '
                     'TAG_DEBUG_CLASS_INDEX:W _:W TAG_BASES:W TAG_ACCESS_DECLS:W '
                     'TAG_VTABLE_SIZE:W TAG_VTABLE_SYMBOL:W TAG_THIS_TYPE:W TAG_OWN_SIZE:W '
                     'TAG_CLASS_FLAGS:B',
        'foreign101': ('TYPE_DEBUG_ID', 'TYPE_KIND', 'TYPE_ATTRS', 'TYPE_MEMBER_CLASS'),
        'gone101': {'TAG_DDVT_COUNT': 'DDVT (dynamically dispatched virtual tables) is 2.0\'s'}},
    'TYPE_C': {  # C front end type record (types/TYPEREC.C, 10 bytes in 2.0)
        # The kind is a byte at 0, as in 2.0, where it shares TYPE_KIND with the C++
        # record; in 1.01 the two differ, so the C layout's kind is TYPE_C_KIND (NEW101).
        # Every C builder of TCC.EXE (ovr133) allocates 0Ch bytes and stores the -a layout:
        # NEW_ARRAY_TYPE kind 11h at 0, the count (long) at 4, the element at 8 (2.0's
        # TYPE_TARGET, 7: the array's element is not TYPE_C_TARGET, the pointer's and
        # function's target, 4), the huge flag at 0Ah; NEW_FUNCTION_TYPE return type 4,
        # parameters 6, calling convention 8, flags 9; NEW_POINTER_TYPE target 4, base 6,
        # qualifiers 8, flags 9; NEW_STRUCT_TYPE byte 0Ah; MAKE_ENUM_TYPE size 2 at 4, its
        # word at 6; SIZE_OF_TYPE_CHECKED size 4, tag symbol 8. DS:1454's C column (6 for
        # scalars, 0Eh for arrays and functions, 10h for pointers, structs, enums) is not
        # this layout: it sizes the C++ layout's records (kind word at 2) in C mode, without
        # the member class word (6) and the C++-only fields.
        'head': 'TYPE_C_KIND:B TYPE_C_DEBUG_INDEX:W',
        'variants': {
            'array': 'TYPE_C_SIZE:L TYPE_TARGET:W TYPE_C_BYTE9:B',
            'struct': 'TYPE_C_SIZE:W TYPE_C_MEMBERS:W TYPE_C_TAG_SYMBOL:W TYPE_C_BYTE9:B',
            'function': 'TYPE_C_TARGET:W TYPE_C_PARAMS:W TYPE_C_CALL_CONV:B TYPE_C_FUNC_FLAGS:B '
                        'TYPE_C_BYTE9:B',
            'pointer': 'TYPE_C_TARGET:W TYPE_C_PTR_BASE:W TYPE_C_PTR_QUALS:B TYPE_C_FUNC_FLAGS:B '
                       'TYPE_C_BYTE9:B',
        }},
    'SYM': {  # C++ symbol record (CPPSCOPE.C ALLOC_SYMBOL_ENTRY), 0x17 bytes in 2.0
        'head': 'SYM_NEXT|SYM_OWNER_CLASS:W SYM_NAME:W SYM_TYPE:W SYM_FLAGS:B SYM_STORAGE_CLASS:B '
                'SYM_STORAGE|SYM_CONST_VALUE|SYM_ALIAS_MEMBER:W '
                'SYM_FUNC_FLAGS|SYM_ALIAS_OBJECT|SYM_GLOBAL_FLAGS:W SYM_INLINE_ACCESS:B '
                'SYM_INLINE_POS|SYM_INTRINSIC_NUM|SYM_SPECIAL_KIND:W SYM_FUNC_KIND:W SYM_LINKAGE:W '
                'SYM_NEXT_OVERLOAD:W SYM_VIRTUAL_INDEX:W',
        'variants': {},
        # 1.01's flag field is a byte (TCC.EXE DECLARE_GLOBAL_SYMBOL: mov [es:si+0Ah],al;
        # inline/access byte +0Bh, function kind +0Eh, linkage +10h; DECLARE_RUNTIME_SYMBOL
        # mov word [es:si+10h],2): 2.0 widened it, for SYMF_DDVT 0x100.
        'sizes101': {'SYM_FUNC_FLAGS': 'B'}},
    'MEMB_C': {  # C front end field record (CSYMTAB.C ADD_STRUCT_MEMBER), 11 bytes in 2.0
        'head': 'MEMB_NEXT:W MEMB_NAME:W MEMB_C_OFFSET:W MEMB_C_BIT_OFFSET:B MEMB_C_BIT_WIDTH:B '
                'MEMB_C_FLAGS:B MEMB_C_TYPE:W',
        'variants': {}},
    'SEGDEF': {  # object segment record (OBJSEGS.C DEFINE_SEGMENT), 0x1B bytes in 2.0
        'head': 'SEGDEF_NEXT:W SEGDEF_GROUP:W SEGDEF_INDEX:W SEGDEF_FIRST_BLOCK:W '
                'SEGDEF_LAST_BLOCK:W SEGDEF_CLASS_NAME:W SEGDEF_SIZE:L SEGDEF_ALIGN:B SEGDEF_NAME:W '
                'SEGDEF_BUFFER_HANDLE:P SEGDEF_BUFFER_BASE:W SEGDEF_PARENT_ID:W',
        'variants': {}},
    'RHIST': {  # register history entry (REGALLOC.C RECORD_REGISTER_MOVE), 9 bytes in 2.0
        'head': 'RHIST_ACTION:B RHIST_IS_WORD:B RHIST_REGISTER:B RHIST_INSN_INDEX:W '
                'RHIST_VALUE_OP:W RHIST_PARTNER:W',
        'variants': {}},
    'VAR': {  # code generator variable table entry (REGVARS.C), 0x1D bytes in 2.0
        'head': 'VAR_SYMBOL:W VAR_SCOPE_BLOCK:W _:W VAR_TYPE_KIND:B VAR_REGISTER:B '
                'VAR_PREFERRED_REG:B VAR_SEGMENT:W VAR_TYPE:W VAR_SYMBOL_KIND:B VAR_FLAGS:B '
                'VAR_FRAME_OFFSET:W VAR_USE_COUNT:W VAR_ES_CLASS_WEIGHT:W VAR_INDEX_WEIGHT:W '
                'VAR_SHIFT_COUNT_USES:W VAR_STORE_STAMP:W VAR_EXCLUDED_REGS:W',
        'variants': {}},
    'LABEL': {  # goto label record (CPPSCOPE.C ALLOC_LABEL_RECORD), 13 bytes in 2.0
        'head': 'LABEL_NEXT:W LABEL_NAME:W LABEL_BLOCK:W LABEL_SERIAL_LOW:W LABEL_SERIAL_HIGH:W '
                'LABEL_DEFINED:B LABEL_TEMPS:W',
        'variants': {}},
    'DCLR': {  # C declarator node (CDECLR.C NEW_DECLARATOR_NODE), 13 bytes in 2.0
        'head': 'DCLR_KIND:B DCLR_FLAGS:B DCLR_ARRAY_SIZE:L DCLR_CALL_CONV:B DCLR_DISTANCE:B '
                'DCLR_EXTRA_MODS:B DCLR_PARAMS|DCLR_PTR_BASE:W DCLR_CHILD:W',
        'variants': {}},
}

# Records whose numbered offsets stay 2.0's in FIELDS.H, with the reason. A record's 1.01
# offsets go into FIELDS.H only if, compiled with them, the bc20/bcc sources carried to TCC
# (199, own opts + -a) gain function MATCHes and lose none, or a merged file proves them
# (docs/TOOLCHAIN.md, "-a and the record offsets"). These two gain no function; the bytes
# agree with the 1.01 offsets printed here (EVIDENCE), so a carried source may #define them.
# (The symbol record was kept as 2.0's too, until the C++ type record's head was right: then
# its 1.01 offsets gained RESOLVE_SYMBOL_NODE and OBJ_PUT_SYMBOL_NAME and lost none.)
KEEP_20 = {}
# (The register history entry and the declarator node were kept as 2.0's too, as they gained
# no function, until the merged codegen/SAVEREGS.C proved the register history entry's 1.01
# offsets (SPILL_EVAL_STACK_TO_TEMPS, in its whole-segment match, allocates 0Ah bytes and
# writes +4, +6, +8) and TCC.EXE's NEW_DECLARATOR_NODE showed the declarator node's whole
# 1.01 layout (0Eh bytes; SIZE_EVIDENCE). With both, the sweep gains and loses no function;
# 4 functions come closer, none farther.)

# 1.01 offsets found by hand in TCC.EXE: first the merged files' (they redefined them locally
# until FIELDS.H had them; their comments give the instructions read), then the sweep's.
EVIDENCE = {
    'TYPE_DEBUG_ID': (0x00, 'TCC.EXE ovr119 (2.0 DEBUGREC.C EMIT_DEBUG_TYPE)'),
    'TYPE_KIND': (0x02, 'codegen/STORAGE.C, expr/EXPRPOOL.C; TCC.EXE ovr098 type constructor'),
    'TYPE_ATTRS': (0x04, 'codegen/STORAGE.C, expr/EXPRPOOL.C'),
    'TYPE_MEMBER_CLASS': (0x06, 'expr/EXPRPOOL.C'),
    'TYPE_TARGET': (0x08, 'codegen/STMTBLK.C, types/CSYMTAB.C; the C layout\'s array element: '
                    'parser/STMTC.C, TCC.EXE ovr133 NEW_ARRAY_TYPE'),
    'TYPE_PARAMS': (0x0A, 'codegen/STMTBLK.C'),
    'TYPE_PTR_BASE': (0x0A, 'expr/EXPRPOOL.C'),
    'TYPE_CALL_CONV': (0x0C, 'codegen/STMTBLK.C'),
    'TYPE_FUNC_FLAGS': (0x0D, 'codegen/STMTBLK.C'),
    'TYPE_PTR_MODE': (0x0E, 'expr/EXPRPOOL.C, codegen/STORAGE.C'),
    'TYPE_TAG_BODY': (0x0C, 'TCC.EXE struct/union/enum constructors (ovr062, ovr069, ovr118: '
                      'mov [es:si+0Ch],si); TYPE_SIZE (ovr063); output/DEBUGREC.C'),
    'TAG_DEBUG_ID': (0x00, 'output/DEBUGREC.C (the id of the record +0Ch names)'),
    'TAG_MEMBERS': (0x08, 'output/DEBUGREC.C'),
    'TAG_SIZE': (0x0A, 'TCC.EXE TYPE_SIZE (ovr063): [[t+0Ch]+0Ah], a word'),
    'TAG_ENUM_BASE': (0x0A, 'codegen/STORAGE.C; TCC.EXE TYPE_SIZE'),
    'TAG_SYMBOL': (0x0E, 'output/DEBUGREC.C'),
    'TAG_DEBUG_CLASS_INDEX': (0x10, 'output/DEBUGREC.C'),
    'TAG_BASES': (0x14, 'output/DEBUGREC.C; TCC.EXE ACCESS_MODE_VIA_BASES (ovr164)'),
    'TAG_ACCESS_DECLS': (0x16, 'TCC.EXE ACCESS_MODE_VIA_BASES (ovr164)'),
    'TAG_VTABLE_SIZE': (0x18, 'TCC.EXE BUILD_VPTR_INITS_REC (ovr068)'),
    'TAG_VTABLE_SYMBOL': (0x1A, 'TCC.EXE BUILD_VPTR_INITS (ovr068)'),
    'TAG_THIS_TYPE': (0x1C, 'TCC.EXE CREATE_PARAM_RECORD (ovr068)'),
    'TAG_OWN_SIZE': (0x1E, 'TCC.EXE MERGE_VBASE_LIST, COLLECT_VBASES_REC (ovr068)'),
    'TAG_CLASS_FLAGS': (0x20, 'output/DEBUGREC.C; TCC.EXE struct constructors (ovr062, ovr069)'),
    'TYPE_C_KIND': (0x00, 'types/CSYMTAB.C, output/OBJSYMS.C; TCC.EXE ovr133 NEW_ARRAY_TYPE'),
    'TYPE_C_SIZE': (0x04, 'types/CSYMTAB.C, expr/EXPRMAKE.C; TCC.EXE ovr133 NEW_ARRAY_TYPE'),
    'TYPE_C_TARGET': (0x04, 'TCC.EXE ovr133 NEW_FUNCTION_TYPE, NEW_POINTER_TYPE'),
    'TYPE_C_PARAMS': (0x06, 'types/CSYMTAB.C; TCC.EXE ovr133 NEW_FUNCTION_TYPE'),
    'TYPE_C_MEMBERS': (0x06, 'types/CSYMTAB.C'),
    'TYPE_C_PTR_BASE': (0x06, 'TCC.EXE ovr133 NEW_POINTER_TYPE'),
    'TYPE_C_CALL_CONV': (0x08, 'TCC.EXE ovr133 NEW_FUNCTION_TYPE'),
    'TYPE_C_PTR_QUALS': (0x08, 'TCC.EXE ovr133 NEW_POINTER_TYPE'),
    'TYPE_C_TAG_SYMBOL': (0x08, 'TCC.EXE ovr133 SIZE_OF_TYPE_CHECKED'),
    'TYPE_C_FUNC_FLAGS': (0x09, 'TCC.EXE ovr133 NEW_FUNCTION_TYPE, NEW_POINTER_TYPE'),
    'TYPE_C_BYTE9': (0x0A, 'TCC.EXE ovr133 NEW_ARRAY_TYPE, NEW_STRUCT_TYPE'),
    'SEGDEF_NAME': (0x12, 'output/OBJSEGS.C'),
    'SEGDEF_BUFFER_HANDLE': (0x14, 'output/OBJSEGS.C'),
    'SEGDEF_BUFFER_BASE': (0x18, 'output/OBJSEGS.C (inferred)'),
    'SEGDEF_PARENT_ID': (0x1A, 'output/OBJSEGS.C'),
    'MEMB_C_TYPE': (0x0A, 'types/CSYMTAB.C'),
    # read from TCC.EXE in the field sweep (docs/TOOLCHAIN.md, "-a and the record offsets")
    'SYM_INLINE_ACCESS': (0x0B, 'TCC.EXE DECLARE_GLOBAL_SYMBOL'),
    'SYM_FUNC_KIND': (0x0E, 'TCC.EXE DECLARE_GLOBAL_SYMBOL'),
    'SYM_LINKAGE': (0x10, 'TCC.EXE DECLARE_GLOBAL_SYMBOL, DECLARE_RUNTIME_SYMBOL; '
                    'OBJPUBS.C OBJ_PUT_SYMBOL_NAME MATCH'),
    'SYM_NEXT_OVERLOAD': (0x12, 'CPPCAST.C RESOLVE_SYMBOL_NODE MATCH'),
    'RHIST_INSN_INDEX': (0x04, 'codegen/SAVEREGS.C SPILL_EVAL_STACK_TO_TEMPS'),
    'RHIST_VALUE_OP': (0x06, 'codegen/SAVEREGS.C SPILL_EVAL_STACK_TO_TEMPS'),
    'RHIST_PARTNER': (0x08, 'codegen/SAVEREGS.C SPILL_EVAL_STACK_TO_TEMPS'),
    'DCLR_PARAMS': (0x0A, 'TCC.EXE BCC_STMT_BIND_TYPE, NEW_DECLARATOR_NODE'),
    'DCLR_CHILD': (0x0C, 'TCC.EXE BCC_STMT_BIND_TYPE, NEW_DECLARATOR_NODE'),
    'DCLR_ARRAY_SIZE': (0x02, 'TCC.EXE NEW_DECLARATOR_NODE'),
    'DCLR_CALL_CONV': (0x06, 'TCC.EXE NEW_DECLARATOR_NODE (the modifier struct)'),
}
SIZE_EVIDENCE = {
    # TYPE_RECORD_SIZE[kind][CPP_MODE] at DS:1454, C++ column: function (12h) 0Eh, near
    # pointer (0Dh) and array (11h) 10h
    'TYPE': ({'function': 0x0E, 'pointer': 0x10, 'array': 0x10}, 'TCC.EXE DS:1454'),
    'TYPE_C': (0x0C, 'TCC.EXE ovr133 NEW_ARRAY/FUNCTION/POINTER/STRUCT_TYPE allocate 0Ch'),
    # DS:1454, C++ column, struct (13h) and union (14h): 22h
    'TAG': (0x22, 'TCC.EXE DS:1454'),
    'SEGDEF': (0x1C, 'output/OBJSEGS.C POOL_ALLOC 1Ch'),
    'MEMB_C': (0x0C, 'types/CSYMTAB.C ADD_STRUCT_MEMBER 0Ch'),
    'RHIST': (0x0A, 'codegen/SAVEREGS.C SPILL_EVAL_STACK_TO_TEMPS allocates 0Ah'),
    'VAR': (0x1E, 'TCC.EXE FIND_OR_ADD_VARIABLE allocates 1Eh'),
    # TCC.EXE ovr131 NEW_DECLARATOR_NODE: push 0Eh to POOL_ALLOC, kind +0, flags +1, the
    # array size +2 (long), the three modifier bytes as one 4-byte struct at +6 (-a rounds
    # its size 3 up to 4), parameters/base +0Ah, child +0Ch
    'DCLR': (0x0E, 'TCC.EXE NEW_DECLARATOR_NODE allocates 0Eh'),
}
# A struct the compiler lays out itself (codegen/JUMPOPT.C): 2.0 0x13 bytes, long at 3; TCC.EXE
# 0x14 bytes, long at 4. Checks the -a rule, not FIELDS.H.
STRUCT_EVIDENCE = ('JUMPOPT.C struct Descriptor', '_:B _:B _:B flags:L ' + ' '.join(['_:B'] * 12),
                   {'flags': 4}, 0x14)

# FIELDS.H names at odd offsets in records not described above: all bytes (POOL.H accessors
# _B/_SC at every site, or not a record offset), so -a does not move them.
ODD_BYTES = {
    'EXPR_NODE_FLAGS2', 'EXPR_BIT_SHIFT', 'EXPR_MEMB_BIT_WIDTH', 'CSYM_CLASS', 'MEMB_BITFIELD',
    'BASE_VIRTUAL', 'FORMAL_IMPLICIT', 'COP_FLAGS', 'COP_REG_CLASS', 'CPARM_BYTE1',
    'CTX_PREV_WORD_INDEX',  # a word index (5 = byte 0x0A), not an offset
    'MACDEF_TEXT', 'TOKPOOL_NEXT_CHAR',  # text after a byte, not record fields
}

# Names 1.01 needs that bc20/bcc's FIELDS.H lacks; --write adds each before the #define of
# `before`. `as20`: the 2.0 name of the same field (the packed layout is checked against it);
# `value`: a field that is in no 2.0 layout here, at its 1.01 offset whatever --records says.
NEW101 = {
    'TYPE_C_KIND': {'as20': 'TYPE_KIND', 'before': 'TYPE_ATTRS',
                    'comment': 'kind byte (C layout); 2.0 reads it as TYPE_KIND, which is the C++ '
                               'record\'s kind (at 2 in 1.01)'},
    # The C layout's array and struct fields that bc20/bcc names by the C++ layout (the element)
    # or by their 2.0 byte number (TYPE_C_BYTE9).
    'TYPE_C_ELEMENT': {'value': 0x08, 'before': 'TYPE_C_CALL_CONV',
                       'comment': 'C layout: array element type (2.0 reads it as TYPE_TARGET)',
                       'where': 'TCC.EXE ovr133 NEW_ARRAY_TYPE; parser/STMTC.C'},
    'TYPE_C_ARRAY_HUGE': {'value': 0x0A, 'before': 'TYPE_C_BYTE9',
                          'comment': 'C layout: array: not 0 for a huge array, which may pass 64K',
                          'where': 'types/TYPEREC.C NEW_ARRAY_TYPE, RESERVE_ARRAY_STORAGE'},
    'TYPE_C_STRUCT_KIND': {'value': 0x0A, 'before': 'TYPE_C_BYTE9',
                           'comment': 'C layout: 1 struct, 2 union (TYPE_C_KIND is TK_STRUCT for both)',
                           'where': 'types/TYPEREC.C NEW_STRUCT_TYPE; output/OBJSYMS.C (debug type 1Eh or '
                                    '1Fh); parser/CDECL.C STINIT (a union takes one initializer)'},
    # Fields that bc20/bcc's FIELDS.H leaves unnamed (readability pass, 9c); each `where` is the
    # code that shows what the field holds.
    'TAG_FRIENDS': {'value': 0x12, 'before': 'TAG_BASES',
                    'comment': 'friends: list of the classes whose friend this class is (CONS_CELL_POOL_SEG)',
                    'where': 'TCC.EXE IS_FRIEND (mov si,[es:bx+12h]); cpp/CLASSDEF.C TYPE_FINALIZE'},
    'SYM_NEXT_ENUMERATOR': {'value': 0x0A, 'before': 'SYM_INLINE_ACCESS',
                            'comment': 'enumerator: next enumerator of its enum (list head TAG_MEMBERS)',
                            'where': 'cpp/CLSMEMB.C TYPE_WRAP; parser/FUNCDEF.C, output/DEBUGREC.C walk it'},
    'CSYM_PREP_VAR_ENTRY': {'value': 0x00, 'before': 'CSYM_PREP_FLAGS',
                            'comment': 'C++ prepared storage record: variable table entry',
                            'where': 'GET/SET_SYMBOL_VARIABLE_HOOK (codegen/STORAGE.C)'},
    'CSYM_PREP_SEGMENT': {'value': 0x02, 'before': 'CSYM_PREP_FLAGS',
                          'comment': 'C++ prepared storage record: segment id',
                          'where': 'GET/SET_SYMBOL_SEGMENT_HOOK (codegen/STORAGE.C)'},
    'CSYM_PREP_OFFSET': {'value': 0x04, 'before': 'CSYM_PREP_FLAGS',
                         'comment': 'C++ prepared storage record: offset in the segment, or the number of '
                                    'an intrinsic function',
                         'where': 'SYMBOL_INDEX_HOOK, SET_SYMBOL_OFFSET_HOOK (codegen/STORAGE.C)'},
    'PSTOR_VAR_ENTRY': {'value': 0x00, 'before': 'PSTOR_SYMBOL',
                        'comment': 'prepared record: variable table entry',
                        'where': 'as CSYM_PREP_VAR_ENTRY'},
    'PSTOR_SEGMENT': {'value': 0x02, 'before': 'PSTOR_SYMBOL',
                      'comment': 'prepared record: segment id', 'where': 'as CSYM_PREP_SEGMENT'},
    'PSTOR_OFFSET': {'value': 0x04, 'before': 'PSTOR_SYMBOL',
                     'comment': 'prepared record: offset in the segment, or the number of an intrinsic '
                                'function', 'where': 'as CSYM_PREP_OFFSET'},
}
# The packed expression node is the expression node's fields copied one by one
# (expr/EXPRPACK.C PACK/UNPACK_EXPR_TREE), so each PEXPR_ name is its EXPR_ field's.
for _n, _o, _c in (
        ('OP', 0x00, 'operator (a byte)'), ('NODE_FLAGS', 0x01, 'flag byte (EXPR_NODE_FLAGS)'),
        ('TYPE', 0x02, 'type'), ('SRC_FILE', 0x04, 'source location, three words (EXPR_SRC_FILE on)'),
        ('LEFT', 0x0A, 'left operand (a packed node, or what EXPR_LEFT held)'),
        ('VALUE', 0x0A, 'constant node: its long value'), ('RIGHT', 0x0C, 'right operand'),
        ('BIT_WIDTH', 0x0C, 'bit-field node: width'), ('BIT_SHIFT', 0x0D, 'bit-field node: shift'),
        ('SCOPE_CLASS', 0x0E, 'qualifying class (EXPR_SCOPE_CLASS)'),
        ('NAME_KIND', 0x10, 'member-name node: kind of name (EXPR_NAME_KIND)')):
    NEW101['PEXPR_' + _n] = {'value': _o, 'before': 'PEXPR_OPERANDS', 'comment': 'packed node: ' + _c,
                             'where': 'expr/EXPRPACK.C copies it from or to the EXPR_ field'}
# Records that have no comment of their own in bc20/bcc's FIELDS.H: `head` is that comment, put
# before the first name; they go at the end of the file.
for _n, _o, _c, _h in (
        ('BPATH_PARENT', 0x00, 'the path one step nearer the complete class (0 at the top)',
         '/* BASE_PATH_POOL_SEG records: one step of a derivation path, 8 bytes (cpp/CPPFINAL.C\n'
         '   C13WALK, C13PATH make them while they walk the bases; C13OVERRIDE climbs to the top by\n'
         '   BPATH_PARENT and comes down by BPATH_CHILD). Prefix BPATH_. */'),
        ('BPATH_CHILD', 0x02, 'the next step towards the base (0 at the bottom)', None),
        ('BPATH_TYPE', 0x04, 'class of this step', None),
        ('BPATH_OFFSET', 0x06, 'offset of the class\'s subobject', None),
        ('VTHUNK_ADJUST', 0x00, 'amount to add to this',
         '/* C13_BIND_BANK records: a this-adjusting thunk of the virtual table being built, 6 bytes\n'
         '   (cpp/CPPFINAL.C C13BIND fills it, C13BINDINGS emits the thunk). Prefix VTHUNK_. */'),
        ('VTHUNK_FUNCTION', 0x02, 'function symbol the thunk jumps to', None),
        ('VTHUNK_SYMBOL', 0x04, 'symbol of the thunk itself', None),
        ('OPINFO_FLAGS', 0x04, 'flag long (OPDF_* bits, BACKEND.H); CODE_OP_INFO_TABLE names this field '
                               'of entry 0, so an entry starts at CODE_OP_INFO_TABLE-OPINFO_FLAGS',
         '/* OPCODE_DESCRIPTOR_TABLE entry (near data): one code op or machine instruction, STRUCTS.H\n'
         '   struct Descriptor, for the code that reaches it by offset. Prefix OPINFO_. */'),
        ('OPINFO_SIZE', 0x08, 'operand size in bytes, a byte (bytes8[0])', None),
        ('OPINFO_LEFT_CLASS', 0x0A, 'register class the left operand needs (REG_CLASS_MASK_TABLE index)', None),
        ('OPINFO_RIGHT_CLASS', 0x0B, 'register class the right operand needs', None),
        ('OPINFO_RESULT_CLASS', 0x0C, 'register class of the result', None),
        ('OPINFO_DESTROYS', 0x0D, 'registers the op changes (REGISTER_MASK_TABLE index)', None)):
    NEW101[_n] = {'value': _o, 'before': None, 'comment': _c, 'head': _h,
                  'where': 'cpp/CPPFINAL.C' if _n[0] in 'BV' else 'STRUCTS.H struct Descriptor'}

# Record sizes: the size each allocation passes and each walk steps by, one name per record,
# NAME_RECSIZE, before the record's first field. `record`: a record laid out above gives the
# size (SIZE_EVIDENCE checks it); else the size and the code that shows it.
RECSIZES = {
    'EXPR_RECSIZE': (0x1A, 'EXPR_QUAL_FLAGS', 'size of the C++ front end\'s node', 'expr/EXPRPOOL.C ALLOC_EXPR_NODE'),
    'EXPR_C_RECSIZE': (0x14, 'EXPR_QUAL_FLAGS', 'size of the C front end\'s node (no source location)',
                       'expr/EXPRMAKE.C NEW_EXPR_NODE'),
    'TYPE_C_RECSIZE': ('TYPE_C', 'TYPE_C_KIND', 'record size, C layout', None),
    'CSYM_RECSIZE': (0x10, 'CSYM_NEXT', 'record size, C symbol', 'types/CSYMTAB.C DECLARE_SYMBOL'),
    'CSYM_PREP_RECSIZE': (0x0A, 'CSYM_PREP_VAR_ENTRY', 'C++ prepared storage record: record size',
                          'cpp/CPPSCOPE.C PREPARE_SYMBOL'),
    'MEMB_C_RECSIZE': ('MEMB_C', 'MEMB_NEXT', 'record size, C layout', None),
    'BASE_RECSIZE': (0x0A, 'BASE_NEXT', 'record size', 'cpp/CPPCTOR.C COLLECT_VBASES_REC (2.0: 9)'),
    'NAME_RECSIZE': (0x06, 'NAME_SYMBOLS', 'record size', 'types/NAMEPOOL.C'),
    'FORMAL_RECSIZE': (0x0A, 'FORMAL_NEXT', 'record size', 'cpp/CPPSCOPE.C ALLOC_FORMAL_RECORD'),
    'MINIT_RECSIZE': (0x06, 'MINIT_NEXT', 'record size', 'cpp/CPPCTOR.C ALLOC_INIT_ENTRY'),
    'TDTOR_RECSIZE': (0x06, 'TDTOR_NEXT', 'record size', 'cpp/CPPCTOR.C REGISTER_TEMP_DESTRUCTOR'),
    'SCOPE_RECSIZE': (0x16, 'SCOPE_C_CHILD', 'record size, C++ scope', 'cpp/CPPSCOPE.C ALLOC_SCOPE (2.0: 0x15)'),
    'SCOPE_C_RECSIZE': (0x08, 'SCOPE_C_CHILD', 'record size, C scope cell', 'parser/SYMSCANC.C, CSYMTAB.C CREATE_SCOPE'),
    'SWCASE_RECSIZE': (0x08, 'SWCASE_NEXT', 'record size', 'parser/STMTC.C, parser/STMTCPP.C'),
    'FRAG_RECSIZE': (0x18, 'FRAG_START_OFFSET', 'record size', 'codegen/BLKLAYOT.C NEW_CODE_FRAGMENT'),
    'CNODE_RECSIZE': (0x2E, 'CNODE_KIND', 'record size', 'codegen/FLOWBLK.C NEW_BLOCK'),
    'OPND_RECSIZE': (0x04, 'OPND_CONST_VALUE', 'record size (the same as COP_RECSIZE)', 'codegen/CODENODE.C'),
    'COP_RECSIZE': (0x04, 'COP_OPCODE', 'record size: op number n is at n*4', 'codegen/CODENODE.C'),
    'CPARM_RECSIZE': (0x08, 'CPARM_REG_MARK', 'record size', 'parser/CDECL.C'),
    'LINENUM_RECSIZE': (0x04, 'LINENUM_LINE', 'record size', 'output/OBJSEGS.C ADD_LINENUM_ENTRY'),
    'LVAL_RECSIZE': (0x04, 'LVAL_OP', 'record size', 'codegen/REGALLOC.C ADD_LIVE_VALUE'),
    'RHIST_RECSIZE': ('RHIST', 'RHIST_ACTION', 'record size', None),
    'RELOC_RECSIZE': (0x08, 'RELOC_NEXT', 'record size', 'output/OBJSEGS.C ADD_RELOCATION'),
    'SEGDEF_RECSIZE': ('SEGDEF', 'SEGDEF_NEXT', 'record size, segment', None),
    'SEGGRP_RECSIZE': (0x06, 'SEGDEF_NEXT', 'record size, group', 'output/OBJSEGS.C DEFINE_SEGMENT'),
    'SRCFILE_RECSIZE': (0x0E, 'SRCFILE_NAME', 'record size', 'output/SRCSEGS.C NEW_SERIAL_NODE'),
    'SEGBLK_RECSIZE': (0x0A, 'SEGBLK_LENGTH', 'record size', 'output/OBJSEGS.C ALLOCATE_DATA_BLOCK'),
    'VAR_RECSIZE': ('VAR', 'VAR_SYMBOL', 'record size', None),
    'CONS_RECSIZE': (0x04, 'CONS_NEXT', 'record size', 'cpp/CPPSCOPE.C LIST_CONS'),
    'HLINK_RECSIZE': (0x06, 'HLINK_NEXT', 'record size (the same as NAME_RECSIZE)', 'types/NAMEPOOL.C'),
    'LCELL_RECSIZE': (0x04, 'LCELL_NEXT', 'record size', 'cpp/CPPSCOPE.C LIST_CONS_ALT'),
    'FNCACHE_RECSIZE': (0x06, 'FNCACHE_NEXT', 'record size', 'cpp/CLASSDEF.C CACHE_ADD'),
    'FRAGFIX_RECSIZE': (0x06, 'FRAGFIX_OFFSET', 'fixup record: record size', 'codegen/BLKLAYOT.C ADD_FIXUP'),
    'CTX_FILE_RECSIZE': (0x1016, 'CTX_FILE_HANDLE', 'file context: record size, buffer included',
                         'lexer/INPUT.C OPEN_SOURCE_FILE'),
    'CTX_STRING_RECSIZE': (0x0C, 'CTX_FILE_HANDLE', 'string context: record size', 'lexer/INPUT.C BCC_INPUT_STRING'),
    'CTX_MACRO_RECSIZE': (0x12, 'CTX_FILE_HANDLE', 'macro context: record size', 'lexer/INPUT.C PUSH_MACRO_EXPANSION'),
    'DCLR_RECSIZE': ('DCLR', 'DCLR_KIND', 'record size', None),
    'GOTO_RECSIZE': (0x0A, 'GOTO_NEXT', 'pending goto: record size', 'cpp/CPPSCOPE.C ALLOC_JUMP_RECORD'),
    'LABEL_RECSIZE': ('LABEL', 'GOTO_NEXT', 'label record: record size', None),
    'LINKSTK_RECSIZE': (0x04, 'LINKSTK_SAVED_LINKAGE', 'record size', 'parser/EXTDECL.C'),
    'PSTOR_RECSIZE': (0x0A, 'PSTOR_VAR_ENTRY', 'prepared record: record size', 'cpp/CPPSCOPE.C PREPARE_SYMBOL'),
    'BPATH_RECSIZE': (0x08, 'BPATH_PARENT', 'record size', 'cpp/CPPFINAL.C C13WALK'),
    'VTHUNK_RECSIZE': (0x06, 'VTHUNK_ADJUST', 'record size', 'cpp/CPPFINAL.C C13BIND'),
    'OPINFO_RECSIZE': (0x14, 'OPINFO_FLAGS', 'entry size', 'TCC.EXE mov dx,14h; imul dx (STRUCT_EVIDENCE; 2.0: 19)'),
}
# (TYPE_ENUM_BASE, 0x0A, was a NEW101 name until the tag body was found in the type record:
# TAG_ENUM_BASE is that offset now, and --write removes a #define that is neither bc20/bcc's
# nor in NEW101.)


def parse(spec):
    out = []
    for item in spec.split():
        names, size = item.rsplit(':', 1)
        out.append(([] if names == '_' else names.split('|'), SIZES[size]))
    return out


def layout(fields, aligned):
    off, res = 0, []
    for names, size in fields:
        if aligned and size > 1 and off & 1: off += 1
        res.append((names, off, size)); off += size
    if aligned and off & 1: off += 1
    return res, off


def read_defines(path):
    d = {}
    for line in open(path, encoding='latin1'):
        m = re.match(r'#define\s+(\w+)\s+(0x[0-9A-Fa-f]+)', line)
        if m: d[m.group(1)] = int(m.group(2), 16)
    return d


def compute(f20):
    """per record: {name: (2.0, 1.01)}, sizes, errors"""
    out, sizes, errors, foreign = {}, {}, [], []
    for rec, r in RECORDS.items():
        variants = r['variants'] or {'': ''}
        names, sz = {}, {}
        gone, moved_out = set(r.get('gone101', ())), set(r.get('moved101', ()))
        moved_in = {n for o in RECORDS.values() for n, to in o.get('moved101', {}).items()
                    if to == rec}
        for vn, vs in variants.items():
            fields = parse(r['head'] + ' ' + vs)
            w101 = r.get('sizes101', {})
            spec101 = r['layout101'] if 'layout101' in r else r.get('head101', r['head']) + ' ' + vs
            fields101 = [(ns, next((SIZES[w101[n]] for n in ns if n in w101), size))
                         for ns, size in parse(spec101)]
            # 1.01's fields are 2.0's, less those 1.01 lacks or lays out in another record,
            # plus those another record's layout moved here and other records' names (head)
            want = ({n for ns, _ in fields for n in ns} - gone - moved_out) | moved_in \
                | set(r.get('foreign101', ()))
            if {n for ns, _ in fields101 for n in ns} != want:
                errors.append(f'{rec}/{vn}: the 1.01 layout has other fields than 2.0\'s')
            packed, s20 = layout(fields, False)
            aligned, s101 = layout(fields101, True)
            sz[vn] = (s20, s101)
            at101 = {n: o for ns, o, _ in aligned for n in ns}
            for ns, o20, _ in packed:
                for n in ns:
                    n20 = NEW101.get(n, {}).get('as20', n)
                    if n20 not in f20: errors.append(f'{rec}: {n20} not in bc20 FIELDS.H')
                    elif f20[n20] != o20:
                        errors.append(f'{rec}/{vn}: {n} at {o20:#x} packed, FIELDS.H {f20[n20]:#x}')
                    if n in gone or n in moved_out: continue
                    o101 = at101[n]
                    if n in names and names[n][1] != o101:
                        errors.append(f'{rec}: {n} at {names[n][1]:#x} and {o101:#x} under -a')
                    names[n] = (o20, o101)
            for n in moved_in: names[n] = (f20[n], at101[n])
            foreign += [(rec, n, at101[n]) for n in r.get('foreign101', ())]
        out[rec], sizes[rec] = names, sz
    seen = {}
    for rec, names in out.items():
        for n, v in names.items():
            if n in seen and seen[n][1] != v:
                errors.append(f'{n}: {seen[n][0]} gives {v[1]:#x}, {rec} {seen[n][1][1]:#x}')
            seen[n] = (rec, v)
    for rec, n, o in foreign:
        if n not in seen or seen[n][1][1] != o:
            errors.append(f'{rec}: {n} at {o:#x}, its own record gives '
                          f'{seen[n][1][1] if n in seen else None}')
    for r in RECORDS.values():
        for n in r.get('gone101', ()): seen[n] = None
    for n, o in f20.items():
        if n in seen or not o & 1 or n.startswith(('SYMF_', 'TAGF_')): continue
        if n not in ODD_BYTES: errors.append(f'{n} at odd {o:#x} in no record described here')
    return out, sizes, errors


def add_recsizes(sizes):
    """RECSIZES as NEW101 names; a record laid out above gives its 1.01 size"""
    for n, (v, before, comment, where) in RECSIZES.items():
        if isinstance(v, str):
            rec, (v,) = v, {s101 for _, s101 in sizes[v].values()}
            where = f'the {rec} layout above'
        NEW101[n] = {'value': v, 'before': before, 'comment': comment, 'where': where}


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--write', action='store_true', help='rewrite src/include/FIELDS.H')
    ap.add_argument('--records', help='records to give 1.01 offsets (comma list, all, none)')
    a = ap.parse_args(argv)
    f20 = read_defines(BC20_FIELDS)
    recs, sizes, errors = compute(f20)
    add_recsizes(sizes)
    for n in NEW101:
        if n in f20: errors.append(f'{n} is in bc20 FIELDS.H already')
    print('-a and the 2.0 layouts: offsets 2.0 -> 1.01 (* moved)')
    for rec, names in recs.items():
        ss = ', '.join(f'{v or rec}: {s20:#x} -> {s101:#x}' for v, (s20, s101) in sizes[rec].items())
        print(f'\n{rec}  (size {ss})' + (f'  KEPT AS 2.0: {KEEP_20[rec]}' if rec in KEEP_20 else ''))
        for n, (o20, o101) in sorted(names.items(), key=lambda x: (x[1][0], x[0])):
            print(f'  {n:28} {o20:#04x} -> {o101:#04x}{"  *" if o20 != o101 else ""}')
        for n, why in RECORDS[rec].get('gone101', {}).items():
            print(f'  {n:28} {f20[n]:#04x} -> none  ({why})')
    print('\nEvidence (offsets found by hand in TCC.EXE):')
    bad = 0
    all101 = {n: v[1] for names in recs.values() for n, v in names.items()}
    all101.update({n: d['value'] for n, d in NEW101.items() if 'value' in d})
    for n, (want, where) in EVIDENCE.items():
        got = all101.get(n)
        ok = got == want; bad += not ok
        print(f'  {n:28} {want:#04x}  computed {got:#04x}  {"ok" if ok else "DIFFERS"}  ({where})')
    for rec, (want, where) in SIZE_EVIDENCE.items():
        if isinstance(want, dict):
            got = {v: sizes[rec][v][1] for v in want}
            ok = got == want
            shown = ', '.join(f'{v} {s:#x}' for v, s in want.items())
            shown_got = ', '.join(f'{v} {s:#x}' for v, s in got.items())
        else:
            got = {s101 for _, s101 in sizes[rec].values()}
            ok = got == {want}
            shown, shown_got = f'{want:#04x}', '/'.join(map(hex, got))
        bad += not ok
        print(f'  {rec + " size":28} {shown}  computed {shown_got}  '
              f'{"ok" if ok else "DIFFERS"}  ({where})')
    print('\nNames 1.01\'s FIELDS.H adds, and the code that shows them:')
    for n, d in NEW101.items():
        if 'where' in d: print(f'  {n:28} {d["value"]:#04x}  ({d["where"]})')
    what, spec, offs, size = STRUCT_EVIDENCE
    lay, s = layout(parse(spec), True)
    got = {n: o for ns, o, _ in lay for n in ns}
    ok = s == size and all(got[n] == o for n, o in offs.items()); bad += not ok
    print(f'  {what:28} size {size:#x}, long at {offs["flags"]}  computed {s:#x}, {got["flags"]}  '
          f'{"ok" if ok else "DIFFERS"}')
    for e in errors: print('ERROR:', e)
    if errors or bad: sys.exit(1)
    if not a.write: return
    if a.records in (None, ''): chosen = [r for r in RECORDS if r not in KEEP_20]
    elif a.records == 'all': chosen = list(RECORDS)
    elif a.records == 'none': chosen = []
    else:
        chosen = a.records.split(',')
        for r in chosen:
            if r not in RECORDS: sys.exit(f'no record {r}')
    want = dict(f20)
    want.update({n: d['value'] if 'value' in d else f20[d['as20']] for n, d in NEW101.items()})
    for r in chosen:
        for n, (_, o101) in recs[r].items(): want[n] = o101
    data = open(TCC_FIELDS, 'rb').read().decode('latin1')
    nl = '\r\n' if '\r\n' in data[:data.index('*/') + 4] else '\n'
    changed = []

    def repl(m):
        n, old = m.group(2), m.group(4)
        if n not in want or int(old, 16) == want[n]: return m.group(0)
        changed.append(n)
        return m.group(1) + n + m.group(3) + f'0x{want[n]:0{len(old) - 2}X}'
    data = re.sub(r'^(#define[ \t]+)(\w+)([ \t]+)(0x[0-9A-Fa-f]+)', repl, data, flags=re.M)
    # a #define neither bc20/bcc's nor NEW101's (a name dropped from NEW101) goes
    for n in re.findall(r'^#define[ \t]+(\w+)[ \t]+0x', data, re.M):
        if n not in f20 and n not in NEW101:
            data = re.sub(rf'^#define[ \t]+{n}\b.*(\r?\n)', '', data, flags=re.M)
            changed.append(n)
    # A field 1.01 lacks (gone101) keeps bc20/bcc's #define and 2.0's value: leaving it
    # undefined stops CPPCTOR.C, which uses TAG_DDVT_COUNT, from compiling and loses its
    # 11 functions in the sweep (docs/TOOLCHAIN.md). A source must not use it.
    for n, d in NEW101.items():
        if re.search(rf'^#define[ \t]+{n}\b', data, re.M): continue
        at = data.rindex('#endif') if d['before'] is None else \
            re.search(rf'^#define[ \t]+{d["before"]}\b.*$', data, re.M).start()
        head = d['head'].replace('\n', nl) + nl if d.get('head') else ''
        data = (data[:at] + head + f'#define {n:28} 0x{want[n]:02X}   /* {d["comment"]} */' + nl
                + data[at:])
        changed.append(n)
    note = ('   Turbo C++ 1.01: TCC.EXE was built with -a, and the offsets of the records whose\n'
            '   layout word alignment changes are 1.01\'s, written by tools/fields101.py --write\n'
            '   (src/include/README.md); the comments describe 2.0\'s layouts and record sizes;\n'
            '   the NAME_RECSIZE names are 1.01\'s record sizes.\n'
            '   The C++ type record\'s head is 1.01\'s own: 0 debug id (of every kind), 2 kind, 4\n'
            '   attribute byte, 6 member class, 8 target. 1.01 has no tag body pool: the body of\n'
            '   a struct, union or enum is in its type record, which TYPE_TAG_BODY (0x0C) names\n'
            '   (itself when made), so the TAG_ names are type record offsets (8 members, 0x0A\n'
            '   size or enum base, 0x0E tag symbol, 0x10 debug class index, 0x14 bases, ...,\n'
            '   0x20 class flags, a byte) and POOL.H\'s TAG_W reads TYPE_POOL. 1.01 has no\n'
            '   DDVT count: TAG_DDVT_COUNT keeps 2.0\'s value and must not be used. The C\n'
            '   layout\'s kind byte is TYPE_C_KIND (0), not TYPE_KIND. */')
    first = data.index('*/')
    old = data.find('   Turbo C++ 1.01:')
    start = old if 0 <= old < first else len(data[:first].rstrip(' '))
    data = (data[:start] + ('' if 0 <= old < first else nl) + note.replace('\n', nl)
            + data[first + 2:])
    open(TCC_FIELDS, 'wb').write(data.encode('latin1'))
    print(f'\nwrote {TCC_FIELDS}: 1.01 offsets for {",".join(chosen) or "no record"}; '
          f'{len(changed)} values changed')


if __name__ == '__main__':
    main(sys.argv[1:])
