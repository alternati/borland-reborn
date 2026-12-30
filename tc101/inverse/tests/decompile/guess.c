/* opts: -ms -G -O */
/* What the functions of a file agree on may be only that a thing is an address (cgen.ANY): it is no
   reason to forget to what, where one of them knows.  And two things given to free(void *) are not
   of one type for that.  Of no program. */
#include <stdlib.h>
/* text ga: fill(int *, char ***, char *) */
/* text gb: unsigned char *fetch(int, int) */
/* text gc: char *title; */
/* text gc: char **names; */
/* text gd: char *title; */
extern int fill(int *, char ***, char *);
extern unsigned char *fetch(int, int);
extern unsigned char *room;
extern char *title, **names;
extern int hits;
int ga(int n, char **v) { hits = fill(&n, &v, "ab"); while (n--) hits += **v++; return hits; }
void gb(int n) { room = fetch(n, 2); hits = n; }
int gc(void) { if (title) free(title); if (names) free(names); return title[1] + **names; }
int gd(int i) { return title[i] + room[i] / 3; }
