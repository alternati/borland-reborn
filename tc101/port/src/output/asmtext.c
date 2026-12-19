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
   OPINFO_RECSIZE, 20 bytes, flags at 4 and sizes at 8 (2.0: 19, 3, 7).

   Stage 10c part 4 carries EMIT_CS_JMP_BX_DISP_ASM, EMIT_SWITCH_JUMP_ASM,
   EMIT_GROUP_DEFINITION, EMIT_GROUP_PREFIX, EMIT_DEPENDENCY_RECORD,
   EMIT_LOAD_DATA_SEGMENT_ASM, EMIT_ASM_TRAILER, INSTRUCTION_SIZE and CREATE_ASM_OUTPUT.
   1.01: CREATE_ASM_OUTPUT allocates no pool copy of the path, and copies the path back to
   ASM_OUTPUT_PATH after CREATE_OUTPUT_FILE; INSTRUCTION_SIZE reads the descriptor's length
   class at byte 2 (the -a pad of struct Descriptor).

   Stage 10c part 9 writes EMIT_ASM_INSTRUCTION and EMIT_ASM_OPERAND from 1.01's source
   (carry.tsv: similar), with CODEOP.H's and BACKEND.H's names for the code ops and operand
   kinds (1.01's code ops from 7Dh up are one lower than 2.0's). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"
#include "kind.h"
#include "codeop.h"
#include "backend.h"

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
#define SEGMENT_LIST_HEAD W(SEGMENT_LIST_HEAD_P)

static int printable(i8 c) { return c >= 0x20 && c <= 0x7E && c != '\''; }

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
#define DESC_LENGTH(op) SB(fp_add(DESC(op), 2))    /* struct Descriptor's pad byte: the length class */
#define FIRST FP_OFF(FIRST_ASM_OPERAND_P)
#define SECOND FP_OFF(SECOND_ASM_OPERAND_P)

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

/* "\tjmp\tword ptr cs:[bx+<value>]", 5 bytes */
void EMIT_CS_JMP_BX_DISP_ASM(u16 value)
{
    PUT_CODE_STRING(STR_JMP_WORD_PTR_CS_BX_P);
    EMIT_DECIMAL(value);
    PUT_CODE_STRING(fp_add(STR_BX_P, 3));
    SEGDEF_L(SELECTED_SEGDEF_ENTRY, SEGDEF_SIZE) += 5;
}

/* switch dispatch through a jump table: "\tjmp\tword ptr cs:@<serial>@C<value>[bx]"; the
   segment size grows by 5 (the instruction's length) */
void EMIT_SWITCH_JUMP_ASM(u16 value)
{
    PUT_CODE_STRING(STR_JMP_WORD_PTR_CS_P);
    EMIT_DECIMAL(FUNCTION_SERIAL);
    PUT_CODE_STRING(STR_C_6_P);
    EMIT_DECIMAL(value);
    PUT_CODE_STRING(STR_BX_P);
    SEGDEF_L(SELECTED_SEGDEF_ENTRY, SEGDEF_SIZE) += 5;
}

/* "NAME\tgroup\tseg1,seg2,..." for group record value, listing every segment whose
   SEGDEF_GROUP is that group (a group record's name is at offset 4) */
void EMIT_GROUP_DEFINITION(u16 value)
{
    u16 emitted = 0;
    put_pool_string(SEGDEF_W(value, SEGGRP_NAME));
    PUT_CODE_STRING(STR_GROUP_P);
    for (u16 node = SEGMENT_LIST_HEAD; node != 0; node = SEGDEF_W(node, SEGDEF_NEXT))
        if (SEGDEF_W(node, SEGDEF_GROUP) == value) {
            if (emitted != 0)
                PUT_CODE_CHAR(',');
            put_pool_string(SEGDEF_W(node, SEGDEF_NAME));
            emitted = 1;
        }
    PUT_CODE_STRING(STR_DB_LINE_CRLF_P);
}

/* "GROUP:" before a reference to symbol value when its segment belongs to a group */
void EMIT_GROUP_PREFIX(u16 value)
{
    if (!value)
        return;
    u16 entry = FIND_SEGMENT((u16)CALL_FAR(GET_SYMBOL_SEGMENT_HOOK, A16(value)));
    if (entry && SEGDEF_W(entry, SEGDEF_GROUP)) {
        put_pool_string(SEGDEF_W(SEGDEF_W(entry, SEGDEF_GROUP), SEGGRP_NAME));
        PUT_CODE_CHAR(':');
    }
}

