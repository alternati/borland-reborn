/* Folding a constant product misses some overflows (LMUL_WITH_OVERFLOW, float/LMULOVF.ASM).

   run: -S -DA=65536L -DB=65536L | exit 0 | says not Numeric constant too large | writes _a label word db 0 db 0 db 0 db 0
   run: -S -DA=46341L -DB=46341L | exit 0 | says not Numeric constant too large | writes _a label word db 25 db 18 db 0 db 128
   control: -S -DA=100000L -DB=100000L | exit 1 | says Numeric constant too large
   control: -S -DA=46340L -DB=46340L | exit 0 | says not Numeric constant too large
*/
long a = A*B;
