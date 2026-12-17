#ifndef MANGLE_H
#define MANGLE_H
#include "RTL.H"
#include "DATA.H"
#include "OVL.H"
/* A counted text: 516 bytes, at most 511 of them characters. */
struct C14Buffer { unsigned int length; char text[514]; };
union C14NameRef {
    char far *raw;
    struct { unsigned int offset; unsigned int near *segment; } parts;
};
/* 2.0's view of C14ARGUMENTS's seen[], where slot 36 is the local search; no 1.01 source
   uses it. */
union C14Arguments {
    struct { unsigned int seen[36]; int search; } fields;
    unsigned int slots[37];
};
extern unsigned int NAME_POOL_SEG;
extern struct C14Buffer C14_NAME_BUFFER; /* the mangled name */
extern char far * near C14_TYPE_ENCODINGS[]; /* DS:0D7A */
extern char far *C14_ARGUMENT_CODES; /* DS:0DD2 */
static void near pascal C14ARGUMENTS(unsigned int,unsigned char,unsigned char,
    struct C14Buffer far *);
void far pascal APPEND_DECIMAL(unsigned long,struct C14Buffer far *);
void far pascal MANGLE_PLAIN_NAME(unsigned int,unsigned int,struct C14Buffer far *);
void far pascal MANGLE_FUNCTION_PREFIX(unsigned int,unsigned int,struct C14Buffer far *);

#endif
