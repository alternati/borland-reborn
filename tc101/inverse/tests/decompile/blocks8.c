/* opts: -ms -O -Z */
/* Blocks one after the other in a list, each with its variables. They have the same bytes of the
   frame (frame.c:96-100) and are other entries of TCC's table: with -O the ends of two arms are
   joined only where they name the same entry (crossjmp.c:82-84), so `held += n` of one block and
   of the block beside it stay apart, and with one n for all they would be one. The reading
   `fblock` takes a place that is set anew by a statement of its own, `n = e;`, for a variable of
   each part (cgen.Gen.fruns), in braces of its own. y1: blocks in the arms of an if, in a row and
   after the loop; c is the function's though it is set twice: a block's variables begin where the
   scope around it ended, and the first block is not inside anything that could have c. y2: the
   same in a while, with a call between the blocks. y3: two blocks in a row that nothing tells
   from one variable. Of no program. */
extern int width(char *), depth(char *);
extern void draw(int, int);
extern int mark, held; extern char *here, *there;
extern int tab[];
int y1(int k)
{
    int a, b, c;
    a = width(here); b = depth(here);
    a += k; b += a; a ^= b; b -= k; a += b; b ^= a; a -= b; b += k;
    do {
        if (a > k) {
            int n; n = tab[k];
            if (n > mark) { int m; m = tab[n]; draw(m, a); mark = m - n; }
            else { draw(b, 1); held += n; }
        } else {
            c = tab[a & 7];
            { int n; n = tab[c];
              if (n > mark) { int m; m = tab[n + 1]; draw(m, b); mark = m - n; }
              else { draw(a, 2); held += n; } }
            c = tab[b & 7];
            if (c) { int n; n = tab[c + 2];
              if (n > mark) { int m; m = tab[n + 2]; draw(m, c); mark = m - n; }
              else { draw(c, 3); held += n; } }
        }
    } while (--k);
    { int n; n = tab[3];
      if (n > mark) { int m; m = tab[n]; draw(m, 0); mark = m - n; }
      else { draw(k, 4); held += n; } }
    return a + b;
}
int y2(int k)
{
    int a, b;
    a = width(here); b = depth(here);
    a += k; b += a; a ^= b; b -= k; a += b; b ^= a; a -= b; b += k;
    while (k--) {
        if (a > k) {
            int n; n = tab[k];
            if (n > mark) { int m; m = tab[n]; draw(m, a); mark = m - n; }
            else { draw(b, 1); held += n; }
        } else {
            b--;
            { int n; n = tab[b];
              if (n > mark) { int m; m = tab[n + 1]; draw(m, b); mark = m - n; }
              else { draw(a, 2); held += n; } }
            draw(a, b);
            { int n; n = tab[a];
              if (n > mark) { int m; m = tab[n + 2]; draw(m, k); mark = m - n; }
              else { draw(k, 3); held += n; } }
        }
    }
    return a + b;
}
int y3(int k)
{
    int a, b;
    a = width(here); b = depth(here);
    a += k; b += a; a ^= b; b -= k; a += b; b ^= a;
    { int n; n = tab[a]; if (n > mark) { int m; m = tab[n]; draw(m, 1); mark = m; } else draw(n, 2); held += n; }
    draw(a, b);
    { int n; n = tab[b]; if (n > mark) { int m; m = tab[n + 1]; draw(m, 3); mark = m; } else draw(n, 4); held -= n; }
    return a + b;
}
