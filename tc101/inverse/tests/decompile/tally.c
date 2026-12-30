/* opts: -mc */
/* unsigned char x = a - 3 is sub al,3, and an int's is add ax,-3 (constfld.c:384-387); after
   *p = c the register is still c, and *p is not read again (peephole.c:64-88, :192-213); the
   block where SI is one variable goes on through what pushes BX for want of a register
   (regalloc.c:664-685). Of no program. */
/* text ta1: = c */
extern unsigned char *p, len[], far_[]; extern int g; extern char tab[]; extern void k(int);
struct fr { unsigned n, code; };
struct st { unsigned ml, ss, ms, pm; struct fr ly[80], dt[30]; unsigned char *lb; unsigned lim, last; unsigned *db; };
void ta1(void) { unsigned char c = tab[g]; p[g++] = c; g += 5; tab[c] = 1; }
void ta2(struct st *s) { unsigned char n = s->ml - 3; s->lb[s->last++] = n; s->ly[len[n] + 20].n++; }
int ta3(struct st *s)
{
    int full;
    s->pm = s->ml;
    s->db[s->pm] = s->last;
    {
        unsigned char n = s->ml - 3;
        unsigned d = s->ss - s->ms;
        s->db[s->last] = d;
        s->lb[s->last++] = n;
        d--;
        s->ly[len[n] + 21].n++;
        s->dt[d < 256 ? far_[d] : far_[256 + (d >> 7)]].n++;
        full = s->last == s->lim - 1;
    }
    s->db[s->pm] = s->last;
    if (full)
        k(2);
    return full;
}
