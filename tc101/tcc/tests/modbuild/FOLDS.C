/* modtest: -O -Z */
/* Arithmetic the compiler simplifies: constants of every type and operator, constants on either
   side of a variable, and expressions that are the same on both sides. */
long la, lb; unsigned long ua; int a, b; unsigned u; double d; int far *p; int far *q;
void folds(void)
{
    la = 7L - 3L; la = -7L / 2L; la = -7L % 4L; la = 6L ^ 3L; la = 5L << 2; la = -8L >> 1;
    ua = 7UL - 3UL; ua = 4000000000UL / 3UL; ua = 4000000000UL % 7UL; ua = 1UL << 31; ua = ~0UL >> 4;
    a = 5 - b - 3; a = b - 5 - 3; a = (b + 7) - (b + 2); a = (5 - b) - (3 - b); a = 0 - b; a = b - 0;
    a = (b - 4) + (6 - a); a = 3 * (b - 2) * 5; a = b * 8 - b * 2; a = b * 1 + b * 0; a = b / 1 + b % 1;
    u = u / 8 + u % 8; u = u * 16 / 4; a = b ^ b; a = b & -1 | 0; a = b - b; a = -(-b); a = ~~b; a = !!b;
    la = (lb - 5L) - 3L; la = 10L - (lb - 3L); la = (lb + 4L) - (lb + 1L); la = lb * 4L / 2L;
    d = 7.0 - 3.0; d = (d - 2.0) - 1.0; d = 9.0 / 2.0 * d; d = 0.0 - d; d = d * 1.0;
    a = (p + 5) - (p + 2); a = (p - 3) - q; p = (p + 4) - 2; a = p - p; a = &p[3] - &p[1];
    a = 5 > 3 ? a : b; a = (b, 4) - 1; a = b == b; a = sizeof(long) - 1;
}
