/* opts: -ml -O -G */
/* lent.c in the large model with -O: the same two functions. Of no program. */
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
