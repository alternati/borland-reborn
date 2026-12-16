// modtest: -ml
// The coded name of every operator that can be overloaded, and of conversions to every basic type.
class X {
public:
    int v; X *p;
    X(); X(int); ~X();
    X &operator=(X &); X *operator->(); int operator()(int, long); int &operator[](int); X *operator&(); int operator!(); int operator~();
    X &operator++(); X &operator--(); X operator-(); X operator+(); X &operator*();
    X operator+(X &); X operator-(X &); X operator*(X &); X operator/(X &); X operator%(X &);
    X operator^(X &); X operator&(X &); X operator|(X &); X operator<<(int); X operator>>(int);
    int operator<(X &); int operator>(X &); int operator<=(X &); int operator>=(X &); int operator==(X &); int operator!=(X &);
    int operator&&(X &); int operator||(X &); X &operator,(X &); int operator->*(int);
    X &operator+=(X &); X &operator-=(X &); X &operator*=(X &); X &operator/=(X &); X &operator%=(X &);
    X &operator^=(X &); X &operator&=(X &); X &operator|=(X &); X &operator<<=(int); X &operator>>=(int);
    void *operator new(unsigned); void operator delete(void *);
    operator int(); operator long(); operator char *(); operator double(); operator unsigned char();
};
int use(X &a, X &b)
{
    a = b; a->v = 1; a(1, 2L); a[3] = 4; &a; !a; (~a); ++a; --a; -a; +a; *a;
    a + b; a - b; a * b; a / b; a % b; a ^ b; a & b; a | b; a << 1; a >> 1;
    a < b; a > b; a <= b; a >= b; a == b; a != b; a && b; a || b; (a, b); a->*1;
    a += b; a -= b; a *= b; a /= b; a %= b; a ^= b; a &= b; a |= b; a <<= 1; a >>= 1;
    X *p = new X; delete p;
    long l = a; char *s = a; double d = a;
    return (int) a + (int) l + *s + (int) d;
}
