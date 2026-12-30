/* opts: -ms -O */
/* A char is widened to be compared with 0 only by a ! on it (R-116): mov al,[c]; mov ah,0; or
   ax,ax is !c, and cmp byte ptr [c],0 is c, c == 0 or c != 0. So the widened test says which
   way round the condition was written, and with it whether if (!c && d) S; else return; or
   if (c || !d) return; S. o1 to o3: the other one. Of no program. */
/* text w1: else if (!hot && */
extern unsigned char hot, wet, dry; extern void ring(void), bell(int);
void w1(int n) { if (n) bell(1); else if (!hot && (wet || dry)) bell(2); else return; ring(); }
void w2(int n) { if (n) bell(1); else if (!hot && (wet || dry)) bell(2); else goto out; ring(); out: bell(n); }
void w3(int n) { if (n) bell(1); else if (!hot) bell(2); else return; ring(); }
int w4(int n, char *s) { while (n) { if (!*s && (wet || dry)) bell(2); else break; ring(); } return n; }
int w5(int n, signed char *s) { do { if (n) bell(1); else if (!*s && wet) bell(2); else return 0; ring(); } while (n); return 1; }
int w6(int n, char *s) { while (n) { if (n == 4) bell(1); else if (!*s) bell(2); else if (!s[1] && !hot) bell(3); else return 0; ring(); } return 1; }
void o1(int n) { if (n) bell(1); else { if (hot || wet == 0 && dry == 0) return; bell(2); } ring(); }
void o2(int n) { if (n) bell(1); else { if (!hot || !wet) return; bell(2); } ring(); }
int o3(int n, char *s) { while (n) { if (!*s) break; bell(2); ring(); } return n; }
