/* asmtext.c: from tc101/tcc/src/output/ASMTEXT.C (overlay ovr176): the core of TCC's
   assembly-text output, used when COMPILER_MODE is set (-S, or -B where TASM assembles the
   result).  The back end calls everything through a table of output hooks: for assembly output
   CREATE_ASM_OUTPUT copies ASM_TEXT_DEFAULT_HOOKS (96 bytes of far function pointers) over the
   live table that starts at EMIT_DEPENDENCY_HOOK.  So most functions here have an object-file
   twin with the same job.  What is written, in file order: - CREATE_ASM_OUTPUT: creates
   <name>.asm, writes .286/.287 or .286p for the CPU and float options and the header (a dummy
   ?debug macro for assemblers other than TASM, then ?debug S "file"); EMIT_DEPENDENCY_RECORD
   adds a ?debug C E9 line (file time and name) per source file unless auto-dependencies are
   off.  - EMIT_ASM_HEADER (on first output): group directives, "assume cs:..,ds:..", and the
   d@/d@w and b@/b@w base labels of the data and BSS segments.  - per instruction:
   EMIT_ASM_INSTRUCTION writes one line from the opcode number and the two operands
   FIRST_ASM_OPERAND / SECOND_ASM_OPERAND, and adds the instruction's length (INSTRUCTION_SIZE)
   to the segment size, since the assembly path must know offsets without assembling.  -
   EMIT_ASM_TRAILER (end): the string-literal block "s@ label byte" with every literal byte as
   db lines (printable runs quoted, up to 61 characters), extrn DGROUP@ and __turboFloat when
   needed, then "end".  Segment and group names are passed to PUT_FAR_STRING as string-pool
   offsets with the address of the string-pool segment word.  Opcode numbers index
   OPCODE_DESCRIPTOR_TABLE (19-byte entries: mnemonic, length class, flags; flag 2 marks x87
   instructions).

   Carried from bc20/port/src/output/asmtext.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): ADD_JUMP_ASM, DEFINE_LABEL_ASM (the source the same); the file's other
   functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   EMIT_DB_LINE, EMIT_PUSH_RETURN_ADDRESS_ASM, EMIT_SWITCH_TABLE_LOAD_ASM, EMIT_ASM_HEADER,
   EMIT_DEBUG_B_DIRECTIVE, EMIT_DEBUG_E_DIRECTIVE, EMIT_HEX_BYTE, EMIT_THIS_ADJUST_THUNK_ASM
   (the source the same).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   INSN_OPERAND_FORMAT, OPERAND_SIZE (the same but for names and constants).

   1.01: an operand's value at +6, its symbol at +8 (2.0: +5, +7); the code-op entries are
   OPINFO_RECSIZE, 20 bytes, flags at 4 and sizes at 8 (2.0: 19, 3, 7). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"

/* assembly-output hook entries that just pass on to the common code */
void DEFINE_LABEL_ASM(u16 value)
{
    DEFINE_LABEL(value);
}

void ADD_JUMP_ASM(u16 kind, u16 node, u16 flag)
{
    ADD_JUMP(kind, node, flag);
}


#define OPTION_TARGET_CPU B(OPTION_TARGET_CPU_P)

/* "\tmov\tbx,offset @<serial>@C<value>": loads the address of a switch table */
void EMIT_SWITCH_TABLE_LOAD_ASM(u16 value)
{
    PUT_CODE_STRING(STR_MOV_BX_OFFSET_P);
    PUT_CODE_CHAR('@');
    EMIT_DECIMAL(FUNCTION_SERIAL);
    PUT_CODE_STRING(STR_C_6_P);
    EMIT_DECIMAL(value);
    PUT_CODE_STRING(STR_DB_LINE_CRLF_P);
}

/* pushes a return address that points past the next instruction: on an 8086 through CX,
   from the 186 on with push immediate */
