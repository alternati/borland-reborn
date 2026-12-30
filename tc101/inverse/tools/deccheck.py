"""`make deccheck`: the decompiler (tools/decompile.py) on hand-written functions.

1. Every function of tests/decompile/*.c, compiled with the options of the file's first line,
   must come back EXACT; those named in a line `/* incomplete: f */` must come back
   INCOMPLETE, and `/* near: f */` NEAR.  `/* text f: x */`: f's C has x in it;
   `/* emit: f */`: f's C needs __emit__, and that of the others does not.
2. Negative control.  Faults are planted in the C of each EXACT function, one at a time,
   and the judge that said EXACT must say otherwise of every one:
   - constant: one number of the body changed by one;
   - branch: one condition of an if, while or for negated;
   - symbol: one use of an outside name replaced by another name of the same declaration;
   - callee: a call to a near function changed into one to another near function;
   - reach: near taken from a function or added to it, the one decompiled and each one it calls;
   - parameter: one use of a parameter replaced by another parameter of the same type;
   - interrupt: the number of each interrupt changed;
   - register: each _AX, _DL, _DS... another register;
   - port: the number of each port changed, or read for write;
   - machine: each interrupt, disable, enable and __emit__ left out, disable for enable;
   - flag: another bit of _FLAGS;
   - outside: each string written as a place past the end of the public before it;
   - number: each constant with a point changed by one in its last bit;
   - size: each float that is declared made a double, and the other way round;
   - relation: each < made <=, each == made !=, and so on;
   - operands: the two sides of each - and / exchanged;
   and in the data the C brings along, every one of them:
   - value: each number of the initialisers changed by one;
   - string: each string with its first letter changed, its last, one more, one less, and cut
     by a NUL;
   and in each name the object has, as if the generator had taken it for the right one:
   - underscore: one more, or the one it has left out;
   - case: small letters for capitals and the other way round, of a cdecl name;
   - convention: pascal for cdecl, or cdecl for pascal.
3. The judge alone, without the decompiler: PAIRS and NAMED below, C written by hand
   for a function, right and wrong; and each function of tests/decompile/init.c as it is written
   there, which has to be exact, and with each value and string of it wrong, which must not.
   And objects changed after the compiler: the right C against its own object with each fixup of
   the emulator made another one, or left out, and each byte of each constant of the 8087 changed
   in one bit.
4. A function gives the same text in an Object of its own, and in one that was asked for all the
   functions of its file before, first in order, then in reverse.  And the same verdict from an
   object without groups, as those made from an EXE are; and INCOMPLETE, and nothing raised, for
   one whose frame is not TCC's.
5. Small files made at random (always the same ones), calls that are given strings and addresses
   of variables: what the C has for each is compared with the source it was made from.  Two things
   an object does not show are counted apart, and may not grow: see LOST.
6. The same with sums of numbers of mixed types: the C has to be exact, and to compute what the
   source does, for several values of the variables.  See REAL.
7. Parts of arrays and structs of numbers, which something else in the file indexes or points to:
   none may be given as a constant (PARTS, and files made at random, tables()).
8. Two objects joined in one, the strings of the first in the middle of its data, with the list of
   where strings begin, without it, and with wrong ones (JOINED, and files made at random).
9. Each file of tests/decompile as one C file (tools/whole.py): the same object if every function
   is exact, or what `/* whole: FUNCTIONS externals */` says; and faults planted in it (AMISS),
   which may not pass as the same object:
   - initialiser: a number of a variable's value changed by one;
   - order: two variables with a value exchanged;
   - public: `static` taken from a variable or a function, or given to a public one;
   - moved: two functions exchanged;
   - prototype: another type for the first argument or for the result of a function outside;
   - merged: a string of a function made the same as another of the file;
   - size: a variable without a value that is longer by one element.
   And the joined objects of 8 have to be told by their name, JOINED.
   Programs of two files with their variables named by address, as in an EXE (renamed()): each
   file asks new names, as few as can be, the maps join, with the joined map each is its object
   again, and with a wrong one, a name missing, two exchanged or two made one, it is not.
   With cgen.BY_USE off the text is the same but for the names (old_names()).
   A function without __emit__ in its source is never taken for assembler (Func.foreign), nor
   any of NATIVE.  And
   each kind of declaration in the file is spoiled (broken()), once as it is and once in all its
   forms: the functions that do not use it must be as exact as before.
10. The compiles that are not made.  Pairs of texts with an int for an unsigned (SIGNS): where
   kinds.same calls them one, TCC makes one object of the two; and each place where TCC reads the
   sign is there once read and once not.  Texts that TCC cannot take, and ones like them that it
   takes (_refusals): Gen.refusal says so of none that compiles.  And said.c, where a type of
   the library is on what the file itself declares: its whole file must have the header also
   when no function asks for one (bare_whole).
11. Functions that have to end (ends).  Long expressions (LONG) and invented assembler where paths
   with other things in a register go on at one chain of ifs (chained): twice the length may take
   five times the steps of work (lift.Work), no more, and all of them a small part of the most
   there may be; one whose text doubles with each instruction (doubled) ends as well.  An error
   put in the tools for one function is its verdict, with its place, and the others of the object
   and the whole file lose nothing; nor by one that has no ret (ruined).  A type of the others
   that is wrong is left out alone, and the rest of what reads better stays (misled).  And the
   steps are the same in each run, whatever order the sets have in it (seeded).
   And no function of 1 may meet an error of the tools' own (Result.faults), whatever its verdict.

    python3 tools/deccheck.py [--files REGEX] [--func REGEX] [--budget N] [--jobs N] [-v]"""
import argparse
import bisect
import collections
import itertools
import multiprocessing as mp
import os
import random
import re
import struct
import subprocess
import sys
import time
import types
from fractions import Fraction
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import cgen  # noqa: E402
import decompile  # noqa: E402
import kinds as signed  # noqa: E402
import lift  # noqa: E402
import objview  # noqa: E402
import style  # noqa: E402
import whole  # noqa: E402

TESTS = HERE.parent / "tests" / "decompile"
FAILED = "errors in Compile"                 # the compiler's last line then
FAULTS = ("constant", "branch", "symbol", "callee", "reach", "parameter", "value", "string",
          "interrupt", "register", "port", "machine", "flag", "outside",
          "number", "size", "relation", "operands",
          "underscore", "case", "convention")

# (what, the original file, C proposed for its function f, is it exact?).  A string of the C may
# not stand for a place that only looks like it as far as the first NUL.
HEAD = "extern void show(char *);\nextern void use(void *);\n"
REAL_HEAD = "extern double d, e; extern float r; extern long double q; extern int i; " \
    "extern unsigned u; extern long w; "
PAIRS = [
    ("the same string", 'void f(void) { show("ab"); }', 'void f(void) { show("ab"); }', True),
    ("another string", 'void f(void) { show("ab"); }', 'void f(void) { show("ac"); }', False),
    ("a string with a NUL inside", 'void f(void) { show("ab\\0cd"); }',
     'void f(void) { show("ab\\0cd"); }', True),
    ("another after the NUL", 'void f(void) { show("ab\\0cd"); }',
     'void f(void) { show("ab\\0ce"); }', False),
    ("cut at the NUL", 'void f(void) { show("ab\\0cd"); }', 'void f(void) { show("ab"); }', False),
    ("more after the NUL", 'void f(void) { show("ab"); show("x"); }',
     'void f(void) { show("ab\\0cd"); show("x"); }', False),
    ("two strings exchanged", 'void f(void) { show("ab"); show("cd"); }',
     'void f(void) { show("cd"); show("ab"); }', False),
    ("the empty string", 'void f(void) { show(""); }', 'void f(void) { show(""); }', True),
    ("\"\" for a static without a value", 'static char s; void f(void) { show(&s); }',
     'void f(void) { show(""); }', False),
    ("\"\" for a table that begins with 0", 'static char s[3] = { 0, 5, 6 }; '
     'void f(void) { show(s); }', 'void f(void) { show(""); }', False),
    ("a string for a public", 'char s[] = "ab"; void f(void) { show(s); }',
     'void f(void) { show("ab"); }', False),
    ("a string for a variable another function writes", 'static char s[] = "ab"; '
     'void f(void) { show(s); } void g(void) { s[1] = 0; }', 'void f(void) { show("ab"); }', False),
    ("the last byte of a copy", 'void f(void) { char t[7] = { 0, 1, 2, 3, 4, 5, 6 }; use(t); }',
     'void f(void) { char t[7] = { 0, 1, 2, 3, 4, 5, 7 }; use(t); }', False),
    ("the second word of a copy of two", 'void f(void) { int t[2] = { 0, 5 }; use(t); }',
     'void f(void) { int t[2] = { 0, 6 }; use(t); }', False),
    ("a string an initialiser points to",
     'void f(void) { char *t[3] = { 0, "ab", "cd" }; use(t); }',
     'void f(void) { char *t[3] = { 0, "ab", "ce" }; use(t); }', False),
    ("the same initialiser", 'void f(void) { char *t[3] = { 0, "ab", "cd" }; use(t); }',
     'void f(void) { char *t[3] = { 0, "ab", "cd" }; use(t); }', True),
    ("a near call", 'void near g(void); void f(void) { g(); }',
     'void near g(void); void f(void) { g(); }', True),
    ("another near function", 'void near g(void); void f(void) { g(); }',
     'void near h(void); void f(void) { h(); }', False),
    ("far for near", 'void near g(void); void f(void) { g(); }',
     'void far g(void); void f(void) { g(); }', False),
    ("near for far", 'void far g(void); void f(void) { g(); }',
     'void near g(void); void f(void) { g(); }', False),
    ("a near function for a far one", 'void far f(void) { show("ab"); }',
     'void near f(void) { show("ab"); }', False),
    ("the second parameter", 'int f(int a, int b) { return b; }',
     'int f(int a, int b) { return b; }', True),
    ("the first one for it", 'int f(int a, int b) { return b; }',
     'int f(int a, int b) { return a; }', False),
    ("the parameters of a near function", 'int near f(int a, int b) { return b; }',
     'int far f(int a, int b) { return b; }', False),
    ("DS loaded on the way in", 'void far _loadds f(void) { show("ab"); }',
     'void far _loadds f(void) { show("ab"); }', True),
    ("DS not loaded", 'void far _loadds f(void) { show("ab"); }',
     'void far f(void) { show("ab"); }', False),
    ("another segment register", 'void f(void) { use((void *)0); _AX = _DS; }',
     'void f(void) { use((void *)0); _AX = _ES; }', False),
    ("the same constant", REAL_HEAD + "void f(void) { d = 0.1; }",
     REAL_HEAD + "void f(void) { d = 0.1; }", True),
    ("its last bit", REAL_HEAD + "void f(void) { d = 0.1; }",
     REAL_HEAD + "void f(void) { d = 0.10000000000000002; }", False),
    ("a float for a double", REAL_HEAD + "void f(void) { d = 0.1; }",
     REAL_HEAD + "void f(void) { d = 0.1f; }", False),
    ("a double for a float", REAL_HEAD + "void f(void) { d = 0.1f; }",
     REAL_HEAD + "void f(void) { d = 0.1; }", False),
    ("the last bit of a float", REAL_HEAD + "void f(void) { r = 0.1; }",
     REAL_HEAD + "void f(void) { r = 0.1000000164; }", False),
    ("another way to write a float", REAL_HEAD + "void f(void) { r = 0.1; }",
     REAL_HEAD + "void f(void) { r = 0.1f; }", True),
    ("a long double for a double", REAL_HEAD + "void f(void) { q = 0.1; }",
     REAL_HEAD + "void f(void) { q = 0.1L; }", False),
    ("the last bit of a long double", REAL_HEAD + "void f(void) { q = 0.5L; }",
     REAL_HEAD + "void f(void) { q = 0.5000000000000000001L; }", False),
    ("another sign", REAL_HEAD + "void f(void) { d = 2.5; }",
     REAL_HEAD + "void f(void) { d = -2.5; }", False),
    ("a constant for a static kept as no constant is",
     REAL_HEAD + "void f(void) { static double k = 2.5; d = k; }",
     REAL_HEAD + "void f(void) { d = 2.5; }", False),
    ("a constant for a static whose address is taken",
     REAL_HEAD + "static double v = 0.1; void f(void) { d = v; } void h(void) { use(&v); }",
     REAL_HEAD + "void f(void) { d = 0.1; }", False),
    ("a constant for a float whose address is taken before",
     REAL_HEAD + "static float v = 0.1; void h(void) { use(&v); } void f(void) { r = v; }",
     REAL_HEAD + "void f(void) { r = 0.1; }", False),
    ("a constant for a static that data points to",
     REAL_HEAD + "static double v = 0.1; double *p = &v; void f(void) { d = v; }",
     REAL_HEAD + "void f(void) { d = 0.1; }", False),
    ("a constant for a static before a public",
     REAL_HEAD + "static double v = 0.1; double z = 5.5; void f(void) { d = v; }",
     REAL_HEAD + "void f(void) { d = 0.1; }", False),
    ("a constant for a member of an indexed array",
     REAL_HEAD + "static struct { int n; double x; } t[2] = { { 1, 0.1 }, { 2, 0.3 } }; "
     "void f(void) { d = t[1].x; } void h(void) { i = t[u].n; }",
     REAL_HEAD + "void f(void) { d = 0.3; }", False),
    ("a constant after a static that is read, and among strings",
     REAL_HEAD + "static int v = 3; void h(void) { i = v; show(\"ab\"); } "
     "void f(void) { d = 0.1; } void k(void) { show(\"c\"); }",
     REAL_HEAD + "void f(void) { d = 0.1; }", True),
    ("a variable of another size", REAL_HEAD + "void f(void) { d = r; }",
     REAL_HEAD + "void f(void) { r = d; }", False),
    ("the sides of a difference", REAL_HEAD + "void f(void) { d = d - e; }",
     REAL_HEAD + "void f(void) { d = e - d; }", False),
    ("the sides of a quotient", REAL_HEAD + "void f(void) { d = r / e; }",
     REAL_HEAD + "void f(void) { d = e / r; }", False),
    ("less for less or equal", REAL_HEAD + "void f(void) { if (d <= e) d = 0; }",
     REAL_HEAD + "void f(void) { if (d < e) d = 0; }", False),
    ("less for greater", REAL_HEAD + "void f(void) { if (d > e) d = 0; }",
     REAL_HEAD + "void f(void) { if (d < e) d = 0; }", False),
    ("a conversion left out", REAL_HEAD + "void f(void) { d = (int)e; }",
     REAL_HEAD + "void f(void) { d = e; }", False),
    ("a conversion through an integer", REAL_HEAD + "void f(void) { d = r; }",
     REAL_HEAD + "void f(void) { d = (int)r; }", False),
    ("a signed conversion", REAL_HEAD + "void f(void) { d = u; }",
     REAL_HEAD + "void f(void) { d = (int)u; }", False),
    ("an unsigned one", REAL_HEAD + "void f(void) { d = i; }",
     REAL_HEAD + "void f(void) { d = (unsigned)i; }", False),
    ("a signed conversion of a long", REAL_HEAD + "void f(void) { d = (unsigned long)w; }",
     REAL_HEAD + "void f(void) { d = w; }", False),
    ("a double as two longs", REAL_HEAD + "void f(void) { d = e; }",
     REAL_HEAD + "void f(void) { ((long *)&d)[0] = ((long *)&e)[0]; "
     "((long *)&d)[1] = ((long *)&e)[1]; }", False),
    ("a float as a long", REAL_HEAD + "void f(void) { r = 1.5; }",
     REAL_HEAD + "void f(void) { *(long *)&r = 1069547520L; }", False),
    ("a long as a float", REAL_HEAD + "void f(void) { w = 1069547520L; }",
     REAL_HEAD + "void f(void) { *(float *)&w = 1.5; }", False),
]

