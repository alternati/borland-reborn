#ifndef RH_OUTPUT_NODE_VIEW_H
#define RH_OUTPUT_NODE_VIEW_H
#include "RHHEAP.H"
/* A heap node that has at +0Eh a far pointer to the caller's handle word. */
struct HeapOutputNodeView {
    unsigned char preceding_observed_fields[0x0e];
    unsigned int far *output;
};
/* The program's error status word. */
extern unsigned int HEAP_STATUS;
#endif