void EMIT_PUSH_RETURN_ADDRESS_ASM(void)
{
    if (OPTION_TARGET_CPU == 0)
        PUT_CODE_STRING(STR_MOV_CX_OFFSET_7_PUSH_P);
    else
        PUT_CODE_STRING(STR_PUSH_OFFSET_6_P);
}

/* one "db value" line */
void EMIT_DB_LINE(u8 value)
{
    PUT_CODE_STRING(STR_DB_P);
    EMIT_SIGNED_DECIMAL(value);
    PUT_CODE_STRING(STR_DB_LINE_CRLF_P);
}


static void put_pool_string(u16 offset) { PUT_FAR_STRING(offset, FP_OFF(STRING_POOL_SEG_P)); }

/* value's low byte as two upper-case hex digits */
void EMIT_HEX_BYTE(u16 value)
{
    i16 digit = (value >> 4) & 0x0F;
    PUT_CODE_CHAR(digit < 10 ? digit + '0' : digit + 0x37);
    digit = value & 0x0F;
    PUT_CODE_CHAR(digit < 10 ? digit + '0' : digit + 0x37);
}

/* the STR_DEBUG_B text, probably the "?debug B" line that opens a block's debug scope */
void EMIT_DEBUG_B_DIRECTIVE(void)
{
    PUT_CODE_STRING(STR_DEBUG_B_P);
}

/* marks code node value in the fragment list, then writes STR_DEBUG_E, probably the
   matching "?debug E" line */
void EMIT_DEBUG_E_DIRECTIVE(u16 value)
{
    INSERT_NODE_MARK_FRAGMENT(value);
    PUT_CODE_STRING(STR_DEBUG_E_P);
}

/* a C++ thunk that adjusts "this" on the stack and jumps to the real function:
     mov bx,sp / add ss:[bx+<offset + 4 or 2>],<adjustment> / jmp far|near ptr <function>
   far set means a far function (the return address is 4 bytes, the jump far) */
void EMIT_THIS_ADJUST_THUNK_ASM(u16 function, u16 adjustment, u16 far_call, u16 offset)
{
    PUT_CODE_STRING(STR_MOV_BX_SP_P);
    PUT_CODE_STRING(STR_ADD_SS_BX_P);
    EMIT_DECIMAL(offset + (far_call ? 4 : 2));
    PUT_CODE_STRING(STR_RBRACKET_COMMA_P);
    EMIT_DECIMAL(adjustment);
    PUT_CODE_STRING(far_call ? STR_JMP_FAR_PTR_P : STR_JMP_NEAR_PTR_P);
    CALL_FAR(NAME_HOOK, A16(function));
    PUT_CODE_STRING(STR_DB_LINE_CRLF_P);
}

/* the group name of segment record node, or its own name */
static u16 group_or_segment_name(u16 node)
{
    return SEGDEF_W(node, SEGDEF_GROUP) != 0 ? SEGDEF_W(SEGDEF_W(node, SEGDEF_GROUP), SEGGRP_NAME)
                                             : SEGDEF_W(node, SEGDEF_NAME);
}

/* the first part of the file body (ASM_OUTPUT_FLAGS bit 0 marks it done): opens and closes
   the code segment once, writes the groups (clearing each group record's own group word
   first), the assume line, and the d@/b@ labels at the start of the data and BSS segments;
   resets LINE_MARK_LAST_FILE */