# The same with options of their own, and what the C's names stand for in the original, as the
# generator would say it: {C name: (symbol, offset)}.  The linker joins by the object's names.
OWN = {"f": ("_f", 0)}
OWNP = {"f": ("F", 0)}
SEGMENT = "static int far t; void f(void) { _AX = (unsigned)(void _seg *)(void far *)&t; }"
TABLE = 'extern void show(char *); char t[12] = "hello world"; '
TABLE_X = "extern void show(char *); extern char t[]; "
SHOW = ("_show", 0)
LES = "void __emit__(); void f(char far *p) { __emit__(%s, 0x56, 4); }"
PAIR = "extern void show(void *); struct s { int a, b; }; "
HUGE_T = "extern int t[]; int t[3] = { 7, 9, 2 }; "      # by its segment, and by DS as t[i]
HUGE_F = "int *f(int i) { t[i] = 1; return t; }"
HUGE_N = {**OWN, "t": ("_t", 0)}
HUGE_V = "int f(void) { return v; }"
NAMED = [
    ("a cdecl name", "-mm -p", "extern int cdecl v; void f(void) { v = 1; }",
     "extern int cdecl v; void f(void) { v = 1; }", {**OWNP, "v": ("_v", 0)}, True),
    ("no cdecl", "-mm -p", "extern int cdecl v; void f(void) { v = 1; }",
     "extern int v; void f(void) { v = 1; }", {**OWNP, "v": ("_v", 0)}, False),
    ("cdecl for pascal", "-mm -p", "extern void v(void); void f(void) { v(); }",
     "extern void cdecl v(void); void f(void) { v(); }", {**OWNP, "v": ("V", 0)}, False),
    ("pascal for cdecl", "-mm", "extern void v(void); void f(void) { v(); }",
     "extern void pascal v(void); void f(void) { v(); }", {**OWN, "v": ("_v", 0)}, False),
    ("another case", "-mm", "extern void Ab(int); void f(void) { Ab(1); }",
     "extern void ab(int); void f(void) { ab(1); }", {**OWN, "ab": ("_Ab", 0)}, False),
    ("another case of a pascal name", "-mm -p", "extern void Ab(int); void f(void) { Ab(1); }",
     "extern void ab(int); void f(void) { ab(1); }", {**OWNP, "ab": ("AB", 0)}, True),
    ("a name with its underscore, -u-", "-mm -p -u-",
     "extern void cdecl _AB(int); void f(void) { _AB(1); }",
     "extern void cdecl _AB(int); void f(void) { _AB(1); }", {**OWNP, "_AB": ("_AB", 0)}, True),
    ("a missing underscore, -u-", "-mm -p -u-",
     "extern void cdecl _AB(int); void f(void) { _AB(1); }",
     "extern void cdecl AB(int); void f(void) { AB(1); }", {**OWNP, "AB": ("_AB", 0)}, False),
    ("a missing underscore, a variable", "-mm -u-", "extern int _v; void f(void) { _v = 1; }",
     "extern int v; void f(void) { v = 1; }", {"f": ("f", 0), "v": ("_v", 0)}, False),
    ("pascal for cdecl, the function", "-mm", "void f(void) { use(0); }",
     "void pascal f(void) { use(0); }", OWN, False),
    ("another case, the function", "-mm", "void f(void) { use(0); }",
     "void F(void) { use(0); }", {"F": ("_f", 0)}, False),
    ("a missing underscore, the function", "-mm -u-", "void _f(void) { use(0); }",
     "void f(void) { use(0); }", {"f": ("_f", 0)}, False),
    ("a name for a static", "-mm -p", "static int s; void f(void) { s = 1; }",
     "extern int s_0; void f(void) { s_0 = 1; }", {**OWNP, "s_0": ("@_BSS", 0)}, True),
    ("another variable's name for a static", "-mm -p",
     "extern int v; static int s; void f(void) { s = 1; } void g(void) { v = 1; }",
     "extern int v; void f(void) { v = 1; }", {**OWNP, "v": ("@_BSS", 0)}, False),
    ("one name in the object for two statics", "-mm -p",
     "static int s, t; void f(void) { s = 1; t = 1; }",
     "extern int v, V; void f(void) { v = 1; V = 1; }",
     {**OWNP, "v": ("@_BSS", 0), "V": ("@_BSS", 2)}, False),
    ("the segment of far data", "-mm", SEGMENT, SEGMENT, OWN, True),
    ("another segment of far data", "-mm", "#pragma option -zEONE\n" + SEGMENT,
     "#pragma option -zETWO\n" + SEGMENT, OWN, False),
    ("the same one", "-mm", "#pragma option -zEONE\n" + SEGMENT,
     "#pragma option -zEONE\n" + SEGMENT, OWN, True),
    ("far data for the file's own", "-mh", "#pragma option -zEONE_DATA\n" + SEGMENT,
     "#pragma option -zETWO_DATA\n" + SEGMENT, OWN, False),
    ("a string past a table, by name", "-mc -G", TABLE + 'void f(void) { show("LEFT"); }',
     TABLE_X + "void f(void) { show(&t[12]); }", {**OWN, "t": ("_t", 0), "show": SHOW}, False),
    ("the string itself", "-mc -G", TABLE + 'void f(void) { show("LEFT"); }',
     TABLE_X + 'void f(void) { show("LEFT"); }', {**OWN, "t": ("_t", 0), "show": SHOW}, True),
    ("one letter, by name", "-ms", TABLE + 'void f(void) { show("C"); }',
     TABLE_X + "void f(void) { show(&t[12]); }", {**OWN, "t": ("_t", 0), "show": SHOW}, False),
    ("the second of two, by name", "-mc -G", TABLE + 'void f(void) { show(""); show("C"); }',
     TABLE_X + 'void f(void) { show(""); show(&t[13]); }',
     {**OWN, "t": ("_t", 0), "show": SHOW}, False),
    ("the first of two, empty, by name", "-mc -G", TABLE +
     'void f(void) { show(""); show("C"); }',
     TABLE_X + 'void f(void) { show(&t[12]); show("C"); }',
     {**OWN, "t": ("_t", 0), "show": SHOW}, False),
    ("a static with text past a table, by name", "-mc -G",
     TABLE + 'static char s[] = "abc"; int n = 5; void f(void) { show(s); }',
     TABLE_X + "void f(void) { show(&t[12]); }", {**OWN, "t": ("_t", 0), "show": SHOW}, False),
    ("a place inside a table", "-mc -G", TABLE + "void f(void) { show(&t[6]); }",
     TABLE_X + "void f(void) { show(&t[6]); }", {**OWN, "t": ("_t", 0), "show": SHOW}, True),
    ("one letter past a char, by name", "-mc -G",
     'extern void show(char *); char t = 120; void f(void) { show("C"); }',
     TABLE_X + "void f(void) { show(&t[1]); }", {**OWN, "t": ("_t", 0), "show": SHOW}, False),
    ("the first string after a number, by name, -d", "-mc -G -O -d",
     'extern void show(char *); int t = 388; void f(void) { show("a b"); show(""); }',
     TABLE_X + "void f(void) { show(&t[2]); show(&t[5]); }",
     {**OWN, "t": ("_t", 0), "show": SHOW}, False),
    ("two strings for one inside the other", "-mm -G -O -Z",
     'extern void show(char *); static int n = 757; static char s[2] = { 65, 66 }; '
     'void f(void) { show(s); show("%d"); }',
     'extern void show(char *); void f(void) { show("AB%d"); show("%d"); }',
     {**OWN, "show": SHOW}, False),
    ("a table without a NUL and a string", "-mm -G -O -Z",
     'extern void show(char *); static int n = 757; static char s[2] = { 65, 66 }; '
     'void f(void) { show(s); show("%d"); }', 'extern void show(char *); extern char data_2[]; '
     'void f(void) { show(data_2); show("%d"); }',
     {**OWN, "data_2": ("@_DATA", 2), "show": SHOW}, True),
    ("a string twice for one table", "-mm",
     'extern void show(char *); static char s[] = "ab"; void f(void) { show(s); show(s); }',
     'extern void show(char *); void f(void) { show("ab"); show("ab"); }',
     {**OWN, "show": SHOW}, False),
    ("one string for two tables, -d", "-mm -d", 'extern void show(char *); static char s[] = "ab", '
     't[] = "ab"; void f(void) { show(s); show(t); }',
     'extern void show(char *); void f(void) { show("ab"); show("ab"); }',
     {**OWN, "show": SHOW}, False),
    ("a table that ends in a string written before, -d", "-mc -G -O -d",
     'extern void show(char *); static char s[1] = { 68 }; '
     'void f(void) { show("b"); show(s); }',
     'extern void show(char *); void f(void) { show("b"); show("Db"); }',
     {**OWN, "show": SHOW}, False),
    ("a variable inside a string, -d", "-mc -G -O -d",
     'extern void show(char *); static char s[1] = { 68 }; '
     'void f(void) { show("b"); show(s); }', 'extern void show(char *); extern char data_1[]; '
     'void f(void) { show(data_1); show("Db"); }',
     {**OWN, "data_1": ("@_DATA", 1), "show": SHOW}, False),
    ("a string before a variable", "-mc", 'extern void show(char *); static char s[] = "ab"; '
     'static char t[] = "cd"; void f(void) { show(s); show(t); }',
     'extern void show(char *); extern char data_3[]; '
     'void f(void) { show("ab"); show(data_3); }',
     {**OWN, "data_3": ("@_DATA", 3), "show": SHOW}, False),
    ("a string and its end, -d", "-mc -d",
     'extern void show(char *); void f(void) { show("abc"); show("bc"); show(""); }',
     'extern void show(char *); void f(void) { show("abc"); show("bc"); show(""); }',
     {**OWN, "show": SHOW}, True),
    ("the end first, with the whole in a function before, -d", "-mc -d",
     'extern void show(char *); void g(void) { show("abc"); } '
     'void f(void) { show("bc"); show("abc"); }',
     'extern void show(char *); void f(void) { show("bc"); show("abc"); }',
     {**OWN, "show": SHOW}, True),
    ("the whole first, with the end in a function before, -d", "-mc -d",
     'extern void show(char *); void g(void) { show("bc"); } '
     'void f(void) { show("abc"); show("bc"); }',
     'extern void show(char *); void f(void) { show("abc"); show("bc"); }',
     {**OWN, "show": SHOW}, True),
    ("a string over the next function's", "-mc", 'extern void show(char *); '
     'void f(void) { show("half"); } void g(void) { show("q"); }',
     'extern void show(char *); void f(void) { show("half\\0q"); }', {**OWN, "show": SHOW}, False),
    ("a string over a table's", "-mc", 'extern void show(char *); '
     'void f(void) { show("half"); } char *t[] = { "q", "r" };',
     'extern void show(char *); void f(void) { show("half\\0q"); }', {**OWN, "show": SHOW}, False),
    ("a string with a NUL inside, then the next function's", "-mc", 'extern void show(char *); '
     'void f(void) { show("half\\0q"); } void g(void) { show("q"); }',
     'extern void show(char *); void f(void) { show("half\\0q"); }', {**OWN, "show": SHOW}, True),
    ("a string over an older one, -d", "-mc -d", 'extern void show(char *); '
     'static char s[] = "half"; void g(void) { show("q"); } void f(void) { show(s); }',
     'extern void show(char *); void f(void) { show("half\\0q"); }', {**OWN, "show": SHOW}, False),
    ("a string whose end the next function has, -d", "-mc -d", 'extern void show(char *); '
     'void f(void) { show("half\\0q"); } void g(void) { show("q"); }',
     'extern void show(char *); void f(void) { show("half\\0q"); }', {**OWN, "show": SHOW}, True),
    ("the halves of a struct from two places", "-mc", PAIR + "static int p = 5, q = 9, r = 6; "
     "void f(void) { struct s t; _AX = r; _DX = p; t.a = _DX; t.b = _AX; show(&t); }",
     PAIR + "void f(void) { struct s t = { 5, 6 }; show(&t); }", {**OWN, "show": SHOW}, False),
    ("the halves of a struct", "-mc", PAIR + "static int p = 5, q = 6, r = 6; "
     "void f(void) { struct s t = { 5, 6 }; show(&t); }",
     PAIR + "void f(void) { struct s t = { 5, 6 }; show(&t); }", {**OWN, "show": SHOW}, True),
    ("lds for les", "-mc", LES % "0xC4", LES % "0xC5", OWN, False),
    ("les for lds", "-mc", LES % "0xC5", LES % "0xC4", OWN, False),
    ("lds", "-mc", LES % "0xC5", LES % "0xC5", OWN, True),
    ("DS for ES", "-mc", "void f(char far *p) { _DS = (unsigned)(void _seg *)p; }",
     "void f(char far *p) { _ES = (unsigned)(void _seg *)p; }", OWN, False),
    ("a function's segment for far data", "-mm", SEGMENT,
     "void f(void) { _AX = (unsigned)(void _seg *)(void far *)f; }", OWN, False),
    ("a function for an array", "-mc", "extern int t[]; void by(int near *); "
     "void f(void) { by((int near *)t); }", "extern int near t(); void by(int near *); "
     "void f(void) { by((int near *)t); }", {**OWN, "t": ("_t", 0), "by": ("_by", 0)}, False),
    ("an array's near address in far data", "-mc", "extern int t[]; void by(int near *); "
     "void f(void) { by(t); }", "extern int t[]; void by(int near *); "
     "void f(void) { by((int near *)t); }", {**OWN, "t": ("_t", 0), "by": ("_by", 0)}, True),
] + [
    # a variable that the C has where the object shows a string says nothing of the string
    (what, opts, 'extern void show(char *); void f(void) { show("abc"); }',
     f"extern void show(char *); {has} void f(void) {{ show(x); }}",
     {**OWN, "show": SHOW, "x": (data, 0)}, False)
    for opts, data in (("-ms", "@_DATA"), ("-mc -G -O", "@_DATA"), ("-ml", "@_DATA"),
                       ("-ms -zRMINE", "@MINE"), ("-mm -zRMINE", "@MINE"), ("-mh", "@T_DATA"),
                       ("-mh -G -O -Z", "@T_DATA"))
    for what, has in (("an array of the file for a string", "extern char x[];" if opts[:3] != "-mh"
                       else "extern char near x[];"),
                      ("an empty array for a string", "char x[1];"),
                      ("a static one", "static char x[1];"),
                      ("a table with its text", 'char x[] = "abc";'))
] + [
    ("a string of -zR", "-ms -zRMINE", 'extern void show(char *); void f(void) { show("abc"); }',
     'extern void show(char *); void f(void) { show("abc"); }', {**OWN, "show": SHOW}, True),
    ("another string of -zR", "-ms -zRMINE", 'extern void show(char *); void f(void) '
     '{ show("abc"); }', 'extern void show(char *); void f(void) { show("abd"); }',
     {**OWN, "show": SHOW}, False),
    ("a string, huge", "-mh", 'extern void show(char *); void f(void) { show("abc"); }',
     'extern void show(char *); void f(void) { show("abc"); }', {**OWN, "show": SHOW}, True),
    ("another string, huge", "-mh", 'extern void show(char *); void f(void) { show("abc"); }',
     'extern void show(char *); void f(void) { show("ab"); }', {**OWN, "show": SHOW}, False),
    ("a table of the file with its values", "-mh", HUGE_T + HUGE_F, HUGE_T + HUGE_F, HUGE_N, True),
    ("a table of the file with another value", "-mh", HUGE_T + HUGE_F,
     HUGE_T.replace("9", "8") + HUGE_F, HUGE_N, False),
    ("a table of the file, empty", "-mh", HUGE_T + HUGE_F, HUGE_T.split("=")[0] + "; " + HUGE_F,
     HUGE_N, False),
    ("one's own by its segment, as an external", "-mh", "extern int v; int v; " + HUGE_V,
     "extern int v; " + HUGE_V, {**OWN, "v": ("_v", 0)}, True),
    ("one's own by its segment, near", "-mh", "extern int v; int v; " + HUGE_V,
     "extern int near v; " + HUGE_V, {**OWN, "v": ("_v", 0)}, False),
    ("one's own by DS, near", "-mh", "int v; " + HUGE_V, "extern int near v; " + HUGE_V,
     {**OWN, "v": ("_v", 0)}, True),
    ("one's own by DS, by its segment", "-mh", "int v; " + HUGE_V, "extern int v; " + HUGE_V,
     {**OWN, "v": ("_v", 0)}, False),
    ("a near external, far", "-mh", "extern int near v; " + HUGE_V, "extern int v; " + HUGE_V,
     {**OWN, "v": ("_v", 0)}, False),
    ("a far external for one's own", "-mh", "extern int v, w; int v; " + HUGE_V,
     "extern int w; int f(void) { return w; }", {**OWN, "w": ("_w", 0)}, False),
]
# under -Y the offset of a far function is of another kind than a variable's (omfwrite.c:491-496)
KIND = {"a far function": "extern void far v();", "a far variable": "extern char far v[];",
        "a near function": "extern void near v();"}
SHOWN = " extern void show(void far *); void f(void) { show(v); }"
NAMED += [(f"{a}, as {b}", opts, x + SHOWN, y + SHOWN, {**OWN, "v": ("_v", 0), "show": SHOW},
           (a == "a far function") == (b == "a far function"))
          for opts in ("-ml -Y", "-mm -Y -G -O", "-mh -Y", "-mh -Y -G -O -Z")
          for a, x in KIND.items() for b, y in KIND.items()]
NAMED += [(f"a variable's address, {what}", opts, "extern char far v[]; void f(void) { show(v); }",
           f"extern {how}; void f(void) {{ show(v); }}", {**OWN, "v": ("_v", 0), "show": SHOW},
           False) for opts in ("-ml -Y", "-mh -Y")
          for what, how in (("as a function's without a prototype", "v()"),)]


def body_at(text):
    """where the body of the last function begins"""
    return text.rindex("\n{\n") + 3


def outside_strings(text, start):
    """text from start with what is inside quotes and comments blanked out, the same length"""
    return re.sub(r'"(?:\\.|[^"\\])*"|/\*.*?\*/', lambda m: " " * len(m[0]), text[start:],
                  flags=re.S)


def wrong_constant(text):
    at = body_at(text)
    body = outside_strings(text, at)
    for m in re.finditer(r"(?<![\w.])(0x[0-9A-Fa-f]+|\d+)(?=[UL]*\b)", body):
        line = body[body.rfind("\n", 0, m.start()) + 1:m.start()]
        if line.endswith("(void)"):
            continue                         # (void)0: no code comes from it
        if re.match(r"\s*(struct|char|int|long|unsigned|register)\b.*$", line) and \
                "=" not in line:
            continue                         # the size of an array: not always in the bytes
        n = int(m[1], 0)
        return text[:at + m.start()] + str(n + 1 if n != 0xFFFF else n - 1) + \
            text[at + m.end():]
    return None


def wrong_branch(text):
    at = body_at(text)
    body = outside_strings(text, at)
    for m in re.finditer(r"\b(if|while|for) \(", body):
        a = m.end()
        depth, p, semis = 1, a, []
        while depth and p < len(body):
            depth += {"(": 1, ")": -1}.get(body[p], 0)
            if body[p] == ";" and depth == 1:
                semis.append(p)
            p += 1
        b = p - 1
        if m[1] == "for":
            if len(semis) != 2 or not body[semis[0] + 1:semis[1]].strip():
                continue
            a, b = semis[0] + 1, semis[1]
        c = text[at + a:at + b].strip()
        return f"{text[:at + a]} !({c}){text[at + b:]}"
    return None


def wrong_symbol(text):
    at = body_at(text)
    head, body = text[:at], outside_strings(text, at)
    for m in re.finditer(r"^extern [^\n]*?\b(\w+)(\[\]|\([^\n]*\))?;$", head, re.M):
        name = m[1]
        use = re.search(rf"(?<!\.)(?<!->)\b{name}\b", body)
        if not use:
            continue
        other = m[0].replace(name, name + "_x")
        text = text[:at + use.start()] + name + "_x" + text[at + use.end():]
        return text[:m.end()] + "\n" + other + text[m.end():]
    return None


def wrong_callee(text):
    at = body_at(text)
    head, body = text[:at], outside_strings(text, at)
    for m in re.finditer(r"^(?!struct|#)(?:extern )?[^\n]*?\bnear (?:cdecl |pascal )?(\w+)"
                         r"\([^\n]*\)(;|(?= \{))", head, re.M):
        name = m[1]
        use = re.search(rf"(?<!\.)(?<!->)\b{name}\(", body)
        if use:
            other = m[0].replace(name, name + "_x").rstrip(";") + ";"
            return text[:m.start()] + other + "\n" + text[m.start():at + use.start()] + \
                name + "_x" + text[at + use.start() + len(name):]
    return None


def wrong_reach(text):
    """a text for each function whose near is taken away or that gets one; in a model with near
    code the word changes nothing, so the caller asks for it only in the others"""
    at = body_at(text)
    head, out = text[:at], []
    for m in re.finditer(r"^(?!struct|#|typedef|    )[^\n;=]*?\b(\w+)\([^\n]*\)", head, re.M):
        line = m[0]
        name = m.start(1) - m.start()
        words = line[:name]
        if "_loadds" in words or "odd_size" in line or "(*" in line:
            continue
        if re.search(r"\bnear\b", words):
            new = re.sub(r"\bnear ", "", words) + line[name:]
        elif re.search(r"\bfar (cdecl |pascal )?$", words):
            new = re.sub(r"\bfar ((?:cdecl |pascal )?)$", r"near \1", words) + line[name:]
        else:
            new = re.sub(r"((?:cdecl |pascal )?)$", r"near \1", words, count=1) + line[name:]
        out.append(text[:m.start()] + new + text[m.end():])
    return out


