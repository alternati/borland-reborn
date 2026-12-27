/* opts: -mc -G */
/* SI or DI a variable of a block, and the code's own where the block does not reach. The
   registers free in a block are those no variable of it or of the blocks around it has
   (codepass.c:161-164), set again where each block begins and ends (regalloc.c:256-263): where a
   far pointer has to be loaded while BX is taken, the lowest free register is DI or SI
   (regalloc.c:664-685), as in putc on a far FILE. A block's variable has the register only in its
   block (regvars.c:49-58, :79-83), so the function's code has DI in both ways. w1: the variable
   of one block, in a loop. w3: two blocks with DI between them. Lifter.lent finds the parts and
   the reading is tried with the others of the blocks. Of no program. */
#include <stdio.h>
extern FILE *out; extern char *cur, *line; extern int lineno, total;
extern char *dup(void); extern void bad(int, char *);
void w1(void)
{
    register int c;
    FILE *f = out;
    for (;;) {
        c = *cur++;
        if (c == '\n') { putc('\n', f); return; }
        if (c == '"') {
            int at = lineno;
            char *s = dup();
            putc(c, f);
            if (*cur == 0) bad(at, s);
            continue;
        }
        putc(c, f);
    }
}
void w3(FILE *f)
{
    register int c = *cur;
    if (c == 1) { int k = lineno; bad(k, cur); total += k; }
    putc(c, f);
    if (c == 2) { int m = total; bad(m, line); lineno += m; }
    putc('\n', f);
}
