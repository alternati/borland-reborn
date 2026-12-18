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
   file's other functions are not translated yet. */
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