def own_names(text):
    """(the parameters, the locals) of the one function of a text"""
    at = body_at(text)
    sig = text[:at].rstrip("{\n").split("\n")[-1]
    head = text[at:].strip("{\n").split("\n\n")[0]
    return set(re.findall(r"[(,] *[^,()]*[ *](\w+)(?=[,)])", sig)), \
        set(re.findall(r"(?m)^    [\w ]+[ *](\w+)(?:\[\w*\])*(?: = [^;]*)?;$", head))


def by_place(text, frame):
    """a text with the names that its variables have by their place: the tests know no others"""
    def old(m):
        at = frame.get(m[0])
        return m[0] if at is None else at.replace("bp+", "arg_").replace("bp-", "loc_") + \
            "_" * (at[:2] != "bp")
    return re.sub(r"(?<![\w.>\"])(?<!struct )[A-Za-z_]\w*", old, text)


def wrong_parameter(text):
    at = body_at(text)
    body = outside_strings(text, at)
    sig = text[:at].rstrip("{\n").split("\n")[-1]
    names = {}
    for d in re.findall(r"[(,] *([^,()]*[ *])(\w+)(?=[,)])", sig):
        names.setdefault(d[0].replace("register ", "").strip(), []).append(d[1])
    for same in names.values():
        for a, b in zip(same, same[1:]):
            use = re.search(rf"\b{a}\b", body)
            if use:
                return text[:at + use.start()] + b + text[at + use.end():]
    return None


def wrong_values(text):
    """a text for each number inside the braces of an initialiser"""
    at = body_at(text)
    body = outside_strings(text, at)
    out = []
    for d in re.finditer(r"= (\{[^;]*\});", body):
        for m in re.finditer(r"(?<![\w.])(0x[0-9A-Fa-f]+|\d+)(?=[UL]*\b)", d[1]):
            a = at + d.start(1) + m.start()
            out.append(text[:a] + str(int(m[1], 0) ^ 1) + text[a + len(m[1]):])
    return out


def wrong_strings(text):
    out = []
    for m in re.finditer(r'"((?:\\.|[^"\\])*)"', text[body_at(text):]):
        parts = re.findall(r"\\[0-7]{3}|\\.|[^\\]", m[1])
        new = [parts + ["q"], parts + ["\\0", "q"]]
        if parts:
            other = ["r" if c == "q" else "q" for c in (parts[0], parts[-1])]
            new += [[other[0]] + parts[1:], parts[:-1] + [other[1]], parts[:-1]]
        at = body_at(text) + m.start(1)
        out += [text[:at] + "".join(p) + text[at + len(m[1]):] for p in new]
    return out


def each(pattern, change):
    """a fault for each place of the body that the pattern finds"""
    def many(text):
        at = body_at(text)
        body = outside_strings(text, at)
        out = [text[:at + m.start()] + new + text[at + m.end():]
               for m in re.finditer(pattern, body) for new in change(m)]
        return [t for t in out if t != text]
    return many


OTHER = {"_AX": "_BX", "_BX": "_CX", "_CX": "_DX", "_DX": "_AX", "_SI": "_DI", "_DI": "_SI",
         "_AL": "_AH", "_AH": "_AL", "_BL": "_BH", "_BH": "_BL", "_CL": "_DL", "_CH": "_CL",
         "_DL": "_DH", "_DH": "_CL", "_ES": "_DS", "_DS": "_ES", "_BP": "_SI"}


def next_number(m):
    return [f"{m[1]}{int(m[2], 0) + 1 & 0xFFFF}"]


def wrong_outside(d, text, names):
    """[(text, names)]: each string that the function takes the address of, as if it were part of
    the public before it"""
    ob, f, out = d.f.ob, d.f, []
    for x in f.ins:
        for _, _, kind, v in x.parts:
            if kind != "fix" or v[1] == "s" or v[0][0] not in "SG" or v[0][1] not in ob.pubs or \
                    f.symbol(v[0])[0] != "@":
                continue
            seg, off = v[0][1], v[0][2]
            data = bytes(ob.obj.segments[seg])
            raw = data[off:data.find(b"\0", off)]
            c = '"' + "".join(f"\\{b:03o}" if b < 32 else chr(b) for b in raw) + '"'
            before = [p for p in ob.pubs[seg] if p[0] < off]
            if not before or off < ob.floor(seg) or c not in text[body_at(text):]:
                continue
            at = text.index(c, body_at(text))
            if text[at + len(c)] == "[":
                continue
            head = text.rfind("\n", 0, body_at(text) - 3) + 1
            new = f"{text[:head]}extern char out_x[];\n{text[head:at]}" \
                f"&out_x[{off - before[-1][0]}]{text[at + len(c):]}"
            out.append((new, {**names, "out_x": (before[-1][1], 0)}))
    return out


def names_wrong(kind, text, names, opt):
    """[(text, names)]: for each name the original has, a text that gives it another underscore,
    case or calling convention, and what the C's names stand for, as the generator would say it
    had it made that mistake"""
    out = []
    head = outside_strings(text, 0)
    for name, (sym, off) in names.items():
        was = re.search(rf"\b(cdecl |pascal )?{name}\b", head[:body_at(text)])
        if off or not was or sym.startswith(("sub_", "@")):
            continue
        cdecl = opt.is_cdecl(sym)
        new = {"case": name.swapcase(), "convention": name}.get(
            kind, name[1:] if name[0] == "_" else "_" + name)
        if kind == "convention":
            other = name.upper() if cdecl else "_" * opt.under + name
            word = ("" if opt.pascal else "pascal ") if cdecl else "cdecl " * opt.pascal
            wrong = text[:was.start()] + word + name + text[was.end():]
        else:
            other = ("_" * opt.under + new) if cdecl else new.upper()
            wrong = re.sub(rf'("(?:\\.|[^"\\])*")|\b{name}\b', lambda m: m[1] or new, text)
        if other == sym or new != name and (
                re.search(rf"\b{new}\b", head) or not re.match(r"[A-Za-z_]", new)):
            continue
        out.append((wrong, {new if n == name else n: v for n, v in names.items()}))
    return out


def lone(plant):
    """the one text a fault gives, as a list"""
    def many(text):
        t = plant(text)
        return [] if t is None else [t]
    return many


def wrong_number(text):
    """each constant with a point, one more in the last bit: as a double, and as a float where
    it is kept as one"""
    at, out = body_at(text), []
    mine = "|".join(sorted(own_names(text)[1])) or "-"
    for m in re.finditer(r"(?<![\w.])(\d+\.\d+(?:e[+-]?\d+)?|\d+e[+-]?\d+)([fL]?)",
                         outside_strings(text, at)):
        v = float(m[1])
        if not v:
            continue
        a, b = at + m.start(), at + m.end()
        line = text[text.rindex("\n", 0, a) + 1:a]
        new = []
        if abs(v) < 3e38 and m[2] != "L":
            f = struct.unpack("<I", struct.pack("<f", v))[0] + 1
            new.append(repr(struct.unpack("<f", struct.pack("<I", f))[0]))
        if not m[2] and not re.search(rf"\b(f\w*(\[[^=]*\])?|{mine}) = [^;]*$",
                                          line):
            q = struct.unpack("<Q", struct.pack("<d", v))[0] + 1
            new.append(repr(struct.unpack("<d", struct.pack("<Q", q))[0]))
        out += [text[:a] + s + m[2] + text[b:] for s in new]
    return out


def wrong_size(text):
    """a text for each variable or parameter, not a pointer, that is a float or a double"""
    out, (args, mine) = [], own_names(text)
    for m in re.finditer(r"\b(?<!long )(float|double) (?=(?:%s)[,);\[ ]|\w+(?:;|\[))" %
                         ("|".join(sorted(args | mine)) or "-"), text):
        head = text[text.rfind("\n", 0, m.start()) + 1:m.start()]
        name = re.match(r"\w+", text[m.end():])[0]
        if not re.search(rf"\b{name}\b(?!\[?\]?;)(?:\[| [-+*/<>=!])|[-+*/=<>(] ?{name}\b[^,\[(]",
                         text[body_at(text):]) or "extern" not in head and head[:4] == "    " and \
                name not in mine:
            continue
        out.append(text[:m.start()] + {"float": "double ", "double": "float "}[m[1]] +
                   text[m.end():])
    return out


RELATED = {"<": "<=", "<=": "<", ">": ">=", ">=": ">", "==": "!=", "!=": "=="}


def swapped(m):
    return [f"{m[3]} {m[2]} {m[1]}"] if m[1] != m[3] else []


PLANT = {"constant": lone(wrong_constant), "branch": lone(wrong_branch),
         "number": wrong_number, "size": wrong_size,
         "relation": each(r" (<|>|<=|>=|==|!=) ", lambda m: [f" {RELATED[m[1]]} "]),
         "operands": each(r"(?<![\w.*/>\]-])(?<!\) )(\w+(?:\.\d+)?) ([-/]) (\w+(?:\.\d+)?)"
                          r"(?![\w.(\[]|->| [*/%])", swapped),
         "symbol": lone(wrong_symbol), "callee": lone(wrong_callee), "reach": wrong_reach,
         "parameter": lone(wrong_parameter), "value": wrong_values, "string": wrong_strings,
         "interrupt": each(r"(\bgeninterrupt\()(\w+)", next_number),
         "port": each(r"(\b(?:in|out)portb\()(0x\w+|\d+)\b", next_number),
         "register": each(r"(?<!\w)_[A-DSEB][A-Z]\b", lambda m: [OTHER[m[0]]] if m[0] in OTHER
                          else []),
         "machine": lambda text: each(r"\b(geninterrupt|disable|enable|__emit__)\([^;]*?\);",
                                      lambda m: [";"])(text) +
         each(r"\b(disable|enable)\(\);", lambda m: [
             "__emit__((char)0xFB);" if m[1] == "disable" else "__emit__((char)0xFA);"])(text) +
         each(r"0xC5(?=,)", lambda m: ["0xC4"])(text),
         "flag": each(r"(_FLAGS & )(\d+)", lambda m: [f"{m[1]}{4 if m[2] != '4' else 1}"])}


def damaged(ob, name, opts, text, names):
    """the right C of a function against its own object damaged: (how many times, which of them
    the judge did not see).  The emulator puts in the instruction by the fixup's name"""
    data, _ = decompile.compile_c(text, opts)
    mine = objview.Object(data, opts)
    me = next(iter(mine.funcs))
    d, n, bad = decompile.Decompiler(ob.func(name), opts), 0, []

    def differs(what):
        mine._plain.clear()                  # its fixups are not as they were
        cmp = objview.Compare(ob, d.f, mine, mine.func(me), d.unnamed(mine, names))
        if cmp.same():
            bad.append(f"{name}: {what} passed as exact")
        return 1
    if list(mine.funcs)[1:]:
        return 0, []
    every = mine.obj.fixups[mine.func(me).seg]
    for f in list(every):
        if f.target[0] == "E" and f.target[1].endswith("RQQ"):
            other = "FIERQQ" if f.target[1] != "FIERQQ" else "FIDRQQ"
            was, k = f.target, every.index(f)
            f.target = ("E", other) + tuple(was[2:])
            n += differs(f"{other} for {was[1]}")
            f.target = was
            del every[k]
            n += differs(f"no {was[1]}")
            every.insert(k, f)
    for (start, at), size in objview.Compare(ob, d.f, mine, mine.func(me), {}).uses.items():
        x = next(x for x in mine.func(me).ins if x.start == start)
        t = next(v[0] for o, _, kind, v in x.parts if kind == "fix" and o == at)
        if not isinstance(size, objview.Real) or t[0] not in "SG" or mine.named(
                mine.locate(t)[0]):
            continue
        seg, was = t[1], mine.obj.segments[t[1]]
        for k in range(size):
            for bit in (1, 128):
                b = bytearray(was)
                b[t[2] + k] ^= bit
                mine.obj.segments[seg] = b
                n += differs(f"byte {k} of a constant of {size}")
        mine.obj.segments[seg] = was
    return n, bad


def pairs():
    """the judge alone, under three option sets: (how many right texts, how many wrong ones, what
    it got wrong)"""
    todo = [(what, HEAD + src, "f", HEAD + text, right, tuple("fghderqiuw") + ("show", "use"))
            for what, src, text, right in PAIRS]
    whole = (TESTS / "init.c").read_text()
    head, *funcs = re.split(r"\n(?=void )", whole)
    outside = tuple(re.findall(r"(\w+)(?=[;,(])", "\n".join(re.findall("extern .*", head))))
    for one in funcs:
        name, text = re.match(r"void (\w+)", one)[1], head + "\n" + one
        todo.append((name, whole, name, text, True, outside + (name,)))
        for kind in ("value", "string"):
            todo += [(f"{name}, wrong {kind}: {t[body_at(t):].split(';')[0].strip()}", whole, name,
                      t, False, outside + (name,)) for t in PLANT[kind](text)]
    bad = []
    for opts in (["-ms"], ["-mc", "-G", "-O", "-Z"], ["-mm", "-G", "-O", "-a"]):
        obs = {}
        for what, src, name, text, right, names in todo:
            if src not in obs:
                data, msg = decompile.compile_c(src, opts)
                if data is None:
                    raise SystemExit(f"deccheck: {what}: {msg}")
                obs[src] = objview.Object(data, opts)
            d = decompile.Decompiler(obs[src].func(name), opts)
            t = decompile.Try()
            t.score = None
            d.judge(t, text, {n: ("_" + n, 0) for n in names})
            if t.score is None or (t.score == 0) != right:
                bad.append(f"judge, {' '.join(opts)}: {what}: score {t.score}, "
                           f"should {'' if right else 'not '}be exact")
    for what, opts, src, text, names, right in NAMED:
        opts, use = opts.split(), "extern void use(int);\n"
        data, msg = decompile.compile_c(use + src, opts)
        if data is None:
            raise SystemExit(f"deccheck: {what}: {msg}")
        own = next(v[0] for v in names.values() if v[0].lower().lstrip("_") == "f")
        d = decompile.Decompiler(objview.Object(data, opts).funcs[own], opts)
        t = decompile.Try()
        t.score = None
        d.judge(t, use + text, {**names, "use": ("USE" if "-p" in opts else "_use", 0)})
        if (t.score == 0) != right or FAILED in t.messages:
            bad.append(f"judge, {' '.join(opts)}: {what}: score {t.score}, "
                       f"should {'' if right else 'not '}be exact")
    n, m = sum(x[4] for x in todo), sum(x[5] for x in NAMED)
    return 3 * n + m, 3 * (len(todo) - n) + len(NAMED) - m, bad


# ---- files made at random

RANDOM = 400
SETS = ("-mc -G -O", "-mc", "-ms -O", "-mm -G -O -Z", "-mc -G -O -d", "-ms -d")
WORDS = ("", ".", "x", "%d", "C", "a b", "b", "LEFT", "FT", "no %d", "end\\n", "d", "AB")
# what the object does not show: a string after a variable that ends in two letters looks like the
# middle of its text; a static array like a string; and the most of them there may be, with the
# functions that are not exact
LOST = {"past two letters": 53, "a static as a string": 9, "a static as a beginning, -d": 5,
        "not exact": 0}


def made(rng):
    """a file at random -> (source, [what function two's code points to, in the order of the
    code]): a string, or the number of a variable"""
    out, names = ["extern void put2(char *, char *);"], []
    for k in range(rng.randint(1, 4)):
        kind = rng.choice(("int", "letters", "text", "numbers", "pointer", "letters", "int"))
        value = {"int": rng.choice((0, 5, 388, 757, 16706, 25000)),
                 "letters": ", ".join(str(rng.randint(65, 90)) for _ in range(rng.randint(1, 3))),
                 "numbers": ", ".join(str(rng.randint(0, 9)) for _ in range(rng.randint(1, 4))),
                 }.get(kind, f'"{rng.choice(WORDS)}"')
        left = {"int": f"int v{k}", "pointer": f"char *v{k}"}.get(kind, f"char v{k}[]")
        if kind in ("letters", "numbers"):
            value = f"{{ {value} }}"
        out.append(f"{rng.choice(('', 'static '))}{left} = {value};")
        names.append(f"v{k}")
    for name in ("one", "two") if rng.random() < .3 else ("two",):
        calls, want = [], []
        for _ in range(rng.randint(1, 4)):
            args = []
            while len(args) < 2:             # not one place twice: the code has it once then
                a = f'"{rng.choice(WORDS)}"' if rng.random() < .7 else rng.choice(names)
                args += [a] if a not in args else []
            want += reversed(args)
            calls.append("put2({}, {});".format(*(
                a if a[0] == '"' else f"(char *)&{a}" for a in args)))
        out.append(f"void {name}(void) {{ {' '.join(calls)} }}")
    return "\n".join(out) + "\n", want


def pointed(f):
    """what each argument of the calls in f points to, in the order of the code"""
    return [v[0] for x in f.ins for _, _, kind, v in x.parts if kind == "fix" and v[1] != "s" and
            not v[2] and not (v[0][0] == "E" and v[0][1] == "_put2")]


# sums of numbers made at random: the variables, how many files, and the most of them where the C
# differs from the source in what the object does not show
KINDS = {"d": "double", "e": "double", "f": "float", "g": "float", "q": "long double", "i": "int",
         "j": "int", "l": "long", "u": "unsigned", "w": "unsigned long", "c": "char",
         "b": "unsigned char"}
REALS = 300
REAL = {"another cast": 101, "another order": 66, "another form": 62, "not exact": 2}


def sum_of(rng, depth):
    """an expression of C at random"""
    if depth == 0 or rng.random() < .25:
        return rng.choice(tuple(KINDS) + ("d", "e", "f", "q", "i")) if rng.random() < .75 else \
            rng.choice(("1.5", "0.1", "2.0", "3", "1.0", "0.3f", "7", "0.1L", "100.0", "-2.5"))
    kind = rng.random()
    if kind < .08:
        x = sum_of(rng, depth - 1)
        return x if x[0] == "-" else f"-({x})"
    if kind < .2:
        t, x = rng.choice(("int", "long", "float", "double", "unsigned")), sum_of(rng, depth - 1)
        return f"({t})({x})" if re.search("[a-z]", x) else x
    a, b = sum_of(rng, depth - 1), sum_of(rng, depth - 1)
    if not re.search("[a-eg-z]", a + b):     # TCC works out a sum of constants, in more bits
        b = rng.choice(tuple(KINDS))         # than any constant can be written with
    return f"({a} {rng.choice('++--**/')} {b})"