/* "\t?debug\tC E9" + the file time of source file text (4 bytes) + name length + the name,
   in hex, continued every 21 bytes; the same bytes a COMENT class E9h dependency record
   holds in an object file.  Not written with OPTION_NO_AUTODEPEND.  DEBUG_STATE is -1
   while writing */
void EMIT_DEPENDENCY_RECORD(farptr text)
{
    if (OPTION_NO_AUTODEPEND != 0)
        return;
    u16 length = STRING_LENGTH(text);
    u16 saved = W(DEBUG_STATE_P);
    W(DEBUG_STATE_P) = 0xFFFF;
    PUT_CODE_STRING(STR_DEBUG_C_3_P);
    EMIT_HEX_BYTE(0xE9);
    u32 stamp = (u32)FILE_TIME(text);
    EMIT_HEX_BYTE((u16)(i16)(i8)stamp);
    EMIT_HEX_BYTE((u16)(i16)(i8)(stamp >> 8));
    EMIT_HEX_BYTE((u16)(i16)(i8)(stamp >> 16));
    EMIT_HEX_BYTE((u16)(i16)(i8)(stamp >> 24));
    EMIT_HEX_BYTE(length);
    for (farptr cursor = text;;) {
        i16 count = 0;
        do {
            EMIT_HEX_BYTE((u16)(i16)SB(cursor));
            cursor = fp_add(cursor, 1);
            if (SB(cursor) == 0)
                goto done;
            count++;
        } while (count <= 20);
        PUT_CODE_STRING(STR_DEBUG_C_4_P);
    }
done:
    PUT_CODE_STRING(STR_DB_LINE_CRLF_P);
    W(DEBUG_STATE_P) = saved;
}

/* loads DS's value into register value: tiny model "mov reg,cs:DGROUP@" (and notes that
   DGROUP@ must be declared extrn), else "mov reg,<data group or segment>" */
void EMIT_LOAD_DATA_SEGMENT_ASM(u8 value)
{
    PUT_CODE_STRING(STR_MOV_P);
    PUT_CODE_STRING(REGISTER_NAME((i8)value, 6));
    if (B(OPTION_MEMORY_MODEL_P) == 0) {
        PUT_CODE_STRING(STR_CS_DGROUP_P);
        ASM_OUTPUT_FLAGS |= 2;
        return;
    }
    PUT_CODE_STRING(fp_add(STR_RBRACKET_COMMA_P, 1));
    put_pool_string(group_or_segment_name(FIND_SEGMENT(DATA_SEGMENT_ID)));
    PUT_CODE_STRING(STR_DB_LINE_CRLF_P);
}

/* the end of the file: "?debug C E9" (end of dependency list), groups that belong to
   another group, the literal block (DATA_BYTE_POOL_SEG, DATA_BYTE_POOL_LENGTH bytes) under
   "s@ label byte", "extrn DGROUP@:word" if a DS load needed it (ASM_OUTPUT_FLAGS bit 1),
   "extrn __turboFloat:word" if floating point was used, ASM_TRAILER_HOOK, and "\tend"
   followed by ^Z.  A printable byte starts a quoted run; it ends at a non-printable byte, a
   quote, the end, or after 60 more characters.  Other bytes are written as signed decimal
   numbers */
