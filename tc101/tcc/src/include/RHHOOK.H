#ifndef HEAP_HOOK_CALLSITE_VIEW_PROPOSAL_H
#define HEAP_HOOK_CALLSITE_VIEW_PROPOSAL_H
/* The heap manager's error hook, as its callers use it: they push domain, then status, and
   do not pop them. The handler that TCC installs is a cdecl function that does not return
   (it ends the compilation), so the difference does no harm. */
typedef void (far pascal *HeapHookCallsite)(unsigned int domain,
                                         unsigned int status);
extern HeapHookCallsite HEAP_HOOK_CALLSITE;
#endif
