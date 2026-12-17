/* A table that reaches 64K stops the compile with "Out of memory" whatever memory is free (POOL_ALLOC,
   heap/POOLS.C): here the C symbols, 16 bytes each, 4096 in 64K.

   run: -S -DBUG | exit 1 | says Out of memory
   control: -S | exit 0 | says not Out of memory
*/
#define D1(n) n##0,n##1,n##2,n##3,n##4,n##5,n##6,n##7,n##8,n##9
extern int D1(x);
#define D2(n) extern int D1(n##0),D1(n##1),D1(n##2),D1(n##3),D1(n##4); extern int D1(n##5),D1(n##6),D1(n##7),D1(n##8),D1(n##9);
#define D3(n) D2(n##0) D2(n##1) D2(n##2) D2(n##3) D2(n##4) D2(n##5) D2(n##6) D2(n##7) D2(n##8) D2(n##9)
D3(a)
D3(b)
D3(c)
#ifdef BUG
D3(d)
D3(e)
#endif
