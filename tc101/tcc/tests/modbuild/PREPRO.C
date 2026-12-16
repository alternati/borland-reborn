/* modtest: */
/* Preprocessor lines and literals: an #elif after a group that was taken, nested groups in a
   skipped one, #line, operators on macro arguments, every escape sequence. */
#define ONE 1
#define TEXT(x) #x
#define JOIN(a, b) a ## b
#if ONE
int first;
#elif ONE > 0
#if ONE
int second;
#else
int third;
#endif
#elif 0
int fourth;
#else
int fifth;
#endif
#if 0
#elif defined(ONE) && !defined(NONE) && (3 * 4 - 2) / 5 % 3 == 2
int sixth;
#endif
char text[] = "\a\b\f\n\r\t\v\\\'\"\?\0\17\177\x41\x7F" "joined" TEXT(a "b\n" c);
char letters[] = { '\a', '\b', '\f', '\n', '\r', '\t', '\v', '\\', '\'', '"', '\?', '\0', '\101', '\x42' };
int pair = 'ab';
int JOIN(se, venth) = __LINE__;
#line 100 "other.c"
int line = __LINE__;
char *file = __FILE__;
