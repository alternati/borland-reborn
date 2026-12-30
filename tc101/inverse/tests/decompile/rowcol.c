/* opts: -ms */
/* An index is multiplied at once by the size of an element (exprpars.c:897-902): m[i][0], of rows of
   16 bytes, is shl by CL, 4, and v[i * 8] is four shifts by 1, i * 8 and then by 2. Of no
   program. */
/* text ra1: m[i] */
/* text ra4: v[i * 8] */
extern int m[][8], n7[][7], v[], g, h; extern int f(int); extern int *fp(int *);
int ra1(int i, int j) { return m[i][0] + m[0][j]; }
int ra2(int i) { return m[i][2] + m[2][i]; }
void ra3(int i) { fp(m[i]); m[2][i]++; }
int ra4(int i) { return v[i * 8]; }
void ra5(int i, int j) { v[i * 16] = 1; v[j * 8 + 3] = 2; }
int ra6(int i) { return n7[i][3] + n7[2][i] + n7[1][1]; }
void ra7(int i) { if (m[0][i]) h = 1; if (m[g][0]) f(i); }
