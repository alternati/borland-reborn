/* opts: -mc -G -O */
/* A FILE that the object also shows as a struct of its own, by putc.  <stdio.h> goes in when all that
   comes from it is taken at once and that struct is left out: one by one TCC refuses each.  And what
   takes a function is not shown as a char * because nobody knows more.  Of no program. */
#include <stdio.h>
/* text oa: #include <stdio.h> */
/* text ob: #include <stdio.h> */
/* text od: hook(int, void near *) */
extern FILE *out;
extern char *at;
extern int more(void), lines;
extern void bad(int, char *, char *);
void oa(void) {
    register int c; FILE *f = out;
    c = more(); if (c != '<') bad(lines, at, at);
    ++lines; fprintf(f, "#say \"");
    for (;;) {
        c = *++at;
        if (c == 10) { fprintf(f, "\"\n"); break; }
        putc(c, f);
        if (c == '"') { putc(10, f); ++at; break; }
    }
}
void ob(int n) { FILE *f = out; while (n--) putc(more(), f); fprintf(f, "%d", lines); }
void oc(char *s) { while (*s) { if (*s == 10) ++lines; putc(*s++, out); } }
extern void hook(int, void (*)(int));
void od(void) { hook(2, ob); }
