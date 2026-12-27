/* opts: -ms -O */
/* Strings of any letters. Invented, of no program. */
extern int memcmp(void *, void *, unsigned), cmp(char *, char *), strcmp(char *, char *);
extern char *strrchr(char *, int), *strchr(char *, int), *getenv(char *); extern unsigned
    strlen(char *); int g;

/* letters of any kind */
/* text magic1: "\037\213" */
void magic1(char *b) { if (!memcmp(b, "\037\213", 2)) g = 1; }
void magic2(char *b) { if (cmp(b, "\037\213\010")) g = 1; }
void magic3(char *b) { if (cmp(b, "\001\002")) g = 1; if (cmp(b, "ab")) g = 2; }
/* text dash: "-"[0] */
char *dash(char *s) { return strrchr(s, "-"[0]); }

/* the value of a function of the library that only gives one */
int tells(char *s) { if (g) return strcmp(s, "a"); return 0; }
char *finds(char *s) { if (g) return strchr(s, 'a'); return s; }
char *finds2(char *s) { return getenv(s); }
int length(char *s) { return strlen(s); }
