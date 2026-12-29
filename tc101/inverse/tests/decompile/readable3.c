/* opts: -ms -G -O */
/* A struct of the file has one definition: the type of a member is what tells most of all that the
   functions see, and each of them writes it, with a cast where it sees something else. */
/* text plain: unsigned i_4; */
/* text plain: int a_8[4]; */
/* text plain: struct s2 *p_10; */
/* text sign: unsigned i_4; */
/* text index: arg_4->a_8[arg_6] */
/* text follow: struct s2 *p_10; */
/* text call: int (*p_6)(); */
/* text table: struct s1 *arg_4 */
/* text odd: struct s1 *arg_4 */
/* text pick: if (arg_4) */
struct leaf { int a, b; long c; };
struct part { int n; char *text; unsigned top; int (*go)(int); int v[4]; struct leaf *leaf;
              struct { int x, y; } at[3]; unsigned char c; };
extern int all, more;
extern void sign(struct part *), index(struct part *, int), follow(struct part *);
extern void call(struct part *), table(struct part *, int), odd(struct part *);

void plain(struct part *p)
{
    p->top = 1;
    p->v[0] = 2;
    p->leaf = 0;
    p->c = 1;
    p->text = 0;
    p->n = 0;
    sign(p);
    index(p, 1);
    follow(p);
    call(p);
    table(p, 2);
    odd(p);
}

void sign(struct part *p) { if (p->top > 10) all = p->top / 3; p->c >>= 1; }

void index(struct part *p, int k) { p->v[k] = p->n; p->text[k] = 'x'; }

void follow(struct part *p) { p->leaf->b = 1; p->leaf->a = 2; }

void call(struct part *p) { all = p->go(3); }

void table(struct part *p, int k) { p->at[k].y = 1; p->at[k + 1].x = 2; }

void odd(struct part *p) { all = *(int *)&p->c; more = (int)p->text + 3; p->n = p->c; }

void pick(int k) { k ? (all = more) : (more = all); all = 3; }
