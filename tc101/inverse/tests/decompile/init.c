/* opts: -mc -G -O -Z */
/* Local arrays and structs with an initialiser, most of them starting with zeros: what comes
   after a zero has to be compared too.  tools/deccheck.py also gives each function's own text to
   the judge, with faults, so the ones the decompiler does not manage count there. */
/* incomplete: with_text text_later */
struct pair { int a, b; };
struct mixed { char tag; int num; char *text; int *place; };
struct tail { int zero; char *name; char last[3]; };
extern int count;
extern void use(void *), show(char *), two(char *, char *);

void zero_chars(int i)
{
    char t[6] = { 0, 21, 34, 55, 0, 89 };
    use(t);
    count = t[i];
}

void zero_ints(int i)
{
    int t[5] = { 0, 0, 710, -3, 256 };
    use(t);
    count = t[i];
}

void zero_longs(void)
{
    long t[3] = { 0L, 65536L, 70001L };
    use(t);
}

void zero_pair(void)
{
    struct pair p = { 0, 47 };
    use(&p);
}

void zero_two(void)
{
    char t[2] = { 0, 63 };
    use(t);
}

void zero_three(void)
{
    char t[3] = { 0, 0, 63 };
    use(t);
}

void zero_table(int i)
{
    int t[3][2] = { { 0, 9 }, { 0, 14 }, { 27, 0 } };
    use(t);
    count = t[i][1];
}

void with_text(void)
{
    struct mixed m = { 0, 517, "seven", &count };
    use(&m);
    show(m.text);
}

void text_later(void)
{
    struct tail t = { 0, "north", { 0, 12, 77 } };
    use(&t);
    show(t.name);
}

void texts(int i)
{
    char *t[3] = { 0, "east", "west" };
    use(t);
    show(t[i]);
}

void both(void)
{
    char a[4] = { 0, 3, 0, 5 };
    char b[4] = { 0, 3, 0, 6 };
    two(a, b);
}

void strings2(void)
{
    show("first");
    two("second", "third");
    show("first");
}
