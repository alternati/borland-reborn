/* target: seg002_RH3CE7 */
/* opts: -mm -G -O -Z -p -a */
/* 1.01: Turbo C++ 1.01 (TC 2.01 drops the frame of an empty function) */
/* Role: far-memory heap: RH_SELF_CALL_AFTER_EMS_BANK, an uncalled stub that only calls
   itself, probably a placeholder kept from Borland's source. Map of all sources:
   docs/SOURCE-MAP.md. */
/* Overview: a function that only calls itself; nothing calls it. */
/* Complete reconstruction of original0094:3CE7..3CEF; scoped ignored-result interface. */
static void near pascal RH_SELF_CALL_AFTER_EMS_BANK(void)
{
    /* 1.01: an empty function (push bp; mov bp,sp; pop bp; ret); 2.0's calls itself */
}
