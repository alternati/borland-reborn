/* opts: -mh -G -Z */
/* A block's variable with its value in the declaration. In a statement ++x of a variable goes in
   front of all of it and x++ after all of it (constfld.c:91-132, called at stmtc.c:507 and :871);
   an initialiser keeps them in their place. In a register (v1, v2) and in the frame (v3 to v6,
   where the block begins with it). v7: the same as statements. v8, v9: two of them, one after the
   other. Of no program. */
/* text v1: = row[++top] = */
/* text v2: = row[top++]; */
/* text v3: char c = *text++; */
extern int row[], top; extern char *text;
int row[20]; int top; char *text;
extern int ask(int); extern void show(int, int);
void v1(int n)
{
    while (n--) {
        int w = row[++top] = ask(n);
        show(w, n);
        show(n, w);
    }
}
void v2(int n)
{
    if (n) {
        int w = row[top++];
        show(w, w);
        if (w > n) ask(w);
    }
    ask(n);
}
void v3(int n)
{
    if (n > 2) {
        char c = *text++;
        show(c, 1);
        if (c == '+') ask(c);
    }
    ask(n);
}
void v4(int n)
{
    ask(n);
    {
        char c = *text++;
        char *rest = text;
        show(c, *rest);
        if (c == '-') ask(*rest);
        text = rest + 2;
    }
    ask(0);
}
void v5(int n)
{
    if (n) {
        char *was = text;
        ask(1);
        if (*was) show(*was, was[1]);
    }
    {
        char c = *text++;
        int k = ask(c);
        if (k == 0 || c == '*') { show(c, k); return; }
        ask(c);
    }
}
int v6(int n)
{
    int sum = 0;
    do {
        long l = row[top++];
        sum += ask((int)l);
        if (l > 5L) sum--;
    } while (--n);
    return sum;
}
void v7(int n)
{
    int w;
    while (n--) {
        w = row[++top] = ask(n);
        show(w, n);
        w = row[top++];
        show(n, w);
    }
}
void v8(int n)
{
    if (n) {
        int many = *text++;
        int back = *text++;
        show(many, back);
    }
    ask(n);
}
void v9(int n)
{
    if (n) {
        int many = *text++;
        int back = *text++;
        show(top - many, back);
        if (back) show(back, many);
    }
    ask(n);
}