def made_real(rng):
    """a file at random whose function two works out numbers"""
    out = [f"extern {t} {n};" for n, t in KINDS.items()]
    lines = []
    for _ in range(rng.randint(1, 3)):
        to = rng.choice("ddeffqqijluwcb")
        value = sum_of(rng, rng.randint(1, 3))
        if not re.search(r"[defgq]" if to in "defgq" else "[a-z]", value):
            value = f"d + {value}"
        kind = rng.random()
        if kind < .2:
            lines.append(f"{to} {rng.choice('+-*/')}= {value};")
        elif kind < .45:
            a, b = (sum_of(rng, 1) for _ in "ab")
            if not re.search("[a-eg-z]", a):
                a = "d"                      # TCC leaves out what is never done
            lines.append(f"if ({a} {rng.choice(('<', '>', '<=', '>=', '==', '!='))} {b}) "
                         f"{to} = {value};")
        else:
            lines.append(f"{to} = {value};")
    return "\n".join(out + [f"void two(void) {{ {' '.join(lines)} }}"]) + "\n"


class Sums:
    """works out the statements of a function in C: enough of it for made_real and for what the
    decompiler writes for that.  A number is (type, value); (float) rounds nothing, as in TCC"""
    TOKEN = re.compile(r"\s*(0x[0-9A-Fa-f]+|\w\.[il]_[02]|\d+\.?\d*(?:e[+-]?\d+)?[fLU]*|\w+|"
                       r"[-+*/<>=!&|]=|\+\+|--|<<|>>|&&|"
                       r"\|\||[-+*/%<>=!&|^~?:;,(){}])")
    LEVEL = {"||": 1, "&&": 2, "|": 3, "^": 4, "&": 5, "==": 6, "!=": 6, "<": 7, ">": 7, "<=": 7,
             ">=": 7, "<<": 8, ">>": 8, "+": 9, "-": 9, "*": 10, "/": 10, "%": 10}
    BITS = {"int": (16, 1), "unsigned": (16, 0), "long": (32, 1), "unsigned long": (32, 0),
            "char": (8, 1), "unsigned char": (8, 0)}

    def __init__(self, text, values):
        text = re.sub(r"/\*.*?\*/", "", text)     # ((int *)&l)[0]: a part of an integer
        text = re.sub(r"\(\((?:unsigned|int) \*\)&([lw])\)\[([01])\] = ", lambda m:
                      f"{m[1]}.i_{2 * int(m[2])} = ", text)
        text = re.sub(r"\(\((unsigned|int|char|unsigned char) \*\)&([ijluwcb])\)\[(\d)\]", lambda m:
                      f"(({m[1]})({m[2]} >> {int(m[3]) * self.BITS[m[1]][0]}))", text)
        text = re.sub(r"\*\((unsigned|int|char|unsigned char) \*\)&([ijluwcb])\b", r"(\1)\2", text)
        self.t = [m[1] for m in self.TOKEN.finditer(text)]
        self.k, self.on, self.kind = 0, True, dict(KINDS)
        self.kind.update((m[2], m[1]) for m in re.finditer(
            r"^extern ((?:unsigned |long )?\w+) (\w);", text, re.M) if m[1] in KINDS.values())
        self.v = {n: self.to(t, (KINDS[n], values[n]))[1] for n, t in self.kind.items()}

    def take(self, want=None):
        self.k += 1
        if want and self.t[self.k - 1] != want:
            raise ValueError(f"{self.t[self.k - 1]}, not {want}")
        return self.t[self.k - 1]

    def to(self, t, x):
        """x made a number of type t"""
        if t not in self.BITS:
            return t, x[1] if x[0] not in self.BITS else Fraction(x[1])
        n, signed = self.BITS[t]
        v = int(x[1]) & (1 << n) - 1
        return t, v - (1 << n) if signed and v >> n - 1 else v

    def run(self):
        """what the variables are after the function"""
        self.k = self.t.index("two")
        while self.take() != "{":
            pass
        while self.t[self.k] != "}":
            self.statement()
        return self.v

    def statement(self):
        if self.t[self.k] == "{":
            self.take()
            while self.t[self.k] != "}":
                self.statement()
            self.take()
        elif self.t[self.k] == "if":
            self.take()
            self.take("(")
            on, c = self.on, self.comma()[1]
            self.take(")")
            self.on = on and bool(c)
            self.statement()
            if self.t[self.k] == "else":
                self.take()
                self.on = on and not c
                self.statement()
            self.on = on
        else:
            self.comma()
            self.take(";")

    def comma(self):
        x = self.assign()
        while self.t[self.k] == ",":
            self.take()
            x = self.assign()
        return x

    def set(self, name, x):
        if "." in name:
            name, at = name[0], 16 * (name[-1] == "2")
            v = self.v[name] & ~(0xFFFF << at) | (int(x[1]) & 0xFFFF) << at
            return self.set(name, ("long", v))
        x = self.to(self.kind[name], x)
        if self.on:
            self.v[name] = x[1]
        return x

    def assign(self):
        name, op = self.t[self.k], self.t[self.k + 1]
        if (name in KINDS or name[1:2] == "." and name[0] in KINDS) and op == "=":
            self.k += 2
            return self.set(name, self.assign())
        if name in KINDS and op in ("+=", "-=", "*=", "/="):
            self.k += 2
            y = self.assign()
            return self.set(name, self.two(op[0], (self.kind[name], self.v[name]), y))
        c = self.binary(1)
        if self.t[self.k] != "?":
            return c
        self.take()
        on = self.on
        self.on = on and bool(c[1])
        x = self.comma()
        self.take(":")
        self.on = on and not c[1]
        y = self.assign()
        self.on = on
        t = self.two("+", (x[0], 0), (y[0], 0))[0]
        return self.to(t, x if c[1] else y)

    def binary(self, level):
        x = self.unary()
        while self.LEVEL.get(self.t[self.k], 0) >= level:
            op, on = self.take(), self.on
            if op in ("&&", "||"):
                self.on = on and bool(x[1]) == (op == "&&")
            y = self.binary(self.LEVEL[op] + 1)
            self.on = on
            x = self.two(op, x, y)
        return x

    def two(self, op, x, y):
        if op in ("&&", "||"):
            return "int", int(bool(x[1]) and bool(y[1]) if op == "&&" else bool(x[1] or y[1]))
        order = ("int", "unsigned", "long", "unsigned long", "float", "double", "long double")
        t = max(["int"] + [z[0] for z in (x, y) if "char" not in z[0]], key=order.index)
        (_, a), (_, b) = self.to(t, x), self.to(t, y)
        if op in RELATED:
            return "int", int({"<": a < b, "<=": a <= b, ">": a > b, ">=": a >= b, "==": a == b,
                               "!=": a != b}[op])
        if op in "/%":
            if b == 0:
                if self.on:
                    raise ZeroDivisionError
                return t, a
            if t in self.BITS:
                q = abs(a) // abs(b) * (1 if (a < 0) == (b < 0) else -1)
                return self.to(t, (t, q if op == "/" else a - q * b))
        v = {"+": lambda: a + b, "-": lambda: a - b, "*": lambda: a * b, "/": lambda: a / b,
             "&": lambda: a & b, "|": lambda: a | b, "^": lambda: a ^ b, "<<": lambda: a << b,
             ">>": lambda: a >> b}[op]()
        return self.to(t, (t, v))

    def unary(self):
        x = self.take()
        if x in ("-", "+", "~", "!"):
            t, v = self.unary()
            t = "int" if "char" in t or x == "!" else t
            return self.to(t, (t, {"-": lambda: -v, "+": lambda: v, "~": lambda: ~v,
                                   "!": lambda: int(not v)}[x]()))
        if x in ("++", "--"):
            name = self.take()
            return self.set(name, self.two(x[0], (self.kind[name], self.v[name]),
                                            ("int", 1)))
        if x == "(" and re.match("int|long|float|double|unsigned|char", self.t[self.k]):
            t = self.take()
            while self.t[self.k] != ")":
                t += " " + self.take()
            self.take()
            return self.to(t, self.unary())
        if x == "(":
            y = self.comma()
            self.take(")")
            return y
        if x in KINDS:
            y = self.kind[x], self.v[x]
            if self.t[self.k] in ("++", "--"):
                self.set(x, self.two(self.take()[0], y, ("int", 1)))
            return y
        if x[1:2] == "." and x[0] in KINDS:
            return "int", self.to("int", ("long", self.v[x[0]] >> 16 * (x[-1] == "2")))[1]
        if x[:2] == "0x":
            return "unsigned" if int(x, 16) > 32767 else "int", int(x, 16)
        n = re.match(r"[\d.]+(?:e[+-]?\d+)?", x)[0]
        if "." in n or "e" in n:
            size = {"f": "float", "L": "long double"}.get(x[-1], "double")
            v = Fraction(n)
            if size != "long double":
                v = Fraction(float(n) if size == "double" else
                             struct.unpack("<f", struct.pack("<f", float(n)))[0])
            return size, v
        v = int(n)
        return ("long" if "L" in x or v > 32767 else "int") if "U" not in x else (
            "unsigned long" if "L" in x else "unsigned"), v


def real_one(job):
    """decompile a function of made_real -> (its kind in REAL, or None; what is wrong)"""
    k, budget = job
    opts = SETS[k % len(SETS)].split() + (["-f287"] if k % 5 == 4 else [])
    rng = random.Random(f"numbers {k}")
    while True:                              # now and then one TCC says no to, or runs out on
        src = made_real(rng)
        data, _ = decompile.compile_c(src, opts)
        if data is not None:
            break
    ob = objview.Object(data, opts)
    r = decompile.Decompiler(ob.func("two"), opts, budget).run()
    if r.verdict != "EXACT":
        return "not exact", [f"{' '.join(opts)}\n{src}{r.verdict} {r.why}:\n{r.text}"]
    bad = None
    for _ in range(6):
        vals = {n: Fraction(rng.randint(-400, 400), rng.choice((1, 8, 3))) if t not in Sums.BITS
                else rng.randint(0 if "unsigned" in t else -90, 90) for n, t in KINDS.items()}
        try:
            want = Sums(src, vals).run()
        except ZeroDivisionError:
            continue
        try:
            mine = Sums(r.text, vals)
            got = mine.run()
        except (TypeError, ValueError, KeyError, ZeroDivisionError) as e:
            bad = f"not understood ({type(e).__name__} {e})"
            break
        for n in KINDS:
            a, b = mine.to(mine.kind[n], (KINDS[n], want[n]))[1], got[n]
            if a != b and (mine.kind[n] in Sums.BITS or abs(a - b) > abs(a) / 10 ** 6):
                bad = f"{n} is {float(b)}, not {float(a)}"
    if bad:
        return None, [f"{' '.join(opts)}\n{src}{bad}:\n{r.text}"]
    a, b = (re.findall(r"\((?:int|long|float|double|unsigned)\)|[\w.]+|[-+*/<>=!]+",
                       t[t.index("{", t.index("two(")):]) for t in (src, r.text))
    cast = [sorted(x for x in t if x[0] == "(") for t in (a, b)]
    if cast[0] != cast[1]:
        return "another cast", []
    if sorted(a) != sorted(b):
        return "another form", []
    return None if a == b else "another order", []


def random_one(job):
    """decompile function two of one such file -> (its kind in LOST, or None; what is wrong)"""
    k, budget = job
    opts = SETS[k % len(SETS)].split()
    src, want = made(random.Random(f"strings {k}"))
    data, msg = decompile.compile_c(src, opts)
    if data is None:
        raise SystemExit(f"deccheck: {src}{msg}")
    ob = objview.Object(data, opts)
    r = decompile.Decompiler(ob.func("two"), opts, budget).run()
    return said(ob, "two", r, opts, src, want)


def said(ob, name, r, opts, src, want):
    """compare what the C of a function of made() has for each argument with its source -> (its
    kind in LOST, or None; what is wrong)"""
    if r.verdict != "EXACT":
        return "not exact", [f"{' '.join(opts)}\n{src}{r.verdict} {r.why}:\n{r.text}"]
    mine = objview.Object(decompile.compile_c(r.text, opts)[0], opts)
    lost, bad = set(), []
    places = [t[2] for f in ob.funcs.values() for t in pointed(f)] + [
        f.target[2] for f in ob.obj.fixups.get("_DATA", ()) if f.loc != "s"]
    for arg, p, q in zip(want, pointed(ob.func(name)), pointed(mine.func(name)), strict=True):
        raw = ob.obj.segments[p[1]]
        if q[0] == "E":                      # a variable: the same place, so it is that arg
            sym, off = r.names.get(q[1], r.names.get(q[1].lstrip("_"), (q[1], 0)))
            seg, start = ob.absolute(sym, off)
            if (seg, start + q[2]) != (p[1], p[2]):
                bad.append(f"{arg}: another place")
            elif arg[0] == '"':
                if any(o > 1 and all(32 <= c < 127 for c in raw[o - 2:o]) for o in places
                       if o == p[2] or "-d" in opts and o < p[2] and 0 not in raw[o:p[2]]):
                    lost.add("past two letters")
                else:
                    bad.append(f"{arg}: as {sym}+{q[2]}")
            elif q[2] and ob.named("_" + arg):
                bad.append(f"{arg}: as {sym}+{q[2]}")
            continue
        text = mine.obj.segments[q[1]]
        text = text[q[2]:text.index(b"\0", q[2])].decode("latin1").replace("\n", "\\n")
        if arg[0] == '"':
            if arg[1:-1] != text:
                bad.append(f'{arg}: as "{text}"')
        elif f"static char {arg}[]" in src or f"static int {arg} " in src:
            within = [o for o in places if p[2] <= o <= raw.index(b"\0", p[2])]
            if len(within) == 1 or "-d" in opts and set(within) == {p[2]}:
                lost.add("a static as a string")
            elif "-d" in opts:
                lost.add("a static as a beginning, -d")
            else:
                bad.append(f'{arg}: as "{text}", with others in it')
        else:
            bad.append(f'{arg}: as "{text}"')
    return min(lost, default=None), [
        f"{' '.join(opts)}\n{src}{'; '.join(bad)}:\n{r.text}"] if bad else []


# parts of something that the rest of the file shows to be whole: the source, whose function f reads
# one that is no constant, and what f would be with its value of today
PART_HEAD = "extern double d, e; extern float r; extern long double q; extern int i; " \
    "extern void use(void *); "
THREE = "static double v[3] = { 0.1, 0.3, 0.7 }; "
READ = "void f(void) { d = v[1]; } "
MADE = "void f(void) { d = 0.3; }"
PAIR = "static struct { double a; double b; } v[2] = { { 0.1, 0.3 }, { 0.7, 0.9 } }; "
PARTS = [
    ("written by an index", THREE + READ + "void h(void) { v[i] = e; }", MADE),
    ("read by an index", THREE + READ + "void h(void) { d = v[i]; }", MADE),
    ("indexed in the function itself", THREE + "void f(void) { d = v[1]; e = v[i]; }",
     "extern double v[]; void f(void) { d = 0.3; e = v[i]; }"),
    ("indexed in a function before", THREE + "void h(void) { v[i] = e; } " + READ, MADE),
    ("floats", "static float v[3] = { 0.1, 0.3, 0.7 }; void f(void) { r = v[2]; } "
     "void h(void) { v[i] += e; }", "void f(void) { r = 0.7; }"),
    ("long doubles", "static long double v[3] = { 0.1L, 0.3L, 0.7L }; void f(void) { q = v[1]; } "
     "void h(void) { v[i] = q; }", "void f(void) { q = 0.3L; }"),
    ("by a pointer", THREE + "static double *p; " + READ +
     "void h(void) { p = v; } void k(void) { p[1] = e; }", MADE),
    ("by a pointer in the data", THREE + "static double *p = v; " + READ +
     "void k(void) { p[i] = e; }", MADE),
    ("by an argument", THREE + READ + "void h(void) { use(v); }", MADE),
    ("past another that is read", THREE + "void h(void) { e = v[1]; v[i] = 0; } "
     "void f(void) { d = v[2]; }", "void f(void) { d = 0.7; }"),
    ("another member", PAIR + "void f(void) { d = v[0].a; } void h(void) { v[i].b = e; }",
     "void f(void) { d = 0.1; }"),
    ("the same member", PAIR + "void f(void) { d = v[1].b; } void h(void) { v[i].b = e; }",
     "void f(void) { d = 0.9; }"),
    ("beside an integer", "static struct { double a; int n; } v[2] = { { 0.1, 3 }, { 0.7, 9 } }; "
     "void f(void) { d = v[0].a; } void h(void) { v[i].n = 4; }", "void f(void) { d = 0.1; }"),
    ("before a variable that is read", "static double v = 0.1; static int n = 3; "
     "void f(void) { d = v; } void h(void) { i = n; }", "void f(void) { d = 0.1; }"),
    ("after a zero", "static float v[3] = { 0.1, 0, 0.3 }; void f(void) { r = v[2]; } "
     "void h(void) { use(v); }", "void f(void) { r = 0.3; }"),
]


def parts():
    """the functions of PARTS under four option sets: (how many, what is wrong)"""
    bad, n = [], 0
    for what, src, text in PARTS:
        for opts in ("-ms", "-mc", "-ml", "-mc -G -O -Z"):
            data, msg = decompile.compile_c(PART_HEAD + src, opts.split())
            if data is None:
                raise SystemExit(f"deccheck: {what}: {msg}")
            n += 1
            d = decompile.Decompiler(objview.Object(data, opts.split()).func("f"), opts.split())
            r = d.run()
            if r.verdict != "EXACT" or re.search(r"\d\.\d", r.text):
                bad.append(f"a part, {opts}: {what}: {r.verdict}\n{r.text}")
            t = decompile.Try()
            t.score = None
            names = {x: ("_" + x, 0) for x in ("d", "e", "r", "q", "i", "use", "f")}
            d.judge(t, PART_HEAD + text, {**names, "v": ("@_DATA", 0)})
            if not t.score:
                bad.append(f"a part, {opts}: {what}: as a constant: score {t.score}")
    return n, bad


# tables of numbers made at random: how many files; the most constants that may come out as
# variables, for after such a table the object does not show which they are; and the most functions
# that are not exact for that, since TCC loads a variable and a constant in another order
TABLES = 200
UNSURE, UNLIKE = 195, 7


