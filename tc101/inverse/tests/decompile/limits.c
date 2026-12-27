/* opts: -mc -G -O -Z */
/* whole: ASSEMBLER not C that TCC compiled */
/* What the decompiler does not do: it must say so, never EXACT. */
/* incomplete: count_down load fill find */
extern void __emit__();
extern int g;
extern char *s, *t;

/* loop with a body, and the string instructions: no C gives them, and __emit__ would hide what
   they do */
void count_down(void) { _CX = 5; g++; __emit__(0xE2, 0xFA); }
int load(void) { __emit__(0xAC); return _AL; }
void fill(void) { _DI = (unsigned)s; _AX = 0; _CX = 8; __emit__(0xF3, 0xAB); }
int find(void) { _DI = (unsigned)t; _AL = 0; _CX = 80; __emit__(0xF2, 0xAE); return _CX; }