void EMIT_ASM_TRAILER(void)
{
    PUT_CODE_STRING(STR_DEBUG_C_E9_P);
    for (u16 current = GROUP_LIST_HEAD; current; current = SEGDEF_W(current, SEGDEF_NEXT))
        if (SEGDEF_W(current, SEGDEF_GROUP))
            EMIT_GROUP_DEFINITION(current);
    EMIT_PROC_BEGIN(DATA_SEGMENT_ID);
    PUT_CODE_STRING(STR_S_LABEL_BYTE_P);
    u16 pool = W(DATA_BYTE_POOL_SEG_P);
#define C(n) SB(MK_FP(pool, offset + (n)))
    for (u16 offset = 0, index = 0; index < DATA_BYTE_POOL_LENGTH; ++offset, ++index) {
        PUT_CODE_STRING(STR_DB_P);
        if (printable(C(0))) {
            PUT_CODE_CHAR('\'');
            PUT_CODE_CHAR(C(0));
            for (i16 count = 0; count < 60; ++count) {
                if (index + 1 == DATA_BYTE_POOL_LENGTH || !printable(C(1)))
                    break;
                ++offset;
                ++index;
                PUT_CODE_CHAR(C(0));
            }
            PUT_CODE_CHAR('\'');
        } else
            EMIT_SIGNED_DECIMAL(C(0));
        PUT_CODE_STRING(STR_DB_LINE_CRLF_P);
    }
#undef C
    EMIT_PROC_BEGIN(W(CODE_SEGMENT_ID_P));
    if (ASM_OUTPUT_FLAGS & 2)
        PUT_CODE_STRING(STR_EXTRN_DGROUP_WORD_P);
    EMIT_PROC_BEGIN(0);
    if (CODE_OUTPUT_FLAGS & 2)
        PUT_CODE_STRING(STR_EXTRN_TURBOFLOAT_WORD_P);
    CALL_FAR0(ASM_TRAILER_HOOK);
    PUT_CODE_STRING(STR_END_CRLF_EOF_P);
}

/* the length in bytes of instruction kind with the current operands: the descriptor's
   base length plus the operand bytes.  Length class -1: 1 extra byte for a register
   operand, else 2 (ModRM form); -2: 2 or 3 bytes for the short accumulator-immediate form,
   else operands + 2.  Opcode 57h under the float emulator (OPTION_FLOAT_MODE 1) gets one
   byte more */
i16 INSTRUCTION_SIZE(u16 kind)
{
    u16 count = OPERAND_SIZE(FIRST, kind) + OPERAND_SIZE(SECOND, kind);
    if (kind == 0x57 && OPTION_FLOAT_MODE == 1)
        count++;
    i16 length = DESC_LENGTH(kind);
    if (length == -1)
        return OPD_KIND(FIRST) == 1 ? count + 1 : count + 2;
    if (length == -2) {
        if (OPD_KIND(SECOND) == 4 && OPD_KIND(FIRST) == 1 && OPD_REG(FIRST) == 0)
            return DESC_TAIL(kind, 0) == 2 ? 3 : 2;
        return count + 2;
    }
    return count + length;
}

#define FORMAT(n) EMIT_ASM_OPERAND(FIRST, (n))
#define DESC_NAME(op) DSPTR(W(DESC(op)))   /* the mnemonic, a near pointer */

/* writes one instruction line "\tmnemonic\toperands" for opcode, and adds its length to the
   selected segment's size.  Before the normal form: OPC_CALL_FAR to a function in the same
   code segment becomes "push cs / call" (always in the tiny model); OPC_RETF in a near
   function is written "db 0cbh"; the REP ops are prefixes written with a space and no line
   end; x87 forms (OPDF_FPU) are "fcompp" or "namep st(n),st(0)".  Operands follow, by
   opcode.  Stage 10c part 9, from 1.01's source: 1.01's code-op numbers (CODEOP.H), the
   20-byte descriptor (flags at 4, its byte 8 tail), "),st(0)" with ")" at +6 (2.0 +8) */
