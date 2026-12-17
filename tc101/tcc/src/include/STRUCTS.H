#ifndef STRUCTS_H
#define STRUCTS_H
/* Records that several modules use, one definition each. The layouts are 1.01's, compiled
   with -a (every field wider than a byte at an even offset); 2.0 packs them. This header holds
   types and the one table whose users all agree on its type; variables are in DATA.H, or in the
   module where a module needs its own view of one. */

/* A memory pool, the four words POOLS.C works on: its segment, its capacity in bytes
   (step), the bytes in use (unit) and the head of its list of freed items (used). The names
   step, unit and used mislead. The pool globals (TYPE_POOL, EXPR_POOL_SEG, ...) are its
   first word. */
struct Pool { unsigned int segment,step,unit,used; };
/* The whole descriptor of a pool whose global is declared as its segment word. */
#define POOL_DESC(name) (*(struct Pool near *)&(name))
/* Sets up the pool of a struct Pool variable (INIT_CODEGEN_POOLS, INIT_BACKEND). The first
   'amount' bytes count as used, so that no item gets offset 0. */
#define INIT_POOL(pool,amount) { \
    (pool).unit=(pool).step=(amount); \
    (pool).used=0; \
    POOL_INIT(&(pool).segment,(amount)); \
}

/* Entry of OPCODE_DESCRIPTOR_TABLE, one per code op and instruction: 20 bytes (2.0: 19).
   bytes8[0] is the operand size (1 byte, 2 word), bytes8[2] and [3] the operand forms, bytes8[5]
   the registers changed, an index into REGISTER_MASK_TABLE. The words at the end are opcode
   bytes or ModRM /digit values; for an op done by a run-time helper, prefix is the helper's index. */
struct Descriptor {
    char near *name;
    unsigned char pad;
    long flags;
    unsigned char bytes8[6];
    unsigned int prefix,opcode,mode;
};
extern struct Descriptor OPCODE_DESCRIPTOR_TABLE[];

/* An instruction's operand (FIRST_ASM_OPERAND, SECOND_ASM_OPERAND): 10 bytes (2.0: 9). The
   registers are -1 for none; DATA.H's FIRST_OPERAND_ and SECOND_OPERAND_ macros name the same
   fields. */
struct Operand { unsigned int kind; signed char seg_reg,index_reg,reg; int value; unsigned int symbol; };

/* The three modifier bytes of a declaration (signed: the code widens them with CBW). */
struct C16Spec { signed char first,second,third; };

/* Smallest and largest value of a type (TYPE_RANGE_TABLE). */
struct Range { long minimum,maximum; };

/* The current token as it is saved and restored. */
struct C24Token {
    unsigned int kind;
    unsigned char flags;
    unsigned int location[3];
    unsigned int name;
    unsigned char payload[8];
};

/* Source position of an expression. */
struct C21Location { unsigned int first,second,third; };
/* The source location of expression node n (C++ layout), as one value. */
#define EXPR_LOCATION(n) (*(struct C21Location far *)MK_FP(EXPR_POOL_SEG,(n)+EXPR_SRC_FILE))

struct ParameterItem { unsigned int next,type,offset; unsigned char scope,qualifier,used; };

/* Expression records copied whole: the C front end's, 20 bytes, and the C++ one's, 26. */
struct Node20 { unsigned char bytes[20]; };
struct C023Node { unsigned int words[13]; };

/* The two blocks of back end hooks. */
struct HookTable { unsigned char bytes[96]; };
struct C31Dispatch { unsigned char representation[196]; };

/* The compiler's tables of names. */
struct C31Keyword { unsigned int token; char near *text; };
struct C31KeywordGroup { struct C31Keyword far *entries; int count; };
struct C9TokenName { unsigned int name,token; };
struct C9Token {
    char near *name;
    unsigned int flags;
    signed char type;
    unsigned char reserved[2];
};
struct C9Intrinsic {
    char near *name;
    signed char result;
    unsigned char reserved3;
    signed char count;
    unsigned char reserved5;
    signed char parameters[4];
};
#endif
