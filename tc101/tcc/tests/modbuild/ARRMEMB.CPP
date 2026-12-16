// modtest: -ml
// Classes with arrays of objects as members, copied and assigned by the code 1.01 generates
// (it copies each array as one block: COPY_VECTOR_ELEMENTS does not run).  A virtual base too.
struct E { int v; E() { v = 0; } E(E &e) { v = e.v; } E &operator=(E &e) { v = e.v; return *this; } ~E() { v = -1; } };
struct Holder { int n; E e[4]; char name[8]; E grid[2][3]; };
struct V { int v; V(int i) { v = i; } };
struct L : virtual V { L() : V(1) { } int l; };
struct R : virtual V { R() : V(2) { } int r; };
struct D : L, R { D() : V(3) { } E e[2]; };
int use(Holder &a, D &d)
{
    Holder b = a;
    Holder c;
    c = b;
    D f = d;
    D g;
    g = f;
    Holder *h = new Holder[3];
    delete [3] h;
    return c.e[1].v + c.grid[1][2].v + g.v + g.l;
}
