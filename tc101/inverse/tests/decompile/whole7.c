/* opts: -ms -O */
/* Values of the data that are near addresses past the start of an external, or before it. */
struct entry { int key; int *value; };
extern int outside[], count; extern struct entry others[];
int *some = outside + 2, *before = outside - 1;
struct entry table[] = { { 1, outside + 3 }, { 2, &others[2].key }, { 3, &count } };
int get(int k) { return some[k] + table[k].key; }
int *move(int k) { before = some; return table[k].value; }
