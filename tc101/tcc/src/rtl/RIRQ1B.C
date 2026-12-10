/* target: seg001_RIRQ1B */
/* opts: -mm -G -O -Z -p -a */
/* Role: run-time library. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: BCC's Ctrl-Break handler.  INT 1Bh is the interrupt the BIOS
   keyboard code raises when Ctrl-Break is pressed.  RMAIN13C installs
   CTRL_BREAK_HANDLER_ENTRY as that vector, probably this function (its
   address follows LINE_HOOK in the same segment).  The handler only sets
   CTRL_BREAK_SEEN; LINE_HOOK (RINIT.C) does the real work later, at a safe
   point.  EXIT (REXIT09F.C) puts the old vector back. */
/* DOS INT 1Bh callback. The interrupt attribute preserves the interrupted
   register/DS state and returns through IRET; the handler only sets the flag.
   1.01: it then chains to the vector saved at start-up (pushf; call far
   [58A2h], the far pointer just before CTRL_BREAK_SEEN, where bc20 has
   SAVED_INT1B_VECTOR). */
#include "DATA.H"
extern void interrupt (far *SAVED_INT1B_VECTOR)(void);   /* 1.01: DS:58A2 */
static void interrupt RIRQ1B(void)   /* Ctrl-Break interrupt handler: sets CTRL_BREAK_SEEN. */
{
    CTRL_BREAK_SEEN=1;
    (*SAVED_INT1B_VECTOR)();   /* 1.01: chains to the old handler */
}