def table_one(k):
    """a file at random with tables of numbers that a second function indexes, changes or passes
    -> (how many constants the C has as variables, or None: not exact; what is wrong): no number
    of a table may be given as a constant"""
    rng = random.Random(f"tables {k}")
    opts = (SETS + ("-ml", "-ml -G -O"))[k % 8].split()
    out, spans, at, tables = [PART_HEAD.strip()], [], 0, []
    for j in range(rng.randint(1, 3)):
        kind, size = rng.choice((("double", 8), ("float", 4), ("long double", 10)))
        n = rng.randint(2, 4)
        value = ", ".join(rng.choice(("0.1", "0.3", "2.5", "0", "0.7", "1e10")) for _ in range(n))
        out.append(f"static {kind} v{j}[{n}] = {{ {value} }};")
        spans.append((at, at + n * size))
        tables.append((f"v{j}", n))
        at += n * size
    lines = []
    for _ in range(rng.randint(1, 4)):
        name, n = rng.choice(tables)
        x = f"{name}[{rng.choice([*range(n), *range(n), 'i'])}]"
        y = rng.choice(("0.1", "2.5", "0.3f", "e", "0.7", "r"))
        lines.append(f"{rng.choice('derq')} = " + rng.choice((x, f"{x} * {y}", f"{y} - {x}")) + ";")
    two = f"void two(void) {{ {' '.join(lines)} }}"
    ways = [rng.choice(("{0}[i] = e;", "e = {0}[i];", "use({0});", "use(&{0}[1]);",
                        "{0}[i] += r;", "while (i--) {0}[i] = 0;")).format(v) for v, _ in tables]
    other = f"void other(void) {{ {' '.join(ways)} }}"
    out += [two, other] if rng.random() < .5 else [other, two]
    src = "\n".join(out) + "\n"
    data, msg = decompile.compile_c(src, opts)
    if data is None:
        raise SystemExit(f"deccheck: {src}{msg}")
    ob = objview.Object(data, opts)
    r = decompile.Decompiler(ob.func("two"), opts).run()
    if r.verdict != "EXACT":
        return None, []
    mine = objview.Object(decompile.compile_c(r.text, opts)[0], opts)
    bad, unsure = [], 0
    for p, q in zip(pointed(ob.func("two")), pointed(mine.func("two")), strict=True):
        if p[0] == "E" or p[1] != "_DATA":
            continue
        inside = any(a <= p[2] < b for a, b in spans)
        if q[0] == "E":                      # the C has a variable: is it the same place?
            sym, off = r.names.get(q[1], r.names.get(q[1].lstrip("_"), (q[1], 0)))
            if ob.absolute(sym, off + q[2]) != ("_DATA", p[2]):
                bad.append(f"{p[2]:#x}: another place")
            unsure += not inside
        elif inside:
            bad.append(f"{p[2]:#x}: as a constant")
    return unsure, [f"{' '.join(opts)}\n{src}{'; '.join(bad)}:\n{r.text}"] if bad else []


# ---- objects put together from two files

def joined(*datas):
    """one object with the code and the data of several, one after the other, as a program that
    makes objects from an EXE can give"""
    segs, fixes, pubs = {}, {}, []
    for ob in map(objview.dictlib.ObjFix, datas):
        base = {}
        for s, raw in ob.segments.items():
            now = segs.setdefault(s, bytearray())
            now += bytes(len(now) % 2)
            base[s] = len(now)
            now += raw
        for s, fs in ob.fixups.items():
            for f in fs:
                at, kind = f.off + base[s], f.target[0]
                if kind == "S" and f.loc != "s":
                    held = int.from_bytes(segs[s][at:at + 2], "little") + base[f.target[1]]
                    segs[s][at:at + 2] = held.to_bytes(2, "little")
                elif kind not in "SE":
                    raise SystemExit(f"deccheck: a fixup to {f.target}")
                fixes.setdefault(s, []).append((at, f))
        pubs += [(n, s, off + base[s]) for n, (s, off) in ob.publics.items()]
    names = list(segs)
    outside = list(dict.fromkeys(f.target[1] for fs in fixes.values() for _, f in fs
                                 if f.target[0] == "E"))
    loc = {v: k for k, v in objview.dictlib._LOC.items()}

    def record(kind, body):
        raw = bytes([kind]) + struct.pack("<H", len(body) + 1) + body
        return raw + bytes([-sum(raw) & 255])

    def named(s):
        return bytes([len(s)]) + s.encode("latin1")

    out = record(0x80, named("T.C")) + record(0x96, b"".join(map(named, names)))
    for k, s in enumerate(names):
        out += record(0x98, b"\x48" + struct.pack("<H", len(segs[s])) + bytes([k + 1, 0, 0]))
    for s in outside:
        out += record(0x8C, named(s) + b"\0")
    for n, s, off in pubs:
        out += record(0x90, bytes([0, names.index(s) + 1]) + named(n) +
                      struct.pack("<H", off) + b"\0")
    for k, s in enumerate(names):
        if "BSS" in s or not segs[s]:
            continue
        assert len(segs[s]) <= 1024
        out += record(0xA0, bytes([k + 1, 0, 0]) + segs[s])
        for at, f in sorted(fixes.get(s, ()), key=lambda x: x[0]):
            kind, name = f.target[:2]
            out += record(0x9C, bytes([
                0x80 | (0 if f.rel else 0x40) | (5 if f.far else loc[f.loc]) << 2 | at >> 8,
                at & 255,
                0x54 | (2 if kind == "E" else 0),
                (outside if kind == "E" else names).index(name) + 1]))
    return out + record(0x8A, b"\0")


JOIN_HEAD = "extern double d; extern int i; extern char c; extern void show(char *); " \
    "extern void use(void *); "
# (what, the options, the files, the strings of the list in the order of the data, {function: what
# its C must have in it})
JOINED = [
    ("strings, then variables", "-mc -G -O", (
        'int a = 5; static int b = 7; void f(void) { show("first"); show(""); show("second"); '
        'b++; }',
        'int x = 9; static int y = 4; void g(void) { show("third"); i = y; y = 2; }'),
     ("first", "", "second"), {"f": ('"first"', '""', '"second"'), "g": ('"third"',)}),
    ("no named variable after them", "-ms", (
        'void f(void) { show("first"); show("second"); }',
        'static int y = 4; void g(void) { y++; show("third"); }'),
     ("first", "second"), {"f": ('"first"', '"second"'), "g": ('"third"',)}),
    ("the same string in both files", "-mc -d", (
        'int a = 5; void f(void) { show("abc"); show("bc"); }',
        'int x = 9; void g(void) { show("bc"); show("abc"); }'),
     ("abc", "bc"), {"f": ('"abc"', '"bc"'), "g": ('"bc"', '"abc"')}),
    ("strings of a file's own segment", "-mh -G -O", (
        'int a = 5; static int b = 7; void f(void) { show("first"); show(""); show("second"); '
        'b++; }',
        'int x = 9; static int y = 4; void g(void) { show("third"); i = y; y = 2; }'),
     ("first", "", "second"), {"f": ('"first"', '""', '"second"'), "g": ('"third"',)}),
    ("strings of a segment of -zR", "-ms -zRMINE", (
        'void f(void) { show("first"); show("second"); }',
        'static int y = 4; void g(void) { y++; show("third"); }'),
     ("first", "second"), {"f": ('"first"', '"second"'), "g": ('"third"',)}),
    ("a string that is indexed", "-ml", (
        'int a = 5; void f(void) { c = "0123"[i]; show("x"); }',
        'int x = 9; void g(void) { x++; }'),
     ("0123", "x"), {"f": ('"0123"[i]', '"x"'), "g": ()}),
    ("strings in the data and in a local", "-mc -G -O", (
        'char *a = "in data"; void f(void) { char *p[1] = { "one" }; show(p[0]); show("x"); }',
        'int x = 9; void g(void) { x++; }'),
     ("in data", "one", "x"), {"f": ('"one"', '"x"'), "g": ()}),
    ("a NUL inside", "-mc", (
        'int a = 5; void f(void) { show("ab\\0cd"); show("x"); }',
        'int x = 9; void g(void) { x++; }'),
     ("ab", "x"), {"f": ('"ab"', '"x"'), "g": ()}),
    ("a variable that nothing uses after them", "-mc", (
        'void f(void) { show("ab"); }', 'static int y = 5; int x = 9; void g(void) { x++; }'),
     ("ab",), {"f": ('"ab"',), "g": ()}),
    ("a constant after a string: a variable, for the list does not say", "-mc -G -O", (
        'int a = 5; void f(void) { show("first"); d = d * 0.1; }',
        'int x = 9; void g(void) { d = d * 0.3; }'),
     ("first",), {"f": ('"first"', "d = d * data_"), "g": ()}),
]
# a listed string is no part of the public before it, neither indexed nor by its address
BEYOND = ('int a = 5; void f(void) { c = "0123"[i]; show("x"); }',
          ['c = "0123"[i]; show( a + 7);', 'c = a[i + 2]; show("x");'])
# offsets that are no string: (what, the source, what stands there, how many bytes from it on, a
# part of the notice)
NO_STRING = [
    ("the middle of a string", 'void f(void) { show("first"); } int x = 1;', b"first", 1,
     "nothing points"),
    ("a public", 'char v[] = "text"; void f(void) { show(v); }', b"text", 0, "_v is there"),
    ("a public inside", 'static char v[2] = { 65, 66 }; int x = 67; void f(void) { show(v); }',
     b"AB", 0, "_x is there"),
    ("a variable that is written", 'static char v[] = "text"; void f(void) { show(v); v[0] = 65; }',
     b"text", 0, "variable"),
    ("one written further on", 'static char v[] = "text"; void f(void) { show(v); v[2] = 65; }',
     b"text", 0, "written"),
    ("a variable that is read", 'static int v = 16706; void f(void) { i = v; }',
     b"BA", 0, "variable"),
    ("what two places point to", 'static char v[] = "text"; void f(void) { show(v); show(v); }',
     b"text", 0, "more than one"),
    ("numbers", 'static int v[2] = { 1025, 3 }; void f(void) { use(v); } int x = 1;', b"\1\4", 0,
     "no text"),
    ("addresses", 'extern int y[]; static int *v[2] = { &y[8224], 0 }; void f(void) { use(v); }',
     b"@@", 0, "address"),
]


def joins():
    """the functions of JOINED and NO_STRING: (how many, what is wrong)"""
    bad, n = [], 0
    for what, opts, files, texts, want in JOINED:
        opts, datas = opts.split(), []
        for src in files:
            data, msg = decompile.compile_c(JOIN_HEAD + src, opts)
            if data is None:
                raise SystemExit(f"deccheck: {what}: {msg}")
            datas.append(data)
        data, spots = joined(*datas), []
        raw = objview.dictlib.ObjFix(data).segments[objview.Object(data, opts).home]
        for t in texts:                      # one after the other, each past the one before
            at = raw.index(t.encode() + b"\0", spots[-1] + 1 if spots else 0)
            if spots and not t:
                at = raw.index(b"\0", spots[-1]) + 1
            spots.append(at)
        ob = objview.Object(data, opts, spots)
        told = [x for x in ob.notices if "up to its NUL" in x]
        if len(told) != (what in ("a NUL inside", "a variable that nothing uses after them")) or \
                len(ob.notices) > len(told):
            bad.append(f"joined, {what}: {ob.notices}")
        w = decompile.whole(ob, opts)
        if w.verdict != ("PARTIAL" if "-d" in opts else "JOINED") or \
                "two files joined" not in w.causes or not any("from _g on" in x for x in w.why):
            bad.append(f"joined, {what}: the whole file is {w.verdict}: {w.why}\n{w.text}")
        for f, has in want.items():
            n += 1
            d = decompile.Decompiler(ob.func(f), opts)
            r = d.run()
            if r.verdict != "EXACT" or any(x not in by_place(r.text, r.frame) for x in has):
                bad.append(f"joined, {what}: {r.verdict} {r.why}, should have {has}:\n{r.text}")
                continue
            for text in PLANT["string"](r.text):
                t = decompile.Try()
                t.score = None
                d.judge(t, text, r.names)
                if t.score == 0:
                    bad.append(f"joined, {what}: a wrong string passed as exact:\n{text}")
            plain = [decompile.decompile(objview.Object(data, opts, s), f, opts)
                     for s in (None, [])]
            if plain[0].text != plain[1].text or plain[0].verdict != plain[1].verdict:
                bad.append(f"joined, {what}: no list and an empty one differ")
            if all(texts) and "-d" not in opts:    # a list that is wrong by one
                away = objview.Object(data, opts, [o + 1 for o in spots])
                r2 = decompile.decompile(away, f, opts)
                if away.strings or len(away.notices) != len(spots) or r2.text != plain[0].text:
                    bad.append(f"joined, {what}: a wrong list: {away.notices}\n{r2.text}")
            t = decompile.Try()              # and the judge has to know of the list
            t.score = None
            decompile.Decompiler(objview.Object(data, opts).func(f), opts).judge(t, r.text, r.names)
            if f == "f" and t.score == 0:
                bad.append(f"joined, {what}: exact without the list:\n{r.text}")
    names = {x: ("_" + x, 0) for x in ("d", "i", "c", "show", "use", "a", "f")}
    for opts in (["-ms"], ["-mc", "-G", "-O"]):
        ob = objview.Object(joined(*(decompile.compile_c(JOIN_HEAD + x, opts)[0] for x in (
            BEYOND[0], "int z = 1; void g(void) { z++; }"))), opts, [2, 7])
        for body in [BEYOND[0][BEYOND[0].index("{") + 1:-1]] + BEYOND[1]:
            n += 1
            t = decompile.Try()
            t.score = None
            decompile.Decompiler(ob.func("f"), opts).judge(
                t, f"{JOIN_HEAD} extern char a[]; void f(void) {{ {body} }}", names)
            if t.score is None or (t.score == 0) != (" a" not in body):
                bad.append(f"joined, {' '.join(opts)}: {body}: score {t.score}, {ob.notices}")
    for what, src, text, more, why in NO_STRING:
        for opts in (["-ms"], ["-mc", "-G", "-O"], ["-ms", "-zRMINE"], ["-mh"]):
            data, msg = decompile.compile_c(JOIN_HEAD + src, opts)
            if data is None:
                raise SystemExit(f"deccheck: {what}: {msg}")
            n += 1
            home = objview.Object(data, opts).home
            at = objview.dictlib.ObjFix(data).segments[home].index(text) + more \
                if text != b"@@" else 0
            ob = objview.Object(data, opts, [at])
            if len(ob.notices) != 1 or why not in ob.notices[0] or ob.strings:
                bad.append(f"a wrong list, {what}: {ob.notices}")
            a, b = (decompile.decompile(x, "f", opts) for x in (ob, objview.Object(data, opts)))
            if (a.verdict, a.text) != (b.verdict, b.text):
                bad.append(f"a wrong list, {what}: another C:\n{a.text}")
            for off in (-1, 1 << 12):
                try:
                    objview.Object(data, opts, [off])
                    bad.append(f"a wrong list: {off} taken")
                except ValueError:
                    pass
    return n, bad


# the list of constants: (what, the files, {function: what its C must have}, [the C the judge must
# not take as exact with the list])
LISTED = [
    ("after a table that is indexed", ("double t[3] = { 0.1, 0.2, 0.3 }; "
                                       "void f(void) { d = t[i] * 2.6; }",),
     {"f": "t[i] * 2.6"}, ("d = t[i] * t[3];", "d = t[i] * 2.7;", "d = t[3] * 2.6;")),
    ("after a static one", ("static float t[3] = { 0.1, 0.2, 0.3 }; "
                            "void f(void) { d = t[i] + 2.6; show(\"a\"); d = d / 3.7; }",),
     {"f": "+ 2.6"}, ()),
    ("in two files", ("double t[3] = { 0.1, 0.2, 0.3 }; void f(void) { d = t[i] * 2.6; }",
                      "double u[2] = { 0.4, 0.7 }; void g(void) { d = u[i] * 5.3; "
                      "d = u[1] * 0.9; }"),
     {"f": "t[i] * 2.6", "g": "u[1] * 0.9"}, ("d = t[i] * t[3];", "d = t[i] * 5.3;")),
    ("between a string and a variable", (
        'int a = 5; void f(void) { show("first"); d = d * 0.1; }',
        "int x = 9; void g(void) { d = d * 0.3; x++; }"),
     {"f": "d * 0.1", "g": "d * 0.3"}, ('show("first"); d = d * 0.3;',)),
]
# what is no constant: (what, the source, its bytes, how many the list says, a part of the notice)
NO_CONSTANT = [
    ("a public", "double v = 0.1; void f(void) { d = v; }", "<d", 0.1, 8, "_v is there"),
    ("one that is written", "static double v = 0.1; void f(void) { d = v; v = d; }", "<d", 0.1, 8,
     "written"),
    ("one whose address is taken", "static double v = 0.1; void f(void) { d = v; use(&v); }", "<d",
     0.1, 8, "something else"),
    ("another size", "static double v = 0.1; void f(void) { d = v; }", "<d", 0.1, 4, "that size"),
    ("no size of the 8087", "static double v = 0.1; void f(void) { d = v; }", "<d", 0.1, 6,
     "no number"),
    ("what a float holds", "static double v = 0.5; void f(void) { d = v; }", "<d", 0.5, 8,
     "another form"),
    ("a string", 'void f(void) { show("abcdefgh"); }', "<8s", b"abcdefgh", 8, "nothing reads"),
]


def listed():
    """the functions of LISTED and NO_CONSTANT: (how many, what is wrong)"""
    bad, n = [], 0

    def score(ob, opts, text, names):
        t = decompile.Try()
        t.score = None
        decompile.Decompiler(ob.func("f"), opts).judge(t, text, names)
        return t.score
    for what, files, want, wrong in LISTED:
        for opts in (["-ms"], ["-mc", "-G", "-O"], ["-ml"]):
            datas = [decompile.compile_c(JOIN_HEAD + x, opts)[0] for x in files]
            data = joined(*datas) if len(datas) > 1 else datas[0]
            raw = objview.dictlib.ObjFix(data).segments["_DATA"]
            nums = [raw.index(struct.pack("<d", float(x))) for src in files
                    for x in re.findall(r"[-+*/] (\d\.\d)", src)]
            texts = [m.start() for m in re.finditer(rb"first\0|a\0(?=[^\0])", raw)
                     if len(files) > 1 or m.start() > 11]
            ob = objview.Object(data, opts, texts, [(o, 8) for o in nums])
            if ob.notices:
                bad.append(f"constants, {what}: {ob.notices}")
            for f, has in want.items():
                n += 1
                r = decompile.decompile(ob, f, opts)
                if r.verdict != "EXACT" or has not in by_place(r.text, r.frame):
                    bad.append(f"constants, {what}: {r.verdict}, should have {has}:\n{r.text}")
            w = decompile.whole(ob, opts)
            if w.verdict != ("JOINED" if len(files) > 1 else "IDENTICAL"):
                bad.append(f"constants, {what}: {w.verdict} {w.why}:\n{w.text}")
            names = {x: ("_" + x, 0) for x in ("d", "i", "t", "f", "show")}
            for body in wrong:
                n += 1
                if score(ob, opts, f"{JOIN_HEAD} extern double t[]; void f(void) {{ {body} }}",
                         names) == 0:
                    bad.append(f"constants, {what}: passed as exact: {body}")
    for what, src, how, value, size, why in NO_CONSTANT:
        for opts in (["-ms"], ["-mc", "-G", "-O"]):
            n += 1
            data = decompile.compile_c(JOIN_HEAD + src, opts)[0]
            at = objview.dictlib.ObjFix(data).segments["_DATA"].index(struct.pack(how, value))
            ob = objview.Object(data, opts, None, [(at, size), (1 << 12, 8), (-1, 8)])
            if len(ob.notices) != 3 or not any(why in x for x in ob.notices) or ob.constants:
                bad.append(f"a wrong list of constants, {what}: {ob.notices}")
            a, b = (decompile.decompile(x, "f", opts) for x in (ob, objview.Object(data, opts)))
            if (a.verdict, a.text) != (b.verdict, b.text):
                bad.append(f"a wrong list of constants, {what}: another C:\n{a.text}")
    return n, bad


