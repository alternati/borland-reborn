#ifndef RHALLOC_H
#define RHALLOC_H
#include "RHHEAP.H"
/* One hook of the heap control block, used in two ways: in the banks that allocate it
   returns a node; bank 5's is only told of the request. */
typedef HeapNode near * (near pascal *HeapAllocateRequest)(unsigned int request);
typedef void (near pascal *HeapNotifyRequest)(unsigned int request);
union HeapRequestSlot {
    HeapAllocateRequest allocate;
    HeapNotifyRequest notify;
};
struct HeapRequestBankView {
    unsigned char preceding_observed_control[0x26];
    union HeapRequestSlot request26;
};
#define HEAP_REQUEST_BANK ((struct HeapRequestBankView near *)&ACTIVE_HEAP)
#endif