void EMIT_ASM_INSTRUCTION(i16 opcode)
{
    SEGDEF_L(SELECTED_SEGDEF_ENTRY, SEGDEF_SIZE) += INSTRUCTION_SIZE((u16)opcode);
    PUT_CODE_CHAR(9);
    if (opcode == OPC_CALL_FAR) {
        u16 symbol = OPD_SYMBOL(FIRST);
        if (B(OPTION_MEMORY_MODEL_P)) {
            if (symbol == 0)
                goto normal;
            if ((u16)CALL_FAR(GET_SYMBOL_KIND_HOOK, A16(symbol)) == 2)   /* SC_EXTERN */
                goto normal;
            if ((u16)CALL_FAR(GET_SYMBOL_SEGMENT_HOOK, A16(symbol)) != FUNCTION_CODE_SEGMENT)
                goto normal;
        }
        PUT_CODE_STRING(STR_PUSH_CS_CALL_P);
        FORMAT(0x12);
        goto newline;
    }
    if (opcode == OPC_RETF && !(CODEGEN_FUNCTION_FLAGS & 1)) {   /* FF_FAR */
        PUT_CODE_STRING(STR_DB_0CBH_P);
        return;
    }
    if (opcode >= OPC_REP && opcode <= OPC_REPNZ) {
        PUT_CODE_STRING(DESC_NAME(opcode));
        PUT_CODE_CHAR(' ');
        return;
    }
    if (DESC_FLAGS(opcode) & OPDF_FPU) {
        if (opcode >= OPC_FCOMP_FLT && opcode <= OPC_FCOMP_LDBL && OPD_KIND(FIRST) == OPK_NONE) {
            PUT_CODE_STRING(STR_FCOMPP_P);
            return;
        }
        if (OPD_KIND(SECOND) == OPK_REGISTER) {
            PUT_CODE_STRING(DESC_NAME(opcode));
            PUT_CODE_STRING(STR_P_ST_P);
            EMIT_DECIMAL((u16)(i16)OPD_REG(FIRST));
            PUT_CODE_STRING(STR_ST_0_P);
            return;
        }
    }
normal:
    PUT_CODE_STRING(DESC_NAME(opcode));
    PUT_CODE_CHAR(9);
    switch (opcode) {
    case OPC_RETF:
    case OPC_RET:
        if (OPD_KIND(SECOND)) {
            EMIT_DECIMAL(OPD_OFFSET(SECOND));
            goto newline;
        }
        break;
    case OPC_DW_ADDR:
    case OPC_DD:
    case OPC_DW_SEG:
    case OPC_DW_OFF:
        if (OPD_KIND(FIRST) != OPK_IMMEDIATE)
            EMIT_GROUP_PREFIX(OPD_SYMBOL(FIRST));
        FORMAT(0);
        break;
    case OPC_FLD_ST:
    case OPC_FFREE:
        PUT_CODE_STRING(fp_add(STR_P_ST_P, 2));
        EMIT_DECIMAL((u16)(i16)OPD_REG(FIRST));
        PUT_CODE_STRING(fp_add(STR_ST_0_P, 6));
        return;
    case OPC_FDIVR_LDBL: case OPC_FCOMP_FLT: case OPC_FCOMP_DBL: case OPC_FCOMP_LDBL:
    case OPC_FADD_FLT: case OPC_FADD_DBL: case OPC_FADD_LDBL:
    case OPC_FSUB_FLT: case OPC_FSUB_DBL: case OPC_FSUB_LDBL:
    case OPC_FSUBR_FLT: case OPC_FSUBR_DBL: case OPC_FSUBR_LDBL:
    case OPC_FMUL_FLT: case OPC_FMUL_DBL: case OPC_FMUL_LDBL:
    case OPC_FDIV_FLT: case OPC_FDIV_DBL: case OPC_FDIV_LDBL: case OPC_FDIVR_FLT: case OPC_FDIVR_DBL:
        if (OPD_KIND(FIRST) != OPK_REGISTER)
            goto fallback;
        PUT_CODE_STRING(STR_ST_0_ST_P);
        EMIT_DECIMAL((u16)(i16)OPD_REG(FIRST));
        PUT_CODE_STRING(fp_add(STR_ST_0_P, 6));
        return;
    case OPC_ENTER:
        EMIT_DECIMAL(OPD_OFFSET(SECOND));
        PUT_CODE_STRING(STR_0_P);
        return;
    case OPC_INT:
        EMIT_DECIMAL(OPD_OFFSET(FIRST));
        break;
    case OPC_IMUL_W:
        if (OPD_KIND(FIRST) == OPK_IMMEDIATE)
            PUT_CODE_STRING(STR_AX_AX_P);
        /* fall through */
    case OPC_IMUL_B: case OPC_IDIV_B: case OPC_IDIV_W:
    case OPC_DIV_W: case OPC_DIV_REM_W: case OPC_IDIV_REM_B: case OPC_IDIV_REM_W:
        EMIT_ASM_OPERAND(SECOND, INSN_OPERAND_FORMAT(opcode));
        break;
    case OPC_CALL_IND_FAR:
        FORMAT(7);
        break;
    case OPC_CALL_FAR:
        FORMAT(0x15);
        break;
    case OPC_CALL_NEAR:
        FORMAT(0x12);
        break;
    default:
    fallback: {
        i16 format = opcode == OPC_FILD_DW ? 7 : INSN_OPERAND_FORMAT(opcode);
        if (DESC_TAIL(opcode, 2) == 1)
            FORMAT(1);
        else
            FORMAT(format);
        if (OPD_KIND(SECOND)) {
            PUT_CODE_CHAR(',');
            if (DESC_TAIL(opcode, 3) == 7 || DESC_TAIL(opcode, 3) == 1)
                format = 1;
            EMIT_ASM_OPERAND(SECOND, format);
        }
        break;
    }
    }
newline:
    PUT_CODE_STRING(STR_DB_LINE_CRLF_P);
}
#undef FORMAT