JOINS = 200


def join_one(job):
    """two files of made() joined, with the list of their strings -> (how many arguments, [their
    kinds in LOST], what is wrong)"""
    k, budget = job
    opts, rng = SETS[k % len(SETS)].split(), random.Random(f"joined {k}")
    files, spots, datas, base = [], [], [], 0
    for j in range(2):
        src, want = made(rng)
        if j:                                # other names
            src = re.sub(r"\bv(\d)\b", r"w\1", src)
            src = src.replace("one(", "three(").replace("two(", "four(")
            want = [re.sub(r"^v(\d)$", r"w\1", a) for a in want]
        data, msg = decompile.compile_c(src, opts)
        if data is None:
            raise SystemExit(f"deccheck: {src}{msg}")
        ob = objview.dictlib.ObjFix(data)
        base += base % 2
        whole = objview.Object(data, opts)   # its strings begin after the last variable
        first = whole.obj.segments["_DATA"]
        used = [f.target[2] for s in ob.fixups for f in ob.fixups[s]
                if f.target[:2] == ("S", "_DATA") and f.loc != "s"]
        spots += [base + o for o in sorted(set(used)) if o >= variables(src, opts)]
        base += len(first)
        files.append((src, want))
        datas.append(data)
    data, out, lost, n = joined(*datas), [], [], 0
    for name, (src, want) in zip(("two", "four"), files):
        ob = objview.Object(data, opts, spots)
        r = decompile.Decompiler(ob.func(name), opts, budget).run()
        n += len(want)
        kind, bad = said(ob, name, r, opts, src, want)
        lost += [kind] if kind else []
        out += bad + [f"{' '.join(opts)}\n{src}{x}" for x in ob.notices if "to its NUL" not in x]
    return n, lost, out


def variables(src, opts):
    """how many bytes the variables of a file of made() take: its strings come after"""
    n = 0
    for m in re.finditer(r"^(?:static )?(int|char) (\*?)v\d(\[\])? = (.*);|"
                         r"^(?:static )?(int|char) (\*?)w\d(\[\])? = (.*);", src, re.M):
        kind, star, many, value = [x for x in m.groups()[:4]] if m[1] else m.groups()[4:]
        if star or kind == "int":
            n += 4 if star and "-mc" in opts else 2
        elif value[0] == '"':
            n += len(value[1:-1].replace("\\n", "n")) + 1
        else:
            n += value.count(",") + 1
    return n


def demands(src, name):
    """(what name's C must contain, does it need __emit__: None when the file does not say)"""
    name = name.lstrip("_").lower()
    emit = re.search(r"/\* emit: ([\w ]+?) \*/", src)
    return [m[2] for m in re.finditer(r"/\* text (\w+): (.*?) \*/", src) if m[1] == name], \
        name in emit[1].split() if emit else None


def by_hand(src, name):
    """is there an __emit__ in a function's source?"""
    m = re.search(rf"(?im)^[^\n#=]*\b{re.escape(name.lstrip('_'))}\([^;]*?\)[^;{{]*\{{", src)
    if m is None:                            # a static one: its name is not in the object
        return "__emit__(" in src
    end = re.search(r"(?m)\}$", src[m.end():])
    return "__emit__(" in src[m.start():m.end() + end.end()]


NATIVE = """extern int g; extern long l; extern void act(int, ...); struct big { int a[9]; } big;
int _saveregs kept(int a) { g = a; return a; }
void _saveregs _loadds both(int a) { int i; for (i = 0; i < a; i++) g += i; }
void interrupt tick(void) { g++; }
void interrupt regs(unsigned bp, unsigned di) { int k = g; while (di--) k += bp; g = k; }
int _loadds loads(int a) { return g + a; }
void passes(struct big x) { act(1, x); }
int early(int a) { if (a) return 1; act(a); if (a > g) return 2; return a & a; }
int table(int a) { switch (a) { case 1: return 5; case 90: return 7; case 300: act(1); case 4000:
    return 9; case -7: act(2); break; case 77: return 1; } return 0; }
long shifts(long a, int n) { return (a << n) / l; }
int code(void) { return *(int _cs *)act + *(int _cs *)&g; }
"""


# ---- compiles that are not made

# an int for an unsigned (tools/kinds.py).  @ is the word that changes; what must hold:
# same: the two texts are one for kinds.same, and TCC makes one object of them; read: TCC reads
# the sign there, the objects differ (with -O) and kinds.same tells them apart; kept: told apart,
# though here the object is the same
SIGN_HEAD = "extern int ga, gb; extern unsigned gu; extern long gl; extern int *gp; " \
    "extern char *gs;\nstruct Q { int a, b; }; extern struct Q st[];\n" \
    "extern void k(void); extern int h(int); extern long hl(long);\n"
SWITCH = "void f(@ v) { switch (v) { case %d: k(); break; case %d: h(1); break; case %d: h(2); " \
    "break; case %d: h(3); } }"
SIGNS = [
    ("void f(@ v) { ga = v * 4; }", "same"),
    ("void f(@ v) { ga = v << 2; }", "same"),
    ("void f(@ v) { ga = v / 3; }", "read"),                     # cgoper.c:78
    ("void f(@ v) { ga = v % 5; }", "read"),
    ("void f(@ v) { ga = v >> 2; }", "read"),
    ("void f(@ v) { if (v == ga) k(); }", "same"),
    ("void f(@ v) { if (v != ga) k(); }", "same"),
    ("void f(@ v) { if (v < ga) k(); }", "read"),                # cgexpr.c:786-793
    ("void f(@ v) { ga = v; }", "same"),
    ("void f(@ v) { gl = v; }", "read"),                         # cgoper.c:384
    ("void f(@ v) { hl(v); }", "read"),
    ("extern @ wd(int); void f(void) { ga = wd(2); }", "same"),
    ("extern @ wd(int); void f(void) { gl = wd(2); }", "read"),
    ("void f(@ v) { if (v & ga) k(); }", "same"),
    ("void f(@ v) { if (v & 0x8000) k(); }", "same"),
    ("void f(@ v) { if (v - ga) k(); }", "read"),                # cgexpr.c:117-143
    ("void f(@ v) { ++v; h(v); }", "same"),
    ("void f(@ v) { if (++v) k(); }", "read"),
    ("void f(@ v) { ga = v + 3; }", "same"),
    ("void f(@ v) { ga = v - 3; }", "read"),                     # constfld.c:384-387
    ("void f(@ v) { ga = gp[v]; }", "same"),
    ("void f(@ v) { ga = st[v].b; }", "same"),
    ("void f(@ v) { ga = gp[v + 1]; }", "kept"),                 # exprpars.c:897
    ("void f(@ v) { ga = ga + v; }", "same"),
    ("void f(@ v) { ga += v; }", "read"),                        # exprpars.c:1356-1366
    (SWITCH % (1, 100, 1000, 20000), "read"),                    # flowblk.c:443-446
    (SWITCH % (0, 1, 2, 3), "kept"),
    ("extern int sub(@, int); void f(void) { sub(7, 7); }", "same"),
    ("extern int sub(@, int); void f(void) { sub(-1, -1); }", "read"),       # exprmake.c:552-562
    ("void f(@ v) { v = ga + 1; h(v); }", "same"),
    ("void f(@ v) { v = ga + 1 - 1; h(v); }", "read"),           # exprmake.c:491
    ("void f(@ v) { h(v + 1); }", "kept"),
    ("int f(@ v) { return v + ga; }", "same"),
    ("extern int rd(@); extern void take(int); void f(void) { take(rd(2)); }", "same"),
    ("extern int rd(@); extern void take(int (*)(int)); void f(void) { take(rd); }", "read"),
    ("void f(void) { @ v = ga; while (v != 0) { k(); v--; } }", "same"),
    ("struct R { @ m; int n; }; extern struct R gr; void f(void) { gr.m = gr.n + 1; }", "same"),
    ("struct R { @ m; int n; }; extern struct R gr; void f(void) { gr.n = gr.m / 2; }", "read"),
    ("extern @ gx; void f(void) { gx = ga & 7; }", "same"),
    ("extern @ gx; void f(void) { gs[gx] = 0; if (!gx) k(); }", "same"),
    ("extern @ gx; void f(void) { if (gx > 2) k(); }", "read"),
    ("void f(@ *p) { *p = ga; p[1] = 2; }", "same"),
    ("void f(@ *p) { ga = *p >> 1; }", "read"),
]


def signs():
    """(how many pairs of texts, what is wrong with them)"""
    bad = []
    for o in ("-ms -G -O", "-mc -G -O -Z", "-ml"):
        opts = o.split()
        for text, want in SIGNS:
            a, b = (SIGN_HEAD + text.replace("@", w) + "\n" for w in ("int", "unsigned"))
            one, other = signed.same(a, opts), signed.same(b, opts)
            alike = same_object(a, b, opts)
            if None in (one, other) or (one == other) != (want == "same") or \
                    one == other and not alike or want == "read" and alike and "-O" in opts:
                bad.append(f"signs, {o}: {text}: should be {want}; kinds.same says "
                           f"{'nothing' if None in (one, other) else one == other}, the objects "
                           f"are {'' if alike else 'not '}the same")
    for o, text in (("-ms -P", SIGNS[0][0]), ("-ms -A", SIGNS[0][0]), ("-ms -v", SIGNS[0][0]),
                    ("-ms", "#define N 2\n" + SIGNS[0][0])):
        if signed.same(SIGN_HEAD + text.replace("@", "int"), o.split()) is not None:
            bad.append(f"signs, {o}: {text[:20]}: read, and it should not be")
    return 3 * len(SIGNS), bad


# readable forms that TCC cannot take (cgen.Gen.refusal): (what, the headers of the text, the
# names of types written, what the text declares, as (name, type, parameters) from the Headers, the
# type the function gives, the library's functions called, the text, is it refused without a
# compile?, does TCC take it?)
def _refusals(h):
    file = h.funcs["fclose"].args[0]
    mine = cgen.T("ptr", 2, to=cgen.T("struct", st=cgen.Struct("t3")))
    chars = cgen.T("ptr", 2, to=cgen.CHAR)
    fn = lambda ret: cgen.T("fn", to=ret)    # noqa: E731
    t3 = "struct t3 { int a; };\n"
    return [
        ("a type of a header that is not there", [], {"FILE"}, [("count", fn(cgen.INT), [file])],
         cgen.INT, (), "extern int count(FILE *);\nint f(FILE *q)\n{\n    return count(q);\n}",
         True, False),
        ("the same before another parameter, and in a cast", [], {"FILE"},
         [("count", fn(cgen.INT), [file, cgen.INT])], cgen.INT, (),
         "extern int count(FILE *, int);\nint f(char *q)\n{\n    return count((FILE *)q, 1);\n}",
         True, False),
        ("the same with its header", ["stdio.h"], {"FILE"}, [("count", fn(cgen.INT), [file])],
         cgen.INT, (), "#include <stdio.h>\nextern int count(FILE *);\nint f(FILE *q)\n{\n"
         "    return count(q);\n}", False, True),
        ("the name in a string only", [], {"FILE"}, [("count", fn(cgen.INT), [chars])],
         cgen.INT, (), 'extern int count(char *);\nint f(void)\n{\n    return count("FILE *");\n}',
         False, True),
        ("a parameter that is another struct", ["stdio.h"], set(),
         [("fclose", fn(cgen.INT), [mine])], cgen.VOID, (),
         "#include <stdio.h>\n" + t3 + "extern int fclose(struct t3 *);\nvoid f(struct t3 *p)\n{\n"
         "    fclose(p);\n}", True, False),
        ("another type given", ["stdio.h"], {"FILE"}, [("fclose", fn(cgen.VOID), [file])],
         cgen.VOID, (), "#include <stdio.h>\nextern void fclose(FILE *);\nvoid f(FILE *p)\n{\n"
         "    fclose(p);\n}", True, False),
        ("one parameter less", ["string.h"], set(), [("strcpy", fn(chars), [chars])],
         cgen.VOID, (), "#include <string.h>\nextern char *strcpy(char *);\nvoid f(char *p)\n{\n"
         "    strcpy(p);\n}", True, False),
        ("a variable that is another thing", ["stdio.h"], set(),
         [("_streams", mine.to, None)], cgen.INT, (),
         "#include <stdio.h>\n" + t3 + "extern struct t3 _streams;\nint f(void)\n{\n"
         "    return _streams.a;\n}", True, False),
        ("as the header has it", ["stdio.h"], {"FILE"}, [("fclose", fn(cgen.INT), [file])],
         cgen.VOID, (), "#include <stdio.h>\nextern int fclose(FILE *);\nvoid f(FILE *p)\n{\n"
         "    fclose(p);\n}", False, True),
        ("without parameters", ["stdio.h"], set(), [("fclose", fn(cgen.INT), None)],
         cgen.VOID, (), "#include <stdio.h>\nextern int fclose();\nvoid f(char *p)\n{\n"
         "    fclose(p);\n}", False, None),
        ("a name of no header", ["stdio.h"], set(), [("shut", fn(cgen.INT), [mine])],
         cgen.VOID, (), "#include <stdio.h>\n" + t3 + "extern int shut(struct t3 *);\n"
         "void f(struct t3 *p)\n{\n    shut(p);\n}", False, True),
        ("a header that is not in the text", [], set(), [("fclose", fn(cgen.INT), [mine])],
         cgen.VOID, (), t3 + "extern int fclose(struct t3 *);\nvoid f(struct t3 *p)\n{\n"
         "    fclose(p);\n}", False, True),
        ("const, which is not known here", ["string.h"], set(),
         [("strcmp", fn(cgen.INT), [chars, chars])], cgen.INT, (),
         "#include <string.h>\nextern int strcmp(char *, char *);\nint f(char *p)\n{\n"
         "    return strcmp(p, p);\n}", False, False),
        ("the value of one that gives none", ["stdlib.h"], set(), [], cgen.INT, ("_free",),
         "#include <stdlib.h>\nint f(char *p)\n{\n    if (*p)\n        return 1;\n"
         "    return free(p);\n}", True, False),
        ("the same where no value is given", ["stdlib.h"], set(), [], cgen.VOID, ("_free",),
         "#include <stdlib.h>\nvoid f(char *p)\n{\n    return free(p);\n}", False, True),
        ("the same before a comma", ["stdlib.h"], set(), [], cgen.INT, ("_free",),
         "#include <stdlib.h>\nint f(char *p)\n{\n    return free(p), 1;\n}", False, True),
        ("one that gives a value", ["stdlib.h"], set(), [], cgen.INT, ("_atoi",),
         "#include <stdlib.h>\nint f(char *p)\n{\n    return atoi(p);\n}", False, True),
    ]


def refusals():
    """(how many texts, what is wrong with them)"""
    h = decompile.headers.get("s")
    g = cgen.Gen.__new__(cgen.Gen)
    g.ob, g.cname, bad = types.SimpleNamespace(headers=h), lambda s: s.lstrip("_"), []
    cases = _refusals(h)
    for what, heads, g.saids, own, g.rtype, lib, text, refused, taken in cases:
        g.lib = {s: h.funcs[s[1:]] for s in lib}
        says = g.refusal(heads, own, text.split("\n"))
        got = decompile.compile_c(text + "\n", ["-ms"])[0] is not None
        if (says is not None) != refused or says is not None and got or \
                taken is not None and got != taken:
            bad.append(f"refusals: {what}: {says}; TCC {'takes' if got else 'refuses'} it")
    return len(cases), bad + bare_whole()


def bare_whole():
    """said.c as one file where no function asks for a header: the file's own declarations
    write FILE, and must bring stdio.h themselves (Whole.compose)"""
    src = (TESTS / "said.c").read_text("latin1")
    opts = re.match(r"/\* opts: (.*?) \*/", src)[1].split()
    data = decompile.compile_c(src, opts)[0]
    ob = objview.Object(data, opts)
    got = {n: decompile.decompile(ob, n, opts) for n in ob.funcs}
    include = whole.Whole.include
    try:
        whole.Whole.include = lambda self, pieces: setattr(self, "heads", [])
        w = whole.Whole(objview.Object(data, opts), opts, results=got)
    finally:
        whole.Whole.include = include
    return [] if w.verdict == "IDENTICAL" and "#include <stdio.h>" in w.text else [
        f"said.c without the headers of its functions: {w.verdict}\n{w.text}"]


def native():
    """functions of TCC's own that come near what Func.foreign() looks for -> what it says"""
    bad = []
    for o in ("-ms", "-mc -G -O", "-ml -k-", "-mh", "-mt -N", "-mm -1 -a", "-mm -p -Y",
              "-mh -O -Z"):
        data, msg = decompile.compile_c(NATIVE, o.split())
        if data is None:
            bad.append(f"NATIVE does not compile: {msg}")
            continue
        bad += [f"{o}: {n} taken for assembler: {f.foreign()}" for n, f in
                objview.Object(data, o.split()).funcs.items() if f.foreign()]
    return bad + old_names()


def old_names():
    """the names by place: the same text but for them, and Result.frame says which are which"""
    bad = []
    for file in ("named.c", "library.c", "library2.c"):
        src = (TESTS / file).read_text("latin1")
        opts = re.search(r"/\* opts: (.*?) \*/", src)[1].split()
        data = decompile.compile_c(src, opts)[0]
        for n in objview.Object(data, opts).funcs:
            got = []
            for cgen.BY_USE in (True, False):
                got.append(decompile.decompile(objview.Object(data, opts), n, opts))
            new, old = got
            if old.verdict != "EXACT" or by_place(new.text, new.frame) != old.text or \
                    sorted(new.frame.values()) != sorted(old.frame.values()):
                bad.append(f"{file}: {n}: names by place\n{old.text}{new.frame}")
            cgen.BY_USE = True
    return bad


