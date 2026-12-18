/* asmcode.c: from tc101/tcc/src/inlasm/ASMCODE.C (overlay ovr139): the machine-code side of
   instruction output, used when TCC writes an object file directly.  The code generator
   (emitinsn.c) and the inline assembler describe each instruction the same way: an opcode
   number (an index into OPCODE_DESCRIPTOR_TABLE) and two operand records, FIRST_ASM_OPERAND
   (LEFT) and SECOND_ASM_OPERAND (RIGHT).  In object mode the output hook table points here and
   ENCODE_ASM_INSTRUCTION turns that description into bytes; in assembly mode the same calls
   reach asmtext.c, which prints the instruction instead.  Most functions here have such a text
   twin (EMIT_SWITCH_JUMP and EMIT_SWITCH_JUMP_ASM, OPEN_OUTPUT_FILE and CREATE_ASM_OUTPUT,
   ...).  Code bytes go to the code buffer CODE_BYTE_POOL_SEG (EMIT_CODE_BYTE/WORD), which
   grows past OUTPUT_BUFFER_LIMIT through POOL_ALLOC, and the selected segment's size grows
   with them.  Addresses not known yet become fixups (ADD_FIXUP, by kind: 1 offset of a symbol,
   3 its segment, 5 offset of a code label or switch table, 6 near call (self-relative), 7 far
   address, 10 the data group's segment, 11 a named external, 16 the location's own offset).
   Register numbers 12..15 are ES, DS, CS, SS (see SEGMENT_PREFIX_OFFSET);
   REGISTER_ENCODING_TABLE maps a register number to its 3-bit machine encoding.  x87
   instructions (descriptor flag 2) under the emulator get an FWAIT (9Bh) and named fixups to
   FIDRQQ, FIERQQ, FIARQQ/FJARQQ and similar symbols in front, so that the emulator library can
   patch them at link time.

   Carried from bc20/port/src/inlasm/asmcode.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): ADD_ASM_JUMP, ADD_FIXUP_KIND, DEFINE_ASM_LABEL, EMIT_CS_JMP_BX_DISP,
   SEGMENT_PREFIX_OFFSET (the source the same); ADD_FAR_CALL_FIXUP, ADD_FIXUP_KIND_3,
   ADD_NEAR_CALL_FIXUP, ADD_OFFSET_FIXUP, EMIT_SWITCH_JUMP, EMIT_SWITCH_TABLE_LOAD,
   OPERAND_SEGMENT_OVERRIDE (the source the same but for names and constants); EMIT_CODE_BYTE
   (1.01's source naming fields and constants that 2.0's wrote as offsets and numbers); the
   file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   OPEN_OUTPUT_FILE, REGISTER_ENCODING (the source the same); EMIT_IMMEDIATE_OPERAND,
   EMIT_LOAD_DATA_SEGMENT, EMIT_PUSH_RETURN_ADDRESS (the same but for names and constants).

   1.01: the operand records are 10 bytes, the value word at +6 and the symbol at +8 (2.0:
   +5 and +7), so OPD_OFFSET and OPD_SYMBOL read there (EMIT_IMMEDIATE_OPERAND);
   EMIT_PUSH_RETURN_ADDRESS emits OPC_PUSH_W, 93h in 1.01's numbering (2.0: 94h). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "fields.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"

/* an operand record (9 bytes at a DS offset): kind (1 register, 2 offset of a symbol, 3
   segment of a symbol, 4 immediate, 5 memory), index (segment override register), scale
   (index register), reg (register, or base register), offset (immediate or displacement),
   symbol */
#define OPD_KIND(o) W(DSPTR(o))
#define OPD_INDEX(o) SB(DSPTR((o) + 2))
#define CODE_BYTE_POOL_SEG W(CODE_BYTE_POOL_SEG_P)
#define SELECTED_SEGMENT_SIZE D(MK_FP(SEGDEF_POOL_SEG, SELECTED_SEGDEF_ENTRY + SEGDEF_SIZE))

/* object-mode hook entries passing straight on to DEFINE_LABEL and ADD_JUMP; the small
   ADD_*_FIXUP helpers after them name the fixup kinds */
void DEFINE_ASM_LABEL(u16 node)
{
    DEFINE_LABEL(node);
}

