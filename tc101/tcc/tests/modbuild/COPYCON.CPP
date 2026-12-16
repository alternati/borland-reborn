// modtest: -ml
// A fault of 1.01 (docs/FINDINGS.md): passing a const object to a function that takes it by value,
// when the class's copy constructor takes a plain reference (S &).  The compiler makes a temporary
// for the constructor's argument, which needs the constructor again, without end, until it
// stops with "Out of memory".  Both compilers must fail alike.
class S { public: S(int r) { v = r; } S(S &s) { v = s.v; } int v; };
int take(S q) { return q.v; }
int use(const S &s) { return take(s); }
