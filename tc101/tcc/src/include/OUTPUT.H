/* OUTPUT.H: the output layer's functions and data that more than their own file uses:
   object file, assembler text, debug records, inline assembler. */
#ifndef OUTPUT_H
#define OUTPUT_H

/* ASMCODE.C: code-byte emitter and inline-asm instruction encoder */
void far pascal EMIT_CODE_BYTE(unsigned char value);
void far pascal OPEN_OUTPUT_FILE(char far *filename);

/* ASMDATA.C: assembly text output (-S) */
unsigned int far pascal EMIT_PROC_BEGIN(unsigned int value);

/* ASMTEXT.C: assembly text output (-S): instruction and operand text */
void far pascal EMIT_GROUP_PREFIX(unsigned int value);

/* DEBUGREC.C: debug information records */
void far pascal BCC_SYMBOL_SWEEP(void);

/* OBJPUBS.C: object output: EXTDEF and PUBDEF records with mangled names, and function
   debug records */
void far pascal OBJ_PUT_SYMBOL_NAME(unsigned int type,int flag);

/* OBJSEGS.C: object output: segment, group and data-buffer manager */
void far pascal ADD_RELOCATION(unsigned int kind, unsigned int value);
void far pascal EMIT_DATA_BYTE(unsigned char value);
void far pascal EMIT_WORD_RELOC(unsigned int mode, unsigned int value);
void far pascal EMIT_DWORD_RELOC(unsigned int mode, unsigned int value);

/* OMFWRITE.C: OMF object-file writer (OBJ_*) */
void far pascal OBJ_WRITE_FILE_ENTRY(unsigned int node);
void far pascal OBJ_WRITE_MODULE_HEADER(char far *text);

#endif