/* writes one operand (FIRST or SECOND): a register (or "st(n)" for a floating type); an
   immediate (its low byte for a byte type); "offset [group:]name[+n]"; the segment of a
   symbol (its group's or segment's name for static data, else "seg [group:]name"); memory,
   with "byte/word/dword/qword/tbyte/far/near ptr" when type is given, a segment override or
   group prefix, then the name, [base+index+disp], or "ds:[n]" for an absolute address.
   Stage 10c part 9, from 1.01's source: no test for segment -1, the segment hook called
   twice; "seg" names written with their group prefix */
void EMIT_ASM_OPERAND(u16 operand, i16 type)
{
    i16 printed = 0;
    switch (OPD_KIND(operand)) {
    case OPK_REGISTER:
        if (EXPR_FLAGS_AT(type) & KF_FLOATING) {
            PUT_CODE_STRING(fp_add(STR_P_ST_P, 2));
            EMIT_DECIMAL((u16)(i16)OPD_REG(operand));
            PUT_CODE_STRING(STR_RPAREN_P);
        } else
            PUT_CODE_STRING(REGISTER_NAME(OPD_REG(operand), type <= 2 ? 2 : 6));
        break;
    case OPK_IMMEDIATE:
        if (type > 2)
            EMIT_DECIMAL(OPD_OFFSET(operand));
        else
            EMIT_DECIMAL(OPD_OFFSET(operand) & 255);
        break;
    case OPK_OFFSET:
        PUT_CODE_STRING(fp_add(STR_MOV_BX_OFFSET_P, 8));
        EMIT_GROUP_PREFIX(OPD_SYMBOL(operand));
        if (OPD_SYMBOL(operand) != 0) {
            CALL_FAR(NAME_HOOK, A16(OPD_SYMBOL(operand)));
            printed = 1;
        }
        if (OPD_OFFSET(operand) != 0) {
            if (printed)
                PUT_CODE_CHAR('+');
            EMIT_DECIMAL(OPD_OFFSET(operand));
        }
        break;
    case OPK_SEGMENT: {
        u16 symbol = OPD_SYMBOL(operand);
        if ((u16)CALL_FAR(GET_SYMBOL_KIND_HOOK, A16(symbol)) == 3 &&            /* SC_STATIC */
            (u8)CALL_FAR(SYMBOL_ELEMENT_KIND_HOOK, A16(symbol)) != 0x12) {      /* TK_FUNCTION */
            u16 node;
            if ((u16)CALL_FAR(GET_SYMBOL_SEGMENT_HOOK, A16(symbol)) == 0)
                node = FIND_SEGMENT(DATA_SEGMENT_ID);
            else
                node = FIND_SEGMENT((u16)CALL_FAR(GET_SYMBOL_SEGMENT_HOOK, A16(symbol)));
            put_pool_string(group_or_segment_name(node));
            return;
        }
        PUT_CODE_STRING(STR_SEG_P);
        EMIT_GROUP_PREFIX(symbol);
        if (symbol != 0)
            CALL_FAR(NAME_HOOK, A16(symbol));
        break;
    }
    case OPK_MEMORY:
        if (type != 0) {
            switch (type) {
            case 1:
            case 2:
                PUT_CODE_STRING(STR_BYTE_2_P);
                break;
            case 10:
                PUT_CODE_STRING(STR_QWORD_P);
                break;
            case 9:
            case 7:
                PUT_CODE_STRING(STR_DWORD_P);
                break;
            case 11:
                PUT_CODE_STRING(STR_TBYTE_P);
                break;
            case 21:
                PUT_CODE_STRING(STR_FAR_5_P);
                break;
            case 18:
                PUT_CODE_STRING(STR_NEAR_6_P);
                break;
            default:
                PUT_CODE_STRING(fp_add(STR_QWORD_P, 1));
                break;
            }
            PUT_CODE_STRING(fp_add(STR_JMP_FAR_PTR_P, 10));
        }
        if (OPD_INDEX(operand) != -1) {
            PUT_CODE_STRING(REGISTER_NAME(OPD_INDEX(operand), 6));
            PUT_CODE_CHAR(':');
        } else
            EMIT_GROUP_PREFIX(OPD_SYMBOL(operand));
        if (OPD_SYMBOL(operand) != 0) {
            CALL_FAR(NAME_HOOK, A16(OPD_SYMBOL(operand)));
            printed = 1;
        } else if (OPD_REG(operand) == -1 && OPD_SCALE(operand) == -1) {
            if (OPD_INDEX(operand) == -1)
                PUT_CODE_STRING(fp_add(STR_DS_P, 1));
            PUT_CODE_CHAR('[');
            EMIT_DECIMAL(OPD_OFFSET(operand));
            PUT_CODE_CHAR(']');
            break;
        }
        if (OPD_REG(operand) != -1 || OPD_SCALE(operand) != -1) {
            PUT_CODE_CHAR('[');
            printed = 0;
            if (OPD_REG(operand) != -1) {
                PUT_CODE_STRING(REGISTER_NAME(OPD_REG(operand), 6));
                printed = 1;
            }
            if (OPD_SCALE(operand) != -1) {
                if (printed)
                    PUT_CODE_CHAR('+');
                PUT_CODE_STRING(REGISTER_NAME(OPD_SCALE(operand), 6));
                printed = 1;
            }
            if (OPD_OFFSET(operand) != 0) {
                if (printed && (i16)OPD_OFFSET(operand) > 0)
                    PUT_CODE_CHAR('+');
                EMIT_SIGNED_DECIMAL((i16)OPD_OFFSET(operand));
            }
            PUT_CODE_CHAR(']');
        } else if (OPD_OFFSET(operand) != 0) {
            if (printed)
                PUT_CODE_CHAR('+');
            EMIT_DECIMAL(OPD_OFFSET(operand));
        }
        break;
    }
}

