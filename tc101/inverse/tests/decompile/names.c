/* opts: -mm -p -u- -O -Z -G */
/* names under -u-: no underscore is put before a cdecl one, so those that have one in the object
   have it in the C; and the case of a cdecl name is the C's.  A cdecl name all in capitals is
   that of a pascal one too: only calls tell them apart, and not without arguments */
extern void cdecl _WARN(int code, long where);
extern void cdecl _note(void);
extern int cdecl _Limit;
extern int cdecl _LEVEL;
extern int depth;
extern char *cdecl _Names[];
extern void close_all(int how);

void warn_deep(long where)
{
    if (depth > _Limit)
        _WARN(3, where);
    else
        _note();
}

void cdecl _Reset(int how)
{
    _LEVEL = how;
    close_all(how);
    _WARN(0, 0L);
}

char *name_of(int n)
{
    return n < _LEVEL ? _Names[n] : 0;
}

void again(void)
{
    _Reset(_LEVEL + 1);
}
