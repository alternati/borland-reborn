/* target: seg002_R1A1A */
/* opts: -mm -G -O -Z -p -a */
/* 1.01: Turbo C++ 1.01 (_loadds, which Turbo C 2.01 rejects); unchanged from 2.0. */
/* Role: far-memory heap: SHRINK_HEAP_FULLY shrinks the heap as far as it will go and
   returns the new top. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: far entry: SHRINK_HEAP_TO(FFFFh), shrink bank 0 as far as it
   goes; returns the new top paragraph. */
extern unsigned int far pascal SHRINK_HEAP_TO(unsigned int);
static unsigned int far pascal _loadds SHRINK_HEAP_FULLY(void)   /* Shrinks bank 0 as far as it goes; returns the new top paragraph. */
{
    return SHRINK_HEAP_TO(0xffffU);
}
