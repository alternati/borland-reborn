/* opts: -mc -G -O */
/* whole: HOLES not C that TCC compiled */
/* incomplete: load fill look */
/* Functions that no C gives, with what it takes for assembler, among others that it does. */
extern void __emit__(); extern int put(char far *, int);
int total = 7; static int used = 3; char line[40]; static char *kinds[] = { "one", "two" };
int load(void) { __emit__(0xAC); return _AL; }
int count(int a) { total += a; return used++; }
void fill(void) { _DI = (unsigned)line; _AX = 0; _CX = 8; __emit__(0xF3, 0xAB); }
int show(int k) { return put(kinds[k], total) + put("three", k); }
int look(void) { _DI = (unsigned)line; _AL = 0; _CX = 40; __emit__(0xF2, 0xAE); return _CX; }
int both(int a) { return load() + count(a); }
