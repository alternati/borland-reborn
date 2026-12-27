/* opts: -mc -G -O */
/* Interrupts, ports and registers by name, as with DOS.H; and what only __emit__ gives, in the
   functions of the line "emit" and in no other. */
/* emit: delay guarded saved text in_word out_word failed done */
/* text mouse: = _BX; */
/* text mode: _AH = 0; */
/* text open_file: _DS = FP_SEG(arg_4); */
/* text key: _FLAGS & 0x40 */
/* text colour: disable(); */
/* text quiet: outportb(0x61, inportb(0x61) & */
/* text at_es: _BP = FP_OFF(arg_4); */
/* text ones: _AL |= 3; */
/* text stop: geninterrupt(3); */
void __int__(int), __emit__();
unsigned char __inportb__(int);
void __outportb__(int, unsigned char);
#define inportb __inportb__
#define outportb __outportb__
#define geninterrupt __int__
#define disable() __emit__((char)0xfa)
#define enable() __emit__((char)0xfb)
#define FP_SEG(p) ((unsigned)(void _seg *)(void far *)(p))
#define FP_OFF(p) ((unsigned)(p))
#define MK_FP(seg, off) ((void _seg *)(seg) + (void near *)(off))
struct xy { int x, y; };
extern int g;
extern unsigned u;
extern unsigned char c;
extern char far *fp;
extern char buf[];
extern void act(int);

int mouse_there(void) { _AX = 0; geninterrupt(0x33); return _AX; }
void mouse(int *x, int *y, int *b) { _AX = 3; geninterrupt(0x33); *b = _BX; *x = _CX; *y = _DX; }
void cursor(struct xy *p) { _AH = 3; _BH = 0; geninterrupt(0x10); p->x = _DL; p->y = _DH; }
void mode(int m) { _AL = m; _AH = 0; geninterrupt(0x10); }
int open_file(char far *name)
{
    _DS = FP_SEG(name);
    _DX = FP_OFF(name);
    _AX = 0x3D00;
    geninterrupt(0x21);
    if (_FLAGS & 1)
        return -1;
    return _AX;
}
int read_file(int fd, char far *b, int n)
{
    int r;
    _BX = fd;
    _CX = n;
    _DX = FP_OFF(b);
    _AH = 0x3F;
    geninterrupt(0x21);
    r = _AX;
    if (_FLAGS & 1) {
        g = r;
        return -1;
    }
    return r;
}
void retrace(void) { while (inportb(0x3DA) & 8) ; while (!(inportb(0x3DA) & 8)) ; }
void colour(int n, unsigned char r, unsigned char b)
{
    disable();
    outportb(0x3C8, n);
    outportb(0x3C9, r);
    outportb(0x3C9, b);
    enable();
}
void sound(int f)
{
    unsigned d;
    d = 0x34DC / f;
    outportb(0x43, 0xB6);
    outportb(0x42, d);
    outportb(0x42, d >> 8);
    outportb(0x61, inportb(0x61) | 3);
}
void quiet(void) { outportb(0x61, inportb(0x61) & 0xFC); }
int key(void)
{
    _AH = 1;
    geninterrupt(0x16);
    if (_FLAGS & 0x40)
        return 0;
    _AH = 0;
    geninterrupt(0x16);
    return _AX;
}
void far *vector(int n) { _AH = 0x35; _AL = n; geninterrupt(0x21); return MK_FP(_ES, _BX); }
void hook(int n, void far *v)
{
    _DS = FP_SEG(v);
    _DX = FP_OFF(v);
    _AL = n;
    _AH = 0x25;
    geninterrupt(0x21);
}
void at_es(char far *s) { _ES = FP_SEG(s); _BP = FP_OFF(s); _AH = 0x13; geninterrupt(0x10); }
int space(int drive) { _DL = drive; _AH = 0x36; geninterrupt(0x21); return _AX * _BX; }
char by_si(void) { _ES = FP_SEG(fp); _SI = FP_OFF(fp); return *(char _es *)_SI; }
int either(int a) { if (a) _AH = 1; else _AH = 2; geninterrupt(0x21); return _AL; }
int print(void)
{
    int i;
    for (i = 0; i < 10; i++) {
        _DL = buf[i];
        _AH = 2;
        geninterrupt(0x21);
    }
    return i;
}
void teletype(char *s) { while (*s) { _AL = *s++; _BL = 7; _AH = 14; geninterrupt(0x10); } }
void stop(void) { geninterrupt(3); }
void ports(void) { c = inportb(0x60); g = inportb(u); u = inportb(0x40) | (inportb(0x40) << 8); }
int installed(void) { _AX = 0x4300; geninterrupt(0x2F); return _AL == 0x80; }
void crtc(int r, int v) { outportb(0x3D4, r); outportb(0x3D5, v >> 8); }
void ones(void) { _CX = g + 4; _AX = 0; _AL |= 3; geninterrupt(0x33); }

int delay(void) { _CX = 9; __emit__(0xE2, 0xFE); return g; }
void guarded(void) { __emit__(0x9C); disable(); g++; __emit__(0x9D); }
void saved(void) { __emit__(0x1E); g++; act(3); __emit__(0x1F); }
void text(char far *p)
{
    __emit__(0x1E, 0xC5, 0x56, 4);
    _AH = 9;
    geninterrupt(0x21);
    __emit__(0x1F);
}
int in_word(int p) { _DX = p; __emit__(0xED); return _AX; }
void out_word(int p, int v) { _DX = p; _AX = v; __emit__(0xEF); }
int failed(void) { __emit__(0xF9); return g; }
int done(void) { __emit__(0xF8); return g; }
