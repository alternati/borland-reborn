/* opts: -ms -d */
/* The same with equal strings merged (-d), where one can be the end of another. */
/* text two: put2("LEFT", "C"); */
/* text two: put2("RIGHT", "km"); */
/* text few: one("x"); */
extern void put2(char *, char *), one(char *);
extern int k;
char banner[] = "hello world";
static char inside[] = "static";
static int num = 5;
int tab[4] = { 1, 2, 3, 0 };
char last;
static int zeros[3];

void two(void) { put2("LEFT", "C"); put2("RIGHT", "km"); }
void few(void) { one(""); one("x"); one(inside); one(banner); num++; zeros[1] = 2; }
void middle(void) { one(banner + 6); banner[4] = 0; last = banner[3]; }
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
