/* Assigning a class with a member array copies the array's bytes and does not call the element
   class's operator=: an array type is not marked as having one (ATTACH_DECLARATOR_BASE,
   parser/DECLSPEC.C).

   run: -S -DBUG | exit 0 | writes N_SCOPY@ | writes not $basg$qr1P
   control: -S | exit 0 | writes call near ptr @P@$basg$qr1P
*/
class P { public: P& operator=(P &); int a; };
#ifdef BUG
struct U { P m[2]; int z; };
#else
struct U { P m; int z; };
#endif
extern U first,second;
void f() { second = first; }
