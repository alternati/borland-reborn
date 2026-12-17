/* A class with a member array of a class with a copy constructor cannot be copied: the
   initialisation, or the whole call that passes it by value, disappears without a message
   (CHECK_MEMBER_CLASS_CALLABLE, cpp/SPECMEMB.C).

   run: -S -DBUG | exit 0 | says not rror | writes not $bctr$qr1P
   run: -S -DBUG -DBYVALUE | exit 0 | says not rror | writes not @h$q1U
   run: -S -DBUG -DHIDDEN | exit 0 | says not is not accessible
   control: -S | exit 0 | writes call near ptr @P@$bctr$qr1P
   control: -S -DBYVALUE | exit 0 | writes call near ptr @P@$bctr$qr1P | writes call near ptr @h$q1U
   control: -S -DHIDDEN | exit 1 | says 'P::P(P near&)' is not accessible
*/
class P {
#ifndef HIDDEN
public:
#endif
    P(P &);
public:
    P();
    int a;
};
#ifdef BUG
struct U { P m[2]; int z; };
#else
struct U { P m; int z; };
#endif
extern U first;
int h(U);
#ifdef BYVALUE
int f() { return h(first); }
#else
int f() { U second = first; return second.z; }
#endif
