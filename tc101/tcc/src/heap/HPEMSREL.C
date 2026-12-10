/* target: seg002_RH3CDD */
/* opts: -mm -G -O -Z -p -a */
/* 1.01: Turbo C++ 1.01, not Turbo C 2.01: TCC.EXE keeps push bp / mov bp,sp / pop bp,
   which Turbo C 2.01 leaves out of a function with no parameters or locals. */
/* Role: far-memory heap: RELEASE_EMS_BANK frees the EMS bank's handle. Map of all sources:
   docs/SOURCE-MAP.md. */
/* Overview: at exit (SHUTDOWN_HEAP_BANKS) frees the EMS bank's pages
   through the overlay manager's FREE_EMS_HANDLE. */
/* Complete reconstruction of original0094:3CDD..3CE7; scoped ignored-result interface. */
extern void far pascal FREE_EMS_HANDLE(void);
/* Frees the EMS bank's pages through the overlay manager. */
static void near pascal RELEASE_EMS_BANK(void)
{
    FREE_EMS_HANDLE();
}
