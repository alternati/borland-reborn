/* target: seg002_RHCYCLE */
/* opts: -mm -G -O -Z -p -a */
/* 1.01: Turbo C++ 1.01 (TC 2.01 drops the frame of an empty function) */
/* Role: far-memory heap: a stub that only calls itself (nothing calls it). Map of all
   sources: docs/SOURCE-MAP.md. */
/* Overview: RHCYCLE only calls itself; nothing is known to call it (like the
   RH_SELF_CALL_* stubs, probably a placeholder kept from Borland's source). */
static void near pascal RHCYCLE(void)
{
    /* 1.01: an empty function (push bp; mov bp,sp; pop bp; ret); 2.0's calls itself */
}
