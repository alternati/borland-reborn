/* target: ovr171_STAOV15F */
/* opts: -mm -G -O -Z -p -Y -a */
/* Role: code generation: emits the bytes of a constant initialiser (integers, float/double
   from long double, addresses through hooks); reports illegal initialisation. Entry points:
   EMIT_INITIALIZER_VALUE_FAR. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: writes the bytes of one constant initialiser value, for static data. The
   value is an already folded expression node: an integer or pointer constant (EXPR_OP 2),
   a floating constant (op 3, held as a 10-byte long double in the node from EXPR_LEFT on
   and narrowed with RTL_LDOUBLE_TO_FLOAT or RTL_LDOUBLE_TO_DOUBLE), or the address of a
   symbol (op 0x32 over a symbol node, op 1, possibly under ops 0x35, probably casts),
   which goes out through WORD_HOOK (near address) or ALT_HOOK (far address) so the output
   layer can add a fixup. Anything else is reported as MSG_ILLEGAL_INITIALIZATION. Bytes go
   either to the data byte pool (EMIT_VALUE, BYTEPOOL.C) or to the current output through
   BYTE_HOOK. Value kinds (KIND.H): 1-2 chars, 3-6 shorts and ints, 13 near pointer, 14 _seg
   pointer, 21 enum, 7-8 longs, 15-16 far and huge pointers, 9-11 float, double, long double.
   The expression pool is reset at the end (RESET_EXPR_POOL_HOOK). */
/* 1.01: carried from bc20/bcc's codegen/INITDATA.C (ovr175_STAOV15F), which the carry
   survey did not pair (TCC.EXE's ovr171 was listed as code with no BCC module). */
#include <dos.h>
#include "MSG.H"
#include "POOL.H"
#include "CODEGEN.H"
extern unsigned int EXPR_POOL_SEG;
typedef void (far pascal *EmitByte)(unsigned char);
extern EmitByte BYTE_HOOK;
extern void far pascal EMIT_VALUE(unsigned char);
extern void (far pascal *WORD_HOOK)(unsigned int,unsigned int);
extern void (far pascal *ALT_HOOK)(unsigned int,unsigned int);
extern void (far pascal *RESET_EXPR_POOL_HOOK)(void);
extern void far cdecl REPORT_FATAL(unsigned int);
extern void far cdecl REPORT_ERROR(unsigned int);
extern void far *far pascal RTL_MEMMOVE(void far *,void far *,unsigned int);
/* EMIT_INITIALIZER_VALUE_FAR: emits constant expression 'node' as initialiser bytes, low
   byte first; 'direct' non-zero sends them to the data byte pool (EMIT_VALUE), zero to
   BYTE_HOOK. Called by STMTBLK.C and CDECL.C. */
/* 1.01: public under the stub's name (TCC.EXE's stub entry 09B6:0020 is offset 0 of this
   overlay; 2.0's source has it static as EMIT_INITIALIZER_VALUE). 2.0's register copy of
   'node' is not there: TCC.EXE reads [bp+8] each time and keeps only 'value' (DI) and
   'index' (SI) in registers. */
void far pascal EMIT_INITIALIZER_VALUE_FAR(unsigned int node,unsigned int direct)
{
    register unsigned int value;
    register int index;
    EmitByte emit;
    unsigned char single[4],wide[8],extended[10];
    if(direct!=0) emit=EMIT_VALUE;
    else emit=BYTE_HOOK;
    if(EXPR_W(node,EXPR_OP)==EOP_CONST) {
        switch(EXPR_W(node,EXPR_KIND)) {
        case TK_CHAR: case TK_UCHAR:
            emit(EXPR_B(node,EXPR_VALUE));break;
        case TK_SHORT: case TK_USHORT: case TK_INT: case TK_UINT: case TK_NEAR_PTR: case TK_SEG_PTR: case TK_ENUM:
            emit(EXPR_B(node,EXPR_VALUE));
            emit(EXPR_L(node,EXPR_LEFT)>>8);break;
        case TK_LONG: case TK_ULONG: case TK_FAR_PTR: case TK_HUGE_PTR:
            emit(EXPR_B(node,EXPR_VALUE));
            emit(EXPR_L(node,EXPR_LEFT)>>8);
            emit(EXPR_L(node,EXPR_LEFT)>>16);
            emit(EXPR_L(node,EXPR_LEFT)>>24);break;
        }
    } else if(EXPR_W(node,EXPR_OP)==EOP_REAL) {
        switch(EXPR_W(node,EXPR_KIND)) {
        case TK_FLOAT:
            RTL_MEMMOVE(extended,MK_FP(EXPR_POOL_SEG,node+EXPR_LEFT),10);
            RTL_LDOUBLE_TO_FLOAT(extended,single);
            for(index=0;(int)index<4;index++) emit(single[index]);
            break;
        case TK_DOUBLE:
            RTL_MEMMOVE(extended,MK_FP(EXPR_POOL_SEG,node+EXPR_LEFT),10);
            RTL_LDOUBLE_TO_DOUBLE(extended,wide);
            for(index=0;(int)index<8;index++) emit(wide[index]);
            break;
        case TK_LDOUBLE:
            for(index=0;(int)index<10;index++) {
                emit(((unsigned char far *)MK_FP(EXPR_POOL_SEG,node+EXPR_LEFT))[index]);
            }
            break;
        }
    } else {
        value=node;
        while(EXPR_W(value,EXPR_OP)==EOP_CAST) value=EXPR_W(value,EXPR_LEFT);
        if(EXPR_W(value,EXPR_OP)!=EOP_ADDR ||
           EXPR_W(EXPR_W(value,EXPR_LEFT),EXPR_OP)!=EOP_SYMBOL)
            REPORT_ERROR(MSG_ILLEGAL_INITIALIZATION);
        else {
            value=EXPR_W(value,EXPR_LEFT);
            switch(EXPR_W(node,EXPR_KIND)) {
            /* A _seg pointer cannot be initialised with an address: fatal error (if REPORT_FATAL ever
               returned, the case would fall into the near-address hook). */
            case TK_SEG_PTR:
                REPORT_FATAL(MSG_ILLEGAL_INITIALIZATION);
            case TK_SHORT: case TK_USHORT: case TK_INT: case TK_UINT: case TK_NEAR_PTR: case TK_ENUM:
                WORD_HOOK(EXPR_W(value,EXPR_LEFT),EXPR_W(value,EXPR_RIGHT));break;
            case TK_LONG: case TK_ULONG: case TK_FAR_PTR: case TK_HUGE_PTR:
                ALT_HOOK(EXPR_W(value,EXPR_LEFT),EXPR_W(value,EXPR_RIGHT));break;
            default:
                REPORT_ERROR(MSG_ILLEGAL_INITIALIZATION);
            }
        }
    }
    RESET_EXPR_POOL_HOOK();
}
