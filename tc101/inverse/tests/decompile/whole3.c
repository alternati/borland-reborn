/* opts: -ml -G -O -Z */
/* Far data, pascal and near functions, and callers that see a thing in different ways. */
int far fa = 3;
int far fb[3];
char far fc = 5;
extern int pascal pas(int, long);
extern void take(char *, int);
extern int plain();
static int near close(int a, int b) { return a - b; }
long words = 100000L;
unsigned char bytes[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
int f1(int i) { fb[i] = fa; return close(i, fb[1]) + fc; }
int f2(int i) { return ((int *)&words)[1] + pas(i, words); }
void f3(void) { take((char *)bytes, 8); take((char *)&words, 4); }
int f4(int i) { return ((int *)bytes)[i] + bytes[i] + plain(i) + plain(i, 2); }
int pascal f5(int a, int b) { return close(b, a); }
int f6(int i) { return f5(i, 3) + f1(i); }
