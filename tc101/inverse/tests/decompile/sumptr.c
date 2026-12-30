/* opts: -ms -O */
/* (p + n)[i] with n in a register: mov di,[p]; add di,si; [di+...].  p[n + i] with p in a register is
   the same code (sumidx.c), so only the search finds that p is the pointer. Of no program. */
/* text p1: (cp + k)[i] */
extern int *ip, tab[]; extern char *cp; extern unsigned char *up;
void p1(int i, int j) { int n = tab[i]; ip[j] -= (unsigned char)(cp + n)[i]; }
void p2(int i, int j, int n) { ip[j] -= (cp + n)[i] & 255; }
void p3(int i, int j, int n) { for (; i < n; i++) ip[j] -= (unsigned char)(cp + n)[i]; }
void p4(int i, int j) { int n = tab[i]; ip[j] -= up[n + i]; }
void p5(int i, int j, int n) { ip[j + 2] -= (unsigned char)(cp + n)[i + 1]; }
void p6(char *s, int j) { int n = tab[j]; s++; ip[j] -= (s + n)[j]; tab[j] = *s; }