void ADD_ASM_JUMP(u16 kind, u16 node, u16 flag)
{
    ADD_JUMP(kind, node, flag);
}

void ADD_OFFSET_FIXUP(u16 node)
{
    ADD_FIXUP_KIND(1, node);
}

void ADD_FAR_CALL_FIXUP(u16 node)
{
    ADD_FIXUP_KIND(7, node);
}

void ADD_NEAR_CALL_FIXUP(u16 node)
{
    ADD_FIXUP_KIND(6, node);
}

void ADD_FIXUP_KIND_3(u16 node)
{
    ADD_FIXUP_KIND(3, node);
}

void ADD_FIXUP_KIND(i8 kind, u16 node)
{
    ADD_FIXUP((u16)(i16)kind, node);
}

/* jmp word ptr cs:[bx+table] (2Eh FFh A7h disp16) through switch table node */
void EMIT_SWITCH_JUMP(u16 node)
{
    EMIT_CODE_BYTE(0x2E);
    EMIT_CODE_BYTE(0xFF);
    EMIT_CODE_BYTE(0xA7);
    ADD_FIXUP_KIND(5, node);
    EMIT_CODE_WORD(0);
}

/* mov bx,offset table (BBh imm16) for switch table node */
void EMIT_SWITCH_TABLE_LOAD(u16 node)
{
    EMIT_CODE_BYTE(0xBB);
    ADD_FIXUP_KIND(5, node);
    EMIT_CODE_WORD(0);
}

/* jmp word ptr cs:[bx+value], with an 8-bit displacement when value is below 80h */
void EMIT_CS_JMP_BX_DISP(i16 value)
{
    EMIT_CODE_BYTE(0x2E);
    EMIT_CODE_BYTE(0xFF);
    if (value < 0x80) {
        EMIT_CODE_BYTE(0x67);
        EMIT_CODE_BYTE((u8)value);
    } else {
        EMIT_CODE_BYTE(0xA7);
        EMIT_CODE_WORD((u16)value);
    }
}

/* the segment-override register of a memory operand, or -1 */
i8 OPERAND_SEGMENT_OVERRIDE(u16 operand)
{
    if (OPD_KIND(operand) == 5)
        return OPD_INDEX(operand);
    return -1;
}

/* the offset of segment register reg in the segment-register opcode pattern: ES 0, CS 8,
   SS 16, DS 24.  Added to 26h it gives the override prefix, to 06h/07h push/pop, and as a
   ModRM reg field it selects the register in mov to or from segment registers */
i16 SEGMENT_PREFIX_OFFSET(i8 reg)
{
    switch (reg) {
    case 12:
        return 0;
    case 15:
        return 16;
    case 13:
        return 24;
    case 14:
        return 8;
    default:
        return 8;
    }
}

/* one byte to the code buffer; the selected segment's size grows by 1 */
void EMIT_CODE_BYTE(u8 value)
{
    if (OUTPUT_BUFFER_POS >= OUTPUT_BUFFER_LIMIT) {
        u16 at_offset = POOL_ALLOC(CODE_BYTE_POOL_SEG_P, 1);
        B(MK_FP(CODE_BYTE_POOL_SEG, at_offset)) = value;
    } else {
        B(MK_FP(CODE_BYTE_POOL_SEG, OUTPUT_BUFFER_POS)) = value;
        ++OUTPUT_BUFFER_POS;
    }
    ++SELECTED_SEGMENT_SIZE;
}

#define OPTION_MEMORY_MODEL B(OPTION_MEMORY_MODEL_P)
#define OPTION_TARGET_CPU B(OPTION_TARGET_CPU_P)
#define STRING_POOL_SEG W(STRING_POOL_SEG_P)
#define OPD_OFFSET(o) W(DSPTR((o) + 6))     /* 1.01: value at +6 (2.0: +5) */
#define OPD_SYMBOL(o) W(DSPTR((o) + 8))     /* 1.01: symbol at +8 (2.0: +7) */
#define RIGHT FP_OFF(SECOND_ASM_OPERAND_P)

/* installs the object-file hook table (OBJ_OUTPUT_DEFAULT_HOOKS, 96 bytes, over the live
   table at EMIT_DEPENDENCY_HOOK), creates <name>.obj (".obj" added unless CODE_OUTPUT_FLAGS
   bit 0 is set), stores the final name back in ASM_OUTPUT_PATH and writes the module header
   (THEADR, translator name) for the source file filename.  Failing to create it is fatal.
   The 80-byte path sits at bp-50h in BCC's frame */
