/* opts: -mc -G -O */
/* Strings after the variables of the file: a string is no part of the last variable before it,
   whatever its length. */
/* text two: put2("LEFT", "C"); */
/* text two: put2("RIGHT", "km"); */
/* text few: one(""); */
/* text few: one("x"); */
/* text few: one(banner); */
/* text middle: &banner + 6 */
/* text past: = ends[4]; */
/* text digit: "0123456789ABCDEF"[ */
extern void put2(char *, char *), one(char *);
extern int k;
char banner[] = "hello world";
static char inside[] = "static";
static int num = 5;
int tab[4] = { 1, 2, 3, 0 };
char last;
static int zeros[3];
int ends[4];

void two(void) { put2("LEFT", "C"); put2("RIGHT", "km"); }
void few(void) { one(""); one("x"); one(inside); one(banner); num++; zeros[1] = 2; }
void middle(void) { one(banner + 6); banner[4] = 0; last = banner[3]; }
void past(int i) { ends[i] = 1; k = ends[4]; }
char digit(void) { return "0123456789ABCDEF"[k & 15]; }
void odd(void)
{
    int *p;
    for (p = tab; p < &tab[4]; p++)
        k += *p;
    one("\033[2J");
    one("a\0b");
    one("\n");
}
