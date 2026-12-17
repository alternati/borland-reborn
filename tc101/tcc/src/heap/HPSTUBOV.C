/* target: seg002_RH45D6 */
/* opts: -mm -G -O -Z -p -a */
/* 1.01: Turbo C++ 1.01 (TC 2.01 drops the frame of an empty function); between OVREXMEM and
   OVRMGR, which 1.01 links before the DOS wrappers */
/* Role: far-memory heap: RH_SELF_CALL_AFTER_OVR_CODE, an empty function that nothing calls,
   probably a placeholder kept from Borland's source. Map of all sources:
   docs/SOURCE-MAP.md. */
/* Overview: does nothing, and nothing calls it.  The name comes from 2.0, where the
   function calls itself. */
static void near pascal RH_SELF_CALL_AFTER_OVR_CODE(void)
{
    /* 1.01: an empty function (push bp; mov bp,sp; pop bp; ret); 2.0's calls itself */
}
