/* symscan.c: from tc101/tcc/src/parser/SYMSCAN.C (overlay ovr075): the scan of every symbol at
   the end of a compilation unit, through the name hash table (1024 buckets of name chains in
   HASH_CHAIN_LINK_SEG, each name heading its symbols): a structure tag used but never defined
   (C only); static functions and data never used, and used functions never defined; tentative
   definitions given their storage now (BSS, a far segment, or huge data segments, through the
   output hooks); objects of unknown or zero size.

   Carried from bc20/port/src/parser/symscan.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): CHECK_FILE_SYMBOLS (the source the same); the file's other functions
   are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "protos.h"
#include "calls.h"

void CHECK_FILE_SYMBOLS(void)
{
    SCAN_FILE_SYMBOLS();
}
