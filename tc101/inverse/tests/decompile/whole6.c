/* opts: -mc -G -O */
/* Names that only a value of the data has; and floats of which only the address is seen, that
   show in the object by an external. */
extern int outside[], other; extern int act(int), done(void); extern char where[];
extern int sscanf(char far *, char far *, ...); extern char far *line;
struct entry { int key; int *value; int (*call)(int); };
int *first = outside; char *place = where; int (*last)(void) = done;
struct entry table[] = { { 1, outside, act }, { 2, &other, act }, { 3, 0, 0 } };
int get(int k) { return table[k].key; }
int read(void) { int n; float x; char c; sscanf(line, "%d %c", &n, &c);
    sscanf(line, "%f", &x); return n; }
