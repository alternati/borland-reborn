/* opts: -mc -G -O */
/* One struct for the file: each function sees some of its members, and writes all that the others
   show.  What nothing in the file ties to the others, as many() and alone(), has its own. */
/* text join: struct s2 *p_12; */
/* text join: int i_0; */
/* text many: struct s3 *arg_4 */
/* text both: long l_e; */
/* text find: struct s1 *find(struct s2 *arg_4, int arg_8) */
/* text give: extern void join(struct s2 *, struct s1 *); */
/* text alone: int i_7 */
struct list;
struct node { int kind; struct node *next; char name[8]; long size; struct list *in; };
struct list { struct node *head; int n; };
struct other { long a; char b; int c[4]; };
extern struct node *fresh(void);
extern struct list all;
extern void use(int);

void join(struct list *l, struct node *p)
{
    p->next = l->head;
    l->head = p;
    l->n++;
    p->in = l;
}

int many(struct list *l) { return l->n; }

long total(struct list *l)
{
    struct node *p;
    long s = 0;
    for (p = l->head; p; p = p->next)
        s += p->size;
    return s + 1;
}

void both(int k)
{
    struct node *p = fresh();
    p->kind = k + (int)total(&all);
    join(&all, p);
}

void give(struct node *p, int k)
{
    if (k)
        join(&all, p);
    else
        use(p->name[k]);
}

struct node *find(struct list *l, int k)
{
    struct node *p;
    for (p = l->head; p && p->kind != k; p = p->next)
        ;
    return p;
}

long size(int k) { return find(&all, k)->size; }

int alone(struct other *o) { return o->c[1] + o->b; }