void EMIT_ASM_HEADER(void)
{
    ASM_OUTPUT_FLAGS |= 1;
    EMIT_PROC_BEGIN(W(CODE_SEGMENT_ID_P));
    EMIT_PROC_BEGIN(0);
    for (u16 item = GROUP_LIST_HEAD; item != 0; item = SEGDEF_W(item, SEGDEF_NEXT)) {
        SEGDEF_W(item, SEGDEF_GROUP) = 0;
        EMIT_GROUP_DEFINITION(item);
    }
    PUT_CODE_STRING(STR_ASSUME_CS_2_P);
    put_pool_string(group_or_segment_name(FIND_SEGMENT(W(CODE_SEGMENT_ID_P))));
    PUT_CODE_STRING(STR_DS_P);
    put_pool_string(group_or_segment_name(FIND_SEGMENT(DATA_SEGMENT_ID)));
    PUT_CODE_STRING(STR_DB_LINE_CRLF_P);
    EMIT_PROC_BEGIN(DATA_SEGMENT_ID);
    PUT_CODE_STRING(STR_D_LABEL_BYTE_D_W_LABEL_WORD_P);
    EMIT_PROC_BEGIN(BSS_SEGMENT_ID);
    PUT_CODE_STRING(STR_B_LABEL_BYTE_B_W_LABEL_WORD_P);
    LINE_MARK_LAST_FILE = 0;
}

/* the operand type (a type kind, used for "byte ptr" and register width) of instruction
   index, from byte 8 of its descriptor through ASM_OPERAND_FORMAT_MAP */
i16 INSN_OPERAND_FORMAT(i16 index)
{
    return ASM_OPERAND_FORMAT_MAP_AT(OPCODE_DESC_BYTE8_AT(index * OPINFO_RECSIZE));
}

/* an assembler operand (FIRST_ASM_OPERAND, SECOND_ASM_OPERAND: 9 bytes at a DS offset):
   kind, index (segment register), scale (second address register), reg (register or
   base), offset, symbol */
#define OPD_KIND(o) W(DSPTR(o))

#define OPD_INDEX(o) SB(DSPTR((o) + 2))

#define OPD_SCALE(o) SB(DSPTR((o) + 3))

#define OPD_REG(o) SB(DSPTR((o) + 4))

#define OPD_OFFSET(o) W(DSPTR((o) + 6))     /* 1.01: value at +6 (2.0: +5) */

#define OPD_SYMBOL(o) W(DSPTR((o) + 8))     /* 1.01: symbol at +8 (2.0: +7) */

/* an instruction descriptor (OPCODE_DESCRIPTOR_TABLE, 19 bytes): 0 the mnemonic (near), 2
   the length class, 3 the flags, 7 and on the tail */
#define DESC(op) fp_add(OPCODE_DESCRIPTOR_TABLE_P, (op) * OPINFO_RECSIZE)   /* 1.01: 20 (2.0: 19) */

#define DESC_FLAGS(op) D(fp_add(DESC(op), OPINFO_FLAGS))

#define DESC_TAIL(op, i) B(fp_add(DESC(op), OPINFO_SIZE + (i)))

/* the bytes an operand adds to instruction type: an immediate (kind 4) 1 or 2 bytes (1
   when the instruction takes a byte, or a sign-extended byte fits); kinds 2 and 3 (offset
   or segment of a symbol) 2; a memory operand (kind 5) its displacement, 0, 1 or 2 bytes,
   plus 1 for a segment override (index set).  Registers (kind 1) add nothing */
i16 OPERAND_SIZE(u16 operand, u16 type)
{
    switch (OPD_KIND(operand)) {
    case 4:
        if (DESC_TAIL(type, 0) == 0)
            return 1;
        if ((DESC_FLAGS(type) & 0x8000) == 0)
            return 2;
        if ((i16)OPD_OFFSET(operand) > 127 || (i16)OPD_OFFSET(operand) < -128)
            return 2;
        return 1;
    case 2:
    case 3:
        return 2;
    case 5: {
        i16 length = 0;
        if (OPD_INDEX(operand) != -1)
            length++;
        if (OPD_SYMBOL(operand) != 0)
            length += 2;
        else if (OPD_REG(operand) == -1 && OPD_SCALE(operand) == -1)
            length += 2;
        else if ((i16)OPD_OFFSET(operand) < -128 || (i16)OPD_OFFSET(operand) > 127)
            length += 2;
        else if (OPD_OFFSET(operand) != 0)
            length++;
        return length;
    }
    default:
        return 0;
    }
}