void OPEN_OUTPUT_FILE(farptr filename)
{
    u16 mark = scratch_mark();
    farptr path = scratch_alloc(0x50);
    STRING_COPY(path, MK_FP(STRING_POOL_SEG, ASM_OUTPUT_PATH));
    memmove(at(EMIT_DEPENDENCY_HOOK_P), at(OBJ_OUTPUT_DEFAULT_HOOKS_P), 96);
    if (!(CODE_OUTPUT_FLAGS & 1))
        STRING_APPEND(path, STR_OBJ_3_P);
    if (CREATE_OUTPUT_FILE(path) == -1)
        REPORT_FATAL(MSG_UNABLE_CREATE_OUTPUT, path);
    STRING_COPY(MK_FP(STRING_POOL_SEG, ASM_OUTPUT_PATH), path);
    OBJ_WRITE_MODULE_HEADER(filename);
    scratch_release(mark);
}

/* loads the data segment's value into BP (kind 10) or AX: in the tiny model from the word
   DGROUP@ in the code segment (mov reg,cs:DGROUP@), else as an immediate fixed up to the
   data group (mov reg,seg DGROUP, fixup kind 10) */
void EMIT_LOAD_DATA_SEGMENT(u8 kind)
{
    if (OPTION_MEMORY_MODEL == 0) {
        EMIT_CODE_BYTE(0x2E);
        EMIT_CODE_BYTE(0x8B);
        EMIT_CODE_BYTE((u8)((kind == 10 ? 0x28 : 0) + 6));
        ADD_OFFSET_FIXUP((u16)CALL_FAR(DECLARE_NAMED_GLOBAL_HOOK, A16(FP_OFF(STR_DGROUP_2_P)), A16(1)));
    } else {
        EMIT_CODE_BYTE(kind == 10 ? 0xBD : 0xB8);
        ADD_FIXUP_KIND(10, 0);
    }
    EMIT_CODE_WORD(0);
}

/* pushes the address just past the following jump as a return address: on an 8086
   "mov cx,offset $+6 / push cx", else "push offset $+5" (fixup kind 16 adds the location's
   own offset) */
void EMIT_PUSH_RETURN_ADDRESS(void)
{
    if (OPTION_TARGET_CPU == 0) {
        EMIT_CODE_BYTE(0xB9);
        ADD_FIXUP_KIND(16, 0);
        EMIT_CODE_WORD(6);
        EMIT_INSN_REG(0x93, 6);     /* 1.01: OPC_PUSH_W is 93h (2.0: 94h) */
    } else {
        EMIT_CODE_BYTE(0x68);
        ADD_FIXUP_KIND(16, 0);
        EMIT_CODE_WORD(5);
    }
}

/* RIGHT as an immediate: a byte, or a word when mode is 1; a symbol's offset (fixup kind 1);
   a memory operand's address; or a symbol's segment (fixup kind 3) */
void EMIT_IMMEDIATE_OPERAND(i16 mode)
{
    switch (OPD_KIND(RIGHT)) {
    case 4:
        EMIT_CODE_BYTE((u8)OPD_OFFSET(RIGHT));
        if (mode == 1)
            EMIT_CODE_BYTE((u8)((i16)OPD_OFFSET(RIGHT) >> 8));
        break;
    case 2:
        ADD_OFFSET_FIXUP(OPD_SYMBOL(RIGHT));
        EMIT_CODE_WORD(OPD_OFFSET(RIGHT));
        break;
    case 5:
        if (OPD_SYMBOL(RIGHT))
            ADD_OFFSET_FIXUP(OPD_SYMBOL(RIGHT));
        EMIT_CODE_WORD(OPD_OFFSET(RIGHT));
        break;
    default:
        ADD_FIXUP_KIND_3(OPD_SYMBOL(RIGHT));
        EMIT_CODE_WORD(0);
        break;
    }
}


/* the machine encoding (0..7) of register number reg */
i16 REGISTER_ENCODING(i8 reg)
{
    return REGISTER_ENCODING_TABLE_AT(reg);
}