def in_turn(job):
    """all the functions of a file from one Object, in order and then in reverse"""
    file, data, opts, budget, texts = job
    ob, bad = objview.Object(data, opts), []
    for names in (list(texts), list(texts)[::-1]):
        for n in names:
            r = decompile.decompile(ob, n, opts, budget)
            if (r.verdict, r.text) != texts[n]:
                bad.append(f"{file}: {n}: another C after other functions")
    ob = objview.Object(data, opts)          # made from an EXE: no address is in a group
    for fs in ob.obj.fixups.values():
        for f in fs:
            f.group = f.group and False
    ob.groups = False
    for n in texts:
        v = decompile.decompile(ob, n, opts, budget).verdict
        if v != texts[n][0]:
            bad.append(f"{file}: {n}: {v} without groups, {texts[n][0]} with them")
    f = objview.Object(data, opts).func(next(iter(texts)))
    f.problem = "the frame is not TCC's"     # as code cut from an EXE may be: nothing is lifted
    v = decompile.Decompiler(f, opts, budget).run().verdict
    if v != "INCOMPLETE":
        bad.append(f"{file}: {f.name}: {v} with a frame that is not TCC's")
    return bad


# expressions of n terms, {} the term's number; what joins them; what goes before
LONG = [("t[{}]", " - ", "g - "), ("(h ? t[{}] : {})", " - ", "g - "), ("(p - q)", " - ", "g - "),
        ("(h && t[{}])", " - ", "g - "), ("t[{}]", " += ", ""), ("t[g - {} - h", " - ", ""),
        ("(g - t[{}] ? h", " : ", "")]
TERMS = 12


def longer(k, n):
    """an expression of LONG with n terms"""
    term, by, first = LONG[k]
    text = first + by.join(term.replace("{}", str(j + 1)) for j in range(n))
    return text + " : 1" * (by == " : ") + "]" * n * (term[0] == "t" and term[-1] == "h") + \
        ")" * n * (by == " : ") + " += g" * (by == " += ")


def emitted(code):
    """a function of the bytes given, between TCC's own frame"""
    return "void __emit__(); void f(int a, int b, int c, int d) {" + "".join(
        f" __emit__({', '.join(f'(char){x}' for x in code[k:k + 16])});"
        for k in range(0, len(code), 16)) + " }"


def chained(n, ways=2):
    """invented assembler: ends that leave each another number in DX, one chain of n ifs that all of
    them go through, and then DX is used"""
    def when(j, more):                       # cmp [bp+4],0; je past it; inc [bp+4]; more
        off = 4 + 2 * (j % 4)
        return [0x83, 0x7E, off, 0, 0x74, 3 + len(more), 0xFF, 0x46, off] + more
    out, chain = [], sum((when(j, []) for j in range(n)), [])
    for w in range(ways):
        left = (ways - w - 1) * 15 + 3       # mov dx,100 + w; jmp to the chain
        out += when(w, [0xBA, 100 + w, 0, 0xE9, left, 0])
    return emitted(out + [0xBA, 99, 0] + chain + [0x89, 0x56, 4])          # mov [bp+4],dx


def doubled(n):
    """invented assembler: AX the sum of what it was and what it was, n times (mov dx,ax; imul
    word [bp+4]; add ax,dx)"""
    return emitted([0x8B, 0x46, 6] + [0x8B, 0xC8, 0xF7, 0x6E, 4, 0x03, 0xC1] * n + [0x89, 0x46, 4])


def _work(src, opts="-ms -O"):
    data, msg = decompile.compile_c(src, opts.split())
    if data is None:
        raise SystemExit(f"deccheck: {msg}\n{src}")
    r = decompile.decompile(objview.Object(data, opts.split()), "_f", opts.split())
    return r


def ends():
    """functions that would not end -> (how many, what is wrong)"""
    bad, some = [], [(f"{LONG[k][0]!r}", lambda n, k=k: "extern int g, h, t[], *p, *q; "
                      f"int f(void) {{ return {longer(k, n)}; }}") for k in range(len(LONG))]
    for what, make in some + [("one chain for many paths", chained)]:
        one, two = (_work(make(n)) for n in (TERMS, 2 * TERMS))
        if two.work > 5 * one.work or two.cut or two.work > decompile.WORK // 8:
            bad.append(f"{what}: {one.work} steps for {TERMS}, {two.work} for {2 * TERMS}")
        if make not in (chained, some[-1][1]) and {one.verdict, two.verdict} != {"EXACT"}:
            bad.append(f"{what}: {one.verdict}, {two.verdict}\n{two.text}")
    r = _work(doubled(40))                   # no C of a size that anybody can read
    if r.verdict == "EXACT" or r.cut or r.work > decompile.WORK // 8:
        bad.append(f"a text that doubles: {r.verdict}, {r.work} steps, {r.why}")
    more, n = ruined()
    return len(some) * 2 + 5 + n, bad + more + misled() + seeded()


SEEDED = """extern int g, h, t[]; int f(int n, int *p) { int k = 0; while (n--) {
    if (p[n] == g) k = t[n]; else if (p[n] > h) k += p[n]; else g++; t[k] = n; } return k; }"""


def seeded():
    """the order of a set of names is another in each run (PYTHONHASHSEED); the steps of work and
    the text are not -> what is wrong"""
    run = [sys.executable, "-c", "import sys; sys.path.insert(0, sys.argv[1]); import deccheck; "
           "r = deccheck._work(deccheck.SEEDED); print(r.work, r.compiles, r.verdict, r.text)",
           str(Path(__file__).resolve().parent)]
    got = {subprocess.run(run, env={**os.environ, "PYTHONHASHSEED": str(k)}, text=True,
                          stdout=subprocess.PIPE).stdout for k in range(3)}
    return [] if len(got) == 1 and " EXACT " in min(got) else [
        "not the same steps in each run: " + "; ".join(x[:20] for x in sorted(got))]


def misled():
    """a type of the others that no C has, of a function that is not as its header says it: it is
    seen only when the header is left out -> what is wrong: the other readable forms have to stay"""
    opts = ["-ms", "-O"]
    ob = objview.Object(decompile.compile_c(
        "extern unsigned char *s; extern int h(int *), mine(), signal(int, int (*)()); "
        "void f(int n) { signal(2, mine); s[n & 0x7F] = h(&n); }", opts)[0], opts)
    decompile.decompile(ob, "_f", opts)      # what they agree on is worked out
    ob.agreed["o", "_signal"] = cgen.T("arr", to=cgen.INT, n=1)
    r = decompile.decompile(ob, "_f", opts)
    return [] if r.verdict == "EXACT" and "0x7F" in r.text and "h(int *)" in r.text else [
        f"with a wrong type of the others: {r.verdict}\n{r.text}"]


RUIN = "int n = 3; static int k(int a) { return a * n; } int f(int a) { return k(a) + 1; } " \
    "int far g(int a) { return f(a) - k(n); }"


def ruined():
    """objects with one function that the tools fail on, or that has no ret -> (what is wrong, how
    many)"""
    bad, n = [], 0
    for opts in ("-ms -O", "-ml -O", "-mh", "-ms -p"):
        o = opts.split()
        data = decompile.compile_c(RUIN, o)[0]
        for me in objview.Object(data, o).funcs:
            for how in ("no ret", "an error"):
                ob, n = objview.Object(data, o), n + 1
                if how == "no ret":
                    f = ob.func(me)
                    code = bytearray(ob.obj.segments[f.seg])
                    code[f.start:f.end] = b"\x90" * (f.end - f.start)
                    ob.obj.segments[f.seg] = bytes(code)
                    ob = objview.Object(ob.obj, o)
                was = lift.Lifter.run

                def run(self):
                    if how == "an error" and self.f.name == me:
                        raise OSError("planted")
                    return was(self)
                try:
                    lift.Lifter.run = run
                    w = whole.whole(ob, o)
                except Exception as e:
                    bad.append(f"{opts}: {how} in {me}: raised {decompile.trouble(e)}")
                    continue
                finally:
                    lift.Lifter.run = was
                left = {x: v for x, v in w.funcs.items() if x != me and v[0] != "EXACT"}
                why = w.funcs[me][1]
                if left or w.funcs[me][0] != "INCOMPLETE" or not (
                        "no ret" in why if how == "no ret" else re.search(
                            r"OSError planted \(\w+\.py:\d+\)", why)):
                    bad.append(f"{opts}: {how} in {me}: {w.funcs}")
    return bad, n


def expected(src):
    out = {}
    for m in re.finditer(r"/\* (incomplete|near): ([\w ]+?) \*/", src):
        for n in m[2].split():
            out[n.lower()] = m[1].upper()
    return out


_SHARED = {}                                 # {a file: what Decompiler.shared() says of it}


def some_of(jobs):
    """one() of functions of the same file: what they share is looked for once.  That each gives
    the same after others, and the last of them from an Object that looks for it anew, in_turn()
    checks"""
    return [one(job) for job in jobs]


def one(job):
    path, name, data, opts, want, budget, (parts, emit) = job
    ob = objview.Object(data, opts)
    if path in _SHARED:
        ob.records, ob.agreed, ob.widths = _SHARED[path]
    d = decompile.Decompiler(ob.func(name), opts, budget)
    r = d.run()
    if ob.records is not None:
        _SHARED.clear()
        _SHARED[path] = ob.records, ob.agreed, ob.widths
    bad = []
    how = ob.funcs[name].foreign()
    if how and not by_hand(path.read_text("latin1"), name):
        bad.append(f"{name}: taken for assembler: {how}")
    if r.verdict != want:
        bad.append(f"{decompile.report(ob.funcs[name], r)}   expected {want}")
    old = by_place(r.text, r.frame)
    bad += [f"{name}: its C should have {p}:\n{r.text}" for p in parts
            if p not in old and p not in r.text]
    if bool(r.emits) != bool(emit) or bool(r.emits) != ("__emit__(0" in r.text):
        bad.append(f"{name}: emits {r.emits}")
    bad += [f"{name}: {x}" for x in r.faults]
    kinds = []
    if r.verdict == "EXACT":
        for kind in FAULTS:
            if kind in ("callee", "reach") and d.f.opt.model not in "mlh":
                continue
            wrong = [(text, r.names) for text in PLANT[kind](r.text)] if kind in PLANT else \
                wrong_outside(d, r.text, r.names) if kind == "outside" else \
                names_wrong(kind, r.text, r.names, d.f.opt)
            for text, names in wrong:
                t = decompile.Try()
                t.score = None
                d.judge(t, text, names)
                kinds.append((kind, FAILED in t.messages))
                if t.score == 0 and not (kind in ("branch", "relation") and
                                         same_object(r.text, text, opts)):
                    bad.append(f"{name}: a wrong {kind} passed as exact:\n{text}")
    hurt = 0
    if r.verdict == "EXACT" and any(objview.dictlib.esc(x) for x in d.f.ins):
        hurt, more = damaged(ob, name, opts, r.text, r.names)
        bad += more
    keep = {k: getattr(r, k) for k in ("verdict", "text", "why", "score", "parts")}
    return path.name, name, r.verdict, r.gained, r.gotos, kinds, bad, hurt, r.text, keep


# ---- the whole file

# the lines of the declarations and definitions of what is in the file
WHOLE = r"(?m)^(?!extern|struct \w+ \{|    |#|/\*|\}).*"


def _initialiser(text):
    for m in re.finditer(WHOLE + r" = .*;.*$", text):
        n = re.search(r"(?<![\w.\[\"])\d+(?![\w.\]])", m[0][m[0].index(" = "):])
        if n:
            a = m.start() + m[0].index(" = ") + n.start()
            yield text[:a] + str(int(n[0]) + (1 if int(n[0]) % 256 != 255 else -1)) + \
                text[a + len(n[0]):]


def _order(text):
    lines = text.split("\n")
    for k in range(len(lines) - 1):
        a, b = lines[k:k + 2]
        if all(re.match(WHOLE + r" = .*;", x) for x in (a, b)):
            yield "\n".join(lines[:k] + [b, a] + lines[k + 2:])


def _public(text):
    names = [re.search(r"(\w+)(?:\[\d*\])*(?:\(|;| =|\))", m[0])[1] for m in re.finditer(
        WHOLE + r"(?:;| = .*;).*$", text) if "(*" not in m[0]]
    for n in dict.fromkeys(names):
        rx = re.compile(WHOLE.replace(".*", "") + rf"(static )?(?=[^=(\n]*\b{n}\b)")
        yield rx.sub(lambda m: "" if m[1] else "static ", text)


def _moved(text):
    head, *parts = re.split(r"(?m)^(?=/\* FUNCTION )", text.rstrip("\n") + "\n\n")
    for k in range(len(parts) - 1):
        yield head + "".join(parts[:k] + [parts[k + 1], parts[k]] + parts[k + 2:])


def _prototype(text):
    other = {"int": "long", "long": "int", "double": "float", "char": "long", "unsigned": "long",
             "float": "int"}
    for m in re.finditer(r"(?m)^extern (\w+)\b.*?\((\w+)?(?=[,)])", text):
        for k in (1, 2):
            if m[k] in other:
                yield text[:m.start(k)] + other[m[k]] + text[m.end(k):]


def _merged(text):
    start = text.index("/* FUNCTION ")
    got = list(re.finditer(r'"(?:[^"\\\n]|\\.)*"', text[start:]))
    for m in got:
        line = text[text.rfind("\n", 0, start + m.start()) + 1:text.index("\n", start + m.end())]
        if line[0] != " " or line[-1] != ";":
            continue                         # not of a function
        for other in sorted({x[0] for x in got} - {m[0]})[:1]:
            yield text[:start + m.start()] + other + text[start + m.end():]


def _size(text):
    for m in re.finditer(WHOLE + r"\[(\d+)\];", text):
        yield text[:m.start(1)] + str(int(m[1]) + 1) + text[m.end(1):]


AMISS = {"initialiser": _initialiser, "order": _order, "public": _public, "moved": _moved,
         "prototype": _prototype, "merged": _merged, "size": _size}
FEW = 25                                     # of each kind in a file, at most


def same_object(one, other, opts):
    """whether two texts give the same object: of a test that decides nothing (if (c) ;) TCC keeps
    the compare and no jump, and the other sense is no fault"""
    a, b = (decompile.compile_c(x, opts)[0] for x in (one, other))
    return None not in (a, b) and bare(a) == bare(b)


def bare(data):
    """an object without its comments and line numbers"""
    out, p = b"", 0
    while p + 3 <= len(data):
        n = 3 + struct.unpack_from("<H", data, p + 1)[0]
        if data[p] not in (0x88, 0x94):
            out += data[p:p + n]
        p += n
    return out


def whole_one(job):
    """a file from the results of its functions -> ({kind: how many faults}, what is wrong)"""
    name, src, data, opts, got = job
    w = whole.Whole(objview.Object(data, opts), opts, results={
        n: types.SimpleNamespace(**r) for n, r in got.items()})
    said = re.search(r"/\* whole: (\w+) ?(.*?) \*/", src)
    want = said[1] if said else "PARTIAL" if any(
        r["verdict"] != "EXACT" for r in got.values()) else "IDENTICAL"
    bad, count = [], collections.Counter()
    if w.verdict != want or said and said[2] not in w.causes:
        bad.append(f"{name}: the whole file is {w.verdict}, not {want}: {w.why}\n{w.text}")
    bad += [f"{name}: {n} is {v} in the whole file: {why}" for n, (v, why) in w.funcs.items()
            if v != got[n]["verdict"]]
    more, n = broken(name, data, opts, got)
    bad += more
    count["declaration"] = n
    if w.verdict not in ("IDENTICAL", "HOLES"):
        return count, bad
    text, right, holes = w.text, bare(w.given), w.verdict == "HOLES"
    for kind, plant in AMISS.items():
        for wrong in itertools.islice(plant(text), FEW):
            w.check(wrong)
            if w.given is None or bare(w.given) == right:
                continue                     # no C, or the same: not a fault
            count[kind] += 1
            if holes:                        # an order or a prototype is not in this verdict
                if w.verdict == "HOLES" and kind in ("initialiser", "merged"):
                    bad.append(f"{name}: a wrong {kind} is HOLES:\n{wrong}")
                continue
            fine = {"initialiser": ("FUNCTIONS",), "merged": ("PARTIAL",)}.get(
                kind, ("FUNCTIONS", "PARTIAL"))
            if w.verdict not in fine:
                bad.append(f"{name}: a wrong {kind} is {w.verdict}: {w.diffs}:\n{wrong}")
            if kind == "initialiser" and all(d[4] == "SAME" for d in w.data):
                bad.append(f"{name}: a wrong {kind} and all the data the same:\n{wrong}")
    return count, bad


# ---- names that are not the program's, and the map of the new ones

GROUP = 6                                    # functions of a file that go to a process together
RENAMED = 10                                 # programs of two files made at random


def program(k):
    """two files made at random, their options -> [(C, the variables without a value that it
    defines)]: each has some, and the second uses some of the first's"""
    rng = random.Random(f"names {k}")
    kinds = ("int {}", "char {}", "long {}", "char {}[37]", "int {}[21]", "unsigned char {}",
             "char *{}", "struct s {{ int a; char b; }} {}")
    names = [f"{rng.choice('abcxyz')}{rng.choice(('', 'a', 'to', 'num'))}{j}" for j in range(24)]
    out = []
    for own, others, f in ((names[:14], [], "one"), (names[14:], names[:4], "two")):
        decl = [re.sub("struct s", f"struct s{n}", rng.choice(kinds)).format(n) for n in own]
        body = []
        for d, n in zip(decl, own):
            x = f"{n}.a" if "struct" in d else f"{n}[1]" if "[" in d else n
            body.append(f"{x} = {x} + 1;" if "[" not in d else f"{x}++;")
        extern = [f"extern char {n}[];" for n in others]
        body += [f"{n}[i] = 0;" for n in others]
        rng.shuffle(body)
        half = len(body) // 2
        out.append(("\n".join(extern + [f"{d};" for d in decl] + [
            f"int at_{f}[2] = {{ {k % 9 + 1}, 2 }};",
            f"void {f}(int i) {{ {' '.join(body[:half])} }}",
            f"int {f}_2(int i) {{ {' '.join(body[half:])} return at_{f}[i]; }}"]) + "\n", own))
    return out, (SETS + ("-ml -G -O", "-mc -p", "-ms -G -O -a"))[k % 7].split()


def by_address(data, names):
    """an object with other names for its publics and externals"""
    o = objview.dictlib.ObjFix(data)

    def new(s):
        return names.get(s, s)
    o.publics = {new(s): v for s, v in o.publics.items()}
    o.externals = [new(s) for s in o.externals]
    for fs in o.fixups.values():
        for f in fs:
            if f.target[0] == "E":
                f.target = "E", new(f.target[1]), f.target[2]
    return o


def rising(at):
    """how many of a list can stay, at most, for it never to go down"""
    top = []
    for x in at:
        k = bisect.bisect_right(top, x)
        top[k:k + 1] = [x]
    return len(top)


