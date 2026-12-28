/* opts: -mc */
/* `register` on two of three variables: it is worth more than any number of uses
   (regvars.c:228-229), and the third stays where it was. Of no program. */
/* text g1: register */
char *text; int lim, row[20];
int g1(int from, int to)
{
    register char mark = text[3];
    register char *p = text + from;
    int k = 0;
    do {
        if (*p == mark) k += to;
        to += from; from++; to ^= from; from &= to;
    } while (*p++ && k < lim);
    return k + from;
}
int g2(int from, int to)
{
    register int step = lim;
    register char mark = text[1];
    int k, n = 0;
    for (k = from; k < to; k++) if (text[k] == mark) n += k;
    to += from; from ^= to; to -= k;
    return n + to + step;
}
