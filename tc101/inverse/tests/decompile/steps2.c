/* opts: -ml -O -G */
/* Steps before and in what uses them, few compiles. Invented, of no program. */
struct t { unsigned char e, b;
int n;
long l;
struct t *x;
};
extern int m[];
extern int g, h;
extern char c[];
extern struct t *q;
int z(int);
int step1(struct t *p, int i, int j) { register struct t *r; r = q; while (m[i += 2] == i) { g
    += c[i]; g = (--r)->n + m[r->b]; i += 2; } return m[r->b]; }
int step2(struct t *p, int i, int j) { struct t *r; r = q; do { g = (p += i)->n + p->e; }
    while ((i << 1) < r->b); if (m[i |= 32] == c[i]) { if ((i = r->e) != 0) { --p; } g = (i += j)
    + i; if (z(i) < r->e) { r += m[i]; } } g = (--i) + z(i); return (p->n + 1); }
int step3(struct t *p, int i, int j) { register struct t *r; r = q; if ((i = (r = q + i)->e)
    != 0) { if (m[i &= 15] == c[i]) { g += i; g = (i &= 15) + (i << 1); } else { j = m[--i]; g +=
    (i << 1); i &= 15; } j = m[i &= 15]; if (r->b == g) { g += i; } } else { do { g += m[i]; }
    while ((i &= 15) > j); p = p->x; } return g; }
int step4(struct t *p, int i, int j) { struct t *r; r = q; i -= m[1]; g = (r -= 2)->n + r->n;
    if (p->e == g) { if ((p = p->x)->n < m[p->b]) { g = (i &= 15) + m[i]; } else { g = (--p)->n +
    p->n; p = p->x; p = q + i; } if ((--i) > j) { --p; } else { p->n = z(i); g = (p += m[i])->n +
    p->n; } } else { j = m[i &= 15]; h = p->e; } return g; }
int step5(struct t *p, int i, int j) { register struct t *r; r = q; while ((i = p->e) != 2) {
    if (m[i += 2] == c[i]) { g = (p += 2)->n + m[p->b]; } p += i; if ((i |= 32) > j) { g = (p -=
    2)->n + p->e; } } if ((--i) > j) { g = (i -= m[1]) + c[i]; if ((++p)->n < m[p->b]) { g = (i +=
    j) + i; p->n = c[i]; } g += c[i]; } if (r->e == g) { r = r->x; g += i; } return i; }
int step6(struct t *p, int i, int j) { register struct t *r; r = q; while ((++p)->n < m[p->b])
    { if (z(i) < r->e) { h = r->b; g += m[i]; g = (i |= 32) + c[i]; } else { r += m[i]; } } return
    p->b; }
int step7(struct t *p, int i, int j) { register struct t *r; r = q; if (r->e == g) { while
    (m[++i] == c[i]) { i += 2; h = p->e; j = m[--i]; } r -= 2; } else { r += m[i]; j = m[i += 2];
    if (p->e == g) { j = m[--i]; } else { g = (++i) + c[i]; --p; r = r->x; } } h = m[r->b]; r -=
    2; return (r->n + 1); }
int step8(struct t *p, int i, int j) { struct t *r; r = q; j = m[i -= m[1]]; if ((i = r->e) !=
    0) { while (r->n == g) { j = m[i += 2]; } } else { do { g = (p += i)->n + p->n; g += i; g =
    (++i) + i; } while ((p = q + i)->n < p->e); while ((r->n + 1) == g) { r += 2; p += 4; g = (r =
    q + i)->n + m[r->b]; } } return p->b; }
int step9(struct t *p, int i, int j) { register struct t *r; r = q; g += m[i]; if (r->b == g)
    { g = (--i) + (i << 1); while (m[--i] == (i << 1)) { g = (--i) + c[i]; h = p->e; } } return i;
    }
int step10(struct t *p, int i, int j) { register struct t *r; r = q; if ((++r)->n < r->b) { if
    ((i << 1) < (r->n + 1)) { j = m[++i]; p += m[i]; j = m[i &= 15]; } if (m[r->b] == g) { p = q +
    i; } else { i += j; g = (i |= 32) + c[i]; g = (p = p->x)->n + (p->n + 1); } if ((i += j) > j)
    { --r; } } j = m[i += j]; return m[p->b]; }