/* installs the assembly hook table and opens the .asm file.  ASM_OUTPUT_PATH gets ".asm"
   added unless CODE_OUTPUT_FLAGS bit 0 is set (probably when -o gave a full name).  A file
   that cannot be created is fatal.  filename is the source name written into the header.
   The 80-byte path sits at bp-50h in the frame.  1.01: the path, ".asm" added or not, is
   copied back over the pool string at ASM_OUTPUT_PATH after the file is created (2.0
   allocates a new pool string for it, before) */
void CREATE_ASM_OUTPUT(farptr filename)
{
    u16 mark = scratch_mark();
    farptr path = scratch_alloc(0x50);
    STRING_COPY(path, MK_FP(STRING_POOL_SEG, ASM_OUTPUT_PATH));
    memmove(at(EMIT_DEPENDENCY_HOOK_P), at(ASM_TEXT_DEFAULT_HOOKS_P), 96);
    if (!(CODE_OUTPUT_FLAGS & 1))
        STRING_APPEND(path, STR_ASM_2_P);
    if (CREATE_OUTPUT_FILE(path) == -1)
        REPORT_FATAL(MSG_UNABLE_CREATE_OUTPUT, path);
    STRING_COPY(MK_FP(STRING_POOL_SEG, ASM_OUTPUT_PATH), path);
    if (OPTION_TARGET_CPU == 1) {
        PUT_CODE_STRING(STR_286_P);
        if (OPTION_FLOAT_MODE == 2)
            PUT_CODE_STRING(STR_287_P);
    } else if (OPTION_TARGET_CPU == 2) {
        PUT_CODE_STRING(STR_286P_P);
        if (OPTION_FLOAT_MODE == 2)
            PUT_CODE_STRING(STR_287_P);
    }
    PUT_CODE_STRING(STR_IFNDEF_VERSION_DEBUG_MACRO_E_P);
    PUT_CODE_STRING(filename);
    PUT_CODE_STRING(STR_QUOTE_CR_NL_P);
    scratch_release(mark);
}
