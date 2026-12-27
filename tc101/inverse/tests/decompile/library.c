/* opts: -ms -G -O -Z */
/* What the headers of the library say of its functions: prototypes, structs, macros. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <dir.h>
#include <dos.h>
/* text copy: while ((c = getc(fp)) != -1) */
/* text copy: putc(c, fp2); */
/* text copy: copy(char *path, char *path2) */
long copy(char *from, char *to)
{
    FILE *f, *g; int c; long n = 0;
    f = fopen(from, "r"); g = fopen(to, "w");
    while ((c = getc(f)) != EOF) { putc(c, g); n++; }
    fclose(f); fclose(g);
    return n;
}
/* text ext: s[len] = '\0'; */
/* text ext: s[len] != '.' */
void ext(char *p, char *q)
{ int n; n = strlen(p); while (n && p[n] != '.') n--; if (n) p[n] = 0; strcat(p, q); }
/* text first: struct ffblk ffblk; */
/* text first: ffblk.ff_name[0] != '.' */
int first(void)
{
    struct ffblk f; int r = findfirst("*.*", &f, 16);
    while (!r) { if (f.ff_name[0] != '.') puts(f.ff_name); r = findnext(&f); }
    return r;
}
/* text line: buf[len - 1] = '\0'; */
/* text line: fgets(buf, 80, stdin); */
void line(void)
{
    char b[80]; int n;
    fgets(b, 80, stdin); n = strlen(b); if (b[n - 1] == '\n') b[n - 1] = 0; puts(b);
}
/* text key: regs.h.ah = 0; */
int key(void) { union REGS r; r.h.ah = 0; int86(0x16, &r, &r); return r.x.ax; }
/* text apart: abs(a1 - a2) */
int apart(int a, int b) { return abs(a - b) > 3; }
/* text base: strrchr(s, '\\') */
char *base(char *s) { char *p = strrchr(s, '\\'); return p ? p + 1 : s; }