def renamed(k):
    """a program the variables of which are named by their address, as those of an EXE: each file
    is its object with the map that it asks, and with that of all; a wrong map is not -> (how many
    names, how many wrong maps, what is wrong)"""
    files, opts = program(k)
    datas = []
    for src, _ in files:
        data, msg = decompile.compile_c(src, opts)
        if data is None:
            raise SystemExit(f"deccheck: {src}{msg}")
        datas.append(data)
    names, base = {}, 0x1000 * (k % 5 + 2) + 0x10 * (k % 9)      # its last digits: no order
    for data in datas:
        o = objview.dictlib.ObjFix(data)
        for s, (seg, off) in o.publics.items():
            if seg and "BSS" in seg:
                names[s] = f"{'_g' if s[0] == '_' else 'G'}_{base + off:04X}"
        base += len(o.segments["_BSS"])
    one, two = (by_address(d, names) for d in datas)
    bad, planted, results = [], 0, {}

    def file(o, given=None):
        ob = objview.Object(o, opts)
        got = results.get(id(o))
        w = whole.Whole(ob, opts, results=got, names=given)
        results[id(o)] = w.results
        return w

    def say(text):
        bad.append(f"names at random {k}, {' '.join(opts)}: {text}\n{files[0][0]}{files[1][0]}")
    first = [file(o) for o in (one, two)]
    for o, w in zip((one, two), first):
        at = [whole.place(w.cname(s)) for _, s in sorted(
            (v[1], s) for s, v in o.publics.items() if "BSS" in v[0])]
        if w.verdict != "IDENTICAL":
            say(f"the file is {w.verdict}: {w.why}\n{w.text}")
        if len(w.names) != len(at) - rising(at):
            say(f"{len(w.names)} new names of {len(at)}, when {rising(at)} could stay")
        if file(o).names != w.names:
            say("another map the second time")
    maps = {n: w.names for n, w in zip(("one", "two"), first)}
    here = {*one.publics, *one.externals, *two.publics, *two.externals}
    every, wrong = whole.join_names(maps, here)
    if wrong or every != {**maps["one"], **maps["two"]}:
        say(f"the maps do not join: {wrong}")
    for o, w in zip((one, two), first):
        w2 = file(o, every)
        used = {s for s in every if s in o.publics or s in o.externals}
        if w2.verdict != "IDENTICAL" or w2.names != {s: every[s] for s in used}:
            say(f"with the map of all the file is {w2.verdict}: {w2.why}\n{w2.text}")
        if any(re.search(rf"\b{w2.cname(s)}\b", w2.text) for s in used):
            say(f"an old name is still there:\n{w2.text}")
    which, names = max(((o, w.names) for o, w in zip((one, two), first)), key=lambda x: len(x[1]))
    w = file(which, names)
    some = sorted(names)
    amiss = [{}] if some else []
    for s in some:
        amiss.append({x: n for x, n in names.items() if x != s})               # missing
    for a, b in zip(some, some[1:]):
        amiss.append({**names, a: names[b], b: names[a]})                      # swapped
        amiss.append({**names, a: names[b]})                                   # two to one
    for given in amiss:
        planted += 1
        try:
            v = file(which, given).verdict
        except ValueError:
            v = "refused"
        if v == "IDENTICAL":
            say(f"a wrong map is IDENTICAL: {given}, not {names}")
    for a, b in zip(some, some[1:] + some[:1]):       # and the judge alone, the text being right
        for given in ({x: n for x, n in names.items() if x != a}, {
                **names, a: names[b], b: names[a]}):
            if given == names:
                continue
            planted += 1
            w.names, w.back = given, {n: s for s, n in given.items()}
            w.check(w.text)
            if w.verdict == "IDENTICAL":
                say(f"the judge takes a wrong map: {given}, not {names}")
    return len(maps["one"]) + len(maps["two"]), planted, bad


def maps_wrong():
    """the maps that join_names() may not join, what it says of them, a public of the library's, and
    a name inside an address"""
    bad = []
    for maps, here, left, how in (
            ({"a": {"_x": "_x_a"}, "b": {"_x": "_x_b"}}, (), {}, "_x: _x_a in a, _x_b in b"),
            ({"a": {"_x": "_x_a"}, "b": {"_x": "_x_a", "_y": "_y_a"}}, (),
             {"_x": "_x_a", "_y": "_y_a"}, None),
            ({"a": {"_x": "_x_a"}}, ("_x", "_x_a"), {}, "is another name already"),
            ({"a": {"_x": "_x_a"}, "b": {"_x_a": "_x_a_b"}}, (), {"_x_a": "_x_a_b"},
             "is another name already"),
            ({"a": {"_x": "_x_1_a"}, "b": {"_y": "_y_a"}}, (), {"_y": "_y_a"},
             "is not _x with something more"),
            ({"a": {"_x": "_y_a", "_y": "_x_a"}}, (), {}, "is not _x with something more"),
            ({"a": {"_x": "_z_a", "_y": "_z_a"}}, (), {}, "are both _z_a"),
            ({"a": {"_x": "_x_" + "a" * 31}}, (), {}, "longer than TCC tells apart")):
        got, wrong = whole.join_names(maps, here)
        if got != left or bool(wrong) != bool(how) or how and how not in " ".join(wrong):
            bad.append(f"the maps {maps} joined: {got}, {wrong}")
    src = "int aa; int ba; int ca; int da;\nchar t[] = \"abc\"; char *q = t;\n" \
        "int f(void) { return aa + ba + ca + da + *q; }\n"
    data, _ = decompile.compile_c(src, ["-ms"])
    order = sorted((v[1], s) for s, v in objview.dictlib.ObjFix(data).publics.items()
                   if v[0] == "_BSS")
    news = ("_z1", "_errno", "_a1", "_b1")
    o = by_address(data, {s: n for (_, s), n in zip(order, news)})
    w = whole.Whole(objview.Object(o, ["-ms"]), ["-ms"])
    if "_errno" in w.names or not w.names or w.verdict != "IDENTICAL":
        bad.append(f"the names changed round one of the library's: {w.names}")
    o = objview.dictlib.ObjFix(data)
    o.publics["_inside"] = "_DATA", o.publics["_q"][1] + 1
    w = whole.Whole(objview.Object(o, ["-ms"]), ["-ms"])
    if w.verdict == "IDENTICAL" or "a name inside an address" not in w.causes:
        bad.append(f"a name inside an address: {w.verdict}, {w.why}")
    data, _ = decompile.compile_c(
        r'char *f(int i) { return i ? "abc" : "\x1f\x8b"; } char *g(void) { return "def"; }',
        ["-ms"])
    o = objview.dictlib.ObjFix(data)
    o.publics["_g_4"] = "_DATA", 4           # a string that is given as a variable
    w = whole.Whole(objview.Object(o, ["-ms"], [0, 7]), ["-ms"])
    if w.verdict != "JOINED" or "a string with a name, or two files joined" not in w.causes:
        bad.append(f"a string with a name: {w.verdict}, {w.why}")
    return 11, bad


class Spoiled(whole.Whole):
    """a file one declaration of which does not compile until it is in another form"""

    def __init__(self, of, until, *args, **kw):
        self.of, self.until = of, until
        super().__init__(*args, **kw, prefer=self.liked)

    def compose(self, heads=()):
        text = super().compose(heads)
        if self.forms.get(self.of, (0,))[0] < self.until:
            lines = text.split("\n")
            for k, of in self.declares.items():
                if of == self.of and k <= len(lines):
                    lines[k - 1] = "nowhere " + lines[k - 1]
            text = "\n".join(lines)
        return text


def uses(w, of):
    """the names in a file that need a declaration: its own; of a struct, also those of the structs
    that have it inside and of the variables of that type"""
    if of[0] != "struct":
        return [w.rename.get(of[1], of[1])]
    names, todo = set(), [of[1]]
    while todo:
        st = w.types.all[todo.pop()]
        if st.name not in names:
            names.add(st.name)
            todo += [s.name for s in w.types.all.values() if any(
                w.has(t, st) for _, _, t in s.fields)]
    structs = [w.types.all[n] for n in names]
    types = [(w.rename.get(i.name, i.name), i.type) for lst in w.items.values() for i in lst
             if i.type is not None] + [(n, t) for n, (t, *_) in w.externs.items()]
    return sorted(names | {n for n, t in types if any(w.has(t, st) for st in structs)})


def broken(name, data, opts, got):
    """spoil one declaration of each kind -> (what is wrong, how many)"""
    def file(cls, *args):
        return cls(*args, objview.Object(data, opts), opts, results={
            n: types.SimpleNamespace(**r) for n, r in got.items()})
    good, bad, n = file(whole.Whole), [], 0
    Spoiled.liked = good.prefer
    kinds = {}
    for of in good.declares.values():
        kinds.setdefault(of[0], of)
    for of in kinds.values():
        for until in (1, 3) if of[0] != "struct" else (1,):
            w = file(Spoiled, of, until)
            n += 1
            if w.given is None or of not in w.forms:
                bad.append(f"{name}: {of} spoiled, and the file does not compile: {w.why}")
                continue
            word = re.compile(r"\b(" + "|".join(uses(good, of)) + r")\b")
            for f, (v, _) in good.funcs.items():
                p = good.parts.get(f)
                if v == "EXACT" != w.funcs[f][0] and not word.search("\n".join(
                        good.body(p) + [good.signature(p)[0]])):
                    bad.append(f"{name}: {of} spoiled, and {f} is {w.funcs[f]}")
            if w.verdict == "IDENTICAL" and until == 3 and of[0] == "item":
                bad.append(f"{name}: {of} left out, and the file is IDENTICAL")
    return bad, n


def one_struct(texts, opts):
    """the structs of an object: each name has one definition in all the texts of its functions,
    and those of all, in one file, compile -> (how many, what is wrong)"""
    structs, several = style.several(texts)
    bad = [f"struct {n} is not the same in all the functions" for n in several]
    if structs and not bad:
        obj, msg = decompile.compile_c(style.together(structs) + "int x;\n", opts)
        if obj is None:
            bad.append(f"the structs together do not compile: {msg}")
    return len(structs), bad


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--files", default="")
    ap.add_argument("--func", default="")
    ap.add_argument("--budget", type=int, default=decompile.BUDGET)
    ap.add_argument("--jobs", type=int, default=max(1, min(10, (os.cpu_count() or 2) - 2)))
    ap.add_argument("--random", type=int, default=RANDOM, help="how many files made at random")
    ap.add_argument("-v", action="store_true", help="each function's verdict")
    a = ap.parse_args(argv)
    sys.setrecursionlimit(5000)              # structs that point to one another
    t0 = time.time()
    jobs = []
    for path in sorted(TESTS.glob("*.c")):
        if not re.search(a.files, path.name):
            continue
        src = path.read_text("latin1")
        opts = re.match(r"/\* opts: (.*?) \*/", src)[1].split()
        data, msg = decompile.compile_c(src, opts)
        if data is None:
            raise SystemExit(f"deccheck: {path.name}: {msg}")
        want = expected(src)
        for n in objview.Object(data, opts).funcs:
            if re.search(a.func, n):
                jobs.append((path, n, data, opts, want.get(n.lstrip("_").lower(), "EXACT"),
                             a.budget, demands(src, n)))
    some = a.random and (a.random == RANDOM or max(1, a.random * TABLES // RANDOM))
    some = TABLES if some is True else some
    with mp.Pool(a.jobs) as pool:            # all in one queue, so that nothing waits for the
        entire, turns, texts, got = [], [], {}, []                   # last of its kind; the
        for path, lst in itertools.groupby(jobs, lambda job: job[0]):    # shortest come last
            lst = list(lst)
            for k in range(0, len(lst), GROUP):
                texts.setdefault(path, []).append((lst[k:k + GROUP], pool.apply_async(
                    some_of, (lst[k:k + GROUP],))))
        for path, lst in texts.items():
            t = {}
            for some_jobs, g in lst:
                got += g.get()
                t.update((job[1], x[9]) for job, x in zip(some_jobs, g.get()))
            if a.func:
                continue
            _, _, data, opts, *_ = lst[0][0][0]
            entire.append(pool.apply_async(whole_one, (
                (path.name, path.read_text("latin1"), data, opts, t),)))
            turns.append(pool.apply_async(in_turn, ((path.name, data, opts, a.budget, {
                n: (r["verdict"], r["text"]) for n, r in t.items()}),)))
        fixed = [pool.apply_async(f) for f in (pairs, parts, native, joins, listed, maps_wrong,
                                               signs, refusals, ends)]
        news = [pool.apply_async(renamed, (k,)) for k in range(a.random and max(
            1, a.random * RENAMED // RANDOM))]
        real = pool.map_async(real_one, [(k, a.budget) for k in range(
            a.random * REALS // RANDOM)], chunksize=4)
        table = pool.map_async(table_one, range(some), chunksize=4)
        joint = pool.map_async(join_one, [(k, a.budget) for k in range(some)], chunksize=4)
        rand = pool.map_async(random_one, [(k, a.budget) for k in range(a.random)], chunksize=4)
        entire, turns, fixed, news = ([x.get() for x in lst]
                                      for lst in (entire, turns, fixed, news))
        rand, real, table, joint = (x.get() for x in (rand, real, table, joint))
    (right, wrong, judged), (apart, part_bad), native_bad, (both, join_bad), \
        (sure, list_bad), (sorts, map_bad), (twos, sign_bad), (forms, form_bad), \
        (ended, end_bad) = fixed
    count, faults, bad = {}, {k: [0, 0] for k in FAULTS}, []
    files = {}
    for job, g in zip(jobs, got):
        files.setdefault(g[0], (job[3], []))[1].append(g[8])
    shared = 0
    for file, (opts, texts) in files.items():
        n, b = one_struct(texts, opts)
        shared += n
        bad += [f"{file}: {x}" for x in b]
    for file, name, verdict, gained, gotos, kinds, b, *_ in got:
        count[verdict] = count.get(verdict, 0) + 1
        for kind, broken in kinds:
            faults[kind][0] += 1
            faults[kind][1] += broken
        bad += [f"{file}: {x}" for x in b]
        if a.v:
            print(f"{file:12} {name:20} {verdict}")
    bad += judged
    lost = {k: sum(x[0] == k for x in rand) for k in LOST}
    for k, n in LOST.items():
        if lost[k] > (n if a.random <= RANDOM else 2 * n * a.random // RANDOM):
            bad.append(f"at random: {lost[k]} {k}, at most {n} in {RANDOM}")
    bad += [f"at random, {t}" for k, x in rand if k != "not exact" or a.v for t in x]
    other = {k: sum(x[0] == k for x in real) for k in REAL}
    for k, n in REAL.items():
        if other[k] > (n if a.random <= RANDOM else 2 * n * a.random // RANDOM):
            bad.append(f"numbers at random: {other[k]} {k}, at most {n} in {REALS}")
    bad += [f"numbers at random, {t}" for k, x in real if k != "not exact" or a.v for t in x]
    unsure, unlike = sum(x[0] or 0 for x in table), sum(x[0] is None for x in table)
    for n, most, text in ((unsure, UNSURE, "constants as variables"),
                          (unlike, UNLIKE, "not exact")):
        if n > (most if some <= TABLES else 2 * most * some // TABLES):
            bad.append(f"tables at random: {n} {text}, at most {most} in {TABLES}")
    bad += [f"tables at random, {t}" for _, x in table for t in x]
    kinds = {k: sum(x[1].count(k) for x in joint) for k in LOST}
    bad += [f"joined at random, {t}" for _, _, x in joint for t in x]
    bad += part_bad + native_bad + join_bad + list_bad + map_bad + sign_bad + form_bad + \
        end_bad
    bad += [t for _, _, b in news for t in b]
    bad += [x for _, b in entire for x in b] + [x for b in turns for x in b]
    amiss = sum((c for c, _ in entire), collections.Counter())
    for b in bad:
        print(b)
    print(f"deccheck: {len(got)} functions: " + ", ".join(
        f"{count.get(v, 0)} {v}" for v in ("EXACT", "NEAR", "INCOMPLETE")) +
        f"; {sum(g[3] for g in got)} only after the search; "
        f"{sum(g[4] > 0 and g[2] == 'EXACT' for g in got)} with goto")
    print(f"deccheck: {shared} structs shared by the functions of their file, one definition each")
    print("deccheck: planted faults: " + ", ".join(
        f"{n} wrong {k}{'es' if k in ('branch', 'reach') else 's' * (k[-1] != 's')} "
        f"({c} do not compile)"
        for k, (n, c) in faults.items()))
    print(f"deccheck: {sum(g[7] for g in got)} objects changed in a fixup or a constant of the "
          "8087")
    print(f"deccheck: the judge alone: {right} right texts, {wrong} wrong ones; "
          f"{len(judged)} misjudged")
    print(f"deccheck: {len(rand)} files at random: " + ", ".join(
        f"{n} {k}" for k, n in lost.items()) +
        f", {sum(bool(x) for k, x in rand if k != 'not exact')} wrong")
    print(f"deccheck: {len(real)} files of numbers at random: " + ", ".join(
        f"{n} {k}" for k, n in other.items()) +
        f", {sum(bool(x) for k, x in real if k != 'not exact')} wrong")
    print(f"deccheck: {apart} functions that read a part of a table; {len(table)} files of tables "
          f"at random, {unsure} constants as variables, {unlike} not exact, "
          f"{sum(bool(x) for _, x in table)} wrong")
    print(f"deccheck: {both} functions of joined objects and of wrong lists; {len(joint)} joined "
          f"at random, {sum(x[0] for x in joint)} arguments: " + ", ".join(
              f"{n} {k}" for k, n in kinds.items()) + f", {sum(bool(x[2]) for x in joint)} wrong")
    print(f"deccheck: {len(news)} programs named by address, {sum(x[0] for x in news)} new names, "
          f"{sum(x[1] for x in news) + sorts} wrong maps, {sum(bool(x[2]) for x in news)} wrong")
    print(f"deccheck: {sure} functions and texts with a list of constants, or a wrong one")
    print(f"deccheck: {len(entire)} whole files, {sum(bool(b) for _, b in entire)} wrong; "
          "planted in them: " + ", ".join(f"{amiss[k]} {k}" for k in (*AMISS, "declaration")))
    print(f"deccheck: {twos} pairs of texts with an int for an unsigned, {forms} texts that TCC "
          "takes or not, said without a compile")
    print(f"deccheck: {ended} functions that have to end, or leave the others alone")
    if not a.files and not a.func and min(
            [n for n, _ in faults.values()] + [amiss[k] for k in AMISS]) == 0:
        bad.append("a kind of fault was never planted")
    print(f"deccheck: {'FAILED, ' + str(len(bad)) if bad else 'ok'} ({time.time() - t0:.0f} s)")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
