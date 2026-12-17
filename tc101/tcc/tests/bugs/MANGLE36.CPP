/* Overloads that differ only in the 36th parameter get one name (C14ARGUMENTS, cpp/MANGLE.C).

   run: -S -DBUG | exit 0 | writes extrn @g$qiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiit:near extrn @g$qiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiit:near | writes not ip2S1: | writes not ip2S2:
   control: -S | exit 0 | writes iiiiip2S1 | writes iiiiip2S2
*/
struct S1;
struct S2;
#define I5 int,int,int,int,int
#define Z5 0,0,0,0,0
#ifdef BUG
#define INTS I5,I5,I5,I5,I5,I5,I5
#define ZEROS Z5,Z5,Z5,Z5,Z5,Z5,Z5
#else
#define INTS I5,I5,I5,I5,I5,I5
#define ZEROS Z5,Z5,Z5,Z5,Z5,Z5
#endif
void g(INTS,S1 *);
void g(INTS,S2 *);
void f(S1 *a,S2 *b) { g(ZEROS,a); g(ZEROS,b); }
