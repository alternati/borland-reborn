/* opts: -ms -O */
/* pascal names without -p, next to cdecl ones that are the same but for the underscore */
extern int pascal STEP;
extern int STEP_;
extern int cdecl Step;
extern int step;
extern void pascal MOVE(int dx, int dy);
extern void Move(int dx, int dy);
extern int pascal STATE, State;

void pascal GO(int n)
{
    STEP = n;
    Step = step + STEP_;
}

void go(int n)
{
    GO(n);
    MOVE(n, STEP);
    Move(step, n);
}

int pascal Both(int a, int b)
{
    return a > b ? STATE : a - b;
}
