"""From a function's instructions to a graph of statements and conditions (docs/DECOMPILER.md,
"Lifting").  Nothing here knows C's syntax or types: a value is a tree of N, a place a LV.

    g = Lifter(func, config).run()     # func: objview.Func; -> Graph (blocks in layout order)

Each basic block is executed symbolically: registers and the stack hold trees, what has an
effect (a store, a call) becomes a statement.  Where paths meet with a different value in a
register the value is a ?:, and where they meet with different things pushed, the code after
the meeting is one TCC cross-jumped (RULES.md, N-012) and is copied back into each path."""
import copy

import iced_x86

import dictlib
import objview

_R = iced_x86.Register
_M = iced_x86.Mnemonic
_K = iced_x86.OpKind

R16 = {_R.AX: "ax", _R.BX: "bx", _R.CX: "cx", _R.DX: "dx", _R.SI: "si", _R.DI: "di",
       _R.SP: "sp", _R.BP: "bp"}
R8 = {_R.AL: ("ax", 0), _R.BL: ("bx", 0), _R.CL: ("cx", 0), _R.DL: ("dx", 0),
      _R.AH: ("ax", 1), _R.BH: ("bx", 1), _R.CH: ("cx", 1), _R.DH: ("dx", 1)}
SEG = {_R.ES: "es", _R.DS: "ds", _R.SS: "ss", _R.CS: "cs"}
UNITS = {"ax": ("al", "ah"), "bx": ("bl", "bh"), "cx": ("cl", "ch"), "dx": ("dl", "dh"),
         "si": ("si",), "di": ("di",), "es": ("es",)}
SCRATCH = ("ax", "bx", "cx", "dx", "es")


class Fail(Exception):
    """the lifter met something it has no meaning for: (reason, address)"""
    def __init__(self, why, at=0):
        super().__init__(why)
        self.why, self.at = why, at


class Again(Exception):
    """read the function again, with these instructions as __emit__: (addresses,)"""


class Fewer(Exception):
    """a pascal function takes fewer words than was thought: (name, words)"""


class Spent(Exception):
    """a function has taken all the work that one may (Work)"""


class Work:
    """what has been done for a function, in steps: nodes of trees looked at or written, blocks
    looked at, instructions executed.  Never time, so that a function has the same C on every
    machine.  limit: the most, after which spend() raises Spent"""
    def __init__(self, limit):
        self.n, self.limit = 0, limit

    def spend(self, n=1):
        self.n += n
        if self.n > self.limit:
            raise Spent


WORK = [Work(1 << 62)]                       # of the function being decompiled: Decompiler.run
# what -O kept once was before in each path that comes to it, all in one function: less than a
# segment.  A reading that copies more takes for the code's own a register that is a variable
COPIES = 1 << 16
TREE = 1 << 13                               # nodes of one expression: more than any code gives


class F(int):
    """the size of a number of the 8087: 4 float, 8 double (and what an operation gives), 10 long
    double.  The class tells it from the size of an integer or a pointer"""


def isfp(sz):
    return isinstance(sz, F)


class N:
    """a value.  op, a (arguments), sz (bytes), f (what else the op needs), at (address of the
    instruction that made it).
    k value; ld LV; lea LV (offset of); seg name|target; b f=op x y; n f=op x; z, s x (widened);
    abs x;
    t x (low part); hi, lo x4; h8 x; sgn x; j hi lo; pa p4 x (far pointer + offset); fa seg off;
    ? c x y; && || c c; ! c; c f=(rel, sign) x y; = LV x; o= f=op LV x; pre f=step LV;
    old effect ld; ref effect; rv call; call f=target args; bw x1 (pushed, high byte unknown);
    in register; x text (unknown);
    port f=name args: inportb, outportb; mach (what it reads) f=(kind, number or bytes, text): an
    interrupt, cli, sti, or an instruction no C gives.
    Of the 8087 (sz an F): ld, b, n, c (its sign "f"), ? and rv as above; fk bytes, or 0 or 1 from
    fldz, fld1; i2f x (f: "u" from an unsigned long); f2i x (sz bytes of the integer); room, fw v k:
    a word pushed to hold a number, and one of v; sw a b: what comparing a with b left"""
    __slots__ = ("op", "a", "sz", "f", "at")

    def __init__(self, op, a=(), sz=2, f=None, at=0):
        self.op, self.a, self.sz, self.f, self.at = op, a, sz, f, at

    def __repr__(self):
        return f"{self.op}{'' if self.f is None else ':' + str(self.f)}/{self.sz}{self.a}"


class LV:
    """a place in memory or a register variable: base ('r', name), ('p', name) (a pseudo-register,
    _AX), ('g', symbol), ('f',) (the frame) or an N, a pointer (4 bytes: far; 2: near); terms
    ((scale, N)...), off, sz"""
    __slots__ = ("base", "terms", "off", "sz", "seg", "way", "by")

    def __init__(self, base, terms=(), off=0, sz=2, seg=None, way=0, by=0):
        self.base, self.terms, self.off, self.sz, self.seg = base, terms, off, sz, seg
        self.way = way                       # how many sums made it: p + (i + j) is 1
        self.by = by                         # where ES got the segment of a named place

    def __repr__(self):
        return f"LV({self.base},{self.terms},{self.off},{self.sz})"

    def moved(self, off, sz):
        return LV(self.base, self.terms, self.off + off, sz, self.seg, self.way, self.by)


def same(x, y):
    """structurally the same value; two calls are never the same"""
    if x is y:
        return True
    if type(x) is not type(y):
        return False
    if isinstance(x, N):
        WORK[0].spend()
        if x.op != y.op or x.sz != y.sz or x.f != y.f or isfp(x.sz) != isfp(y.sz) or \
                x.op in ("call", "=", "o=", "pre", "bf=", "in", "port", "mach"):
            return x.op == "in" and y.op == "in" and x.a == y.a
        return len(x.a) == len(y.a) and all(same(p, q) for p, q in zip(x.a, y.a))
    if isinstance(x, LV):
        return x.sz == y.sz and same_place(x, y)
    if isinstance(x, tuple):
        return len(x) == len(y) and all(same(p, q) for p, q in zip(x, y))
    return x == y


def same_place(x, y):
    return x.off == y.off and same(x.base, y.base) and same(x.terms, y.terms)


def K(v, sz=2, at=0):
    return N("k", (v & (1 << 8 * sz) - 1,), sz, None, at)


def _run(m):
    """(shift, width) of the bits set in m, which are all together, or None"""
    s = (m & -m).bit_length() - 1
    return (s, m.bit_length() - s) if m and m >> s & (m >> s) + 1 == 0 else None


def _wordfield(y, top):
    """(place, (shift, width, signed)) if y may be a field of more than a byte
    (bitfield.c:53-79), which begins before bit top"""
    if y.op != "b" or y.sz != 2 or y.a[1].op != "k":
        return None
    x, k = y.a[0], y.a[1].a[0]
    if y.f == "&" and k and k & k + 1 == 0:
        s, w = 0, k.bit_length()
        if x.op == "b" and x.f == ">>u" and x.a[1].op == "k":
            x, s = x.a[0], x.a[1].a[0]
        f = (s, w, False)
    elif y.f == ">>s" and k < 16:
        up = 0
        if x.op == "b" and x.f == "<<" and x.a[1].op == "k":
            x, up = x.a[0], x.a[1].a[0]
        f = (k - up, 16 - k, True)
    else:
        return None
    return (x.a[0], f) if x.op == "ld" and x.sz == 2 and not _isreg(x.a[0]) and \
        0 <= f[0] < top and 8 < f[0] + f[1] <= 16 else None


def unshift(func):
    """give the places of the frame that cgen.Gen.frame_blocks moved their offsets back: the
    graph is kept from one try to the next, and the next reads it anew"""
    for lv, off in getattr(func, "fshift", ()):
        lv.off = off
    func.fshift = []


def apart(func):
    """the ends that -O compared and left apart although their last instructions are the same
    bytes: [(instruction, instruction)], each the last of a block, the two blocks going on at
    one place.  The blocks that fall into a place or jump to it are compared from their last
    operations back, and what is the same operation on the same entries is kept once
    (crossjmp.c:76-90, :109-151): every block with the one that falls in, and without -G
    with each other too (crossjmp.c:253-268)"""
    body = func.body
    if not func.opt.jumps or not body:
        return []
    index = {x.start: k for k, x in enumerate(body)}

    def to(x):
        return next((v for _, _, kind, v in x.parts if kind == "br"), None)

    def last(k):                             # the instruction a block ends with, at k
        x = body[k] if 0 <= k < len(body) else None
        if x is None or to(x) is not None or x.cc is not None or \
                x.ins.mnemonic in (_M.RET, _M.RETF, _M.IRET):
            return None
        return x
    ends = {}
    for k, x in enumerate(body):
        if x.ins.mnemonic == _M.JMP and x.cc is None and to(x) is not None:
            ends.setdefault(to(x), []).append(last(k - 1))
    out = []
    for t, js in ends.items():
        fall = last(index[t] - 1 if t in index else len(body) - 1 if t == func.body_end
                    else -1)
        js = [x for x in js if x is not None]
        pairs = [(fall, x) for x in js] if fall is not None else []
        if not func.opt.speed:
            pairs += [(x, y) for i, x in enumerate(js) for y in js[i + 1:]]
        out += [(x, y) for x, y in pairs if x.raw == y.raw and x.parts == y.parts]
    return out


def after_step(func, x):
    """does the instruction x of the body load a place of the frame that the instruction
    before it stepped where it is, add [p],2; les bx,[p]?  -> the place, or None"""
    k = next((k for k, y in enumerate(func.body) if y is x), 0)
    mine = {v for _, _, kind, v in x.parts if kind == "frame"}
    y = func.body[k - 1] if k else None
    if y is None or not mine or x.ins.op0_kind != _K.REGISTER or \
            y.ins.mnemonic not in (_M.ADD, _M.SUB, _M.INC, _M.DEC) or \
            y.ins.op0_kind != _K.MEMORY or \
            mine != {v for _, _, kind, v in y.parts if kind == "frame"}:
        return None
    return min(mine)


def seams(func):
    """the loads of a place of the frame that -O should have dropped and did not: {where the
    second is: where the first is}.  The register still holds the variable: nothing between
    the two writes it, stores to the place, calls or is jumped to (peephole.c:55-80, :168-176,
    :218-221); nor stores through a pointer, where the function takes an address in the frame
    (:73, a variable whose address is taken).  So the registers were forgotten between them,
    which is done at the start of a block that a jump went to when the jumps were resolved
    (jumpopt.c:273, peephole.c:142-143).  No jump goes there now: the ends of the blocks
    before it were the same and are kept once, in a block that all of them go to
    (crossjmp.c:160-176).  Not when the first load comes after a step of the place, where
    it may be the step's value (after_step)"""
    body = func.body
    if not func.opt.jumps or not body:
        return {}
    info, regs = iced_x86.InstructionInfoFactory(), iced_x86.RegisterExt.full_register
    R = iced_x86.Register
    ways = {v for x in body for _, _, kind, v in x.parts if kind == "br"}
    lent = any(x.ins.mnemonic == _M.LEA and x.ins.memory_base == R.BP for x in body)
    out = {}
    for k, one in enumerate(body):
        if one.ins.mnemonic not in (_M.MOV, _M.LES) or one.ins.op0_kind != _K.REGISTER or \
                one.ins.op1_kind != _K.MEMORY or one.ins.memory_base != R.BP or \
                one.ins.memory_index != R.NONE:
            continue
        mine = {regs(u.register) for u in info.info(one.ins).used_registers()
                if u.access in objview.WRITES}
        at, wide = _s16(one.ins.memory_displacement), iced_x86.MemorySizeExt.size(
            one.ins.memory_size)
        for x in body[k + 1:]:
            if x.start in ways:
                break
            if x.raw == one.raw:
                if one.start in ways or after_step(func, one) is None:
                    out[x.start] = one.start
                break
            i = info.info(x.ins)
            if x.ins.flow_control not in (iced_x86.FlowControl.NEXT,
                                          iced_x86.FlowControl.CONDITIONAL_BRANCH) or \
                    any(regs(u.register) in mine and u.access in objview.WRITES
                        for u in i.used_registers()) or \
                    any(m.access in objview.WRITES and (
                        m.base in (R.SP, R.BP) and m.index != R.NONE or
                        lent and m.base not in (R.SP, R.BP, R.NONE) or
                        m.base == R.BP and _s16(m.displacement) < at + wide and
                        at < _s16(m.displacement) + iced_x86.MemorySizeExt.size(m.memory_size) or
                        x.ins.op1_kind == _K.REGISTER and regs(x.ins.op1_register) in mine)
                        for m in i.used_memory()):   # a register stored holds what it was
                    #                                  stored to from then on (peephole.c:192-213)
                break
    return out


def _s16(v):
    return (v & 0xFFFF) - 0x10000 if v & 0x8000 else v & 0xFFFF


def unjoined(func):
    """the places of the frame that two blocks use in their last instructions, the same bytes
    in both, where the two go on at one place and TCC, with -O, left them apart (apart):
    {offset}.  Such a place is two variables: blocks beside each other have the same bytes
    (frame.c:96-100), and each declaration is an entry of its own (cdecl.c:1570).  Not where
    one of the two loads what was stepped just before: that may be one variable, the value
    of ++p in a register against p itself (Lifter.kept)"""
    out = set()
    for x, y in apart(func):
        if after_step(func, x) is None and after_step(func, y) is None:
            out |= {v for _, _, kind, v in x.parts if kind == "frame" and v < 0}
    return out


def walk(x):
    """every N in a tree, outermost first, as a list"""
    out, todo = [], [x]
    while todo:
        x = todo.pop()
        kind = type(x)
        if kind is N:
            out.append(x)
            todo += x.a[::-1]
            if len(out) > TREE:              # one node in many places, each made of two
                raise Fail("an expression that doubles with each step", out[0].at)
        elif kind is LV:
            for _, t in x.terms[::-1]:
                todo.append(t)
            if type(x.base) is N:
                todo.append(x.base)
        elif kind is tuple:
            todo += x[::-1]
    WORK[0].spend(len(out))
    return out


def walk_on(x):
    """walk() for a loop that changes the tree on its way: what is below a node is looked up
    only after the loop has seen the node"""
    todo = [x]
    while todo:
        x = todo.pop()
        if isinstance(x, N):
            WORK[0].spend()
            yield x
            todo.extend(reversed(x.a))
        elif isinstance(x, LV):
            todo.extend(reversed(x.terms))
            if isinstance(x.base, N):
                todo.append(x.base)
        elif isinstance(x, tuple):
            todo.extend(reversed(x))


def rebuild(x, fn):
    """the tree with fn(node) (None: go on inside) applied from the outside in"""
    if isinstance(x, N):
        WORK[0].spend()
        y = fn(x)
        if y is not None:
            return y
        a = tuple(rebuild(p, fn) for p in x.a)
        if all(p is q for p, q in zip(a, x.a)):
            return x
        return N(x.op, a, x.sz, x.f, x.at)
    if isinstance(x, LV):
        base = rebuild(x.base, fn) if isinstance(x.base, N) else x.base
        terms = tuple((c, rebuild(t, fn)) for c, t in x.terms)
        if base is x.base and all(p[1] is q[1] for p, q in zip(terms, x.terms)):
            return x
        return LV(base, terms, x.off, x.sz, x.seg, x.way, x.by)
    return x


def clone(x, memo):
    """a copy with nodes of its own: a tail written twice"""
    if isinstance(x, N):
        if id(x) not in memo:
            WORK[0].spend()
            memo[id(x)] = y = N(x.op, (), x.sz, x.f, x.at)
            y.a = clone(x.a, memo)
        return memo[id(x)]
    if isinstance(x, LV):
        return LV(clone(x.base, memo) if isinstance(x.base, N) else x.base,
                  clone(x.terms, memo), x.off, x.sz, x.seg, x.way, x.by)
    if isinstance(x, (tuple, list)):
        return type(x)(clone(y, memo) for y in x)
    return x


def half(x4, hi, at=0):
    if x4.op == "k":
        return K(x4.a[0] >> 16 if hi else x4.a[0], 2, at)
    if x4.op == "ld":
        return N("ld", (x4.a[0].moved(2 if hi else 0, 2),), 2, None, at)
    if x4.op in ("z", "s") and x4.a[0].sz == 2 and not hi:
        return x4.a[0]
    return N("hi" if hi else "lo", (x4,), 2, None, at)


def whole(j):
    """a long of two words that were worked out apart: (long)lo | (long)hi << 16"""
    hi, lo = j.a
    return N("b", (N("z", (lo,), 4, None, j.at),
                   N("b", (N("z", (hi,), 4, None, j.at), K(16, 1, j.at)), 4, "<<", j.at)),
             4, "|", j.at)


def _segment(hi, lo):
    """p = q + 5; r = q + 9: AX still holds the segment of q, and of p: q, when lo is its offset"""
    if hi.op != "hi" or hi.a[0].op != "ref" or hi.a[0].a[0].op != "=" or lo.op != "ld" or \
            _isreg(lo.a[0]):
        return None
    x = hi.a[0].a[0].a[1]
    while x.op == "pa":
        x = x.a[0]
    if x.op == "ld" and x.sz == 4 and lo.sz == 2 and same_place(x.a[0], lo.a[0].moved(0, 4)):
        return N("ld", (x.a[0],), 4, None, lo.at)
    return None


ZEROS = [False]                              # -O, set by each Lifter


def _unzeroed(hi, lo, at):
    """x | 5 of a long with -O: its high half is x's, for TCC leaves out | 0 and ^ 0
    (codepass.c:597-658)"""
    if ZEROS[0] and lo.op == "b" and lo.f in ("|", "^") and lo.sz == 2:
        for k in (0, 1):
            p, q = lo.a[k], lo.a[1 - k]
            if p.op != "k" and q.op in ("k", "z", "ld", "b"):
                x = join(hi, p, at)
                if x.op in ("j", "x", "z", "k", "pa"):
                    continue
                y = K(q.a[0], 4, q.at) if q.op == "k" else N("z", (q,), 4, None, q.at)
                return N("b", (y, x) if k else (x, y), 4, lo.f, at)
    return None


def _anded(hi, x):
    """l | (ul & u) with -O: its or dx,0 is there, for what is no 0 yet when TCC leaves those out
    is ul's high half & 0 (codepass.c:597-658, from the last to the first).  So a long is anded"""
    if x.op != "z" or hi.op != "k" or x.a[0].op != "b" or x.a[0].f != "&":
        return x
    y = x.a[0]
    return N("b", tuple(K(p.a[0] & 0xFFFF, 4, p.at) if p.op == "k" else N("z", (p,), 4, None, p.at)
                        for p in y.a), 4, "&", y.at)


def _raised(hi, lo, at):
    """y | (long)w << 16 with -O: the low half is y's, for that of w << 16 is a 0
    (cgexpr.c:367-370) and is left out as those of _unzeroed are"""
    if ZEROS[0] and hi.op == "b" and hi.f in ("|", "^") and hi.sz == 2:
        for k in (1, 0):
            y = join(hi.a[1 - k], lo, at)
            if y.op not in ("j", "x", "z", "k", "pa"):
                w = hi.a[k]
                x = K(w.a[0] << 16, 4, w.at) if w.op == "k" else \
                    N("b", (N("z", (w,), 4, None, at), K(16, 1, at)), 4, "<<", at)
                return N("b", (y, x) if k else (x, y), 4, hi.f, at)
    return None


def join(hi, lo, at=0):
    """the 4-byte value of two halves; op j when they have nothing to do with each other"""
    if hi is None or lo is None:
        return N("x", ("half a long",), 4, None, at)
    if hi.op == "hi" and lo.op == "lo" and same(hi.a[0], lo.a[0]):
        return hi.a[0]
    if hi.op == "hi" and hi.a[0].op == lo.op and lo.op in ("rv", "f2i") and \
            hi.a[0].a[0] is lo.a[0]:
        return hi.a[0]                       # DX:AX of a call
    was = hi
    j = _segment(hi, lo)
    if j is not None:
        return j
    if hi.op == "hi" and hi.a[0].op in ("ld", "ref") and lo.op != "lo":
        x = hi.a[0].a[0]                     # ES still holds the segment, BX was loaded again
        x = x if hi.a[0].op == "ld" else x.a[0]
        hi = N("ld", (x.moved(2, 2),), 2, None, hi.at)
    if lo.op == "lo" and lo.a[0].op in ("ld", "ref") and hi.op == "ld":
        x = lo.a[0].a[0]                     # BX still holds the offset, ES was loaded again
        x = x if lo.a[0].op == "ld" else x.a[0]
        if x.sz == 4 and same_place(hi.a[0], x.moved(2, 2)):
            if lo.a[0].op == "ref" and lo.a[0].a[0].op == "o=" and lo.at == lo.a[0].at < hi.at:
                return lo.a[0]               # if (--l), a long: each half loaded after its step
            return N("ld", (x,), 4, None, lo.a[0].at)
    if hi.op == "ld" and lo.op == "ld" and hi.sz == lo.sz == 2 and \
            not _isreg(hi.a[0]) and same_place(hi.a[0], lo.a[0].moved(2, 2)):
        return N("ld", (lo.a[0].moved(0, 4),), 4, None, lo.at or at)
    if lo.op == "lo" and lo.a[0].op == "ref" and hi.op == "ld":
        y = lo.a[0].a[0].a[-1]               # q = p; r = p: DX still holds p's offset
        if isinstance(y, N) and y.op == "ld" and y.sz == 4 and \
                same_place(hi.a[0], y.a[0].moved(2, 2)):
            return N("ld", (y.a[0],), 4, None, y.at)
    if lo.op == "b" and lo.f in ("+", "-"):
        x, y = lo.a
        for p, q in ((x, y), (y, x)):
            j = _segment(was, p) or join(hi, p, at)
            if j.op not in ("j", "x", "z", "k", "s") and (lo.f == "+" or p is x):
                return N("pa", (j, q if lo.f == "+" else K(-q.a[0], 2, at) if q.op == "k" else
                                N("n", (q,), 2, "sub", at)), 4, None, at)
    if hi.op == "b" and lo.op == "b" and hi.f == lo.f and hi.f in ("&", "|", "^"):
        x, y = (N("b", (N("z", (p,), 4, None, at), K(16, 1, at)), 4, "<<", at)      # x << 16
                if hi.f != "&" and q.op == "k" and q.a[0] == 0 and p.op != "k" else join(p, q, at)
                for p, q in zip(hi.a, lo.a))
        if x.op not in ("j", "x") and y.op not in ("j", "x"):
            if ZEROS[0] and hi.f != "&":
                x, y = _anded(hi.a[0], x), _anded(hi.a[1], y)
            return N("b", (x, y), 4, hi.f, at)
    if hi.op == "b" and hi.f == "|" and lo.op in ("lo", "ld"):           # (long)x << 16 | y
        for k in (0, 1):
            if hi.a[k].op == "sgn":          # (long)i | (long)w << 16: that is i's
                continue
            y = join(hi.a[1 - k], lo, at)
            if y.op == "ld" and not _isreg(y.a[0]) or y.op == "s":
                x = N("b", (N("z", (hi.a[k],), 4, None, at), K(16, 1, at)), 4, "<<", at)
                return N("b", (y, x) if k else (x, y), 4, "|", at)
    for fn in (_raised, _unzeroed) if hi.at > lo.at else (_unzeroed, _raised):
        x = fn(hi, lo, at)                   # the last | made first
        if x is not None:
            return x
    if hi.op == lo.op == "n" and hi.f == lo.f == "~":
        x = join(hi.a[0], lo.a[0], at)
        if x.op not in ("j", "x"):
            return N("n", (x,), 4, "~", at)
    if lo.op == "old" and lo.sz == 2 and (lo.a[0].op == "pre" or lo.a[0].op == "o=" and
                                          lo.a[0].f in ("+", "-") and
                                          lo.a[0].a[1].op == "k"):       # p++, a far pointer
        x = join(hi, lo.a[1], at)
        if x.op == "ld":
            return N("old", (lo.a[0], x), 4, None, lo.at)
    if lo.op == "ref" and hi.op == "ld" and lo.sz == hi.sz == 2 and not _isreg(hi.a[0]) and (
            lo.a[0].op == "pre" or lo.a[0].op == "o=" and lo.a[0].f in ("+", "-")) and \
            same_place(hi.a[0], lo.a[0].a[0].moved(2, 2)):
        return N("ref", (lo.a[0],), 4, None, lo.at)          # ++p, a far pointer
    if hi.op == lo.op == "old" and hi.a[0] is lo.a[0]:       # a long, n--
        x = join(hi.a[1], lo.a[1], at)
        if x.op == "ld":
            return N("old", (lo.a[0], x), 4, None, lo.at)
    if hi.op == "sgn" and same(hi.a[0], lo):
        return N("s", (lo,), 4, None, at)
    if hi.op == "k" and lo.op == "k":
        return K(hi.a[0] << 16 | lo.a[0], 4, at)
    if hi.op == "seg":
        return N("fa", (hi, lo), 4, None, at)
    if hi.op == "k" and hi.a[0] == 0:
        return N("z", (lo,), 4, None, at)
    return N("j", (hi, lo), 4, None, at)


def pseudo(name):
    """what a register holds, as C reads it: _AX, _AL, _FLAGS"""
    sz = 1 if name[-1] in "lh" else 2
    return N("ld", (LV(("p", name), (), 0, sz),), sz)


def is_pseudo(x):
    return x is not None and x.op == "ld" and x.a[0].base in _PSEUDO


def related(x4):
    """did join find one value (rather than two that may only sit together)?"""
    return x4.op not in ("j", "x", "k", "z")


TURN = {"<": ">", ">": "<", "<=": ">=", ">=": "<="}
NEG = {"==": "!=", "!=": "==", "<": ">=", ">=": "<", ">": "<=", "<=": ">"}


def widened(c):
    """how the chars that were made an int to be compared with 0 are compared in c: a set of == and
    !=.  Only a ! on it does that: !c is c == 0 on an int, c and c != 0 test the byte (R-116)"""
    return {x.f[0] for x in walk(c) if x.op == "c" and x.sz == 2 and
            x.a[0].op in ("z", "s", "bw") and x.a[0].a[0].op == "ld" and
            x.a[1].op == "k" and x.a[1].a[0] == 0}


def negate(c):
    if c.op == "c":
        return N("c", c.a, c.sz, (NEG[c.f[0]], c.f[1]), c.at)
    if c.op == "!":
        return c.a[0]
    if c.op in ("&&", "||"):
        return N("||" if c.op == "&&" else "&&", tuple(negate(x) for x in c.a), 2, None, c.at)
    if c.op == ",":
        return N(",", c.a[:-1] + (negate(c.a[-1]),), 2, None, c.at)
    return N("!", (c,), 2, None, c.at)


class State:
    """registers, stack and flags.  r[reg] = [word or None, low byte, high byte]"""
    def __init__(self):
        self.r, self.es, self.stack, self.flags = {}, None, [], None
        self.kept = None                     # what ES held before an interrupt
        self.fs = []                         # the 8087's stack, its top last
        self.tmp = {}                        # {offset: value} of the frame's words TCC works in
        self.fcall = None                    # the last call: its result may be on that stack
        self.sw = None                       # what the 8087 compared last

    def copy(self):
        s = State()
        s.r = {k: list(v) for k, v in self.r.items()}
        s.es, s.stack, s.flags = self.es, list(self.stack), self.flags
        s.kept = self.kept
        s.fs, s.tmp, s.fcall = list(self.fs), dict(self.tmp), self.fcall
        s.sw = self.sw
        return s

    def word(self, reg):
        v = self.r.get(reg)
        if v is None:
            return N("in", (reg,), 2)
        if v[0] is None:
            v[0] = N("bw", (v[1] if v[1] is not None else N("in", (reg,), 1),), 2)
        return v[0]

    def byte(self, reg, hi):
        v = self.r.get(reg)
        if v is None:
            return N("in", (reg,), 1)
        if v[1 + hi] is None:
            w = v[0]
            if w is None:
                return N("in", (reg,), 1)
            if not hi:
                v[1] = w.a[0] if w.op in ("z", "s", "bw") and w.a[0].sz == 1 else \
                    K(w.a[0], 1, w.at) if w.op == "k" else N("t", (w,), 1, None, w.at)
            else:
                v[2] = N("h8", (w,), 1, None, w.at)
        return v[1 + hi]

    def set_word(self, reg, x):
        self.r[reg] = [x, None, None]

    def set_byte(self, reg, hi, x, at=0):
        old = self.r.get(reg)
        if hi and x.op == "k" and x.a[0] == 0 and old:
            lo = self.byte(reg, 0)
            self.r[reg] = [N("z", (lo,), 2, None, lo.at), lo, x]
        elif old and not hi:
            self.r[reg] = [None, x, self.byte(reg, 1)]
        else:
            self.r[reg] = [None, old and self.byte(reg, 0), x] if hi else [None, x, None]

    def values(self):
        """[(get, set)] for each value held"""
        out = []
        for v in self.r.values():
            for k in range(3):
                if v[k] is not None:
                    out.append((v, k))
        for k in range(len(self.stack)):
            out.append((self.stack, k))
        out += [(self.fs, k) for k in range(len(self.fs))] + [(self.tmp, k) for k in self.tmp]
        if self.es is not None:
            out.append((self.__dict__, "es"))
        return out


class Block:
    """a node of the graph: id (address, or a tuple for one made by copying), stmts [N], term
    ('j', id), ('c', cond, id if true, id if false), ('s', value, [(case, id)], default id),
    ('r',) the function's end; out: State; code: its instructions, not yet executed"""
    def __init__(self, bid, code=()):
        self.id, self.code = bid, list(code)
        self.stmts, self.term, self.out, self.done = [], None, None, False
        self.fall, self.ret, self.scanned = None, UNSET, None
        self.joined = None                   # the block where the arms of its ?: met
        self.idle = None                     # the register whose value at its end nothing uses
        self.made = None                     # the path whose copy of a block it is part of: absorb

    def succ(self):
        t = self.term
        if t is None or t[0] == "r":
            return []
        if t[0] == "j":
            return [t[1]]
        if t[0] == "c":
            return [t[2], t[3]]
        return [x for _, x in t[2]] + ([t[3]] if t[3] is not None else [])


EXIT = "exit"
UNSET = object()


class Graph:
    """blocks in layout order, func, notes (what the search may try differently)"""


class Regs(set):
    """the registers that are variables.  Those of an inner block of the C are variables only in
    its code (regvars.c:157: the free registers are of each scope): scoped, [(register, from, to,
    its name as a variable)], looked up by the address the lifter is at"""

    def __init__(self, lifter, always, scoped):
        super().__init__(always)
        self.l, self.scoped = lifter, [tuple(x) for x in scoped]

    def here(self, r, at=None):
        """the name of the block's variable that r is at this address, or None"""
        at = self.l.at if at is None else at
        return next((n for q, lo, hi, n in self.scoped if q == r and lo <= at < hi), None)

    def __contains__(self, r):
        return set.__contains__(self, r) or bool(self.scoped) and self.here(r) is not None

    def at(self, at):
        """those of the code at an address"""
        return set(self) | {q for q, lo, hi, _ in self.scoped if lo <= at < hi}

    def name(self, r):
        """what the variable in r is called here: r, or the name of the block's"""
        return self.scoped and self.here(r) or r


def too_early(e, x):
    """g = h; m[i][g]: was e done before what TCC works out first in m[i][g = h]?  That is the row,
    and a far pointer loaded through another one, r->vals[g = h]: the side of a sum that needs more
    registers goes first, the left one if both need the same (flowblk.c:529-590)"""
    steps = [y for y in walk(e) if y.op in ("o=", "pre") and y.at > e.at]
    if steps and any(z.op == "ld" and z.at > y.at and same_place(z.a[0], y.a[0])
                     for y in steps for z in walk(x)):
        return True                          # g = *p++; if (p[g]): e ended with the step
    for y in walk(x):
        lv = y.a[0] if y.op in ("ld", "=", "o=", "pre", "lea") and y.a else None
        if not isinstance(lv, LV) or not lv.terms:
            continue
        for n, t in lv.terms:
            if any(z.op == "ref" and z.a[0] is e for z in walk(t)):
                b = lv.base
                rows = [[z.at for z in walk(u) if z.op == "ld"] for m, u in lv.terms if m > n]
                return any(r and min(r) > e.at for r in rows) or \
                    isinstance(b, N) and b.op == "ld" and b.sz == 4 and b.at > e.at and \
                    isinstance(b.a[0].base, N)
    return False


class Lifter:
    """config: {'regvars': {reg names that are variables}, 'words': {function: argument words}}"""
    def __init__(self, func, config=None):
        self.f = func
        self.cfg = config or {}
        self.words = {}                      # {id: (call, a, f)}: before cgen paired its words
        self.known = {}                      # {id of an instruction: (it, reads() of it)}
        self.turned = 0                      # how often the trees were changed after run()
        self.near_code = func.model in "tsc"
        self.far_data = func.model in "clh"
        self.info = iced_x86.InstructionInfoFactory()
        self.at = func.start
        self.regvars = Regs(self, (set(func.regvars) | set(self.cfg.get("regvars", ()))) -
                            set(self.cfg.get("scratch", ())), self.cfg.get("block", ()))
        ZEROS[0] = func.opt.jumps
        for x in func.body:                  # les si,..: a second far pointer, SI only borrowed
            if x.ins.mnemonic == _M.LES and R16.get(x.ins.op0_register) in ("si", "di"):
                self.regvars.discard(R16[x.ins.op0_register])
        if self.cfg.get("regvars"):          # parameters in BX, CX, DX: loaded first of all
            func.regparams = {r: o for r, o in func.regparams.items() if r in ("si", "di")}
            while func.body0 and func.framed:
                x = func.body0[0]
                r = R16.get(x.ins.op0_register) if x.raw[0] == 0x8B and len(x.raw) == 3 else \
                    next((UNITS[n][h] for q, (n, h) in R8.items()
                          if q == x.ins.op0_register), None) if x.raw[0] == 0x8A and \
                    len(x.raw) == 3 else None
                if r is None or r not in self.cfg["regvars"] or x.raw[1] & 0xC7 != 0x46 or \
                        not (6 if func.far else 4) <= x.raw[2] < 0x80 or r in func.regparams or \
                        x.raw[2] in func.regparams.values():
                    break
                func.regparams[r] = x.raw[2]
                func.body0 = func.body0[1:]
            func.body = func.body0
        self._evidence()
        self.body = [_alone(x) for x in func.body]
        self._temps()
        # fnstsw [t]; mov ax,[t]; sahf: a comparison of the 8087's, no instruction by itself
        self.sahf = {y.start for x, y in zip(self.body, self.body[1:])
                     if y.ins.mnemonic == _M.SAHF and (x.ins.mnemonic == _M.FNSTSW or
                                                       x.raw[:2] in (b"\x8b\x46", b"\x8b\x86"))}
        # does it work on the machine: interrupts, ports, registers by name?
        self.machine = bool(self.cfg.get("les")) or any(
            x.ins.mnemonic in _MACHINE and x.start not in self.sahf or self._sets_ds(x.ins)
            for x in self.body)
        self.raws = set()                    # push and pop that only __emit__ gives: addresses
        if self.machine:                     # SI set only for an interrupt: _SI = ...
            for r in ("si", "di"):
                if r in self.regvars and r not in func.regparams and not any(
                        r in self.reads(x)[0] for x in self.body
                        if x.ins.mnemonic not in (_M.INT, _M.INT3)):
                    self.regvars.discard(r)
        self.leaders, self.before = set(), {}
        self.surely = set()
        self.counted = set()                 # shifts of a long whose count was loaded first
        self.valued = set()                  # effects whose value was left in AX for nothing
        self.dead = set()                    # tests that no jump looks at
        self.cwds = set()                    # words made long, and only the word used
        self.wide = set()                    # counts of a shift loaded as words
        self.bytemul = set()                 # imul of a byte
        self.es_at = 0                       # the last mov es: see LV.by
        self.ahead = set()                   # pushes of a 0 made before the word pushed first
        self.arrays = set()                  # copies from data that are an array's initialiser
        self.cases = {}                      # {switch: its values in the order they are tested}
        self.took = {}                       # {pascal function: words}, learnt from another call
        self.apart = set()                   # terms of a sum whose constant the instruction adds
        self.plain = {}                      # two terms of p[i], no constant -> the pointer
        self.told = False                    # did the code show which term is a pointer?
        self.leads = False                   # may it be another, what a sum begins with?
        self.idled = False                   # is there a value that nothing uses (idle_values)?
        self.dropped = set()                 # ids of the statements that are such a value
        self.either = False                  # is there a ++p; *p that could be *++p?
        self.seam = None                     # the loads that tell where a block began (seams)
        self.taken = []                      # [(pascal function, words)] as guessed
        self.sums, self.weighed = [], False  # near addresses of which any term may be the pointer

    def _temps(self):
        """the words of the frame that are no variable of the C: where the 8087 leaves its status
        and takes integers from (self.tmp), and where a number waits while a function is called
        (self.spill): a long double stored as often as it is loaded, unless the configuration
        "ldvars" says it is a variable.  With -ff- also where a cast to float is rounded"""
        self.tmp, self.spill = set(), set()
        self.known = {}                      # reads() goes by these two
        count, casts = {}, {}
        for w, x, y in zip([None] + self.body, self.body, self.body[1:] + [None]):
            if not dictlib.esc(x) or x.ins.memory_base != _R.BP or \
                    x.ins.memory_index != _R.NONE:
                continue
            off, m = _signed(x.ins.memory_displacement & 0xFFFF), x.ins.mnemonic
            n = iced_x86.MemorySizeExt.size(x.ins.memory_size)
            if m in (_M.FNSTSW, _M.FILD):
                self.tmp |= {off + k for k in range(0, n, 2)}
            elif n == 10 and -self.f.locals <= off < 0:
                count.setdefault(off, []).append(m)
            elif n in (4, 8) and self.f.opt.casts and -self.f.locals <= off < 0:
                z = y if m == _M.FSTP else w     # stored, and loaded by the next one
                casts.setdefault((off, n), []).append(
                    z is not None and dictlib.esc(z) and z.ins.memory_base == _R.BP and
                    z.ins.memory_displacement == x.ins.memory_displacement and
                    z.ins.memory_size == x.ins.memory_size and
                    (m == _M.FSTP) != (z.ins.mnemonic == _M.FSTP))
        self.spills = [o for o, ms in count.items() if set(ms) == {_M.FLD, _M.FSTP} and
                       ms.count(_M.FLD) == ms.count(_M.FSTP)]
        for (off, n), ms in casts.items():
            if all(ms):
                self.spills.append(off)
                if not self.cfg.get("ldvars"):
                    self.tmp |= {off + k for k in range(0, n, 2)}
        if not self.cfg.get("ldvars"):
            self.spill = set(self.spills) - self.tmp
        self.known = {}
        slots = []
        for a, b in sorted([(o, o + 2) for o in self.tmp] + [(o, o + 10) for o in self.spill]):
            if slots and a <= slots[-1][1]:
                slots[-1][1] = max(b, slots[-1][1])
            else:
                slots.append([a, b])
        self.f.slots = slots

    def _slot(self, ins):
        """the offset of the working place that a memory operand is, or None"""
        if (self.tmp or self.spill) and ins.memory_base == _R.BP and \
                ins.memory_index == _R.NONE and any(
                    ins.op_kind(k) == _K.MEMORY for k in range(ins.op_count)):
            off = _signed(ins.memory_displacement & 0xFFFF)
            if off in self.tmp or off in self.spill:
                return off
        return None

    @staticmethod
    def _sets_ds(ins):
        return ins.mnemonic in (_M.MOV, _M.POP, _M.LDS) and (
            ins.mnemonic == _M.LDS or
            ins.op0_kind == _K.REGISTER and ins.op0_register == _R.DS)

    def _evidence(self):
        """which variables are used as near pointers (func.ptrs), and which as numbers"""
        f = self.f
        f.ptrs, f.ints = set(), set()
        if self.far_data:
            return
        holds = {}

        def var(x, k):
            ins = x.ins
            if ins.op_kind(k) == _K.REGISTER:
                r = R16.get(ins.op_register(k))
                return (("r", r), 0) if r in ("si", "di") else holds.get(r)
            if ins.op_kind(k) != _K.MEMORY or self.opsize(ins) != 2:
                return None
            if ins.memory_base == _R.BP and ins.memory_index == _R.NONE:
                return ("f",), _signed(ins.memory_displacement & 0xFFFF)
            fix = next((v for _, _, kind, v in x.parts if kind == "fix"), None)
            if fix and ins.memory_base == ins.memory_index == _R.NONE:
                return ("g", f.symbol(fix[0])), f.offset(fix[0])
            if not fix and ins.memory_base not in (_R.BP, _R.NONE) and \
                    ins.memory_index == _R.NONE:             # a member, of whatever it is
                return ("m",), _signed(ins.memory_displacement & 0xFFFF)
            return None
        for x in f.body:
            ins, m = x.ins, x.ins.mnemonic
            if any(kind == "br" for _, _, kind, _ in x.parts) or m == _M.CALL:
                holds.clear()
                continue
            fixed = any(kind == "fix" for _, _, kind, _ in x.parts)
            r = ins.memory_base if ins.memory_index == _R.NONE else _R.NONE
            if r not in (_R.NONE, _R.BP) and not fixed and \
                    any(ins.op_kind(k) == _K.MEMORY for k in range(ins.op_count)):
                f.ptrs.add((("r", R16[r]), 0) if R16[r] in ("si", "di") else holds.get(R16[r]))
            if m == _M.SHL or m == _M.CMP and not fixed and \
                    ins.op1_kind not in (_K.REGISTER, _K.MEMORY) and ins.immediate(1) or \
                    m in (_M.AND, _M.OR, _M.XOR) and not fixed and \
                    ins.op1_kind not in (_K.REGISTER, _K.MEMORY):
                f.ints.add(var(x, 0))
            if ins.op_count and ins.op0_kind == _K.REGISTER:
                r = R16.get(ins.op0_register) or (R8.get(ins.op0_register) or (None,))[0]
                if m == _M.MOV and ins.op0_register in R16:
                    holds[r] = var(x, 1)
                elif m != _M.CMP:
                    holds.pop(r, None)
        f.ptrs.discard(None)
        f.ints.discard(None)

    # -- blocks and liveness

    def cut(self):
        ins = self.body
        self.end = self.f.body_end
        at = {x.start: k for k, x in enumerate(ins)}
        self.entries = self._entries()
        lead = {ins[0].start} | set(self.leaders) | set(self.entries.values())
        for x in ins:
            br = next((v for _, _, kind, v in x.parts if kind == "br"), None)
            if br is not None:
                if br != self.end and br not in at:
                    raise Fail("a jump out of the function", x.start)
                lead |= {br, x.end}
            elif x.ins.mnemonic in (_M.JMP, _M.LOOP):
                lead.add(x.end)
        self.tables = {}
        for x in ins:
            t = self.f.jump_table(x)
            if t:
                self.tables[x.start] = t
                lead |= {v for _, v in t}
        scans = {}                           # a switch that searches a table of values
        for k, x in enumerate(ins):
            s = self.f.scan(ins[:k + 1]) if x.raw[0] == 0xBB else None
            if s:
                scans[x.start] = s
                lead |= {v for _, v in s[1]} | {s[2], s[3]}
        lead = sorted(v for v in lead if v in at)
        self.blocks = []
        for a, b in zip(lead, lead[1:] + [None]):
            k = at[a]
            e = at[b] if b is not None else len(ins)
            self.blocks.append(Block(a, ins[k:e]))
        for b in list(self.blocks):
            s = scans.get(b.code[-1].start)
            if s:
                self.blocks = [q for q in self.blocks if not b.code[-1].start < q.id < s[3]]
                b.code, b.scanned = b.code[:-2], s
        for p, q in zip(self.blocks, self.blocks[1:] + [None]):
            p.fall = q.id if q else EXIT
        self.raw = {b.id: list(b.code) for b in self.blocks}
        self.rawnext = {b.id: b.fall for b in self.blocks}
        self.live, self.sets = {}, {}
        self.fneed = {}
        self._junk()
        self._liveness()
        if self.machine:
            self._settings()
        if self._twins():
            self._liveness()
        if self.f.returns is None:
            self.f.returns = self._returns()
            r = self.f.returns
            self.f.returns_in = {"al", "ah", "dl", "dh"} if r == 4 else \
                {"al", "ah"} if r == 2 else {"al"} if r == 1 else set()
            self._liveness()
        self._numbers()

    def _numbers(self):
        """self.fneed {block: how many numbers it takes from the 8087's stack as it finds it}"""
        if not any(dictlib.esc(x) for x in self.body):
            return
        change, n = True, 0
        while change and n < 50:
            change, n = False, n + 1
            for b in reversed(self.blocks):
                got = self.needs(b.code, self.rawsucc[b.id])
                if got != self.fneed.get(b.id, 0):
                    self.fneed[b.id], change = got, True

    def needs(self, code, succ):
        need = depth = called = 0
        for x in code:
            if x.ins.mnemonic == _M.CALL:
                if "FTOL@" not in str(self.f.callee(x)):
                    called = 1
                    continue
                k, net = 1, -1
            elif dictlib.esc(x):
                k, net = objview.fpu(x)
            else:
                continue
            if k > depth and called:
                depth, called = depth + 1, 0
            if k > depth:
                need, depth = need + k - depth, k
            depth += net
        after = max((self.fneed.get(s, 0) for s in succ), default=0) - depth - called
        return need + max(after, 0)

    @staticmethod
    def fill(st, n):
        """the numbers a block needs, with the last call's result where one is missing"""
        if len(st.fs) < n and st.fcall is not None:
            st.fs.insert(0, N("rv", (st.fcall,), F(8), None, st.fcall.at))
            st.fcall = None

    def _twins(self):
        """a jump to code that only puts a constant in AX for what comes next: two values ended
        alike, x = a < b; ... x = c == d;, and share it.  Each gets its own copy.  Something jumps
        to such an arm: one after a test that goes elsewhere is a switch's way to its default,
        since a jump over a jump is turned into one (jumpopt.c, MERGE_JUMP_OVER_JUMP)"""
        by, done = {b.id: b for b in self.blocks}, False
        to = {v for b in self.blocks if b.code
              for _, _, kind, v in b.code[-1].parts if kind == "br"}
        for b in self.blocks:
            t = by.get(self.rawsucc[b.id][0]) if len(self.rawsucc[b.id]) == 1 else None
            if t is None or t is b or b.scanned or t.scanned or len(b.code) != 1 or \
                    b.code[0].raw[0] not in (0xEB, 0xE9) or b.id not in to:
                continue
            x, n = t.code[0], self.rawsucc[t.id]
            if (x.raw[0] == 0xB8 or x.raw[0] == 0x33 and x.raw[1] == 0xC0) and \
                    not x.ins.is_call_near and len(n) == 1 and n[0] in by and \
                    "al" in self.live[n[0]] and self.f.opt.jumps and (
                        len(t.code) == 1 or len(t.code) == 2 and
                        t.code[1].raw[0] in (0xEB, 0xE9)):
                b.code, b.fall = list(t.code), t.fall
                self.raw[b.id], self.rawnext[b.id] = list(b.code), b.fall
                done = True
        for a, b, u in zip(self.blocks, self.blocks[1:], self.blocks[2:]):
            # x = c ? 1 : 0; whose store was merged with another: the jump nothing reaches is
            # in its own place, and the two arms go there
            t = by.get(self.rawsucc[u.id][0]) if len(self.rawsucc[u.id]) == 1 else None
            if t is None or not self.f.opt.jumps or len(u.code) != 1 or t in (a, b, u) or \
                    any(q.scanned or not q.code or q.code[-1].raw[0] not in (0xEB, 0xE9) or
                        self.rawsucc[q.id] != [t.id] for q in (a, b, u)) or \
                    len(a.code) < 2 or len(b.code) < 2 or t.scanned or \
                    "al" not in self.live[t.id] or \
                    any(u.id in to for to in self.rawsucc.values()) or not any(
                        t.id in to for q, to in self.rawsucc.items()
                        if q not in (a.id, b.id, u.id)):
                continue
            u.code, u.fall = list(t.code), t.fall
            b.code, b.fall = b.code[:-1], u.id
            x = copy.copy(a.code[-1])
            x.parts = [(o, s, kind, u.id if kind == "br" else v) for o, s, kind, v in x.parts]
            a.code = a.code[:-1] + [x]
            for q in (a, b, u):
                self.raw[q.id], self.rawnext[q.id] = list(q.code), q.fall
            done = True
        return done

    def _junk(self):
        """mov al,1; push ax: AH is pushed too, but nobody set it.  The pushes that do so"""
        self.junk = {}
        ins = self.f.body
        for b in self.blocks:
            self._masked(b.code)
            last = {}
            for x in b.code:
                k = self.f.index[x.start]
                r = R16.get(x.ins.op0_register) if x.ins.mnemonic == _M.PUSH and \
                    x.ins.op0_kind == _K.REGISTER else None
                if r in ("ax", "bx", "cx", "dx"):
                    w = last.get(r)
                    p = self.f.ins[k - 1] if w is None and k and x.start > ins[0].start else None
                    if p is not None:
                        q = self.reads(p)[1]
                        w = "byte" if UNITS[r][0] in q and UNITS[r][1] not in q else "word"
                    if w == "byte":
                        self.junk[x.start] = UNITS[r][1]
                for r, (lo, hi) in ((r, UNITS[r]) for r in ("ax", "bx", "cx", "dx")):
                    q = self.reads(x)[1]
                    if hi in q:
                        last[r] = "word"
                    elif lo in q:
                        last[r] = "byte"

    def _masked(self, code):
        """mov al,[x]; shr ax,n; and ax,m: AH comes into it, and the mask takes it out again.
        So does shl ax,n; sar ax,m of a signed bit-field (bitfield.c:64-70).  These
        instructions, as junk"""
        for k, x in enumerate(code):
            by = {_M.AND: _M.SHR, _M.SHL: _M.SHL}.get(x.ins.mnemonic)
            if by is None or x.ins.op0_kind != _K.REGISTER or \
                    x.ins.op0_register not in R16 or x.ins.op_count != 2 or by == _M.SHR and (
                    x.ins.op1_kind == _K.REGISTER or x.ins.op1_kind == _K.MEMORY):
                continue
            r, m, n, run, cl = x.ins.op0_register, 0, 0, [x], None
            if len(UNITS.get(R16[r], ())) != 2:
                continue
            if by == _M.SHR:
                m = x.ins.immediate(1)
            elif x.ins.op1_kind == _K.REGISTER:
                cl = True
            else:
                n = x.ins.immediate(1)
            for y in reversed(code[:k]):
                i = y.ins
                if i.mnemonic == by and i.op0_kind == _K.REGISTER and i.op0_register == r:
                    if i.op1_kind == _K.REGISTER:
                        cl = True
                    else:
                        n += i.immediate(1)
                    run.append(y)
                elif cl and i.mnemonic == _M.MOV and i.op0_kind == _K.REGISTER and \
                        i.op0_register == _R.CL and i.op1_kind == _K.IMMEDIATE8:
                    n, cl = n + i.immediate(1), None
                else:
                    lo, hi = UNITS[R16[r]]
                    if i.mnemonic == _M.MOV and self.reads(y)[1] == {lo} and cl is None and (
                            m < 1 << max(8 - n, 0) if by == _M.SHR else n >= 8):
                        self.junk.update({z.start: hi for z in run})
                    break

    def _settings(self):
        """self.sets, {address: units}: the instructions that leave something in a register for
        an interrupt, _AH = 9; and not for the C around it.  Found backwards from each interrupt:
        a register set and not looked at in between.  With the configuration "machine" also one
        that something else looks at, _BX = _AX = 5"""
        plain = not self.cfg.get("machine")
        want = {b.id: set() for b in self.blocks}
        change = True
        while change:
            change, self.sets = False, {}
            for b in reversed(self.blocks):
                succ = [s for s in self.rawsucc[b.id] if s in want]
                w = set().union(*(want[s] for s in succ))
                live = set().union(*(self.live[s] for s in self.rawsucc[b.id]))
                for x in reversed(b.code):
                    m = x.ins.mnemonic
                    rd, wr = self._uses(x)
                    if m in (_M.INT, _M.INT3):
                        w = set(_ASKS)
                    elif m == _M.CALL:
                        w = set()
                    elif self._israw(x):
                        w = (w - wr) | rd
                        rd = set()
                    else:
                        got = (wr & w) - {"cf"}
                        got |= {u for us in UNITS.values() if len(us) == 2 and set(us) <= wr and
                                got & set(us) for u in us}   # xor ax,ax; or al,3
                        if got and m not in (_M.CWD, _M.IN) and not (plain and got & live):
                            self.sets[x.start] = got
                        w = w - wr
                        if plain or m in _ALU:
                            w = w - rd
                    live = rd | (live - wr)
                if w != want[b.id]:
                    want[b.id] = w
                    change = True

    def _israw(self, x):
        """does only __emit__ give this instruction?"""
        m = x.ins.mnemonic
        return m in _RAW and x.start not in self.sahf or m == _M.LDS or x.start in self.raws or \
            m == _M.IN and x.raw != b"\xec" or m == _M.OUT and x.raw != b"\xee"

    def _set(self, st, b, at):
        """write what instruction at left for an interrupt: _AH = 9;"""
        got = self.sets[at]
        for r in ("es", "ax", "bx", "cx", "dx", "si", "di"):
            us = UNITS[r]
            if len(us) == 1:
                if r not in got or r in self.regvars:
                    continue
                name, v = r, st.es if r == "es" else st.r.get(r) and st.word(r)
            elif r in self.regvars or not set(us) & got:
                continue
            else:
                word = set(us) <= got
                name = r if word else next(u for u in us if u in got)
                v = st.word(r) if word else st.byte(r, us.index(name))
            if v is None or v.op in ("x", "in") or v.op == "ld" and \
                    v.a[0].base == ("p", name):
                continue
            y = pseudo(name)
            self.effect(st, b, N("=", (y.a[0], v), y.sz, None, at))
            if r == "es":
                st.es, st.kept = y, v
            elif name == r:
                st.r[r] = [y] + ([pseudo(u) for u in us] if len(us) == 2 else [None, None])
            else:
                old = st.r[r]
                old[0], old[1 + us.index(name)] = None, y

    def _uses(self, x):
        rd, wr = self.reads(x)
        return (rd - {self.junk[x.start]} if x.start in self.junk else rd), wr

    def scopes(self):
        """where DX, BX, CX or AX may be the variable of an inner block: [(register or its low
        byte, from, to)].  After the registers are given out the variables left take what the
        code of their own scope leaves free, the lowest first (cgdriver.c:50, regvars.c:157,
        :203-222), so a block that calls nothing can have one where the function cannot.  A
        scratch register holds its value within one statement.  One that keeps it past a store
        that does not take it, or past a jump, or that is set by a move and never read, or that
        goes back to the register it came from while that one has it still, may be
        such a variable: from the first of those to the last, with what lies between, and no call"""
        body = self.f.body
        targets = {v for x in body for _, _, kind, v in x.parts if kind == "br"}
        fixed = [r for r in ("si", "di") if r in self.regvars]
        out = []
        for r in ("dx", "bx", "cx", "ax"):
            us = set(UNITS[r])
            runs, spans, cur = [], [], None  # a span: [from, to, a byte, like a variable, waits]
            whence = None                    # (it, the register it was set from) while both hold it
            for x in body:
                rd, wr = self.reads(x)
                m, ins = x.ins.mnemonic, x.ins
                if m in (_M.CALL, _M.INT, _M.INT3) or x.start in getattr(self, "sets", ()):
                    runs.append(spans)
                    spans, cur, whence = [], None, None
                    continue
                if cur is not None and x.start in targets:
                    cur[4] = True
                regs = (ins.op0_register, ins.op1_register) if m == _M.MOV and \
                    ins.op0_kind == ins.op1_kind == _K.REGISTER else None
                back = regs is not None and regs[::-1] == whence
                if us & wr and not us & rd and len(us & wr) == 2 or \
                        us & wr == {UNITS[r][0]} and not us & rd:
                    cur = [x.start, x.end, len(us & wr) == 1, None, False]
                    if m != _M.MOV or ins.op1_kind not in (_K.REGISTER, _K.MEMORY):
                        cur[3] = False       # set by something else: never a variable by itself
                    spans.append(cur)
                    whence = regs
                elif us & (rd | wr):
                    if cur is None:
                        continue
                    if cur[4] and us & rd or back:
                        cur[3] = True
                    cur[4] = False
                    cur[1] = x.end
                    if UNITS[r][1] in rd | wr:
                        cur[2] = False
                elif cur is not None:
                    stores = m != _M.PUSH and ins.op_count and (
                        ins.op0_kind == _K.MEMORY and m not in (_M.CMP, _M.TEST) or
                        any(q in wr for q in fixed))
                    if stores or x.cc is not None or m in _JCC or m == _M.JMP:
                        cur[4] = True
                if whence is not None and x.start != cur[0] and wr & (
                        us | set(UNITS.get(_word(whence[1]), ()))):
                    whence = None
            runs.append(spans)
            for spans in runs:
                k = 0
                while k < len(spans):
                    s = spans[k]
                    like = s[3] or s[3] is None and s[1] == self._end(s[0]) and r != "ax"
                    if not like:
                        k += 1
                        continue
                    j = last = k
                    while j + 1 < len(spans) and spans[j + 1][2] == s[2] and \
                            spans[j + 1][3] is not False:
                        j += 1
                        if spans[j][3] or spans[j][1] == self._end(spans[j][0]) and r != "ax":
                            last = j
                    out.append((UNITS[r][0] if s[2] else r, s[0], spans[last][1]))
                    k = last + 1
        return out

    def parts(self, found):
        """scopes() cut into the variables it may be: two blocks that are not one inside the
        other have the same registers free, each for a variable of its own (regvars.c:157,
        :192-247), and scopes() gives them as one.  Cut as webs() cuts SI and DI: where the
        register is set without being read and no jump takes its value over the cut"""
        body, out = self.f.body, []
        edges = [(x.start, v) for x in body for _, _, kind, v in x.parts if kind == "br"]
        edges += [(a, v) for a, t in self.tables.items() for _, v in t]
        edges += [(a, v) for a, s in self.rawsucc.items() for v in s if len(s) > 2]
        for r, lo, hi in found:
            us = set(UNITS.get(r, (r,)))
            over = [(u, v) for u, v in edges if us & set(self.live.get(v, ()))]
            cuts, last = [lo], lo
            for x in body:
                if not lo <= x.start < hi:
                    continue
                rd, wr = self.reads(x)
                if x.start > lo and us & wr and not us & rd and not any(
                        u < x.start < v or v < x.start <= u for u, v in over):
                    out.append((r, cuts[-1], last))
                    cuts.append(x.start)
                if us & (rd | wr):
                    last = x.end
            out.append((r, cuts[-1], hi))
        return out

    def lives(self):
        """every value that DX, BX or CX holds, from where it is set to where it is last read:
        [(register or its low byte, from, to)], cut as parts() cuts.  Any of them can be a
        variable of a block (regvars.c:157, :192-247): nothing tells but what a C without it
        compiles to.  Not a value that BX has only for an address, in one go: that is the
        code's"""
        body, out = self.f.body, []
        edges = [(x.start, v) for x in body for _, _, kind, v in x.parts if kind == "br"]
        edges += [(a, v) for a, t in self.tables.items() for _, v in t]
        edges += [(a, v) for a, s in self.rawsucc.items() for v in s if len(s) > 2]
        into = {v for _, v in edges}
        for r in ("dx", "bx", "cx"):
            us, cur = set(UNITS[r]), None    # cur: [from, to, units, waits, like a variable]
            over = [(u, v) for u, v in edges if us & set(self.live.get(v, ()))]
            lst = []
            for x in body:
                rd, wr = self.reads(x)
                ins, m = x.ins, x.ins.mnemonic
                call = m in (_M.CALL, _M.INT, _M.INT3)
                if us & wr and not us & rd and not any(
                        u < x.start < v or v < x.start <= u for u, v in over):
                    if cur:
                        lst.append(cur)
                    cur = None if call else [x.start, x.end, us & wr, False, r != "bx"]
                elif cur and call and us & (rd | wr):
                    cur = None               # what a call spoils is no variable
                elif cur and us & (rd | wr):
                    base = _R.BX in (ins.memory_base, ins.memory_index) and not any(
                        ins.op_kind(k) == _K.REGISTER and _word(ins.op_register(k)) == "bx"
                        for k in range(ins.op_count))
                    cur[4] |= cur[3] or not base and not us & wr
                    cur[1], cur[2], cur[3] = x.end, cur[2] | us & (rd | wr), False
                if cur and cur[0] != x.start:
                    cur[3] |= x.cc is not None or m in _JCC or m == _M.JMP or x.start in into or \
                        m != _M.PUSH and ins.op_count > 0 and ins.op0_kind == _K.MEMORY and \
                        m not in (_M.CMP, _M.TEST)
            if cur:
                lst.append(cur)
            out += [(UNITS[r][0] if u == {UNITS[r][0]} else r, lo, hi)
                    for lo, hi, u, _, like in lst if like or hi == self._end(lo)]
        return out

    def webs(self):
        """where SI or DI may be one variable after another, of blocks that are not one inside
        the other: [(register, from, to)].  A register given to a variable is marked in its
        scope, in those around it and in those inside it (regvars.c:66-100), so a block beside
        it has the register free for a variable of its own (regvars.c:157).  The code is cut
        where the register is set without being read, if its value goes over the cut by no
        jump; the first part is left out when it is a parameter's, or holds what the function
        was called with"""
        body, out = self.f.body, []
        if not body:
            return out
        edges = [(x.start, v) for x in body for _, _, kind, v in x.parts if kind == "br"]
        edges += [(a, v) for a, t in self.tables.items() for _, v in t]
        edges += [(a, v) for a, s in self.rawsucc.items() for v in s if len(s) > 2]
        for r in ("si", "di"):
            if not set.__contains__(self.regvars, r):
                continue
            over = [(u, v) for u, v in edges if r in self.live.get(v, ())]
            cuts = []
            for x in body:
                rd, wr = self.reads(x)
                if r in wr and r not in rd and x.start != body[0].start and not any(
                        u < x.start < v or v < x.start <= u for u, v in over):
                    cuts.append(x.start)
            if not cuts:
                continue
            first = [] if r in self.f.regparams or r in self.live.get(body[0].start, ()) else \
                [body[0].start]
            cuts = [body[0].start] + cuts + [body[-1].end]
            # a part that never reads it is no variable by itself, for one that is named once
            # gets no register (regvars.c:77, :169, :243): it is that of the part before, set again,
            # or that of the part after, whichever is nearer and in the same arm
            k = 1
            while k < len(cuts) - 1:
                a, lo, hi = cuts[k - 1:k + 2]
                used = [x for x in body if a <= x.start < hi and r in set().union(*self.reads(x))]
                if any(r in self.reads(x)[0] for x in used if x.start >= lo):
                    k += 1
                elif k + 2 < len(cuts) and hi - lo < min([lo - x.end if not any(
                        x.end <= y.start < lo and y.ins.mnemonic == _M.JMP for y in body)
                        else hi for x in used if x.start < lo], default=hi):
                    del cuts[k + 1]
                else:
                    del cuts[k]
            cuts = cuts if first else cuts[1:]
            if len(cuts) > 2 or not first:
                out += [(r, lo, hi) for lo, hi in zip(cuts, cuts[1:])]
        return out

    def lent(self):
        """where SI or DI is a block's variable in a function whose code also borrows the
        register: [(register, from, to)], the parts of webs()' cut that are a variable's.  The
        registers the code may use for its own values are set anew at each scope's entry and
        exit, to those that no variable of the scope has (regalloc.c:256-263, codepass.c:161-
        164), and a register given to a block's variable is the block's own in that block and
        inside it, not around it (regvars.c:49-58, :79-83).  So outside the block SI is the
        code's.  It takes
        SI or DI only for an address, when BX is busy (the lowest free register of the class
        asked for, regalloc.c:664-685), and a value of the code's own does not outlive its
        expression: a part where the register is set once by a load, then read only as the
        base of an address, with no jump or call on the way, is borrowed.  Nothing unless
        the register has parts of both kinds"""
        body, out = self.f.body, []
        if not body:
            return out
        edges = [(x.start, v) for x in body for _, _, kind, v in x.parts if kind == "br"]
        edges += [(a, v) for a, t in self.tables.items() for _, v in t]
        edges += [(a, v) for a, s in self.rawsucc.items() for v in s if len(s) > 2]
        into = {v for _, v in edges}
        for r in ("si", "di"):
            if r not in self.f.saved or r in self.f.regparams or \
                    r in self.live.get(body[0].start, ()):
                continue
            over = [(u, v) for u, v in edges if r in self.live.get(v, ())]
            cuts, uses = [body[0].start], {}
            for x in body:
                rd, wr = self.reads(x)
                if r in wr and r not in rd and x.start != body[0].start and not any(
                        u < x.start < v or v < x.start <= u for u, v in over):
                    cuts.append(x.start)
                if r in rd | wr:
                    uses.setdefault(cuts[-1], []).append(x)
            cuts.append(body[-1].end)
            mine, borrowed = [], 0
            for lo, hi in zip(cuts, cuts[1:]):
                us = uses.get(lo)
                if not us:
                    continue
                if self._borrowed(r, us, into):
                    borrowed += 1
                else:
                    mine.append((r, lo, hi))
            if borrowed and mine:
                out += mine
        return out

    def _borrowed(self, r, us, into):
        """is this part of SI's or DI's life the code's own use of it (lent): us, the
        instructions that touch it, in order; into, where jumps go"""
        reg = _R.SI if r == "si" else _R.DI
        first, ins = us[0], us[0].ins
        if ins.mnemonic not in (_M.MOV, _M.LES) or ins.op0_register != reg or \
                ins.op1_kind != _K.MEMORY or len(us) < 2:
            return False
        for x in us[1:]:
            i = x.ins
            if r in self.reads(x)[1] or reg not in (i.memory_base, i.memory_index) or any(
                    i.op_kind(k) == _K.REGISTER and i.op_register(k) == reg
                    for k in range(i.op_count)):
                return False
        k, j = self.f.index[first.start], self.f.index[us[-1].start]
        return not any(x.ins.mnemonic in (_M.CALL, _M.JMP, _M.INT, _M.INT3) or x.cc is not None
                       or x.ins.mnemonic in _JCC or x.start in into
                       for x in self.f.ins[k + 1:j + 1])

    def _end(self, at):
        return self.f.ins[self.f.index[at]].end

    def _returns(self):
        """how many bytes the function returns: a value put in AX (DX:AX) that nothing in the
        function uses is for the caller"""
        size = none = 0
        ways = {EXIT}                        # and return c ? 1L : 2L; without -O: the arms meet
        for b in reversed(self.blocks):      # at a jump to the end, or to one: c ? (d ? x : y) : z
            into = [s for s in self.rawsucc.values() if b.id in s]
            if len(b.code) == 1 and b.code[0].ins.mnemonic == _M.JMP and into and \
                    set(self.rawsucc[b.id]) <= ways and all(set(s) == {b.id} for s in into):
                ways.add(b.id)
        for b in self.blocks:
            if b.scanned or b.id in ways:
                continue
            found = False
            live = set().union(*(self.live[s] for s in self.rawsucc[b.id]))
            exits = any(s in ways for s in self.rawsucc[b.id])
            if exits and b.code[-1].ins.mnemonic == _M.CALL and \
                    "FTOL@" in str(self.f.callee(b.code[-1])):
                size, found = max(size, 2), True             # return d; from an int or a long
            z = next((x for x in reversed(b.code) if x.ins.mnemonic != _M.JMP), None)
            if exits and z is not None and z.ins.mnemonic == _M.CALL and any(
                    h + "@" in str(self.f.callee(z)) for h in _LONGS):
                size, found = 4, True        # return l * m; (nothing else would call it last)
            n = self._asked(b) if exits else 0
            if n:
                size, found = max(size, n), True
            for x in reversed(b.code):
                r, w = self._uses(x)
                w = w - {"cf"}
                for q, lo, hi, _ in self.regvars.scoped:     # a block's variable is no result
                    if lo <= x.start < hi:
                        w = w - set(UNITS.get(q, (q,)))
                ins = x.ins
                if x.start in self.sets:     # for an interrupt
                    live = r | (live - w)
                    continue
                pure = ins.op_count and ins.op0_kind == _K.REGISTER and \
                    ins.mnemonic not in (_M.CALL, _M.POP, _M.IMUL, _M.MUL, _M.IDIV, _M.DIV) or \
                    ins.mnemonic in (_M.CBW, _M.CWD)
                if pure and exits and w and not w & live and w <= {"al", "ah", "dl", "dh"}:
                    size = max(size, 1 if w == {"al"} else 4 if "dl" in w else 2)
                    found = True
                live = r | (live - w)
            if exits and not found and not any(
                    x.ins.mnemonic in (_M.CALL, _M.INT, _M.INT3, _M.IN) for x in b.code) \
                    and not self._loaded(b):
                none += 1                    # a way out that leaves nothing
        if not size and not self.f.opt.jumps:
            size = self._last_return()
            none = none if not size else 0
        self.f.maybe = size
        return size if not none else 0

    def _asked(self, b):
        """does b end in a call of a function of the library that does nothing but give a value?
        Then the value is what it was called for -> its size, or 0.  Without -O a return jumps"""
        if not self.f.opt.jumps and b.code[-1].ins.mnemonic != _M.JMP:
            return 0
        for x in reversed(b.code):
            m = x.ins.mnemonic
            if m == _M.CALL:
                name = self.f.callee(x)
                if name in self.f.ob.funcs:
                    return 0
                return 2 if name in _TELLS else (4 if self.far_data else 2) if name in _FINDS else 0
            if m != _M.JMP and not (m == _M.POP and x.ins.op0_register == _R.CX) and not (
                    m == _M.ADD and x.ins.op0_register == _R.SP):
                return 0
        return 0

    def _last_return(self):
        """return g = c;: AX has the value because it was stored, and that says nothing.  But one
        way out only, by a jump to the next instruction, is a return written last: as `return;` it
        would do nothing there, so it returns what AX holds"""
        out = [b for b in self.blocks if EXIT in self.rawsucc[b.id]]
        if len(out) != 1 or out[0].scanned or not out[0].code:
            return 0
        x = out[0].code[-1]
        if x.raw[0] not in (0xEB, 0xE9) or x.start + len(x.raw) != self.end:
            return 0
        for x in reversed(out[0].code):
            w = self._uses(x)[1]
            if "al" in w:
                ok = x.ins.op_count and x.ins.op0_kind == _K.REGISTER and x.ins.mnemonic in (
                    _M.MOV, _M.INC, _M.DEC, _M.ADD, _M.SUB, _M.AND, _M.OR, _M.XOR)
                return (2 if "ah" in w else 1) if ok else 0
        return 0

    def _loaded(self, b):
        """does b leave a value nobody uses in AX on its way out?"""
        live = set()
        for x in reversed(b.code):
            r, w = self._uses(x)
            if "al" in w:
                return "al" not in live and x.ins.mnemonic == _M.MOV
            live |= r
        return len(b.code) == 1 and b.code[0].raw[0] in (0xEB, 0xE9)

    def reads(self, x):
        """(units read, units written) of an instruction, two frozensets.  Kept for the Lifter:
        they go by the instruction, which nothing changes once it is in a block, by the name of
        what it calls, and by self.tmp and self.spill, which _temps() alone sets"""
        got = self.known.get(id(x))
        if got is None:
            rd, wr = self._reads(x)
            got = self.known[id(x)] = x, (frozenset(rd), frozenset(wr))
        return got[1]

    def _reads(self, x):
        rd, wr = set(), set()
        ins = x.ins
        for u in self.info.info(ins).used_registers():
            names = ()
            if u.register in R8:
                r, h = R8[u.register]
                names = (UNITS[r][h],)
            elif u.register in R16 and R16[u.register] in UNITS:
                names = UNITS[R16[u.register]]
            elif u.register == _R.ES:
                names = ("es",)
            a = u.access
            if a in (iced_x86.OpAccess.READ, iced_x86.OpAccess.COND_READ,
                     iced_x86.OpAccess.READ_WRITE, iced_x86.OpAccess.READ_COND_WRITE):
                rd |= set(names)
            if a in (iced_x86.OpAccess.WRITE, iced_x86.OpAccess.READ_WRITE):
                wr |= set(names)
        m = ins.mnemonic
        if m in (_M.XOR, _M.SUB) and ins.op_count == 2 and ins.op0_kind == ins.op1_kind == \
                _K.REGISTER and ins.op0_register == ins.op1_register:
            rd = set()
        t = self._slot(ins)
        if t is not None:                    # a working place is live or not as a register is
            n = 10 if t in self.spill else iced_x86.MemorySizeExt.size(ins.memory_size) or 2
            ts = {f"t{t}"} if n == 10 else {f"t{t + k}" for k in range(0, n, 2)}
            if ins.op1_kind == _K.MEMORY and ins.op_count > 1 or m in (_M.FILD, _M.FLD):
                rd |= ts
            else:
                wr |= ts
        if m in (_M.ADC, _M.SBB, _M.RCL, _M.RCR):
            rd.add("cf")
        elif m in (_M.ADD, _M.SUB, _M.NEG, _M.CMP, _M.SHL, _M.SHR, _M.SAR):
            wr.add("cf")
        if m == _M.CALL:
            for r in SCRATCH:
                wr |= set(UNITS[r])
            name = self.f.callee(x)
            if name and "@" in str(name):    # a helper of the library
                if "SCOPY" in name:
                    rd |= {"cl", "ch"}
                elif "SH@" in name:
                    rd |= {"al", "ah", "dl", "dh", "cl"}
                elif "FTOL@" in name:
                    pass
                elif "DIV" not in name and "MOD" not in name:
                    rd |= {"al", "ah", "dl", "dh", "bl", "bh", "cl", "ch"}
        if m in (_M.INT, _M.INT3):           # what it is given is written as statements
            rd, wr = set(), {"al", "ah", "bl", "bh", "cl", "ch", "dl", "dh"}
        return rd, wr

    def _liveness(self):
        succ, use = {}, {}
        for b in self.blocks:
            code = b.code
            if b.scanned:
                succ[b.id] = [EXIT if v == self.end else v for v in
                              [v for _, v in b.scanned[1]] + [b.scanned[2]]]
                rd, wr = set(), set()
                for x in code:
                    r, w = self._uses(x)
                    rd |= r - wr
                    wr |= w
                use[b.id] = rd | (set(UNITS.get(b.scanned[0], ())) - wr), wr
                continue
            last = code[-1]
            br = next((v for _, _, kind, v in last.parts if kind == "br"), None)
            if last.start in self.tables:
                t = [EXIT if v == self.end else v for _, v in self.tables[last.start]]
            elif br is not None:
                t = [EXIT if br == self.end else br]
                if last.raw[0] not in (0xEB, 0xE9):
                    t.append(b.fall)
            else:
                t = [b.fall]
            succ[b.id] = t
            rd, wr = set(), set()
            for x in code:
                r, w = self._uses(x)
                rd |= r - wr
                wr |= w
            use[b.id] = rd, wr
        self.rawsucc = succ
        ret = set(self.f.returns_in)
        live = {b.id: set() for b in self.blocks}
        live[EXIT] = ret
        change = True
        while change:
            change = False
            for b in reversed(self.blocks):
                out = set().union(*(live[s] for s in succ[b.id]))
                new = use[b.id][0] | (out - use[b.id][1])
                if new != live[b.id]:
                    live[b.id] = new
                    change = True
        self.live = live
        heads = {t for k, b in enumerate(self.blocks) for t in succ[b.id]
                 if t in live and any(t == q.id for q in self.blocks[:k + 1])}
        held = {}
        for name, bs in (("loop", heads), ("join", {b.id for b in self.blocks if sum(
                s.count(b.id) for s in succ.values()) > 1})):
            u = set().union(*(live[t] for t in bs)) if bs else set()
            held[name] = tuple(r if h in u else lo for r, (lo, h) in (
                (r, UNITS[r]) for r in ("dx", "bx", "cx")) if lo in u)
        self.f.held = held

    def live_at(self, bid, k):
        """units live before instruction k of raw block bid"""
        code = self.raw[bid]
        out = set().union(*(self.live[s] for s in self.rawsucc[bid]))
        for x in reversed(code[k:]):
            r, w = self._uses(x)
            out = r | (out - w)
        return out

    def idle_tests(self):
        """the tests whose flags nothing looks at.  if (c) ; or if (c) return; at the end: with -O
        the jump, to what comes next, goes (jumpopt.c:371-386) and the test stays.  A sum that is
        only tested, if (a + b) ;, counts when nothing takes its value either"""
        ins, out = self.body, set()
        at = {x.start: k for k, x in enumerate(ins)}
        for b in self.blocks if self.f.opt.jumps else ():
            code = self.raw[b.id]
            for k, x in enumerate(code):
                i, m = x.ins, x.ins.mnemonic
                own = i.op_count == 2 and i.op0_kind == i.op1_kind == _K.REGISTER and \
                    i.op0_register == i.op1_register
                if m in (_M.CMP, _M.TEST) or m in (_M.OR, _M.AND) and own or \
                        m == _M.SAHF and x.start in self.sahf:
                    pass
                elif m in (_M.ADD, _M.SUB, _M.AND, _M.OR, _M.XOR) and not own and \
                        i.op0_kind == _K.REGISTER and i.op0_register in (_R.AX, _R.AL) and \
                        EXIT not in self.rawsucc[b.id] and k and \
                        not {"al", "ah"} & self.live_at(b.id, k + 1):
                    pass
                else:
                    continue
                n = at[x.start] + 1
                for _ in range(9):           # the jump may be further on, in a shared tail
                    y = ins[n] if n is not None and n < len(ins) else None
                    if y is not None and (y.ins.mnemonic == _M.POP or y.raw[0] == 0x8E):
                        n += 1               # cmp bx,dx; pop dx; jl.  Or mov es,dx, where what was
                        continue             # kept of ES went (regalloc.c:664-685)
                    if y is None or y.raw[0] not in (0xEB, 0xE9):
                        break
                    n = at.get(next((v for _, _, kind, v in y.parts if kind == "br"), None))
                if y is None or not (y.cc is not None or y.ins.mnemonic in _JCC or
                                     y.ins.mnemonic in (_M.ADC, _M.SBB, _M.RCL, _M.RCR, _M.PUSHF,
                                                        _M.LAHF)):
                    out.add(x.start)
        return out

    def idle_values(self):
        """{address: ax or bx} of the last instruction of each value that is worked out and that
        nothing uses.  TCC makes the code of a whole expression, though it is a statement and its
        value is dropped (flowblk.c:460): `c ? *p : f();` loads *p,
        `n * k;` multiplies.  Not what may be the function's result"""
        out, last = {}, set()
        full = {}                            # does the block set AX before anything reads it?
        for b in self.blocks:
            for x in self.raw[b.id]:
                r, w = self._uses(x)
                if {"al", "ah"} & (r | w):
                    full[b.id] = "al" in w and "al" not in r
                    break
        change = {EXIT}
        while change:                        # from where AX gets to the end as it was
            last |= change
            change = {b.id for b in self.blocks if b.id not in last and b.id not in full and
                      last & set(self.rawsucc[b.id])}
        for b in self.blocks:
            code = self.raw[b.id]
            for k, x in enumerate(code):
                i = x.ins
                r = R16.get(i.op0_register) if i.op_count and i.op0_kind == _K.REGISTER else None
                if i.mnemonic in (_M.CBW, _M.IMUL, _M.MUL) or i.op_count and \
                        i.op0_kind == _K.REGISTER and i.op0_register in (_R.AL, _R.AH):
                    r = "ax"
                if r not in ("ax", "bx") or r in self.regvars.at(x.start) or \
                        i.mnemonic not in _VALUE or x.start in self.dead or \
                        x.start in self.tables or "cf" in self.live_at(b.id, k + 1):
                    continue
                y = next((y for y in code[k + 1:] if y.cc is not None or y.ins.mnemonic not in (
                    _M.MOV, _M.PUSH, _M.POP, _M.LES, _M.LEA)), None)
                if i.mnemonic not in (_M.MOV, _M.CBW) and y is not None and (
                        y.cc is not None or y.ins.mnemonic in _JCC):
                    continue                 # and ax,4; jne: its flags are what is used
                lo, hi = UNITS[r]
                for y in code[k + 1:]:       # the next that reads or sets it
                    rd, wr = self._uses(y)
                    if {lo, hi} & (rd | wr):
                        if lo in wr and not {lo, hi} & rd:
                            out[x.start] = r
                        break
                else:
                    if not {lo, hi} & self.live_at(b.id, k + 1) and not (
                            r == "ax" and last & set(self.rawsucc[b.id])):
                        out[x.start] = r
        return out

    def drop(self, st, b, r):
        """the value in AX or BX is a statement of its own: *p, for an address in BX"""
        v = st.r.get(r)
        if v is None or v[0] is None and v[1] is None:
            return
        v = v[0] if v[0] is not None and v[0].op != "bw" else st.byte(r, 0)
        e = b.stmts[-1] if b.stmts else None
        if e is not None and (v.op == "ref" and v.a[0] is e or v.op == "ld" and
                              e.op in ("=", "o=", "pre") and same_place(v.a[0], e.a[0])):
            return                           # x++; mov ax,[x]: see _dead_load
        if r == "bx":
            v = N("ld", (LV(v, (), 0, 1),), 1, None, self.at)
        self.effect(st, b, v)
        self.dropped.add(id(v))
        del st.r[r]

    # -- operands

    def lin(self, x):
        """an offset as (base, terms, constant); base ('g', s), ('f',), ('lo', far pointer) or
        None"""
        if x.op == "k":
            return None, (), _signed(x.a[0])
        if x.op == "lea":
            lv = x.a[0]
            return (lv.base if not isinstance(lv.base, N) else lv.base), lv.terms, lv.off
        if x.op == "lo" and x.a[0].op not in ("b", "n", "s", "z"):   # a far pointer's sum is pa
            return ("lo", x.a[0]), (), 0
        if x.op == "ld" and x.f == "lo4":
            return ("lo", x.a[0]), (), 0
        if x.op == "b" and x.f == "+":
            b1, t1, c1 = self.lin(x.a[0])
            b2, t2, c2 = self.lin(x.a[1])
            if b1 is None or b2 is None:
                return b1 or b2, t1 + t2, c1 + c2
        if x.op == "b" and x.f == "-" and x.a[1].op == "k" and x.a[1].f != "then":
            b1, t1, c1 = self.lin(x.a[0])
            return b1, t1, c1 - _signed(x.a[1].a[0])
        if x.op == "b" and x.f == "<<" and x.a[1].op == "k":
            k = 1 << x.a[1].a[0]
        elif x.op == "b" and x.f == "*" and x.a[1].op == "k":
            k = _signed(x.a[1].a[0])
        else:
            return None, ((1, x),), 0
        b, t, c = self.lin(x.a[0])
        if b is None and len(t) == 1 and not c:
            return None, ((t[0][0] * k, t[0][1]),), 0
        return None, ((k, x.a[0]),), 0

    def place(self, st, ins, x, sz):
        """the LV of a memory operand"""
        at = x.start
        fix = next((v for o, _, kind, v in x.parts if kind == "fix" and v[1] == "o"
                    and o == self._dispoff(x)), None)
        base, idx = ins.memory_base, ins.memory_index
        seg = SEG.get(ins.segment_prefix)
        disp = 0
        if ins.memory_displ_size or base == _R.NONE and idx == _R.NONE:
            disp = _signed(ins.memory_displacement & 0xFFFF)
        parts = []
        if fix:
            t = fix[0]
            parts.append(N("lea", (LV(("g", self.f.symbol(t)), (), self.f.offset(t), 1),)))
            disp = 0
        if base == _R.BP:
            parts.append(N("lea", (LV(("f",), (), disp, 1),)))
            disp = 0
            base = _R.NONE
        for r in (base, idx):
            if r != _R.NONE:
                parts.append(self.reg(st, R16[r]))
        if not parts:
            parts.append(K(disp))
            disp = 0
        e = parts[0]
        for p in parts[1:]:
            e = N("b", (p, e) if e.op == "lea" and e.a[0].base[0] == "g" and len(parts) > 1
                  else (e, p), 2, "+", at)
        b, terms, off = self.lin(e)
        added = off
        off = _signed(off + disp & 0xFFFF)
        if disp and not added:
            self.apart |= {t.at for _, t in terms}
        # inc ax; add bx,ax: what has a constant of its own is the i of p[i + 1], an unsigned
        alone = {id(y.a[0]) for y in walk(e) if y.op == "b" and y.f in ("+", "-") and
                 y.a[1].op == "k" and y.a[0].op == "ld"}
        if seg == "es":
            es = st.es
            if is_pseudo(es) and st.kept is not None and \
                    not any(is_pseudo(y) for y in walk(e)):
                es = st.kept                 # the interrupt left ES alone, TCC takes it
            if es is None:
                return LV(N("x", ("es unknown",), 4), terms, off, sz)
            if isinstance(b, tuple) and b[0] == "lo":
                j = join(es, N("lo", (b[1],), 2), at)
                if j.op != "j":
                    return self._far(j, terms, off, sz, self._sums(e))
                b, terms = None, ((1, N("lo", (b[1],), 2)),) + terms
            if b is None:
                # a pointer whose halves were loaded apart: the term that goes with es
                for k, (c, t) in enumerate(terms):
                    if c == 1:
                        j = join(es, t, at)
                        if j.op not in ("j", "x", "z", "k", "fa"):
                            return self._far(j, terms[:k] + terms[k + 1:], off, sz)
                ones = [k for k, (c, t) in enumerate(terms) if c == 1]
                if not terms:
                    return LV(join(es, K(off), at), (), 0, sz)
                if not ones or es.op == "k":
                    return LV(join(es, _sum(terms, off), at), (), 0, sz)
                # a segment, and an offset in it: a member is what the instruction adds
                k = self._pointer(terms, ones, disp, alone, self._led(e, at))
                p = terms[k][1]
                first = p.at if p.op == "ld" and not _isreg(p.a[0]) else 0
                return LV(join(es, _sum((terms[k],), added), at), terms[:k] + terms[k + 1:],
                          _signed(off - added & 0xFFFF), sz, None,
                          "in" if 0 < first < es.at else False, self._twice(es))
            if es.op == "seg":               # es loaded with a segment: its data by name
                return LV(b, terms, off, sz, es.f, 0, self.es_at)
            return LV(join(es, _addr(b, terms, off), at), (), 0, sz, by=self._twice(es))
        if b is None or isinstance(b, tuple) and b[0] == "lo":
            if isinstance(b, tuple):
                terms = ((1, N("lo", (b[1],), 2)),) + terms
            ones = [k for k, (c, t) in enumerate(terms) if c == 1]
            if not terms:
                return LV(K(off), (), 0, sz, seg)
            if not ones:
                return LV(K(off), terms, 0, sz, seg)
            k = self._pointer(terms, ones, disp, alone, self._led(e, at))
            return LV(terms[k][1], terms[:k] + terms[k + 1:], off, sz, seg)
        if isinstance(b, N):
            return LV(b, terms, off, sz, seg)
        return LV(b, terms, off, sz, seg if seg not in ("ss", "ds") else None)

    @staticmethod
    def _led(e, at):
        """mov bx,[p]; add bx,si: what the register of a sum was loaded with, where the sum was made
        before the instruction at at.  (p + n)[i] begins with p: the operand that needs more is
        made first, and of two that need the same the left one (flowblk.c:528-588).  By the same
        rule n + i is made before p in p[n + i], so that begins with n"""
        while e.op == "b" and e.f == "+" and e.at == at:
            e = e.a[0]                       # [bx+si] is no sum of its own
        made = False
        while e.op == "b" and e.f == "+":
            e, made = e.a[0], True
        return e if made and e.op == "ld" else None

    def _pointer(self, terms, ones, disp, alone, led=None):
        """which of the terms of a near address is the pointer"""
        if len(ones) == 1:
            return ones[0]
        flip = self.cfg.get("near", 0)

        def score(k):
            t = terms[k][1]
            s = 0
            if t.op in ("z", "s", "b"):
                s -= 4
            if t.op == "old":
                s -= 2                       # t[i++]
            if id(t) in alone:
                s -= 20
            lv = t.a[0] if t.op in ("ld", "ref") else None
            lv = lv.a[0] if isinstance(lv, N) else lv
            if lv is not None and not lv.terms and isinstance(lv.base, tuple):
                key = lv.base, lv.off
                s += 8 * (key in self.f.ptrs) - 3 * (key in self.f.ints)
            elif lv is not None and not lv.terms and lv.off:
                s += (("m",), lv.off) in self.f.ptrs
            return s
        # both in memory: of two that need the same TCC takes the left one first, the p of p[i]
        # (flowblk.c:528-588).  Of p[i - 1] it is the i: p + (i - 1) becomes (i + p) - 1
        # (constfld.c:344-345, :713-722), unless i is unsigned and i - 1 converted: then the
        # instruction has no constant.  With one in a register the code does not tell: "near" 1
        # takes the other there, 2 everywhere
        first = all(terms[k][1].op == "ld" and not _isreg(terms[k][1].a[0]) and
                    terms[k][1].at > 0 for k in ones)
        self.told |= first
        led = next((k for k in ones if terms[k][1] is led), None)
        lead, flip = flip == 3, flip % 3 > first
        turn = -1 if bool(flip) != (first and disp != 0) else 1
        order = sorted(ones, key=lambda k: (-score(k), (terms[k][1].at if first else -k) * turn))
        # mov bx,[x]; add bx,si; [bx+di] is (x + i)[j] with x the pointer, and p[x + i] with p in
        # DI: no code tells them apart, so x is the pointer only when "near" 3 asks for it
        if led is not None and order[0] != led and score(led) == score(order[0]):
            self.leads = True
            if lead:
                order.insert(0, order.pop(order.index(led)))
        keys = []
        for k in order:
            t = terms[k][1]
            lv = t.a[0] if t.op == "ld" else None
            keys.append((lv.base, lv.off) if lv is not None and not lv.terms and
                        isinstance(lv.base, tuple) else None)
        self.sums.append(keys)
        if first and not disp and not flip and None not in keys:
            self.plain[frozenset(keys)] = keys[0]
        return order[0]

    def _weigh(self):
        """p->a[i] and p->a[j]: the term that more of the sums have is the pointer.  True to read
        the function again"""
        if self.weighed:
            return False
        self.weighed, n, new = True, {}, set()
        sums = {(at, tuple(keys)) for at, keys in enumerate(self.sums)}
        for _, keys in sums:
            for k in set(keys) - {None}:
                n[k] = n.get(k, 0) + 1
        ptrs = set(self.plain.values())      # what p[i] showed says it for p[i + 2] and q[i] too
        ints = {k for pair in self.plain for k in pair} - ptrs
        for _, keys in sums:
            sure = [k for k in keys if k in ptrs]
            if not sure and any(k in ints for k in keys):
                sure = [k for k in keys if k is not None and k not in ints]
            if sure and len(sure) == 1:
                if keys[0] is not None and sure[0] != keys[0] and sure[0] not in self.f.ints and \
                        keys[0] not in self.f.ptrs:
                    new.add(sure[0])
                continue
            best = max(keys, key=lambda k: n.get(k, 0))
            if best is not None and keys[0] is not None and n[best] > n[keys[0]] and \
                    keys[0] not in self.f.ptrs and best not in self.f.ints:
                new.add(best)
        self.f.ptrs |= new
        return bool(new)

    @staticmethod
    def _sums(e):
        """how many times something was added to the pointer that the offset e began as"""
        n = 0
        while e.op == "b" and e.f in "+-":
            x, y = e.a
            if y.op != "k":
                n += 1
                if any(z.op == "lo" or z.op == "ld" and z.f == "lo4" for z in walk(y)):
                    x = y
            e = x
        return n

    def _twice(self, es):
        """where ES got `es`, the segment kept in a variable that is itself reached by its segment:
        ES had that one before, so it is loaded again for each value (see LV.by)"""
        return self.es_at if es.op == "ld" and es.sz == 2 and es.a[0].by else 0

    def _far(self, p, terms, off, sz, way=None):
        way = bool(terms) if way is None else way
        while p.op == "pa":
            b, t, c = self.lin(p.a[1])
            if b is not None:
                break
            terms, off, p = t + terms, off + c, p.a[0]
            way += bool(t)
        if p.op == "fa" and p.a[1].op == "lea" and p.a[0].f in ("ds", "ss"):
            lv = p.a[1].a[0]
            return LV(lv.base, lv.terms + terms, lv.off + off, sz)
        return LV(p, terms, _signed(off & 0xFFFF), sz, None, way)

    @staticmethod
    def _dispoff(x):
        return x.fields[0][0] if x.fields and x.ins.memory_displ_size else -1

    def reg(self, st, name):
        if name in self.regvars:
            return N("ld", (LV(("r", self.regvars.name(name)), (), 0, 2),), 2, None, self.at)
        return st.word(name)

    def rbyte(self, st, name, hi):
        if name in self.regvars or UNITS[name][hi] in self.regvars:
            return N("ld", (LV(("r", self.regvars.name(
                name if name in self.regvars else UNITS[name][hi])), (), 0, 1),), 1, None, self.at)
        return st.byte(name, hi)

    def read(self, st, x, k, sz=None):
        """operand k's value"""
        ins, at = x.ins, x.start
        kind = ins.op_kind(k)
        if kind == _K.REGISTER:
            r = ins.op_register(k)
            if r in R8:
                return self.rbyte(st, *R8[r])
            if r in R16:
                if R16[r] in ("sp", "bp"):
                    if self.machine:
                        return pseudo(R16[r])
                    raise Fail("the stack pointer in an expression", at)
                return self.reg(st, R16[r])
            if r == _R.ES:
                return st.es or (pseudo("es") if self.machine else N("in", ("es",), 2))
            return N("seg", (), 2, SEG[r], at)
        if kind == _K.MEMORY:
            t = self._slot(ins)
            if t is not None:
                return self.work(st, t, at)
            lv = self.place(st, ins, x, sz or self.opsize(ins))
            return N("ld", (lv,), lv.sz, None, at)
        # an immediate, perhaps an address
        for o, s, pk, v in x.parts:
            if pk == "fix" and o == self._immoff(x):
                t, loc, _ = v
                if loc == "s":
                    return N("seg", (), 2, self.f.segment(t), at)
                end = ins.mnemonic == _M.CMP
                return N("lea", (LV(("g", self.f.symbol(t, end)), (), self.f.offset(t, end), 1),),
                         2, None, at)
        sz = sz or self.opsize(ins)
        return K(ins.immediate(k), sz, at)

    @staticmethod
    def work(st, t, at):
        v = st.tmp.get(t)
        if v is None:
            raise Fail("a working place of the frame with nothing in it", at)
        return v

    @staticmethod
    def _immoff(x):
        f = x.fields
        return f[-1][0] if f and (len(f) > 1 or not x.ins.memory_displ_size) else -1

    @staticmethod
    def opsize(ins):
        if ins.op0_kind == _K.MEMORY and ins.mnemonic in _SHIFT:     # shr word ptr [x],cl
            return iced_x86.MemorySizeExt.size(ins.memory_size)
        for k in range(ins.op_count):
            if ins.op_kind(k) == _K.REGISTER:
                return 1 if ins.op_register(k) in R8 else 2
        n = iced_x86.MemorySizeExt.size(ins.memory_size)
        return n or 2

    # -- effects

    def effect(self, st, b, e):
        """a statement; the values that are part of it come out of the block's list"""
        self.pull(b, e)
        b.stmts.append(e)
        return e

    def pull(self, b, e):
        """what e has the value of is no statement of its own.  t[i] - (i = n), where t[i] was
        reached first, needs it all the same: e has what i was before it, and after"""
        after = {id(y.a[0]) for y in walk(e) if y.op == "ref"}
        for y in walk(e):
            if y is e and y.op in ("call", "=", "o=", "pre", "bf=", "port", "mach"):
                continue
            z = y.a[0] if y.op in ("rv", "old") else None
            if z is not None and (y.op == "rv" or id(z) not in after):
                for k, s in enumerate(b.stmts):
                    if s is z:
                        del b.stmts[k]
                        break

    def _loaded_once(self, p):
        """do two statements in a row that store through p load it once?  With -O they do
        (peephole.c, ELIMINATE_REDUNDANT_LOADS), if p is a local or with -Z: a store through a
        pointer makes TCC forget a p that lives elsewhere (RULES.md, R-103)"""
        opt = self.f.opt
        return opt.jumps and ("-Z" in opt.list or opt.regs and p.op == "ld" and
                              p.a[0].base == ("f",))

    def store(self, st, b, lv, x, at):
        """lv = x"""
        v = x.a[0] if x.op == "t" else x
        if lv.sz == 1 and v.op == "b" and v.at in self.bytemul:
            p, q = (y.a[0] if y.op in ("z", "s") else y for y in v.a)
            if p.op == "ld" and same_place(p.a[0], lv):
                e = self.effect(st, b, N("o=", (lv, q), 1, "*", at))
                self.after(st, e, lv, x)
                return e
        if lv.sz == 2 and b.stmts:           # the other half of a long or far pointer
            p = b.stmts[-1]
            if p.op == "=" and p.a[0].sz == 2 and not _isreg(p.a[0]) and not _isreg(lv):
                q, v = p.a
                lohi = None
                if v.op == x.op == "k" and (lv.terms or isinstance(q.base, N) and
                                            q.base.op == "ref") and \
                        same_place(q.moved(2, 2), lv) and self.f.next_to(p.at, at):
                    # t[i] = 0L, *(q = r) = 0L: two statements would work the index out twice
                    b.stmts.pop()
                    e = N("=", (q.moved(0, 4), join(x, v)), 4, None, p.at)
                    return self.effect(st, b, e)
                if v.op == x.op == "k" and v.at in (0, p.at) and x.at in (0, at) and \
                        same_place(q.moved(2, 2), lv) and isinstance(lv.base, N) and \
                        q.base.at == lv.base.at and self.f.next_to(p.at, at) and \
                        not self._loaded_once(lv.base):
                    b.stmts.pop()            # two statements would load the pointer twice
                    return self.effect(st, b, N("=", (q.moved(0, 4), join(x, v)), 4, None, p.at))
                if x.op == "k" and x.a[0] == 0 and v.op != "k" and isinstance(lv.base, N) and \
                        isinstance(q.base, N) and lv.base.op == q.base.op == "ld" and \
                        q.base.at == lv.base.at and \
                        same_place(q.moved(2, 2), lv) and self.f.next_to(p.at, at) and \
                        not self._loaded_once(lv.base):
                    b.stmts.pop()            # p->l = (unsigned)i: two would load p twice
                    return self.effect(st, b, N("=", (q.moved(0, 4), N("z", (v,), 4, None, at)),
                                                4, None, p.at))
                if same_place(q.moved(2, 2), lv):
                    lohi = (v, x, q)
                elif same_place(lv.moved(2, 2), q):
                    lohi = (x, v, lv)
                if lohi and not (x.op == "ld" and p.at < x.at < at):     # both halves loaded first,
                    # which come after the stores where a loop jumps back into a tail: backwards()
                    lo, hi = (y.a[0].a[1] if y.op == "ref" and y.a[0] is p else
                              self.before.get(id(y), (y, y))[1] for y in lohi[:2])
                    if hi.op == "sgn":       # cwd came before the first store
                        hi = N("sgn", (lo,), 2, None, hi.at) if hi.a[0].op == "ref" and \
                            hi.a[0].a[0] is p or same(hi.a[0], lo) else hi
                    j = join(hi, lo, at)
                    if related(j) or v.op == x.op == "k" and v.at != x.at and \
                            0 < max(v.at, x.at) < p.at or j.op == "j" and 0 < x.at < p.at and \
                            x.op != "ref" and v.op != "ref" and not any(
                                y.op == "ld" and same_place(y.a[0], lohi[2].moved(2, 2))
                                for y in walk(hi)):          # n = n + k; is a word's own
                        b.stmts.pop()
                        e = self.effect(st, b, N("=", (lohi[2].moved(0, 4), j), 4, None, p.at))
                        r = N("ref", (e,), 4, None, at)
                        for box, k in st.values():
                            y = box[k]
                            if not isinstance(y, N):
                                continue     # pushed before
                            if y is lohi[0] or y is lo or y.op == "ref" and y.a[0] is p and \
                                    lohi[0] is v:
                                box[k] = N("lo", (r,), 2, None, at)
                            elif y is lohi[1] or y is hi or y.op == "ref" and y.a[0] is p:
                                box[k] = N("hi", (r,), 2, None, at)
                        return e
        e = self.effect(st, b, N("=", (lv, x), lv.sz, None, at))
        if x.op == "k" and x.at not in (0, at) and not _isreg(lv):
            self.valued.add(at)              # through a register: the value is used, or was to
        self.after(st, e, lv, x)
        return e

    def after(self, st, e, lv, x=None):
        """what the registers hold once e has changed lv: x, if there, is lv's value now"""
        ref = N("ref", (e,), lv.sz, None, e.at)
        direct = not isinstance(lv.base, N) and not lv.terms

        def fn(y):
            if y is x:
                return ref
            if direct and y.op == "ld" and y.a[0].base == lv.base and not y.a[0].terms and \
                    y.a[0].off < lv.off + lv.sz and lv.off < y.a[0].off + y.a[0].sz or \
                    not direct and y.op == "ld" and y.sz == lv.sz and same_place(y.a[0], lv):
                return N("old", (e, y), y.sz, None, y.at)
            if y.op in ("old", "ref", "rv", "call") or x is not None and \
                    x.op in ("lo", "hi") and y.op in ("lo", "hi") and y.a[0] is x.a[0]:
                return y                     # the other half of a value half stored
            return None
        if x is not None and x.sz == 2:      # the low byte is the word's from here on
            for v in st.r.values():
                if v[0] is x and x.op != "k":
                    v[1] = v[2] = None
        self.before = {}                     # id(new) -> (new, what it was before the store)
        for box, k in st.values():
            if box[k] is not None:
                if x is not None and box[k] is x and x.op == "k" and lv.sz != box[k].sz:
                    continue
                y = box[k]
                if x is not None and y is not x and isinstance(y, N) and x.op == y.op == "ld" \
                        and x.sz == y.sz == 2 and (related(join(x, y)) or related(join(y, x))):
                    continue                 # the other half, loaded before this one was stored
                box[k] = rebuild(y, fn)
                if box[k] is not y:
                    self.before[id(box[k])] = box[k], y

    def update(self, st, b, op, lv, y, at):
        """lv op= y in memory"""
        p = b.stmts[-1] if b.stmts else None
        if lv.sz == 2 and op in ("&", "|", "^") and p is not None and p.op == "o=" and \
                p.f == op and p.a[0].sz == 2 and same_place(p.a[0].moved(2, 2), lv):
            # the other half of a long.  l |= d - l: what was read of l is from before both
            y4 = rebuild(y, lambda z: z.a[1] if z.op == "old" and z.a[0] is p else None)
            j = join(y4, p.a[1], at)
            by16 = p.a[1].op == "k" and not p.a[1].a[0] and y.op != "k" and 0 < y.at < p.at and \
                self.f.next_to(p.at, at)     # l |= (long)i << 16 (cgexpr.c:367-370)
            # x |= 0 is no operation on a word: a long's half (constfld.c:359-367)
            none = op != "&" and j.op in ("k", "z") and any(
                z.op == "k" and not z.a[0] for z in (y, p.a[1]))
            if related(j) or by16 or none:
                b.stmts.pop()
                e = self.effect(st, b, N("o=", (p.a[0].moved(0, 4), j), 4, op, p.at))
                self.after(st, e, e.a[0])
                st.flags = None
                return e
        e = self.effect(st, b, N("o=", (lv, y), lv.sz, op, at))
        self.after(st, e, lv)
        st.flags = ("t", N("ref", (e,), lv.sz, None, at), op)
        return e

    def write(self, st, b, x, k, v):
        """operand k = v"""
        ins, at = x.ins, x.start
        if ins.op_kind(k) == _K.REGISTER:
            r = ins.op_register(k)
            if r in R8:
                name, hi = R8[r]
                var = name if name in self.regvars else UNITS[name][hi]
                if var in self.regvars:
                    if hi and name in self.regvars and v.op == "k" and v.a[0] == 0:
                        return
                    self.store(st, b, LV(("r", self.regvars.name(var)), (), 0, 1), v, at)
                else:
                    st.set_byte(name, hi, v, at)
            elif r in R16:
                if R16[r] in self.regvars:
                    self.store(st, b, LV(("r", self.regvars.name(R16[r])), (), 0, 2), v, at)
                elif R16[r] in ("sp", "bp") and self.machine and ins.mnemonic == _M.MOV:
                    self.effect(st, b, N("=", (pseudo(R16[r]).a[0], v), 2, None, at))
                elif R16[r] in ("sp", "bp"):
                    raise Fail("the stack pointer is changed", at)
                else:
                    st.set_word(R16[r], v)
            elif r == _R.ES:
                st.es, st.kept, self.es_at = v, None, at
            elif r == _R.DS and ins.mnemonic == _M.MOV:
                self.effect(st, b, N("=", (pseudo("ds").a[0], v), 2, None, at))
            else:
                raise Fail("a segment register is changed", at)
        elif self._slot(ins) is not None:
            st.tmp[self._slot(ins)] = v
        else:
            self.store(st, b, self.place(st, ins, x, v.sz), v, at)

    # -- one instruction

    def step(self, st, b, x):
        WORK[0].spend()
        ins, at = x.ins, x.start
        self.at = at
        m = ins.mnemonic
        fn = _STEP.get(m)
        if fn is None and x.raw.lstrip(b"\x26\x2e\x36\x3e")[:1] in _STRING:
            raise Fail(f"{x.text}: only inline assembly gives it, TCC calls the library", at)
        if fn is None:
            raise Fail(f"no meaning for {x.text}", at)
        fn(self, st, b, x, ins, at)
        if at in self.sets:
            self._set(st, b, at)

    def _mov(self, st, b, x, ins, at):
        sz = self.opsize(ins)
        v = self.read(st, x, 1, sz)
        if ins.op1_kind == _K.REGISTER and ins.op1_register in SEG and ins.op0_kind == _K.MEMORY:
            sz = 2
        if self.machine and ins.op0_kind == _K.MEMORY and ins.op1_kind == _K.REGISTER and \
                ins.memory_base == _R.BX and ins.op1_register in (_R.BX, _R.BL, _R.BH) and \
                "bx" not in self.regvars:    # les bx,[p]; mov es:[bx],bx: *p = _BX, too late
            v = pseudo({_R.BX: "bx", _R.BL: "bl", _R.BH: "bh"}[ins.op1_register])
        if v.op == "ld" and sz == 2 and ins.op1_kind == _K.MEMORY and b.stmts and \
                b.stmts[-1].op == "pre" and b.stmts[-1].at == self.prev and \
                same(b.stmts[-1].a[0], v.a[0]):
            v = N("ref", (b.stmts[-1],), sz, None, at)       # inc [x]; mov ax,[x]: ++x's value
        p = b.stmts[-1] if b.stmts else None
        if p is not None and x.raw in (b"\x8b\xde", b"\x8b\xdf") and p.op in ("pre", "o=") and \
                same(p.a[0], v.a[0]) and "bx" not in self.regvars and \
                self.f.ins[self.f.index[at] - 1].ins.op0_register == ins.op1_register:
            n = self.f.index[at] + 1         # inc si; mov bx,si; mov al,[bx]: *++p, not p++; *p
            if n < len(self.f.ins) and self.f.ins[n].ins.memory_base == _R.BX:
                v = N("ref", (p,), sz, None, at)
        if x.raw == b"\xb4\x00" and p is not None and p.op == "=" and p.a[0].sz == 1:
            y = st.byte("ax", 0)
            if y.op == "ref" and y.a[0] is p:
                self.surely.add(p.at)        # mov [bx],al; mov ah,0: the value is used
        self.write(st, b, x, 0, v)

    def _push(self, st, b, x, ins, at):
        if at in self.raws:
            return self._raw(st, b, x, ins, at)
        v = self.read(st, x, 0, 2)
        how = R16.get(ins.op0_register, "s") if ins.op0_kind == _K.REGISTER else "m"
        if v.op == "k" and v.a[0] == 0 and how in SCRATCH and st.stack and \
                st.stack[-1].how == "m" and v.at and v.at < st.stack[-1].at:
            self.ahead.add(at)
        v = N(v.op, v.a, v.sz, v.f, at) if v.op == "k" else v
        p = b.stmts[-1] if b.stmts else None
        t = st.stack[-1] if st.stack else None
        if how in SCRATCH and v.op == "ld" and p is not None and \
                p.op in ("pre", "o=") and p.at < v.at and p.sz == v.sz and \
                same_place(p.a[0], v.a[0]) and (
                    v.at == self.prev or t is not None and t.at == self.prev and t.how == "m" and
                    v.at < t.at and t.v.op == "ld" and same_place(t.v.a[0], v.a[0].moved(2, 2))):
            v = N("ref", (p,), v.sz, None, at)   # a variable alone is pushed as it is
        st.stack.append(Pushed(v, how, at))

    def _pop(self, st, b, x, ins, at):
        r = ins.op0_register
        if at in self.raws:
            return self._raw(st, b, x, ins, at)
        if not st.stack:
            raise Fail("a pop of nothing pushed", at)
        p = st.stack.pop()
        if self.machine and (r == _R.DS or R16.get(r) in ("bp", "si", "di")):
            raise Again({p.at, at})          # push ds; ... pop ds: no C saves it so
        if r == _R.ES:
            st.es = p.v
        elif R16.get(r) in self.regvars:
            raise Fail("a pop into a register variable", at)
        else:
            st.set_word(R16[r], p.v)

    def _lea(self, st, b, x, ins, at):
        lv = self.place(st, ins, x, 1)
        if isinstance(lv.base, N):
            v = _sum(((1, lv.base),) + lv.terms, lv.off)
        else:
            v = N("lea", (lv,), 2, None, at)
        self.write(st, b, x, 0, v)

    def _les(self, st, b, x, ins, at):
        lv = self.place(st, ins, x, 4)
        p = N("ld", (lv,), 4, None, at)
        r = R16[ins.op0_register]
        if ins.mnemonic != _M.LES:           # TCC has no lds: _DS = ..., _DX = ... are two moves
            return self._raw(st, b, x, ins, at, (p,))
        lo = N("lo", (p,), 2, None, at)
        st.es, st.kept = N("hi", (p,), 2, None, at), None
        if r == "bx" and not self.machine and self._unused(b, at, "bx") and not any(
                "es" in self.live.get(s, ()) for s in self.rawsucc.get(b.id, ())):
            self.effect(st, b, N("ld", (LV(p, (), 0, 1),), 1, None, at))
        if r in self.regvars or r == "bp" or self.cfg.get("les"):
            y = pseudo("es")                 # _ES = FP_SEG(p), r = FP_OFF(p)
            self.effect(st, b, N("=", (y.a[0], st.es), 2, None, at))
            st.es = y
            if r in self.regvars:
                self.store(st, b, LV(("r", self.regvars.name(r)), (), 0, 2), lo, at)
            else:
                y = pseudo(r)
                self.effect(st, b, N("=", (y.a[0], lo), 2, None, at))
                if r != "bp":
                    st.set_word(r, y)
        else:
            st.set_word(r, lo)

    def _alu(self, st, b, x, ins, at):
        op = _ALU[ins.mnemonic]
        sz = self.opsize(ins)
        reg = ins.op0_kind == _K.REGISTER
        if op == "+" and reg and ins.op0_register == _R.SP and x.raw[-1] > 0x7F:
            n = -_signed(ins.immediate(1)) // 2          # add sp,-8: room for a double
            st.stack += [Pushed(N("room", (), 2, None, at), "f", at) for _ in range(n)]
            return
        if op in ("^", "-") and reg and ins.op1_kind == _K.REGISTER and \
                ins.op0_register == ins.op1_register:
            v = K(0, sz, at)
            if sz == 2 and ins.op0_register == _R.DX:
                self._high(st, at)
                if "dx" not in self.regvars and self._half_only(st, b, "u", at):
                    return
            self.write(st, b, x, 0, v)
            st.flags = ("t", v, op)
            return
        y = self.read(st, x, 1, sz)
        if reg and not self._isvar(ins.op0_register):
            a = self.read(st, x, 0, sz)
            if op == "-" and y.op == "sgn" and a.op == "b" and a.f == "^" and a.a[1] is y:
                v = N("abs", (a.a[0],), 2, None, at)         # cwd; xor ax,dx; sub ax,dx
                self.write(st, b, x, 0, v)
                st.flags = ("t", v, op)
                return
            if op in ("|", "&") and ins.op1_kind == _K.REGISTER and \
                    ins.op0_register == ins.op1_register:
                p = b.stmts[-1] if b.stmts else None
                if p is not None and p.op in ("pre", "o=") and p.at < a.at and a.op == "ld" and \
                        a.at == self.prev and same_place(p.a[0], a.a[0]):
                    a = N("ref", (p,), sz, None, at)     # dec si; mov ax,si; or ax,ax: if (--n)
                if a.op == "b" and a.f == "&" and a.at == self.prev:
                    self.tested.add(a.at)    # and ax,k; or ax,ax: see bitfields()
                st.flags = ("t", a, op)
                return
            if op == "|" and y.op == "k" and not y.a[0] and self._upper(a) and \
                    a.at == self.prev:       # or ax,0: if (ul >> 16)
                st.flags = ("t", self._moved16(a, "u", a.at), op)
                return
            if op == "|" and sz == 2:        # or ax,[x+2]: is a long zero?
                for p, q in ((a, y), (y, a)):
                    j = join(p, q, at)
                    if q.op == "k" and not q.a[0] and p.op == "b" and p.f == "&" and \
                            p.a[1].op == "k" and (p.a[0].op == "lo" or p.a[0].op == "ld" and
                                                  not _isreg(p.a[0].a[0])):
                        u = p.a[0]           # and ax,k; or ax,0: l & kL
                        u = u.a[0] if u.op == "lo" else N("ld", (u.a[0].moved(0, 4),), 4, None,
                                                          u.at)
                        j = N("b", (u, K(p.a[1].a[0], 4, at)), 4, "&", at)
                        st.set_word(R16[ins.op0_register], N("b", (a, y), 2, "|", at))
                        st.flags = ("t", j, op)
                        return
                    if related(j):
                        if j.op == "s" and self._upper(j.a[0]):
                            j = self._moved16(j.a[0], "s", at)       # (long)i is tested as i
                        v = N("b", (a, y), 2, "|", at)
                        st.set_word(R16[ins.op0_register], v)
                        st.flags = ("t", j, op)
                        return
            if op == "&" and sz == 1 and y.op == "k" and a.op == "t" and a.a[0].op == "ld" and \
                    a.a[0].at == self.prev and self._upper(a.a[0]):
                u = self._moved16(a.a[0], "u", at)           # mov ax,[l+2]; and al,k: l >> 16 & k,
                a = N("t", (N("lo", (u,), 2, None, at),), 1, None, at)      # not mov al,[l+2]
            v = self.arith(op, a, y, sz, at)
            self.write(st, b, x, 0, v)
            st.flags = ("cy", op, a, y, v, None)
            return
        if reg and op in ("|", "&") and ins.op1_kind == _K.REGISTER and \
                ins.op0_register == ins.op1_register:
            st.flags = ("t", y, op)
            return
        lv = self._lv0(st, x, ins, sz)
        if not reg and op in ("&", "|") and (self._bits if sz == 1 else self._bits2)(
                st, b, op, lv, y, at):
            return
        e = self.update(st, b, op, lv, y, at)
        st.flags = ("cy", op, None, y, N("ref", (e,), sz, None, at), e)

    @staticmethod
    def _high(st, at):
        """not dx; not ax; ...; xor dx,dx: nothing used DX, so AX is the high half of ~x"""
        lo, v = st.word("dx"), st.word("ax")
        up = v
        while up.op == "b" and up.a[1].op == "k":
            up = up.a[0]
        if lo.op == up.op == "n" and lo.f == up.f == "~" and up.a[0].op == "ld":
            x = join(up, lo, at)
            if x.op == "n":
                new = N("hi", (x,), 2, None, up.at)
                while v.op == "b":
                    new = N("b", (new, v.a[1]), v.sz, v.f, v.at)
                    v = v.a[0]
                st.set_word("ax", new)

    def _bits(self, st, b, op, lv, y, at):
        """and byte [x],~m; or byte [x],v: only a store to a bit-field does this in memory"""
        p = b.stmts[-1] if b.stmts else None
        p = p if p is not None and p.op == "bf=" and same_place(p.a[0], lv) and \
            p.a[1].op == "k" and p.a[1].a[0] == 0 and p.at not in self.fielded else None
        if y.op == "k":
            m = ~y.a[0] & 0xFF if op == "&" else y.a[0]
            s = (m & -m).bit_length() - 1
            if not m:
                return False
            if op == "|" and p is not None and not m & ~((1 << p.f[1]) - 1 << p.f[0]):
                p.a = (lv, K(m >> p.f[0], 2, at))
                self.fielded.add(p.at)
                return True
            w = (m >> s).bit_length()
            if m >> s != (1 << w) - 1:
                return False
            v = K(0 if op == "&" else (1 << w) - 1, 2, at)
            if op == "|":
                self.fielded.add(at)
            e = self.effect(st, b, N("bf=", (lv, v), 1, (s, w, False), at))
            self.after(st, e, lv)
            return True
        if op != "|" or p is None:
            return False
        return self._field(st, b, p, p.f, lv, y, at)

    def _bits2(self, st, b, op, lv, y, at):
        """and [x],~m; or [x],v << s: a field across a byte's edge (bitfield.c:86-93).  An
        unsigned that is x &= ~m; x |= (v & k) << s has the same, but v & k after the and, where
        a field has it before (bitfield.c:108-112).  Of constants see bitfields()"""
        p = b.stmts[-1] if b.stmts else None
        if op != "|" or y.op == "k" or p is None or p.op != "o=" or p.f != "&" or p.sz != 2 or \
                p.a[1].op != "k" or not same_place(p.a[0], lv):
            return False
        f = _run(~p.a[1].a[0] & 0xFFFF)
        if f is not None and self._kept(p, f + (False,), lv, y, at):
            return True
        return f is not None and self._field(st, b, p, f + (False,), lv, y, at)

    def _kept(self, p, f, lv, y, at):
        """h = s.b++ with its value used: the unit copied, 1 << shift added to it or taken
        away, the sum masked in its place and put in after the field was cleared, all in
        words (bitfield.c:155-185).  Is y that sum?  Then p, which cleared the field, is the
        step; what is taken out of the copy is the value (bitfields())"""
        s, w, _ = f
        while y.op in ("t", "bw"):
            y = y.a[0]
        if y.op != "b" or y.f != "&" or y.a[1].op != "k" or y.a[1].a[0] != (1 << w) - 1 << s:
            return False
        z = y.a[0]
        if z.op != "b" or z.f not in ("+", "-") or z.a[1].op != "k" or z.a[1].a[0] != 1 << s:
            return False
        u = z.a[0]
        if u.op == "old" and u.a[0] is p:
            u = u.a[1]
        if u.op != "ld" or u.sz != 2 or not same_place(u.a[0], lv):
            return False
        if s + w <= 8:                       # a field of one byte, for all the words
            lv = LV(lv.base, lv.terms, lv.off, 1, lv.seg, lv.way)
        v = N("b", (N("bf", (lv,), 2, f, u.at), K(1, 2, at)), 2, z.f, z.at)
        p.op, p.a, p.f = "bf=", (lv, v), f
        self.fielded.add(p.at)
        self.stepped.add(id(p))
        return True

    def _values(self, roots):
        """the value of s.b++: the field taken out of the unit as it was before the step, as a
        load takes it, by shr and and, or by shl and sar if it is signed (bitfield.c:193-203)"""
        for r in roots:
            for y in walk_on(r):
                if y.op != "b" or y.a[1].op != "k":
                    continue
                k = y.a[1].a[0]
                if y.f == "&" and k and k & k + 1 == 0:
                    x, f = y.a[0], (0, k.bit_length(), False)
                    if x.op == "b" and x.f == ">>u" and x.a[1].op == "k":
                        x, f = x.a[0], (x.a[1].a[0], f[1], False)
                elif y.f == ">>s" and 0 < k < 16:
                    x, up = y.a[0], 0
                    if x.op == "b" and x.f == "<<" and x.a[1].op == "k":
                        x, up = x.a[0], x.a[1].a[0]
                    f = (k - up, 16 - k, True)
                else:
                    continue
                p = x.a[0] if x.op == "old" else None
                if p is not None and id(p) in self.stepped and p.op == "bf=" and \
                        p.f[:2] == f[:2]:
                    p.f = p.a[1].a[0].f = f
                    y.op, y.f, y.a = "old", None, (p, N("bf", (p.a[0],), 2, f, y.at))

    def _field(self, st, b, p, f, lv, y, at):
        """is y what a store to the field f that p has cleared puts in?"""
        s, w, _ = f
        while y.op in ("t", "bw"):
            y = y.a[0]
        if s:
            if y.op != "b" or y.f != "<<" or y.a[1].op != "k" or y.a[1].a[0] != s:
                return False
            y = y.a[0]
        while y.op in ("t", "bw"):
            y = y.a[0]
        masked = y
        if y.op == "b" and y.f == "&" and y.a[1].op == "k" and y.a[1].a[0] == (1 << w) - 1:
            y = y.a[0]
        elif y.op == "bf" and y.f == (0, w, False):
            y = N("ld", y.a, 1, None, y.at)
        else:
            return False
        if p.op != "bf=" and masked.at >= p.at:
            return False
        while y.op == "bw":
            y = y.a[0]
        y = rebuild(y, lambda x: x.a[1] if x.op == "old" and x.a[0] is p else None)
        self.pull(b, y)                      # x.b = x.b + 1: read before p, so not "before p"
        p.op, p.a, p.f = "bf=", (lv, y), f
        self.fielded.add(p.at)
        for box, k in st.values():           # mov dx,ax before it was moved into place: the
            if box[k] is masked:             # value of the assignment (bitfield.c:137-140)
                box[k] = N("ref", (p,), 2, None, at)
        return True

    def bitfields(self, blocks):
        """The fields that go across a byte's edge, once the trees are whole.  n >> 3 & 511 of an
        unsigned n is what a field's value is too, and n &= ~m; n |= k a constant put in one:
        only where a byte is shared with what must be a field, and no other field is cut, is it
        taken for one.  Fields that share a byte get one place, their bits counted from it.  A
        field begins in the first byte of its place, with -a in a word (cdecl.c:966-990)"""
        if self.whole:
            return
        self.whole = True
        roots = [y for b in blocks for y in (*b.stmts, *b.term[1:2], b.ret) if isinstance(y, N)]
        if self.stepped:
            self._values(roots)
        sure = [y for r in roots for y in walk(r) if y.op in ("bf", "bf=")]
        align = self.f.opt.align
        top = 16 if align else 8
        maybe = [(y, *g) for r in roots for y in walk(r) for g in [_wordfield(y, top)] if g]
        # if (n & 511) is a test of n; and ax,511; or ax,ax are a field's, or if ((int)(n & 511)).
        # A field, if nothing takes the word for a number
        held = {id(z) for y, _, _ in maybe for z in walk(y) if z.op == "ld"}
        for y, lv, f in maybe if self.tested else ():
            if y.op == "b" and y.f == "&" and y.at in self.tested and not any(
                    z.op in ("ld", "=", "o=", "pre") and id(z) not in held and
                    z.a[0].off < lv.off + 2 and lv.off < z.a[0].off + z.a[0].sz and
                    same(z.a[0].base, lv.base) and not (z.op == "o=" and z.f in ("&", "|"))
                    for r in roots for z in walk(r)):
                y.op, y.a, y.f = "bf", (lv,), f
                sure.append(y)
        if not sure:
            return

        def at(lv):                          # t[i].b and t[i + 1].b are one field
            return lv.off % max(abs(c) for c, _ in lv.terms) if lv.terms else lv.off

        def key(lv):
            return lv.base if isinstance(lv.base, tuple) else repr(lv.base), \
                tuple(c for c, _ in lv.terms)

        def add(lv, f, y):
            lo = 8 * at(lv) + f[0]
            found.setdefault(key(lv), {}).setdefault((lo, lo + f[1]), []).append(y)

        def fits(lv, f):
            lo = 8 * at(lv) + f[0]
            hi, all_ = lo + f[1], found.get(key(lv), ())
            return any(p >> 3 <= hi - 1 >> 3 and lo >> 3 <= q - 1 >> 3 for p, q in all_) and \
                all((p, q) == (lo, hi) or q <= lo or hi <= p for p, q in all_)
        found, seen = {}, set()
        for y in sure:
            if id(y) not in seen:
                seen.add(id(y))
                add(y.a[0], y.f, y)
        for r in roots:                      # s = t: what is in one is in the other
            for y in walk(r):
                if y.op == "=" and y.a[1].op == "ld" and y.a[1].sz == y.a[0].sz > 1:
                    p, q = y.a[0], y.a[1].a[0]
                    for u, v in ((p, q), (q, p)):
                        for lo, hi in list(found.get(key(u), ())):
                            d = 8 * at(u)
                            if d <= lo and hi <= d + 8 * u.sz:
                                found.setdefault(key(v), {}).setdefault(
                                    (lo - d + 8 * at(v), hi - d + 8 * at(v)), [])
        for b in blocks:
            for p, q in zip(b.stmts, b.stmts[1:] + [None]):
                if p.op == "o=" and p.f == "&" and p.sz == 2 and p.a[1].op == "k":
                    f = _run(~p.a[1].a[0] & 0xFFFF)
                    if f is not None and f[0] < top and sum(f) > 8:
                        k = q is not None and q.op == "o=" and q.f == "|" and q.sz == 2 and \
                            q.a[1].op == "k" and same_place(p.a[0], q.a[0]) and \
                            not q.a[1].a[0] & p.a[1].a[0]
                        maybe.append((p, p.a[0], f + (False,), b, q if k else None))
                elif align and p.op == "o=" and p.f == "|" and p.sz == 2 and p.a[1].op == "k":
                    f = _run(p.a[1].a[0])    # one bit is set by itself (bitfield.c:96-106)
                    if f is not None and f[1] == 1 and f[0] > 7:
                        maybe.append((p, p.a[0], f + (False,), b, p))
        more = True
        while more:
            more = False
            for m in list(maybe):
                y, lv, f = m[:3]
                if y.op not in ("bf", "bf=") and fits(lv, f):
                    more = True
                    maybe.remove(m)
                    if len(m) > 3:
                        v = 0 if m[4] is None else m[4].a[1].a[0] >> f[0]
                        y.a = (lv, K(v, 2, y.at))
                        if m[4] is not None and m[4] is not y:
                            m[3].stmts = [z for z in m[3].stmts if z is not m[4]]
                    else:
                        y.a = (lv,)
                    y.op, y.f = "bf=" if len(m) > 3 else "bf", f
                    add(lv, f, y)
        for fs in found.values():
            groups = []
            for (p, q), ys in sorted(fs.items(), key=lambda x: x[0]):
                lo, hi = p >> 3, (q + 7) >> 3
                if groups and lo < groups[-1][1]:
                    groups[-1][1] = max(groups[-1][1], hi)
                    groups[-1][2] += ys
                else:
                    groups.append([lo, hi, list(ys)])
            for lo, hi, ys in groups:
                hi += align and hi - lo > 1 and hi - lo & 1
                for y in ys if hi - lo > 1 else ():
                    lv = y.a[0]
                    d = at(lv) - lo
                    y.f = (y.f[0] + 8 * d,) + y.f[1:]
                    y.a = (LV(lv.base, lv.terms, lv.off - d, hi - lo, lv.seg, lv.way),) + y.a[1:]

    def _isvar(self, r):
        if r in R8:
            return R8[r][0] in self.regvars or UNITS[R8[r][0]][R8[r][1]] in self.regvars
        return R16.get(r) in self.regvars

    def _lv0(self, st, x, ins, sz):
        if ins.op0_kind == _K.REGISTER:
            r = ins.op0_register
            if r in R8:
                n, h = R8[r]
                return LV(("r", self.regvars.name(n if n in self.regvars else UNITS[n][h])),
                          (), 0, 1)
            return LV(("r", self.regvars.name(R16[r])), (), 0, 2)
        return self.place(st, ins, x, sz)

    def arith(self, op, a, y, sz, at):
        if op == "+" and y.op == "k" and _signed(y.a[0], sz) < 0 and \
                y.a[0] != 1 << 8 * sz - 1 and not (sz > 1 and y.a[0] == 0xFFFF):
            return N("b", (a, N("k", K(-y.a[0], sz).a, sz, "add", y.at)), sz, "-", at)
        if op == "-" and y.op == "k":
            return N("b", (a, N("k", y.a, sz, "sub", y.at)), sz, "-", at)
        if op == "&" and y.op == "k" and y.a[0] & y.a[0] + 1 == 0 and y.a[0]:
            x, s = a, 0                      # mov al,[x]; shr ax,s; and ax,m: a bit-field
            if x.op == "b" and x.f == ">>u" and x.a[1].op == "k":
                x, s = x.a[0], x.a[1].a[0]
            w = y.a[0].bit_length()
            if x.op == "bw" and x.a[0].op == "ld" and s + w <= 8 and not _isreg(x.a[0].a[0]):
                return N("bf", (x.a[0].a[0],), 2, (s, w, False), at)
        if op == "+" and sz == 2:
            v = N("b", (a, y), 2, "+", at)
            b, t, c = self.lin(v)
            if isinstance(b, tuple) and b[0] != "lo":
                return N("lea", (LV(b, t, c, 1),), 2, None, at)
        return N("b", (a, y), sz, op, at)

    def _carry(self, st, b, x, ins, at):
        """adc, sbb: the high half of what the add or sub before began"""
        fl = st.flags
        y = self.read(st, x, 1, 2)
        if fl and fl[0] == "neg" and ins.mnemonic == _M.SBB and \
                ins.op0_kind == ins.op1_kind == _K.REGISTER and \
                ins.op0_register == ins.op1_register and R16.get(ins.op0_register) == fl[1]:
            v = st.word(fl[1])               # neg ax; sbb ax,ax; inc ax: !x
            if v.op == "n" and v.f == "-":
                st.set_word(fl[1], N("sbbn", v.a, 2, None, at))
                st.flags = None
                return
        if fl and fl[0] == "neg" and ins.mnemonic == _M.SBB and y.op == "k" and y.a[0] == 0:
            hi, lo = R16[ins.op0_register], fl[1]
            h, l = st.word(hi), st.word(lo)
            if h.op == "n" and l.op == "n":
                v = N("n", (join(h.a[0], l.a[0], at),), 4, "-", at)
                st.set_word(lo, N("lo", (v,), 2, None, at))
                st.set_word(hi, N("hi", (v,), 2, None, at))
                return
        if not fl or fl[0] != "cy" or fl[1] != ("+" if ins.mnemonic == _M.ADC else "-"):
            raise Fail("a carry from nowhere", at)
        if ins.op0_kind == _K.REGISTER and ins.op0_register not in R16:
            raise Fail(f"{x.text}: TCC carries into a word", at)
        _, op, a, ylo, v, e = fl
        if e is not None and self.before.get(id(y), (0,))[0] is y:
            y = self.before[id(y)][1]        # l -= l + 5: the sum made before l's first half
        y4 = join(y, ylo, at)
        if op == "+" and y4.op == "k" and y4.a[0] >> 31 and not e:
            op, y4 = "-", N("k", K(-y4.a[0], 4).a, 4, "add", y4.at)
        if e is not None:                    # in memory
            lv = self._lv0(st, x, ins, 2)
            if not b.stmts or b.stmts[-1] is not e or not same_place(e.a[0].moved(2, 2), lv):
                raise Fail("adc to another place than its add", at)
            b.stmts.pop()
            e4 = self.effect(st, b, N("o=", (e.a[0].moved(0, 4), y4), 4, op, e.at))
            for box, k in st.values():       # mov ax,[l] between the two halves: if (--l)
                v = box[k]
                if v is not None and v.op == "ld" and v.at > e.at and v.sz == 2 and \
                        same_place(v.a[0], e.a[0]):
                    box[k] = N("lo", (N("ref", (e4,), 4, None, v.at),), 2, None, v.at)
            self.after(st, e4, lv)
            for box, k in st.values():       # the low half as it was, of the whole step now
                box[k] = rebuild(box[k], lambda y: N("old", (e4, y.a[1]), y.sz, None, y.at)
                                 if y.op == "old" and y.a[0] is e else None)
            st.flags = ("t", N("ref", (e4,), 4, None, at), op)
            return
        hi = R16[ins.op0_register]
        lo = next((r for r in ("ax", "bx", "cx", "dx", "si", "di") if r not in self.regvars and
                   st.r.get(r) and st.r[r][0] is v), None)
        if lo is None or hi in self.regvars:
            raise Fail("adc without its low half", at)
        v4 = N("b", (join(st.word(hi), a, at), y4), 4, op, at)
        st.set_word(lo, N("lo", (v4,), 2, None, at))
        st.set_word(hi, N("hi", (v4,), 2, None, at))
        st.flags = None

    def _incdec(self, st, b, x, ins, at):
        step = 1 if ins.mnemonic == _M.INC else -1
        sz = self.opsize(ins)
        if ins.op0_kind == _K.REGISTER and ins.op0_register == _R.SP:
            raise Fail("sp changed away from a call", at)
        if ins.op0_kind == _K.REGISTER and not self._isvar(ins.op0_register):
            a = self.read(st, x, 0, sz)
            if a.op == "sbbn" and step > 0:
                v = N("!", a.a, 2, None, at)
                self.write(st, b, x, 0, v)
                st.flags = ("t", v, "+")
                return
            if a.op == "b" and a.f in "+-" and a.a[1].op == "k" and a.at and not a.a[1].f:
                k = _signed(a.a[1].a[0], sz) * (1 if a.f == "+" else -1)
                if k * step > 0 and abs(k) == 1 and sz == 2:       # emitinsn.c:228
                    v = N("b", (a.a[0], K(abs(k) + 1, sz, at)), sz, a.f, at)
                    self.write(st, b, x, 0, v)
                    st.flags = ("t", v, "+")
                    return
            k = K(1, sz, at)
            if step < 0 and sz == 2 and a.op == "b" and a.f == "+" and a.a[1].op == "k" and \
                    2 < a.a[1].a[0] < 0x8000:                # add ax,3; dec ax: x + 3 - 1
                k = N("k", k.a, sz, "then", at)
            v = N("b", (a, k), sz, "+" if step > 0 else "-", at)
            self.write(st, b, x, 0, v)
            st.flags = ("t", v, "+")
            return
        lv = self._lv0(st, x, ins, sz)
        s = b.stmts[-1] if b.stmts else None
        if s is not None and s.op == "=" and self.wide:      # a = x << n++: steps come last
            y = next((y for y in walk(s.a[1]) if y.op == "ld" and y.at in self.wide and
                      same_place(y.a[0], lv)), None)
            if y is not None:
                e = N("pre", (lv,), sz, step, at)
                self.wide.discard(y.at)
                s.a = (s.a[0], rebuild(s.a[1], lambda z: N("old", (e, y), y.sz, None, y.at)
                                       if z is y else None))
                self.after(st, e, lv)
                st.flags = None
                return
        if b.stmts and b.stmts[-1].op == "pre" and b.stmts[-1].f * step > 0 and \
                same(b.stmts[-1].a[0], lv) and _isreg(lv) and \
                b.stmts[-1].at == self.prev:
            p = b.stmts.pop()                # inc si; inc si: a step of 2
            e = N("pre", (lv,), sz, p.f + step, p.at)
            b.stmts.append(e)
            for box, k in st.values():
                box[k] = rebuild(box[k], lambda y: N("old", (e, y.a[1]), y.sz, None, y.at)
                                 if y.op == "old" and y.a[0] is p else None)
        else:
            e = self.effect(st, b, N("pre", (lv,), sz, step, at))
            self.after(st, e, lv)
        st.flags = ("t", N("ref", (e,), sz, None, at), "+")

    def _shift(self, st, b, x, ins, at):
        op = _SHIFT[ins.mnemonic]
        sz = self.opsize(ins)
        n = K(ins.immediate(1), 1, at) if ins.op1_kind == _K.IMMEDIATE8 else K(1, 1, at) \
            if ins.op1_kind != _K.REGISTER else self.rbyte(st, "cx", 0)
        if n.op == "t" and n.a[0].op in ("ld", "z", "s"):
            n, p = n.a[0], b.stmts[-1] if b.stmts else None
            if n.op == "ld" and n.a[0].base not in (("r", "cx"), ("r", "dx")) and \
                    p is not None and p.at < n.at and p.op in ("=", "o=", "pre") and \
                    same_place(p.a[0], n.a[0]):
                n = N("ref", (p,), 2, None, n.at)            # mov cx,[n]: x << (n -= m)
        elif n.op == "b" and n.f == "-" and n.a[1].op == "k" and n.a[1].f != "add" and (
                n.a[0].op in ("t", "ld")):
            y = n.a[0]                       # mov cl,dl; dec cl: x << n - 1
            y = y.a[0] if y.op == "t" else N("ld", (y.a[0].moved(0, 2),), 2, None, y.at)
            n = N("b", (y, K(n.a[1].a[0], 2, at)), 2, "-", at)
        one = ins.op1_kind != _K.REGISTER    # over three, TCC shifts by CL (codepass.c:301)
        if not one and n.op == "k":
            n = N("k", n.a, 1, "cl", n.at)
        if not one and n.op == "ld" and st.r.get("cx") and st.r["cx"][0] is not None and \
                st.r["cx"][0].op == "ld":
            self.wide.add(n.at)              # mov cx,[n], not mov cl: x << n++
        if ins.op0_kind == _K.REGISTER and not self._isvar(ins.op0_register):
            a = self.read(st, x, 0, sz)
            if one and a.op == "b" and a.f == op and a.a[1].op == "k" and \
                    a.a[1].f != "cl" and a.a[1].a[0] < 3:
                v = N("b", (a.a[0], K(a.a[1].a[0] + n.a[0], 1, at)), sz, op, at)
            else:
                v = N("b", (a, n), sz, op, at)
            y = v.a[0]
            if op == ">>s" and n.op == "k" and y.op == "b" and y.f == "<<" and \
                    y.a[0].op == "bw" and y.a[0].a[0].op == "ld" and y.a[1].op == "k":
                up, down = y.a[1].a[0], v.a[1].a[0]          # mov al,[x]; shl ax,n; sar ax,m
                if 8 <= up <= down < 16:
                    v = N("bf", (y.a[0].a[0].a[0],), 2, (down - up, 16 - down, True), at)
            self.write(st, b, x, 0, v)
            st.flags = ("t", v, op)
            return
        lv = self._lv0(st, x, ins, sz)
        p = b.stmts[-1] if b.stmts else None
        if one and p is not None and p.op == "o=" and p.f == op and same(p.a[0], lv) \
                and p.a[1].op == "k" and p.at == self.prev and p.a[1].f != "cl" and \
                p.a[1].a[0] < 3:
            b.stmts[-1] = N("o=", (lv, K(p.a[1].a[0] + n.a[0], 1, at)), sz, op, at)
            e = b.stmts[-1]
        else:
            e = self.effect(st, b, N("o=", (lv, n), sz, op, at))
            self.after(st, e, lv)
        st.flags = ("t", N("ref", (e,), sz, None, at), op)

    def _rotate(self, st, b, x, ins, at):
        """shl dx,1; rcl ax,1: a long moved by one bit, or twice that long"""
        fl, k = st.flags, self.f.index[x.start]
        q = self.f.ins[k - 1].ins if k else None
        left = ins.mnemonic == _M.RCL
        if x.raw[0] != 0xD1 or ins.op0_kind != _K.REGISTER or not fl or fl[0] != "t" or \
                len(fl) < 3 or fl[2] not in (("<<",) if left else (">>u", ">>s")) or \
                fl[1].op != "b" or fl[1].a[1].op != "k" or q.op0_kind != _K.REGISTER or \
                self._isvar(ins.op0_register) or self._isvar(q.op0_register):
            raise Fail(f"no meaning for {x.text}", at)
        one, old = R16[q.op0_register], fl[1].a[0]
        if fl[1].a[1].a[0] > 1:              # (long)(i << 1) * 2
            old = N("b", (old, K(fl[1].a[1].a[0] - 1, 1, at)), 2, fl[2], fl[1].at)
        two = self.read(st, x, 0, 2)
        v = N("b", (join(two, old, at) if left else join(old, two, at), K(1, 1, at)), 4,
              fl[2], at)
        st.set_word(one, N("lo" if left else "hi", (v,), 2, None, at))
        st.set_word(R16[ins.op0_register], N("hi" if left else "lo", (v,), 2, None, at))
        st.flags = None

    def _cmp(self, st, b, x, ins, at):
        sz = self.opsize(ins)
        a, y = self.read(st, x, 0, sz), self.read(st, x, 1, sz)
        st.flags = ("c", a, y, sz)

    def _test(self, st, b, x, ins, at):
        sz = self.opsize(ins)
        a, y = self.read(st, x, 0, sz), self.read(st, x, 1, sz)
        if same(a, y):
            st.flags = ("t", a, "&")
        else:
            if ins.op1_kind == _K.REGISTER and ins.op0_kind == _K.REGISTER:
                a, y = y, a                  # test dx,ax: AX holds the left one
            st.flags = ("t", N("b", (a, y), sz, "&", at), "&")

    def _neg(self, st, b, x, ins, at):
        op = "-" if ins.mnemonic == _M.NEG else "~"
        sz = self.opsize(ins)
        if ins.op0_kind == _K.REGISTER and not self._isvar(ins.op0_register):
            v = N("n", (self.read(st, x, 0, sz),), sz, op, at)
            self.write(st, b, x, 0, v)
            st.flags = ("neg", R16.get(ins.op0_register)) if op == "-" else None
            return
        lv = self._lv0(st, x, ins, sz)
        e = self.store(st, b, lv, N("n", (N("ld", (lv,), sz, None, at),), sz, op, at), at)
        st.flags = ("t", N("ref", (e,), sz, None, at), op)

    def _mul(self, st, b, x, ins, at):
        sign = "s" if ins.mnemonic == _M.IMUL else "u"
        if ins.op_count == 3:
            v = N("b", (self.read(st, x, 1, 2), K(ins.immediate(2), 2, at)), 2, "*", at)
            self.write(st, b, x, 0, v)
            return
        sz = self.opsize(ins)
        y = self.read(st, x, ins.op_count - 1, sz)
        if sz == 1:
            self.bytemul.add(at)
            st.set_word("ax", N("b", (N("z" if sign == "u" else "s", (st.byte("ax", 0),), 2),
                                      N("z" if sign == "u" else "s", (y,), 2)), 2, "*", at))
            return
        a = st.word("ax")
        if a.op == "k" and y.op != "k":
            a, y = y, a
        v = N("b", (a, y), 2, "*", at)
        v = N("b", (a, y), 2, "*u" if sign == "u" else "*", at)
        st.set_word("ax", v)
        st.set_word("dx", N("x", ("high half of a product",), 2))

    def _div(self, st, b, x, ins, at):
        sign = "s" if ins.mnemonic == _M.IDIV else "u"
        y = self.read(st, x, 0, self.opsize(ins))
        if y.sz == 1:
            raise Fail("a byte division", at)
        a = st.word("ax")
        h = st.word("dx")
        if not (h.op == "sgn" if sign == "s" else h.op == "k" and h.a[0] == 0):
            raise Fail("a division of a long by an int", at)
        st.set_word("ax", N("b", (a, y), 2, "/" + sign, at))
        st.set_word("dx", N("b", (a, y), 2, "%" + sign, at))

    def _cbw(self, st, b, x, ins, at):
        st.set_word("ax", N("s", (st.byte("ax", 0),), 2, None, at))

    def _upper(self, x):
        """can the word x be the high half of a long?  The first parameter cannot"""
        return x.op == "ld" and x.sz == 2 and not _isreg(x.a[0]) and (
            x.a[0].off != (6 if self.f.far else 4) or bool(x.a[0].terms)
            if x.a[0].base == ("f",) else x.a[0].off >= 2 or isinstance(x.a[0].base, N))

    @staticmethod
    def _moved16(x, sign, at):
        """l >> 16, x its high half: the words only move, and DX is filled (cgexpr.c:371-377)"""
        return N("b", (N("ld", (x.a[0].moved(-2, 4),), 4, None, x.at), K(16, 1, at)), 4,
                 ">>" + sign, at)

    def _half_only(self, st, b, sign, at):
        """mov ax,[l+2]; cwd (or xor dx,dx), and nobody looks at DX, or only to mask it: of a
        word made long nothing would be left of the filling.  It is l >> 16"""
        a = st.word("ax")
        if not self._upper(a) or a.at != self.prev:
            return False
        for x in b.code[next(k for k, y in enumerate(b.code) if y.start == at) + 1:]:
            r, w = self.reads(x)
            if x.ins.mnemonic == _M.AND and x.ins.op0_register == _R.DX and \
                    x.ins.op1_kind != _K.REGISTER and x.ins.op1_kind != _K.MEMORY:
                break
            if "dl" in r or "dh" in r:
                return False
            if "dl" in w and "dh" in w:
                break
        else:
            if any(u in self.live.get(s, ()) for s in self.rawsucc.get(b.id, ())
                   for u in UNITS["dx"]):
                return False
        v = self._moved16(a, sign, at)
        st.set_word("ax", N("lo", (v,), 2, None, at))
        st.set_word("dx", N("hi", (v,), 2, None, at))
        return True

    def _cwd(self, st, b, x, ins, at):
        a = st.word("ax")
        if self._half_only(st, b, "s", at):
            return
        if self._unused(b, at, "dx"):
            j = join(a, st.r["dx"][0], at) if st.r.get("dx") and st.r["dx"][0] is not None else None
            if j is not None and j.op in ("b", "n") and "dx" not in self.regvars:
                v = N("b", (j, K(16, 1, at)), 4, ">>s", at)          # ~m >> 16: the words move
                st.set_word("ax", N("lo", (v,), 2, None, at))
                st.set_word("dx", N("hi", (v,), 2, None, at))
                return
            self.cwds.add(a.at)              # (long)i << 16
        st.set_word("dx", N("sgn", (a,), 2, None, at))

    def whole4(self, hi, lo):
        """DX:AX, what a function returns: (long)i << 16 if i was made long for it"""
        if lo.op == "k" and not lo.a[0] and hi.at in self.cwds:
            return N("b", (N("s", (hi,), 4, None, hi.at), K(16, 1, lo.at)), 4, "<<", lo.at)
        return join(hi, lo)

    def _unused(self, b, at, reg):
        """does nothing read the register before it is set again?"""
        lo, hi = UNITS[reg]
        k = next((k for k, y in enumerate(b.code) if y.start == at), None)
        if k is None:                        # a tail copied here: its code is of another block
            return False
        for x in b.code[k + 1:]:
            r, w = self._uses(x)
            if lo in r or hi in r:
                return False
            if lo in w and hi in w:
                return True
        return not any(u in self.live.get(s, ()) for s in self.rawsucc.get(b.id, ())
                       for u in (lo, hi))

    def _xchg(self, st, b, x, ins, at):
        p, q = self.read(st, x, 0), self.read(st, x, 1)
        self.write(st, b, x, 0, q)
        self.write(st, b, x, 1, p)

    def _nop(self, st, b, x, ins, at):
        pass

    def _int(self, st, b, x, ins, at):
        n = 3 if ins.mnemonic == _M.INT3 else ins.immediate(0)
        if ins.mnemonic == _M.INT and n == 3:
            return self._raw(st, b, x, ins, at)
        self.effect(st, b, N("mach", (), 0, ("int", n, x.text), at))
        for r in ("ax", "bx", "cx", "dx"):
            if r not in self.regvars:
                st.r[r] = [pseudo(r)] + [pseudo(u) for u in UNITS[r]]
        for r in ("si", "di"):
            if r not in self.regvars:
                st.r.pop(r, None)
        if not is_pseudo(st.es):             # TCC goes on with the ES it had
            st.es, st.kept = pseudo("es"), st.es
        st.flags = ("int",)

    def _irq(self, st, b, x, ins, at):
        self.effect(st, b, N("mach", (), 0, ("cli" if ins.mnemonic == _M.CLI else "sti", 0,
                                             x.text), at))

    def _port(self, st, b, x, ins, at):
        """in al,dx: inportb(dx); out dx,al: outportb(dx, al).  The others only by __emit__"""
        out = ins.mnemonic == _M.OUT
        if self._israw(x):
            return self._raw(st, b, x, ins, at)
        args = (self.reg(st, "dx"),) + ((self.rbyte(st, "ax", 0),) if out else ())
        e = self.effect(st, b, N("port", args, 1, "outportb" if out else "inportb", at))
        if not out:
            st.set_byte("ax", 0, N("rv", (e,), 1, None, at), at)

    def _pushf(self, st, b, x, ins, at):
        k = self.f.index[at] + 1
        y = self.f.ins[k] if k < len(self.f.ins) else None
        if y is None or y.ins.mnemonic != _M.POP or R16.get(y.ins.op0_register) not in SCRATCH:
            return self._raw(st, b, x, ins, at)
        v = pseudo("flags")                  # pushf; pop ax: _FLAGS
        v.at = at
        st.stack.append(Pushed(v, "s", at))

    def _raw(self, st, b, x, ins, at, looks=()):
        """an instruction that no C gives: __emit__ of its bytes"""
        if any(kind in ("fix", "br") for _, _, kind, _ in x.parts):
            raise Fail(f"no C for {x.text}", at)
        self.effect(st, b, N("mach", tuple(looks), 0, (
            "emit", bytes(x.raw), x.text if ins.mnemonic != _M.LOOP else "loop $"), at))
        wr = self.reads(x)[1]
        for r in ("ax", "bx", "cx", "dx", "si", "di"):
            us = UNITS[r]
            if r in self.regvars or not set(us) & wr:
                continue
            if set(us) <= wr:
                st.r[r] = [pseudo(r)] + ([pseudo(u) for u in us] if len(us) == 2 else
                                         [None, None])
            else:
                st.set_byte(r, us.index(next(u for u in us if u in wr)),
                            pseudo(next(u for u in us if u in wr)), at)
        if ins.mnemonic not in (_M.PUSH, _M.POP, _M.LDS, _M.IN, _M.OUT, _M.PUSHF, _M.LAHF):
            st.flags = ("int",)

    # -- calls

    def _call(self, st, b, x, ins, at):
        f = self.f
        name = f.callee(x)
        if name and "@" in str(name):
            return self._helper(st, b, x, name, at)
        if ins.op0_kind == _K.MEMORY:
            lv = self.place(st, ins, x, 4 if self._farcall(ins) else 2)
            target = N("ld", (lv,), lv.sz, None, at)
        elif name is None:
            if ins.op0_kind != _K.REGISTER:
                raise Fail("a call to an unknown place", at)
            target = self.read(st, x, 0, 2)
        else:
            target = name
        if st.fs:
            raise Fail("a call with a number on the 8087's stack", at)
        near = x.raw[0] == 0xE8
        if near and not self.near_code:
            if st.stack and st.stack[-1].v.op == "seg" and st.stack[-1].v.f == "cs":
                st.stack.pop()               # push cs; call near: a far function of this file
            else:
                near = "near"                # a near function, wherever it is
        words, self.skip = self._cleanup(x)
        pascal = f.is_pascal(name) if name is not None else f.pascal and words == 0
        loose = 0
        if pascal and words:                 # f(int, ...): pushed the C way, and the caller
            loose = words                    # takes off only what stands for the dots
            words = max(words, self._pascal_words(st, name, x))
            pascal = False
            if words == loose and name is not None and not f.opt.under:
                f.capitals.add(name)         # nothing before the dots: no pascal function, but
                                             # a cdecl one whose own name is in capitals
                loose = 0
        if words == 0 and st.stack:
            if pascal:
                words = self._pascal_words(st, name, x)
            elif self._at_end(x):
                words = len(st.stack)
        if words > len(st.stack):
            gone = words - len(st.stack)     # f(a, g(1, 2)): g took f's too
            t = next(((t, n) for t, n in reversed(self.taken) if n >= gone), None)
            if t is not None and t[0] not in self.took:
                raise Fewer(t[0], t[1] - gone)
            raise Fail("a call that takes more than was pushed", at)
        args = tuple(st.stack[len(st.stack) - words:]) if words else ()
        if words:
            del st.stack[len(st.stack) - words:]
        args = self._whole(args, at)
        call = N("call", tuple(p.v for p in args), 2,
                 Call(target, pascal, self._hows(args), near, loose), at)
        if isinstance(target, N):
            call.a = (target,) + call.a
        self.effect(st, b, call)
        st.r = {r: v for r, v in st.r.items() if r not in SCRATCH}
        st.es, st.flags = None, None
        st.fcall = call
        r4 = N("rv", (call,), 4, None, at)
        st.r["ax"] = [N("lo", (r4,), 2, None, at), N("rv", (call,), 1, None, at), None]
        st.r["ax"][0] = N("rv", (call,), 2, None, at)
        st.r["dx"] = [N("hi", (r4,), 2, None, at), None, None]

    @staticmethod
    def _whole(args, at):
        """the pushed words with each number of the 8087 as one"""
        out, k = [], 0
        while k < len(args):
            p = args[k]
            if p.v.op == "room":
                raise Fail("room on the stack for nothing", at)
            if p.v.op == "fw":
                v, n = p.v.a[0], p.v.f[1]
                if p.v.f[0] or [q.v.f for q in args[k:k + n] if q.v.op == "fw"] != [
                        (j, n) for j in range(n)]:
                    raise Fail("half a number among a call's arguments", at)
                p, k = Pushed(N("arg", (v,), F(2 * n), None, p.at) if isfp(v.sz) else v,
                              "f", p.at), k + n - 1
            out.append(p)
            k += 1
        return tuple(out)

    @staticmethod
    def _hows(args):
        """how each word was pushed; in capitals the second of two registers that were both
        loaded before the first push: the halves of one value"""
        out = [p.how for p in args]
        for k in range(1, len(args)):
            p, q = args[k - 1], args[k]
            regs = ("ax", "dx", "bx", "cx")
            if p.how in regs and q.how in regs and p.how != q.how and p.v.at and q.v.at and \
                    max(y.at for y in walk(q.v)) < p.at and out[k - 1].islower():
                out[k] = q.how.upper()
        return out

    @staticmethod
    def _farcall(ins):
        return iced_x86.MemorySizeExt.size(ins.memory_size) == 4

    def _cleanup(self, x):
        """(words the caller takes off after the call x, the instructions that do it)"""
        k = self.f.index[x.start] + 1
        if k < len(self.f.ins) and self.f.ins[k].raw == b"\xdd\xd8":
            k += 1                           # fstp st(0): a result nobody wants
        if k < len(self.f.ins) and self.f.ins[k].raw[0] in (0xEB, 0xE9) and \
                self.f.ins[k].start < self.end:
            t = next(v for _, _, kind, v in self.f.ins[k].parts if kind == "br")
            if t < self.end:                 # shared with another call's
                k = self.f.index[t]
        code = [y for y in self.f.ins[k:k + 2] if y.start < self.end]
        if not code:
            return 0, set()
        y = code[0]
        if y.raw[:2] in (b"\x83\xc4", b"\x81\xc4") and y.raw[-1] < 0x80:
            return int.from_bytes(y.raw[2:], "little") // 2, {y.start}
        both = len(code) > 1 and code[1].raw == y.raw and code[1].start not in self.targets
        if y.raw == b"\x44" and both:
            return 1, {c.start for c in code}
        if y.raw == b"\x59":                 # without -G: one pop cx a word, up to two
            return 1 + both, {c.start for c in code[:1 + both]}
        return 0, set()

    def _at_end(self, x):
        """is the call the function's last, its arguments left for mov sp,bp?"""
        if not self.f.restores_sp:
            return False
        code = self.f.ins
        k = self.f.index[x.start] + 1
        while k < len(code) and code[k].start < self.end:
            y = code[k]
            if y.raw[0] in (0xEB, 0xE9):
                t = next(v for _, _, kind, v in y.parts if kind == "br")
                if t == self.end:
                    return True
                k = self.f.index[t]
                continue
            return False
        return True

    def _pascal_words(self, st, name, x):
        """how many of the words pushed a call that cleans its own stack takes"""
        n = self.cfg.get("words", {}).get(name)
        if n is None:
            n = self.f.words_of(name)
        if n is None and not self.cfg.get("greedy"):
            n = self.f.ob.words.get(name)
        n = self.took.get(name, n)
        if n is not None and n <= len(st.stack):
            self.taken.append((name, n))
            return n
        self.guessed = True
        n = 0                                # f(a, c ? g(b) : d): a is not g's
        while n < len(st.stack) and not self.cfg.get("greedy") and \
                self.sure(st.stack[-1 - n].at, x.start):
            n += 1
        n = n or len(st.stack)
        self.taken.append((name, n))
        return n

    def sure(self, a, z):
        """does every way from the instruction at a pass by the one at z?"""
        a, z = (max((b for b in self.raw if b <= p), default=None) for p in (a, z))
        if a is None or z is None:
            return True
        seen, todo = {z}, [a]
        while todo:
            q = todo.pop()
            if q == EXIT:
                return False
            if q not in seen:
                seen.add(q)
                todo += self.rawsucc.get(q, ())
        return True

    def _helper(self, st, b, x, name, at):
        kind = name.split("@")[0].lstrip("_").split("_")[-1]
        far = x.raw[0] == 0x9A
        if x.raw[0] == 0xE8 and not far and st.stack and st.stack[-1].v.op == "seg" and \
                st.stack[-1].v.f == "cs":
            st.stack.pop()

        def pair(hi, lo, v):
            st.set_word(lo, N("lo", (v,), 2, None, at))
            st.set_word(hi, N("hi", (v,), 2, None, at))
        if kind == "LXMUL":
            v = N("b", (join(st.word("cx"), st.word("bx"), at),
                        join(st.word("dx"), st.word("ax"), at)), 4, "*", at)
            pair("dx", "ax", v)
        elif kind in ("LXLSH", "LXRSH", "LXURSH"):
            n = self.rbyte(st, "cx", 0)
            if n.op == "t":
                n = n.a[0]
            k = self.f.index[at]
            if k and self.f.ins[k - 1].ins.op0_register not in (_R.CL, _R.CX):
                self.counted.add(at)         # mov cl,3 before the long: l >>= 3, not l = l >> 3
            v = N("b", (join(st.word("dx"), st.word("ax"), at), n), 4,
                  {"LXLSH": "<<", "LXRSH": ">>s", "LXURSH": ">>u"}[kind], at)
            pair("dx", "ax", v)
        elif kind in ("LDIV", "LMOD", "LUDIV", "LUMOD"):
            if len(st.stack) < 4:
                raise Fail("a long division without its arguments", at)
            q = [p.v for p in st.stack[-4:]]
            del st.stack[-4:]
            v = N("b", (join(q[2], q[3], at), join(q[0], q[1], at)), 4,
                  {"LDIV": "/s", "LMOD": "%s", "LUDIV": "/u", "LUMOD": "%u"}[kind], at)
            pair("dx", "ax", v)
        elif kind == "SCOPY":
            if len(st.stack) < 4 or st.word("cx").op != "k":
                raise Fail("a struct copy without its arguments", at)
            q, st_at = [p.v for p in st.stack[-4:]], st.stack[-4].at
            del st.stack[-4:]
            n = st.word("cx").a[0]
            dst = self._struct(join(q[0], q[1], at), n, at)
            src = self._struct(join(q[2], q[3], at), n, at)
            if q[0].op == "seg" and q[1].op == "lea" and st_at < q[1].at:
                self.arrays.add(at)
            self.effect(st, b, N("=", (dst, N("ld", (src,), n, None, at)), n, "copy", at))
        elif kind == "SPUSH":                # f(s), s a struct of more than four bytes
            if st.word("cx").op != "k":
                raise Fail("a struct pushed without its size", at)
            n = st.word("cx").a[0]
            v = N("ld", (self._struct(join(st.word("dx"), st.word("ax"), at), n, at),), n, None, at)
            k = (n + 1) // 2
            st.stack += [Pushed(N("fw", (v,), 2, (j, k), at), "f", at) for j in range(k)]
        elif kind == "FTOL":
            v = self.fpop(st, at)
            st.r["ax"] = [N("f2i", (v,), 2, None, at), N("f2i", (v,), 1, None, at), None]
            st.r["dx"] = [N("hi", (N("f2i", (v,), 4, None, at),), 2, None, at), None, None]
        else:
            raise Fail(f"no meaning for the helper {name}", at)
        keep = {r: v for r, v in st.r.items() if r in self.regvars or r in ("ax", "dx")}
        if kind in ("SCOPY", "SPUSH"):
            keep = {r: v for r, v in keep.items() if r in self.regvars}
        st.r, st.es, st.flags = keep, None, None

    def _struct(self, p, n, at):
        return self._far(p, (), 0, n)

    # -- the 8087

    def fpop(self, st, at):
        """the number on top of the 8087's stack; when there is none, what the last call left"""
        self.fill(st, 1)
        if not st.fs:
            raise Fail("the 8087's stack is empty", at)
        return st.fs.pop()

    def fmem(self, st, x, ins, at):
        """the number a memory operand is"""
        n = iced_x86.MemorySizeExt.size(ins.memory_size)
        t = self._slot(ins)
        if t is not None:
            return self.work(st, t, at)
        lv = self.place(st, ins, x, F(n))
        if isinstance(lv.base, tuple) and lv.base[0] == "g" and not lv.terms and \
                lv.base[1].startswith("@") and lv.seg is None and \
                self.f.ob.constant(lv.base[1][1:], lv.off, n):
            raw = bytes(self.f.ob.obj.segments[lv.base[1][1:]][lv.off:lv.off + n])
            return N("fk", (raw,), F(n), None, at)
        return N("ld", (lv,), F(n), None, at)

    def _fld(self, st, b, x, ins, at):
        m = ins.mnemonic
        if m in (_M.FLD1, _M.FLDZ):
            v = N("fk", (int(m == _M.FLD1),), F(8), None, at)
        elif ins.op0_kind != _K.MEMORY:
            raise Fail(f"no meaning for {x.text}", at)
        else:
            v = self.fmem(st, x, ins, at)
        st.fs.append(v)

    def _fild(self, st, b, x, ins, at):
        t, n = self._slot(ins), iced_x86.MemorySizeExt.size(ins.memory_size)
        if t is None:
            raise Fail(f"no meaning for {x.text}", at)
        v, f = self.work(st, t, at), None
        if n > 2:
            v = join(self.work(st, t + 2, at), v, at)
            if v.op in ("j", "x"):
                raise Fail("a long made of two halves for the 8087", at)
        if n == 8:
            if any(self.work(st, t + k, at).op != "k" or st.tmp[t + k].a[0] for k in (4, 6)):
                raise Fail("eight bytes of an integer", at)
            f = "u"
        st.fs.append(N("i2f", (v,), F(8), f, at))

    def _fst(self, st, b, x, ins, at):
        v = self.fpop(st, at)
        if ins.op0_kind != _K.MEMORY:        # fstp st(0)
            if x.raw != b"\xdd\xd8":
                raise Fail(f"no meaning for {x.text}", at)
            if v.op == "rv":
                v.a[0].f.fp = True           # it returns a number, which is not used
            return
        n = iced_x86.MemorySizeExt.size(ins.memory_size)
        if ins.mnemonic == _M.FST:
            st.fs.append(v)
        t = self._slot(ins)
        if t is not None:
            st.tmp[t] = v if n == 10 else N("cast", (v,), F(n), None, at)
        elif ins.memory_base == _R.BP and ins.memory_index == _R.NONE and \
                _signed(ins.memory_displacement & 0xFFFF) < -self.f.locals:
            k = n // 2                       # below the frame: an argument
            if len(st.stack) < k or any(p.v.op != "room" for p in st.stack[-k:]):
                raise Fail("a number put on the stack without room for it", at)
            st.stack[-k:] = [Pushed(N("fw", (v,), 2, (j, k), at), "f", at) for j in range(k)]
        else:
            self.store(st, b, self.place(st, ins, x, F(n)), v, at)

    def _farith(self, st, b, x, ins, at):
        """fadd m: the top and m; faddp: the top and the one below it, which was there before"""
        name = _M_NAME[ins.mnemonic]
        op = {"add": "+", "sub": "-", "mul": "*", "div": "/"}[name[1:4]]
        if x.raw[-2:-1] == b"\xde" and ins.memory_base == _R.NONE and x.raw[-1] >= 0xC0:
            q = self.fpop(st, at)            # the top
            p = self.fpop(st, at)
            if x.raw[-1] & 7 != 1:
                raise Fail(f"no meaning for {x.text}", at)
            if name.startswith(("fsubr", "fdivr")) or op in "+*" and q.at < p.at:
                p, q = q, p                  # (the second: it waited in the frame)
        elif any(ins.op_kind(k) == _K.MEMORY for k in range(ins.op_count)):
            p = self.fpop(st, at)
            q = self.fmem(st, x, ins, at)
            if name in ("fsubr", "fdivr"):
                p, q = q, p
        else:
            raise Fail(f"no meaning for {x.text}", at)
        sz = F(max(8, *(y.sz for y in (p, q) if y.op != "fk")) if any(
            y.op != "fk" for y in (p, q)) else 8)
        st.fs.append(N("b", (p, q), sz, op, at))

    def _fchs(self, st, b, x, ins, at):
        v = self.fpop(st, at)
        st.fs.append(N("n", (v,), F(max(8, v.sz)), "-", at))

    def _fcomp(self, st, b, x, ins, at):
        """a: the one loaded first"""
        if ins.mnemonic == _M.FCOMPP:
            q = self.fpop(st, at)
            p = self.fpop(st, at)
            st.sw = N("sw", (p, q), 2, True, at)         # the 8087 compared q with p
        else:
            p = self.fpop(st, at)
            st.sw = N("sw", (p, self.fmem(st, x, ins, at)), 2, False, at)

    def _fstsw(self, st, b, x, ins, at):
        v = st.sw
        if v is None:
            raise Fail("a status of the 8087 without a comparison", at)
        if ins.op0_kind == _K.REGISTER:
            st.set_word("ax", v)
        else:
            st.tmp[self._slot(ins)] = v

    def _sahf(self, st, b, x, ins, at):
        if at not in self.sahf:
            return self._raw(st, b, x, ins, at)
        v = st.word("ax")
        if v.op != "sw":
            raise Fail("flags from nowhere", at)
        st.flags = ("f",) + v.a + (v.f,)

    # -- the ends of blocks

    def cond(self, st, ins, x, at):
        """the condition of a conditional jump, true when it jumps"""
        rel, sign = _JCC[ins.mnemonic] if x.cc is None else _JCC[_CC[x.cc & 0xF]]
        fl = st.flags
        if fl is None and not self.machine:
            v = st.word("ax")
            if self.f.opt.jumps and self._upper(v) and v.at == self.prev and rel in ("==", "!="):
                fl = ("t", self._moved16(v, "u", v.at), "|")
            else:
                raise Fail("a jump on flags nothing set", at)
        if fl is None or fl[0] == "int":     # what an interrupt says by the flags
            m = _FLAG.get((rel, sign))
            if m is None:
                raise Fail("a jump on several flags at once", at)
            v = pseudo("flags")
            return N("c", (N("b", (v, K(m[0])), 2, "&", at), K(0)), 2, (m[1], ""), at)
        if rel in ("o", "no", "p", "np"):
            raise Fail("a jump on the overflow or parity flag", at)
        return self._flags(fl, rel, sign, at)

    @staticmethod
    def _flags(fl, rel, sign, at):
        """what the flags fl say, by this relation"""
        if fl[0] == "f":
            _, a, y, turned = fl
            if rel not in NEG or sign == "s":
                raise Fail("a jump on another flag than the 8087's", at)
            return N("c", (a, y), F(8), (TURN.get(rel, rel) if turned else rel, "f"), at)
        if fl[0] == "c":
            _, a, y, sz = fl
            return N("c", (a, y), sz, (rel, sign), at)
        if fl[0] in ("t", "cy"):
            v = fl[1] if fl[0] == "t" else fl[4]
            if rel in ("s", "ns"):
                rel, sign = {"s": "<", "ns": ">="}[rel], "s"
            return N("c", (v, K(0, v.sz if v.sz < 4 else 4, 0)), v.sz, (rel, sign), at)
        raise Fail("a jump on the flags of " + fl[0], at)

    def go(self, st, b, code):
        """execute code in b; -> the last instruction if it is a jump, else None"""
        self.skip = set()
        self.prev = None
        for x in code:
            if x.start in self.skip or x.start in self.cleaned:
                continue
            m = x.ins.mnemonic
            if x.cc is not None or m in _JCC or m in (_M.JMP, _M.LOOP) and x.parts:
                return x
            self.step(st, b, x)
            self.prev = x.start
            if x.start in self.idles and self.cfg.get("idle"):
                if x is code[-1] or x is code[-2] and code[-1].ins.mnemonic == _M.JMP:
                    b.idle = self.idles[x.start]     # where the paths meet, it may be a ?:
                else:
                    self.drop(st, b, self.idles[x.start])
        return None

    def finish(self, st, b, last, fall):
        """b's term from its last instruction"""
        b.out = st
        b.done = True
        self._dead_load(st, b, last, fall)
        if last is None:
            x = b.code[-1] if b.code else None
            if x is not None and x.start in self.dead and x.start == self.prev and st.flags and \
                    st.flags[0] in ("c", "t", "cy", "f"):
                c = self._flags(st.flags, "!=", "", x.start)
                self.pull(b, c)
                b.term = ("c", self.embed(b, c), fall, fall)
                return
            b.term = ("j", fall)
            return
        t = next((v for _, _, kind, v in last.parts if kind == "br"), None)
        t = EXIT if t == self.end else t
        m = last.ins.mnemonic
        if last.start in self.tables:
            self._table(st, b, last)
        elif m == _M.JMP and last.cc is None:
            if t is None:
                raise Fail("a jump to a computed place", last.start)
            b.term = ("j", t)
        elif m == _M.LOOP:
            raise Fail("a loop instruction: only inline assembly gives one that is not a switch's",
                       last.start)
        else:
            c = self.cond(st, last.ins, last, last.start)
            self.pull(b, c)
            c = self.unembed(b, self.embed(b, c))
            b.term = ("c", c, self.entry(last.start, t), fall)

    def entry(self, at, t):
        """jne T from before a loop whose test is at T, which starts with jmp T: with -O a jump to
        a jump goes straight there (jumpopt.c:147), so this one was to the loop's start, the
        end of an if before it or the || of one around it -> where the jmp is, else t"""
        j = self.entries.get(t)
        return j if j is not None and at < j else t

    def _entries(self):
        """{a loop's test: the jmp to it that the loop starts with}, of those that a test before
        the loop jumps to (entry)"""
        def to(x):
            return next((v for _, _, kind, v in x.parts if kind == "br"), None)
        tests = [x for x in self.body if x.cc is not None or x.ins.mnemonic in _JCC]
        back = {to(x): x.start for x in tests if to(x) is not None and to(x) <= x.start}
        out = {}
        for x in self.body if self.f.opt.jumps else ():
            v = to(x)
            if x.raw[0] in (0xEB, 0xE9) and v is not None and \
                    x.start < v <= back.get(x.end, -1) and \
                    any(to(y) == v and y.start < x.start for y in tests):
                out[v] = x.start
        return out

    def _dead_load(self, st, b, last, fall):
        """x++; mov al,[x] and nobody looks at AL: the effect was written where a value goes"""
        x = self.f.ins[self.f.index[self.prev]] if self.prev in self.f.index else None
        if x is None or not b.stmts or x.ins.mnemonic != _M.MOV or \
                x.ins.op0_kind != _K.REGISTER or x.ins.op0_register not in (_R.AL, _R.AX):
            return
        e = b.stmts[-1]
        if e.op not in ("=", "o=", "pre") or e.at >= x.start:
            return
        t = [fall] if last is None else \
            [v for _, _, kind, v in last.parts if kind == "br"] + [fall] * (last.cc is not None)
        for s in t:
            if "al" in self.live.get(EXIT if s == self.end else s, ()):
                return
        v = st.byte("ax", 0) if e.sz == 1 else st.word("ax")
        if v.op == "ref" and v.a[0] is e or v.op == "ld" and same_place(v.a[0], e.a[0]):
            self.valued.add(e.at)

    def unembed(self, b, c):
        """while (x = v, y < x + (x >> 5)): what a comma leaves is a value, 0 or 1 loaded as a
        word (cgexpr.c:425-429, :546-552), and what it did first is no part of the comparison if
        that reads x elsewhere too: not in v, as (x = x) != 7 does, whose x is in the register"""
        v = c.a[0] if c.op == "c" else c
        if v.op != "?" or v.sz != 2 or c.a[1].op != "k" or c.a[1].a[0] or not all(
                y.op == "k" and y.a[0] in (0, 1) for y in v.a[1:]):
            return c
        ys = list(walk(v.a[0]))
        z = next((y for y in ys if y.op == "="), None)
        own = {id(y) for y in walk(z)} if z is not None else ()
        if z is None or not any(y.op == "ld" and id(y) not in own and same_place(y.a[0], z.a[0])
                                for y in ys):
            return c
        b.stmts.append(z)
        return rebuild(c, lambda y: N("ld", (z.a[0],), z.sz, None, y.at) if y is z else None)

    def embed(self, b, c):
        """if ((x = f()) != 0): the test uses the value where it was made, so the assignment is
        part of the condition"""
        while b.stmts:
            e = b.stmts[-1]
            if not any(y.op == "ref" and y.a[0] is e for y in walk(c)) or too_early(e, c):
                break
            used = [0]

            def fn(y):
                if y.op == "ref" and y.a[0] is e:
                    used[0] += 1
                    if used[0] == 1:
                        z = N(e.op, e.a, e.sz, e.f, e.at)
                        return N("ref", (z,), 4, "in", y.at) if y.sz > e.sz else z
                    return N("ld", (e.a[0],), e.sz, None, y.at)
                return None
            c = rebuild(c, fn)
            b.stmts.pop()
        return c

    def _val(self, b, v):
        self.pull(b, v)
        return v

    def _table(self, st, b, x):
        """jmp cs:[bx+table]: the switch whose range test is the block before"""
        b.term = ("s", None, self.tables[x.start], None)

    # -- the graph

    def run(self):
        for _ in range(16):
            self.cut()
            dead = self.idle_tests()
            if dead - self.dead:
                self.dead |= dead
                self.leaders |= {x.end for x in self.body if x.start in dead}
                continue
            try:
                again = self.attempt()
            except Again as e:
                self.raws |= e.args[0]
                continue
            except Fewer as e:
                self.took[e.args[0]] = e.args[1]
                continue
            if again is None and self._weigh():
                continue
            if again is None:
                n = self._number_out() if self.cfg.get("ret") is None and \
                    not isfp(self.f.returns) else 0
                if not n:
                    break
                self.f.returns, self.f.returns_in = F(n), set()
                continue
            self.leaders |= again
        else:
            raise Fail("tails that never settle")
        into = {}
        for p in self.blocks:
            for t in dict.fromkeys(p.succ()):
                into.setdefault(t, []).append(p)
        for b in self.blocks:                # a call whose value the next block uses
            pred = into.get(b.id, ())
            if len(pred) == 1 and pred[0].term == ("j", b.id) and pred[0].stmts and b.stmts and \
                    any(y.op == "rv" and y.a[0] is pred[0].stmts[-1] for y in walk(b.stmts[0])):
                pred[0].stmts.pop()
        self.tidy()
        for b in self.blocks if self.machine else ():
            self._pointers(b.stmts)
        self.f.lifter = self
        g = Graph()
        g.blocks, g.func, g.lifter = self.blocks, self.f, self
        g.guessed = self.guessed
        return g

    def _number_out(self):
        """the size of the number the function leaves on the 8087's stack for its caller, or 0.
        float and double are returned alike; a call right before the end leaves its own, if it is
        known to return one"""
        out = 0
        for b in self.blocks:
            if EXIT in b.succ() and b.out is not None:
                if b.out.fs:
                    out = max(out, 8, b.out.fs[-1].sz)
                elif b.out.fcall is not None and b.out.fcall.f.target in self.f.ob.results() | \
                        MATH and not b.out.fcall.f.fp:
                    out = max(out, 8)
        return out

    @staticmethod
    def _pointers(lst):
        """_DS = the word after the one that goes to _DX beside it: the halves of a far pointer"""
        for s, t in list(zip(lst, lst[1:])) + list(zip(lst[1:], lst)):
            if s.op == t.op == "=" and s.a[0].base in (("p", "ds"), ("p", "es")) and \
                    t.a[0].base in _PSEUDO and t.sz == 2 and t.a[0].base[1] not in SEG.values() \
                    and s.a[1].op == t.a[1].op == "ld":
                j = join(s.a[1], t.a[1], t.at)
                if j.op == "ld":
                    s.a = (s.a[0], N("hi", (j,), 2, None, s.at))
                    t.a = (t.a[0], N("lo", (j,), 2, None, t.at))

    def tidy(self):
        """one block for a ?: and what follows it; and no block that nothing reaches any more,
        its code copied to where the jumps to it were"""
        for d in list(self.blocks):
            while d in self.blocks and d.joined is not None and d.term == ("j", d.joined):
                b = next((q for q in self.blocks if q.id == d.joined), None)
                if b is None or b is d or \
                        any(b.id in q.succ() for q in self.blocks if q is not d):
                    break
                d.stmts, d.code = d.stmts + b.stmts, d.code + b.code
                d.term, d.out, d.ret, d.joined = b.term, b.out, b.ret, b.joined
                self.blocks.remove(b)
        for b in self.blocks:
            b.stmts = [self.lost(e) for e in b.stmts]
            if b.term[0] == "c":
                b.term = ("c", self.lost(b.term[1])) + b.term[2:]
            if b.stmts and b.term[0] == "c":
                b.stmts, c = self._steps(b, False)
                b.term = b.term[:1] + (c,) + b.term[2:]

    def lost(self, e):
        """(i += n) - t[i], where t[i] was reached first: e has what i was before the step, which
        has no form in C but for i++, and what it is after.  The step goes to the second.  i++
        steps right after it has read i"""
        if not isinstance(e, N):
            return e
        for y in list(walk(e)):
            z = y.a[0] if y.op == "old" else None
            if z is None or z.op not in ("o=", "pre") or z.sz != 2 or \
                    (z.op == "pre" or z.a[1].op == "k") and (
                        y.a[1].at <= 0 or self.f.next_to(y.a[1].at, z.at)) or \
                    any(w is z for x in walk(e) if x.op != "old" for w in x.a):
                continue
            w = min((w for w in walk(e) if w.op == "ld" and w.at > z.at and
                     same_place(w.a[0], z.a[0])), key=lambda w: w.at, default=None)
            if w is not None:
                e = rebuild(e, lambda x, w=w, z=z: N(z.op, z.a, w.sz, z.f, z.at) if x is w
                            else x.a[1] if x.op == "old" and x.a[0] is z else None)
        return e

    def preds(self, bid):
        WORK[0].spend(len(self.blocks))
        return [b for b in self.blocks if b.done and bid in b.succ()]

    def idle(self, b):
        """a jump nothing reaches, all that is left of the end of an arm that TCC found written
        twice (crossjmp.c:219-255): no path comes from it"""
        return b is not self.blocks[0] and not b.stmts and len(b.code) == 1 and \
            b.code[0].ins.mnemonic == _M.JMP and \
            not any(b.id in s for s in self.rawsucc.values())

    def attempt(self):
        self.guessed, self.taken, self.sums = False, [], []
        self.targets = {v for x in self.f.body for _, _, kind, v in x.parts if kind == "br"}
        self.cleaned, self.halved, self.fielded, self.whole = set(), set(), set(), False
        self.stepped = set()                 # stores to a field that are s.b++, its value used
        self.idles, self.dropped = self.idle_values(), set()
        self.idled = self.idled or bool(self.idles)
        self.tested = set()
        for x in self.f.body:
            if x.ins.mnemonic == _M.CALL and "@" not in str(self.f.callee(x)):
                self.cleaned |= self._cleanup(x)[1]
        self.order = {b.id: k for k, b in enumerate(self.blocks)}
        self.gone = {}
        self.copied = 0                      # bytes of code
        todo = list(self.blocks)
        while todo:
            b = todo.pop(0)
            if b not in self.blocks:
                continue
            self.at = b.id
            late = [k for k, q in enumerate(todo) if b.id in self.rawsucc.get(q.id, ()) and
                    q in self.blocks and not self.reaches(b.id, q.id)] \
                if self.fneed.get(b.id) else ()
            if late:                         # case 2: jumps back to the fstp of case 1
                todo.insert(late[-1] + 1, b)
                continue
            self.reduce(b.id)
            every = self.preds(b.id)
            pred = [p for p in every if not self.idle(p)] or every
            st, rest = self.meet(b, pred)
            if rest is not None:             # b's code went into its predecessors
                self.blocks = [p for p in self.blocks if p in pred or p not in every]
                if rest:
                    todo.insert(0, rest)
                continue
            if st is None:
                st = State()
                if self.machine and b is self.blocks[0]:     # what the caller left in them
                    for r in ("ax", "bx", "cx", "dx"):
                        if r not in self.regvars:
                            st.r[r] = [pseudo(r)] + [pseudo(u) for u in UNITS[r]]
                    st.es = pseudo("es")
            if pred and any(b.id in self.rawsucc.get(q.id, ()) and self.reaches(b.id, q.id)
                            for q in todo) and not self.carried(b.id):
                st.r, st.tmp, st.fcall = {}, {}, None        # a loop's head: nothing is known
                st.es = st.flags = None
            last = self.go(st, b, b.code)
            if b.scanned:
                b.out, b.done = st, True
                self.at = b.id
                v = self.embed(b, self._val(b, self._scanned(st, b)))
                b.term = ("s", v, [(k, EXIT if t == self.end else t) for k, t in b.scanned[1]],
                          EXIT if b.scanned[2] == self.end else b.scanned[2])
                continue
            self.finish(st, b, last, b.fall)
            if b.term[0] == "s":             # through a table: the range test is the default
                p = next((q for q in self.preds(b.id)), None)
                if p is None or p.term[0] != "c" or b.stmts or p.term[3] != b.id:
                    raise Fail("a switch table without its range test", b.id)
                v = p.term[1].a[0]
                low = 0
                if v.op == "b" and v.f in ("+", "-") and v.a[1].op == "k":
                    low = _signed(v.a[1].a[0] * (1 if v.f == "-" else -1) & 0xFFFF)
                    v = v.a[0]
                cs = [(k + low, EXIT if t == self.end else t) for k, t in b.term[2]]
                cs = [c for n, c in enumerate(cs) if n in (0, len(cs) - 1) or
                      c[1] != p.term[2]]     # a value without a case, between the others
                p.term = ("s", v, cs, p.term[2])
                p.out = b.out
                self.blocks.remove(b)
                continue
            pred = self.preds(b.id)
            if len(pred) == 1 and pred[0].joined == b.id and pred[0].term == ("j", b.id) and \
                    not any(b.id in self.rawsucc.get(q.id, ()) for q in todo):
                self._goes_on(pred[0], b)
                again = self.backwards(pred[0])
                if again:
                    return again
                continue
            if len(pred) == 1 and pred[0].term == ("j", b.id) and not b.stmts and \
                    len(b.code) == 1 and b.code[0].ins.mnemonic == _M.JMP and \
                    b.term[0] == "j" and b.term[1] != EXIT and \
                    not any(b.id in self.rawsucc.get(q.id, ()) for q in todo) and not (
                        not self.f.opt.jumps and not pred[0].out.stack and (
                            len(pred[0].code) == 1 and not pred[0].stmts or
                            not self.carried(b.id) & {"al", "ah"})):     # nothing on the way:
                                                                         # a statement's jump
                pred[0].term, pred[0].out = b.term, b.out    # c ? (d ? x : y) : z
                self.gone[b.id] = b.term[1]
                self.blocks.remove(b)
                again = self.backwards(pred[0])
                if again:
                    return again
                continue
            again = self.backwards(b)
            if again:
                return again
        for b in self.blocks:
            if b.term[0] == "s" and b.term[1] is None:   # copied apart from it
                raise Fail("a switch table without its range test", b.code[-1].start if b.code
                           else self.f.start)
        for b in self.blocks:                # what goes back to a loop's test
            if b.idle and b.out is not None:
                self.drop(b.out, b, b.idle)
                b.idle = None
        self.reduce(None)
        return None

    def _goes_on(self, d, b):
        """d is a ?: whose arms met at b.  What follows is a block of its own and the same
        expression (cgexpr.c:350-357), which may be an arm or a test of another: one block, now,
        so a call before the ?: whose value waited for what follows is part of that"""
        for e in b.stmts + ([b.term[1]] if b.term[0] == "c" else []):
            self.pull(d, e)
        d.stmts, d.code = d.stmts + b.stmts, d.code + b.code
        d.term, d.out, d.ret, d.joined = b.term, b.out, b.ret, None
        self.blocks.remove(b)

    def _scanned(self, st, b):
        """the value a search looks for: in a register, or kept in the frame meanwhile"""
        r = b.scanned[0]
        if isinstance(r, str):
            return self.reg(st, r)
        e = b.stmts[-1] if b.stmts else None
        if e is None or e.op != "=" or not same_place(e.a[0], LV(("f",), (), r)):
            raise Fail("a search for an unknown value", b.id)
        b.stmts.pop()
        return e.a[1]

    def carried(self, t):
        """the registers of t's code that hold a value on the way in and are no variables"""
        return self._carried(self.live[t], t)

    def _carried(self, live, t):
        return {u for u in live if u not in ("si", "di") and
                not any(u == r or u in UNITS.get(r, ()) for r in self.regvars.at(t))}

    def backwards(self, b):
        """a jump back into the middle of what another path pushed is no loop: a tail merged
        into an earlier copy (without -G).  Copy it: b goes on with the code there"""
        if b.term[0] != "j" or self.idle(b):
            return None
        t, been = b.term[1], set()
        while t in self.raw and t not in been and b.term[0] == "j" and \
                self.order.get(t, 1e9) <= self.order.get(b.id, -1):
            live = self.carried(t)
            if not b.out.stack and not live:
                break
            if not live and self.reaches(t, b.id):
                break                        # no statement leaves a value to the next round
            been.add(t)
            code = self.raw[t]
            st = b.out
            self.skip, self.prev = set(), None
            for k, x in enumerate(code):
                if x.start in self.skip or x.start in self.cleaned:
                    continue
                m = x.ins.mnemonic
                if x.cc is not None or m in _JCC or m in (_M.JMP, _M.LOOP) and x.parts:
                    self.finish(st, b, x, self.rawnext[t])
                    break
                self.step(st, b, x)
                self.prev = x.start
                if not st.stack and k + 1 < len(code) and code[k + 1].start not in self.skip:
                    lv = {u for u in self.live_at(t, k + 1) if u not in ("si", "di")}
                    if not lv:
                        at = code[k + 1].start
                        if at not in self.raw:
                            return {at}
                        while at in self.gone:
                            at = self.gone[at]
                        b.term = ("j", at)
                        break
            else:
                at = self.rawnext[t]
                while at in self.gone:
                    at = self.gone[at]
                b.term = ("j", at)
            t = b.term[1] if b.term[0] == "j" else None
        return None

    def reaches(self, a, z):
        seen, todo = set(), [a]
        while todo:
            q = todo.pop()
            if q == z:
                return True
            if q in seen or q == EXIT:
                continue
            WORK[0].spend()
            seen.add(q)
            todo += self.rawsucc.get(q, ())
        return False

    # -- where paths meet

    def _agree(self, states, live):
        """do the states say the same of what is still used?"""
        s0 = states[0]
        for s in states[1:]:
            if len(s.stack) != len(s0.stack) or \
                    not all(same(p.v, q.v) for p, q in zip(s.stack, s0.stack)) or \
                    len(s.fs) != len(s0.fs) or not all(map(same, s.fs, s0.fs)):
                return False
        for u in sorted(live):               # in order: it ends at the first that differs, and what
            if u in self.regvars or u in ("si", "di"):   # it looked at until then is work (Work)
                continue
            if u == "cf":                    # adc shared by two adds
                if any(s.flags is not s0.flags for s in states):
                    return False
                continue
            if u[0] == "t" and u[1:].lstrip("-").isdigit():
                vals = [s.tmp.get(int(u[1:])) for s in states]
                if not all(_eq(vals[0], v) for v in vals[1:]):
                    return False
                continue
            vals = [self._unit(s, u) for s in states]
            if not all(_eq(vals[0], v) for v in vals[1:]):
                return False
        return True

    def _unit(self, s, u):
        if u == "es":
            return s.es
        reg = next(r for r, us in UNITS.items() if u in us)
        if reg in self.regvars:
            return None
        v = s.r.get(reg)
        if v is None:
            return None
        if v[0] is not None:
            return v[0]
        return v[1 + UNITS[reg].index(u)]

    def meet(self, b, pred):
        """(state at b's start, None), or (None, what is left of b, False if nothing) when its
        code was copied into the paths that come to it"""
        if not pred:
            return None, None
        if len(pred) == 1 and pred[0].succ().count(b.id) == 1:
            if pred[0].idle:
                self.drop(pred[0].out, pred[0], pred[0].idle)
                pred[0].idle = None
            late = [q for q, to in self.rawsucc.items() if b.id in to and q != pred[0].id and
                    self.order.get(q, -1) > self.order.get(b.id, 1e9)]
            if late and self.carried(b.id) and not any(self.reaches(b.id, q) for q in late) and \
                    self._half_store(b, pred):   # a later path ends here: backwards() copies it
                return self.absorb(b, pred)
            return pred[0].out.copy(), None
        live = self.live[b.id]
        while True:
            pred = self.preds(b.id)
            if any(p.idle for p in pred):    # c ? x : f(); and nobody uses it
                if self.ternary(b, pred, live | {"al", "ah"}):
                    continue
                for p in pred:
                    if p.idle and p.term == ("j", b.id):
                        self.drop(p.out, p, p.idle)
                    p.idle = None
            sts = [p.out for p in pred]
            for s in sts:
                self.fill(s, self.fneed.get(b.id, 0))
            alike = self._agree(sts, live)
            if (not alike or self._arms_alike(pred, live)) and self.ternary(b, pred, live):
                continue
            if alike:
                if self._half_store(b, pred):
                    break
                if self._unjoined(b, pred, live):
                    return self.absorb(b, self.preds(b.id), True)
                cut = self._seam(b, pred)
                if cut is not None:
                    return self.absorb(b, self.preds(b.id), cut)
                s = sts[0].copy()
                self._forget(s, live)
                return s, None
            self._rejoin(b, pred, live)
            break
        return self.absorb(b, self.preds(b.id))

    def _rejoin(self, b, pred, live):
        """a block copied into a path that ends in a test makes two paths of one.  Where they meet
        again at b and say the same of what is still used, they come together before b's code is
        copied, as they did before: one copy of b for the path that they were.  With a copy for
        each, every if on the way would double them"""
        groups = []
        for p in pred:
            g = next((g for g in groups if p.made is not None and p.made is g[0].made and
                      self._agree([g[0].out, p.out], live)), None)
            if g is None:
                groups.append([p])
            else:
                g.append(p)
        for g in groups if len(groups) > 1 else ():
            if len(g) == 1:
                continue
            q = Block((b.id, "of", g[0].id))
            q.out, q.term, q.done, q.made = g[0].out.copy(), ("j", b.id), True, g[0].made
            self._forget(q.out, live)
            for p in g:
                p.term = _goes(p.term, b.id, q.id)
            self.blocks.insert(self.blocks.index(b), q)

    def _half_store(self, b, pred):
        """does b begin by storing the second half of what each path stored the first half of?"""
        x = b.code[0]
        if x.ins.mnemonic != _M.MOV or x.ins.op0_kind != _K.MEMORY or \
                x.ins.op1_kind != _K.REGISTER or self.opsize(x.ins) != 2 or b.id in self.halved:
            return False
        for p in pred:
            if p.term != ("j", b.id) or not p.stmts or p.stmts[-1].op != "=" or \
                    p.stmts[-1].a[0].sz != 2 or _isreg(p.stmts[-1].a[0]):
                return False
            self.at = x.start
            if not same_place(p.stmts[-1].a[0].moved(2, 2),
                              self.place(p.out.copy(), x.ins, x, 2)):
                return False
        self.halved.add(b.id)
        return True

    def _forget(self, s, live):
        for r in list(s.r):
            if r not in self.regvars and not any(u in live for u in UNITS[r]):
                del s.r[r]
        if "es" not in live:
            s.es = None
        s.flags = s.fcall = None
        s.tmp = {t: v for t, v in s.tmp.items() if f"t{t}" in live}

    def ternary(self, b, pred, live):
        """c ? x : y : two paths from one test that did nothing but leave a value"""
        for d in pred_of(self.blocks, pred) if "cf" not in live else ():
            if d.term is None or d.term[0] != "c":
                continue
            arms = []
            for t in d.succ():
                p = next((q for q in pred if q.id == t), None)
                if p is None or p.term != ("j", b.id) or self.count(p.id) != 1:
                    break
                arms.append(p)
            if len(arms) != 2 or arms[0] is arms[1]:
                continue
            x, y = arms                      # f(a, c ? x : y) pushes a once: R-176
            if self.f.opt.jumps and min(arms, key=self.blocks.index).joined == b.id:
                continue                     # c ? (d ? 1 : 2) : 3: the inner arms meet before the
                                             # jump past the 3.  These are ifs with one tail
            if self.f.opt.jumps and b.id != EXIT and all(
                    p.code and p.code[-1].ins.mnemonic == _M.JMP and b.id in self.rawsucc.get(
                        p.id, ()) for p in arms):
                continue                     # the last arm of a ?: falls into what follows, and a
                                             # tail merged later leaves its jump there for both
            if len(x.out.stack) != len(y.out.stack) or \
                    not all(p.at == q.at and same(p.v, q.v)
                            for p, q in zip(x.out.stack, y.out.stack)):
                continue
            fx, fy = x.out.fs, y.out.fs
            if len(fx) != len(fy) or not all(map(same, fx[:-1], fy[:-1])) or any(
                    u[0] == "t" and not _eq(x.out.tmp.get(int(u[1:])), y.out.tmp.get(int(u[1:])))
                    for u in live if u[1:].lstrip("-").isdigit()):
                continue
            st = x.out.copy()
            st.flags = st.fcall = None
            vals = []

            def pick(u, v):
                n = N("?", (negate(d.term[1]), v, u), u.sz, None, d.term[1].at)
                vals.append(n)
                return n
            regs = [r for r in UNITS if r != "es" and r not in self.regvars and
                    r not in ("si", "di") and any(u in live for u in UNITS[r])]
            diff = []
            bad = False
            for r in regs:
                u, v = x.out.r.get(r), y.out.r.get(r)
                if u is None or v is None:
                    if u is not v:
                        bad = True
                    continue
                if not (_eq(u[0], v[0]) and _eq(u[1], v[1])) or u[0] is None and v[0] is None \
                        and not _eq(u[1], v[1]) or \
                        not self.f.opt.jumps and self._again(x, y, r):
                    diff.append(r)           # c ? x : x: without -O no two ends become one
            if "bx" in diff and self.f.opt.jumps:
                continue                     # what ?: leaves is in AX, or DX:AX, the first that
            #                                  is free (regalloc.c:444-471): BX is the pointer of
            #                                  two statements that end alike (crossjmp.c:99-151)
            es = "es" in live and not _eq(x.out.es, y.out.es)
            other = [r for r in regs if r not in diff and not (r == "dx" and "ax" in diff)]
            if bad or diff and any(self._again(x, y, r) for r in other):
                continue
            if fx and not same(fx[-1], fy[-1]):
                st.fs[-1] = pick(fx[-1], fy[-1])
            pairs = [("dx", "ax")] if "ax" in diff and "dx" in regs and (
                "dx" in diff or self._again(x, y, "dx")) else []
            if es and "bx" in diff:
                pairs = [("es", "bx")]
            elif es:
                continue
            if pairs == [("dx", "ax")] and all(
                    related(join(p.out.word("ax"), p.out.word("dx"))) for p in (x, y)):
                continue
            for h, lo in pairs:
                hx = x.out.es if h == "es" else x.out.word(h)
                hy = y.out.es if h == "es" else y.out.word(h)
                v = pick(join(hx, x.out.word(lo)), join(hy, y.out.word(lo)))
                st.set_word(lo, N("lo", (v,), 2, None, v.at))
                if h == "es":
                    st.es = N("hi", (v,), 2, None, v.at)
                else:
                    st.set_word(h, N("hi", (v,), 2, None, v.at))
                diff = [r for r in diff if r not in (h, lo)]
            for r in diff:
                byte = not any(u in live for u in UNITS[r][1:]) or \
                    x.out.r[r][0] is None or y.out.r[r][0] is None or \
                    x.out.r[r][0].op == "bw" or y.out.r[r][0].op == "bw"
                if byte:
                    v = pick(x.out.byte(r, 0), y.out.byte(r, 0))
                    st.r[r] = [None, v, None]
                else:
                    u, v = x.out.word(r), y.out.word(r)
                    st.set_word(r, pick(u, v))
            if not vals:
                continue
            # what the arms did must be part of the values they left
            ok = True
            for arm, k in ((x, 2), (y, 1)):
                tmp = Block("tmp")
                tmp.stmts = list(arm.stmts)
                new = []
                if b.id != EXIT:
                    for v in vals:
                        v.a = tuple(self._stepped(arm, y) if j == k else y
                                    for j, y in enumerate(v.a))
                for v in vals:
                    self.pull(tmp, v.a[k])
                    w = self.embed(tmp, v.a[k])
                    if tmp.stmts and len(vals) == 1 and not self.f.opt.jumps and \
                            w.sz <= 2:       # c ? (a = 2, b) : d: no tail is merged without -O
                        w = N(",", tuple(tmp.stmts) + (w,), w.sz, None, w.at)
                        tmp.stmts = []
                    new.append(w)
                if tmp.stmts:
                    ok = False
                    break
                for v, w in zip(vals, new):
                    a = list(v.a)
                    a[k] = w
                    v.a = tuple(a)
            if not ok:
                continue
            d.out = st
            d.term = ("j", b.id)
            d.joined = b.id
            if x.idle or y.idle:
                d.idle = "ax"                # it may be the arm of another ?:
            for arm in (x, y):
                self.blocks.remove(arm)
            self.reduce(b.id)
            return True
        return False

    def _stepped(self, arm, v):
        """inc si; mov ax,si where an arm of c ? x : y ends: the value of ++i.  An if with
        i++; x = i; in it would store SI itself.  Of i = n only if it is the whole arm: in
        (i = n) * 5 the register that n came in is used.  Where the value has the step
        already, as what i was before it, t[i * 2 + --i], it is not taken twice"""
        e, y = arm.stmts[-1] if arm.stmts else None, v
        if e is None or e.op not in ("=", "o=", "pre") or e.sz != 2:
            return v
        if any(z.op in ("old", "ref") and z.a[0] is e for z in walk(v)):
            return v
        while y.op in ("t", "s", "z"):
            y = y.a[0]
        return rebuild(v, lambda z: N("ref", (e,), 2, None, z.at) if z.op == "ld" and
                       z.sz == 2 and (e.op != "=" or z is y) and
                       same_place(z.a[0], e.a[0]) and self.f.after(e, z.at) else None)

    def _arms_alike(self, pred, live):
        """c ? x : x: without -O TCC does not make one of two ends that are the same
        (cgdriver.c:33-36), so two paths that each work out what comes next are the arms of a ?:"""
        return len(pred) == 2 and not self.f.opt.jumps and any(
            self._again(*pred, r) for r in UNITS if set(UNITS[r]) & live)

    def _unjoined(self, b, pred, live):
        """do the paths that meet at b each end by making for themselves what b's first
        statement goes on with, and all alike?  With -O the ends of the blocks that go on at
        one place are compared from the last operation back and what is the same is kept
        once (crossjmp.c:109-151, :219-268), the arms of a ?: among them.  So ends that are
        alike and still apart are not the same operations: they use two entries of TCC's
        table that have one place (crossjmp.c:50-51, :82-84; frame.c:96-100), and the
        statement that b goes on with was written in each path, on its own variable"""
        if not self.f.opt.jumps or len(pred) < 2:
            return False
        regs = [r for r in UNITS if r != "es" and r not in self.regvars and
                r not in ("si", "di") and set(UNITS[r]) & live]
        for p in pred:
            if p.term != ("j", b.id) or not p.code:
                return False
            lo, hi = p.code[0].start, p.code[-1].start
            ats = [w.at for r in regs for w in p.out.r.get(r) or () if w is not None]
            ats += [q.at for q in p.out.stack]
            if not any(lo <= at <= hi for at in ats):
                return False
        return True

    def _seam(self, b, pred):
        """where the block ended that the paths to b were joined before, when b's code has a
        load that tells it (seams): the last place up to that load where a statement can
        begin, nothing in a register and nothing pushed.  Up to there b's statements were
        written in each of the paths"""
        if self.seam is None:
            self.seam = seams(self.f)
        code = b.code
        own = {x.start: k for k, x in enumerate(code)}
        ks = [own[at] for at, first in self.seam.items()
              if at in own and first in own and own[first] < own[at]]
        if not ks or len(pred) < 2 or any(
                self.order.get(p.id, 1e9) >= self.order.get(b.id, -1) for p in pred):
            return None
        k = min(ks)
        while k > 0:
            if not self._carried(self._live_code(b, k), code[k].start) and \
                    not any(x.ins.mnemonic in (_M.PUSH, _M.POP) for x in code[:k]):
                return code[k].start
            k -= 1
        return None

    def kept(self, at):
        """is the instruction at `at`, that loads a place stepped just before, the value of the
        step and not the variable read again?  An expression that is a statement, or a for's
        first one, has its steps taken out and done beside it (stmtc.c:507, :871;
        constfld.c:91-132), and then the variable is read as any other is.  A for's third
        expression keeps its own (stmtc.c:565), and ++p is one operation that leaves p in a
        register.  The two are the same bytes but not the same operation (crossjmp.c:76-80):
        at the end of a block, an end that reads p itself is left apart from it"""
        return any(z.start == at and after_step(self.f, z) is not None
                   for x, y in apart(self.f) for z in (x, y))

    @staticmethod
    def _again(x, y, r):
        """do both arms work the same thing out in r?  A ?: leaves one value, and nothing else
        that its arms did (cgexpr.c:322-356): they are two statements that end alike, and TCC
        kept one of the ends.  Or r is DX, and in c ? 5L : 7L the high halves are alike"""
        u, v = (next((w for w in p.out.r.get(r) or () if w is not None), None) for p in (x, y))
        return u is not None and v is not None and \
            all(p.code and p.code[0].start <= w.at <= p.code[-1].start
                for p, w in ((x, u), (y, v)))

    def count(self, bid):
        """edges into a block"""
        return sum(b.succ().count(bid) for b in self.blocks if b.term)

    def absorb(self, b, pred, whole=0):
        """copy b's code into each path that comes to it, as far as the paths differ; whole:
        True, as far as the statement goes that the paths began (_unjoined), which is where
        nothing is left in a register or on the stack; or the place to go as far as (_seam)"""
        sinks = []
        pos = self.blocks.index(b)
        for p in pred:
            if p.term[0] == "j":
                sinks.append(p)
                continue
            for side in range(2, 4) if p.term[0] == "c" else ():
                if p.term[side] == b.id:
                    q = Block((b.id, p.id, side))
                    q.out, q.term, q.done, q.made = p.out.copy(), ("j", b.id), True, p.made
                    t = list(p.term)
                    t[side] = q.id
                    p.term = tuple(t)
                    if p is self.blocks[pos - 1]:
                        self.blocks.insert(pos, q)
                    else:
                        self.blocks.insert(self.blocks.index(b), q)
                    pos = self.blocks.index(b)
                    sinks.append(q)
            if p.term[0] == "s":
                q = Block((b.id, p.id, 0))
                q.out, q.term, q.done, q.made = p.out.copy(), ("j", b.id), True, p.made
                p.term = ("s", p.term[1], [(v, q.id if t == b.id else t) for v, t in p.term[2]],
                          q.id if p.term[3] == b.id else p.term[3])
                self.blocks.insert(self.blocks.index(b), q)
                pos = self.blocks.index(b)
                sinks.append(q)
        for s in sinks:
            s.made = s.made or object()
        code = b.code
        self.copied += len(sinks) * sum(len(x.raw) for x in code)
        if self.copied > COPIES:
            raise Fail("ends that many paths share, with other things in the registers: more code "
                       "than a function has", b.id if isinstance(b.id, int) else code[0].start)
        last = None
        skips = [set() for _ in sinks]
        for k, x in enumerate(code):
            m = x.ins.mnemonic
            if x.cc is not None or m in _JCC or m in (_M.JMP, _M.LOOP):
                last = x
                break
            for n, s in enumerate(sinks):
                self.skip, self.prev = skips[n], None
                if x.start not in self.skip and x.start not in self.cleaned:
                    self.step(s.out, s, x)
                skips[n] = self.skip
            if k + 1 < len(code) and self._agree(
                    [s.out for s in sinks], self._live_code(b, k + 1)) and \
                    code[k + 1].start not in skips[0] and not (
                        code[k + 1].start < whole if whole is not True else
                        any(s.out.stack for s in sinks) or
                        self._carried(self._live_code(b, k + 1), code[k + 1].start)):
                rest = Block(code[k + 1].start, code[k + 1:])
                rest.fall = b.fall
                self.live[rest.id] = self._live_code(b, k + 1)
                self.raw[rest.id] = code[k + 1:]
                self.rawnext[rest.id] = b.fall
                self.rawsucc[rest.id] = self.rawsucc[b.id]
                self.fneed[rest.id] = self.needs(code[k + 1:], self.rawsucc[b.id])
                self.order[rest.id] = self.order.get(b.id, 0)
                for s in sinks:
                    s.term = ("j", rest.id)
                self.blocks[self.blocks.index(b)] = rest
                return None, rest
        for s in sinks:
            self.finish(s.out, s, last, b.fall)
        self.blocks.remove(b)
        return None, False

    def _live_code(self, b, k):
        out = set().union(*(self.live[s] for s in self.rawsucc[b.id]))
        for x in reversed(b.code[k:]):
            r, w = self._uses(x)
            out = r | (out - w)
        return out

    # -- conditions of several tests

    def reduce(self, stop):
        """join tests into && and ||, long compares into one, chains of tests of one register
        into a switch; blocks up to stop"""
        change = True
        while change:
            change = False
            WORK[0].spend(len(self.blocks))
            two = []                         # what can be joined: a block and the test after it
            for k, (b, n) in enumerate(zip(self.blocks, self.blocks[1:])):
                if b.id == stop or n.id == stop:
                    break
                if b.term is not None and n.term is not None and n.term[0] == "c" and (
                        b.term[0] in "cs" or b.term[0] == "j" and b.term[1] in n.term[2:]):
                    two.append((k, b, n))
            if not two:
                return
            cnt = {}
            for b in self.blocks:
                # what is not read yet counts too: the end of a loop that goes back to its test
                for s in b.succ() if b.term else self.rawsucc.get(b.id, ()):
                    cnt[s] = cnt.get(s, 0) + 1
            for k, b, n in two:
                if self._never(b, n, cnt):
                    change = True
                    break
                if b.term[0] == "c" and n.id in b.term[2:] and cnt.get(n.id) == 1 and \
                        self._long(b, n, k, cnt):
                    change = True
                    break
            for k, b, n in two if not change else ():
                if b.term[0] not in "cs":
                    continue
                if n.id != stop and self._chain(b, n, cnt):
                    change = True
                    break
                if b.term[0] == "s":
                    continue
                if n.id != stop and self._tree(b, n, cnt, stop):
                    change = True
                    break
                if n.id not in b.term[2:] or cnt.get(n.id) != 1:
                    continue
                if self._both(b, n):
                    change = True
                    break

    def _never(self, b, n, cnt):
        """jmp T, and after it a test that nothing reaches, one of whose ways is T: 5 || x or
        0 && x.  The constant decides when compiling, and the other test is written all the
        same (flowblk.c:212-216, 257-260); -O takes it out (jumpopt.c:152-158)"""
        if b.term is None or n.term is None or b.term[0] != "j" or n.term[0] != "c" or \
                n.stmts or cnt.get(n.id) or not b.code or \
                not (cnt.get(b.id) or b is self.blocks[0]) or \
                b.code[-1].raw[0] not in (0xEB, 0xE9) or n.term[2] == n.term[3] or \
                b.term[1] not in n.term[2:]:
            return False
        c, t, f = n.term[1:]
        at = b.code[-1].start
        yes = b.term[1] == t
        k = N("c", (K(int(yes), 2, at), K(0, 2, at)), 2, ("!=", ""), at)
        b.term = ("c", _logic("||" if yes else "&&", k, c), t, f)
        b.out = n.out
        self.blocks.remove(n)
        return True

    def _long(self, b, n, k, cnt):
        """cmp hi; jl F; jg T; cmp lo; jbe F -> one compare of longs"""
        c1 = b.term[1]
        if b.term[2] == b.term[3] or n.term[2] == n.term[3] and not (
                c1.op == "c" and c1.f[0] == "!=" and b.term[2] == n.term[2]):
            return False                     # a test for nothing
        if c1.op != "c" or c1.sz != 2 or n.stmts:
            return False
        h1, h2 = c1.a
        c2 = n.term[1]
        if c2.op != "c" or any(len(q.code) > 1 and q.code[-2].ins.mnemonic == _M.TEST
                               for q in (b, n)):
            return False                     # a & 1 || b & 1: test is for a word (cgexpr.c:606),
            #                                  a long's halves are worked out and or'ed
        z = h1.a[0] if h1.op == "hi" and h1.a[0].op in ("=", "o=", "pre") else None
        # with -O a jump to a jump goes straight on (jumpopt.c:147-150): if (l >= m) break; has
        # jne to where its jmp goes
        far = self._onward if self.f.opt.jumps else lambda t: t

        def mine(c):                         # if ((x = y) == 5): the value is in the registers
            return c if z is None else rebuild(c, lambda y: z if y.op == "ref" and
                                               y.a[0].op == z.op and y.a[0].at == z.at else None)
        c2 = mine(c2)
        if c1.f[0] == "!=" and n.id == b.term[3] and c2.f[0] in ("==", "!="):
            e, lo = h1.a[0] if h1.op == "hi" else None, c2.a[0]
            if e is not None and e.op == "=" and lo.op == "ld" and \
                    same_place(lo.a[0], e.a[0].moved(0, 2)):
                b.stmts.append(e)            # x = y; if (x == z): its low half loaded again
                h1 = N("ld", (e.a[0].moved(2, 2),), 2, None, h1.at)
            x, y = join(h1, c2.a[0]), join(h2, c2.a[1])
            miss = b.term[2]
            if x.op == "j" and y.op in ("ld", "k") and x.a[0].op == x.a[1].op == "b":
                x = whole(x)                 # each half worked out: (long)lo | (long)hi << 16
            u = x.a[0] if x.op == "z" else None
            if u is not None and h1.op == "k" and u.op == "b" and u.f == "&" and \
                    u.a[1].op == "k" and y.op in "ksz":      # (l & 15) == 3: of a word TCC
                w = u.a[0]                                   # compares the word alone
                w = w.a[0] if w.op == "lo" else N("ld", (w.a[0].moved(0, 4),), 4, None, w.at) \
                    if w.op == "ld" and not _isreg(w.a[0]) else None
                x = N("b", (w, K(u.a[1].a[0], 4, u.at)), 4, "&", u.at) if w is not None else x
            if any(x.ins.mnemonic == _M.MOV for x in n.code):
                return False                 # a long is loaded whole: these are two words
            wide = x.op == "z" and h1.op == "k"      # xor dx,dx; cmp dx,[p + 2]: a constant
            if x.op in ("j", "x", "k") or x.op == "z" and not wide or y.op in ("x", "j"):
                return False                         # goes on the right, but for a long's half
            if c2.f[0] == "==" and (n.term[3] == miss or far(n.term[3]) == far(miss)):
                b.term = ("c", N("c", (x, y), 4, ("==", ""), c1.at), n.term[2], n.term[3])
            elif c2.f[0] == "!=" and (n.term[2] == miss or far(n.term[2]) == far(miss)):
                b.term = ("c", N("c", (x, y), 4, ("!=", ""), c1.at), n.term[2], n.term[3])
            else:
                return False
            b.out = n.out
            self.blocks.remove(n)
            return True
        # the second jump on the same flags
        if not (c2.a[0] is h1 or same(c2.a[0], h1)) or not same(c2.a[1], h2) or \
                n.id != b.term[3] or k + 2 >= len(self.blocks):
            return False
        m = self.blocks[k + 2]
        if m.term is None or m.term[0] != "c" or m.stmts or cnt.get(m.id) != 1 or \
                n.term[3] != m.id:
            return False
        c3 = mine(m.term[1])
        if c3.op != "c" or c3.f[1] not in ("u", ""):
            return False
        x, y = join(h1, c3.a[0]), join(h2, c3.a[1])
        if x.op in ("j", "x") or y.op in ("j", "x"):
            return False
        r1, r2, r3 = c1.f[0], c2.f[0], c3.f[0]
        t1, t2 = b.term[2], n.term[2]
        sign = c1.f[1]
        lt = r1 if r1 in "<>" else None
        yes, no = m.term[2], m.term[3]
        # one of the first two jumps goes where the third's true side does, one to its false
        want = {("<", ">"): None, (">", "<"): None}
        if (r1, r2) not in want and r2 != "!=":
            return False
        t1, t2 = far(t1), far(t2)
        for rel, goyes in ((r3, yes),):
            up = t1 if r1 == ">" else t2 if r2 == ">" or r2 == "!=" and lt == "<" else None
            down = t1 if r1 == "<" else t2 if r2 == "<" or r2 == "!=" and lt == ">" else None
            if rel in (">", ">=") and up == far(yes) and down == far(no) or \
                    rel in ("<", "<=") and down == far(yes) and up == far(no):
                b.term = ("c", N("c", (x, y), 4, (rel, sign), c1.at), yes, no)
                b.out = m.out
                self.blocks.remove(n)
                self.blocks.remove(m)
                return True
        return False

    def _onward(self, t):
        """where the jumps from t go, if there is nothing but them there"""
        for _ in range(4):
            b = next((q for q in self.blocks if q.id == t), None)
            if b is None or b.stmts or len(b.code) != 1 or b.code[0].ins.mnemonic != _M.JMP or \
                    len(self.rawsucc.get(t, ())) != 1:
                break
            t = next(iter(self.rawsucc[t]))
        return t

    @staticmethod
    def _jcc(b):
        """does b begin with a jump on the flags of the block before it?"""
        return bool(b.code) and (b.code[0].cc is not None or b.code[0].ins.mnemonic in _JCC)

    @staticmethod
    def _steps(b, every):
        """p += 2; q += 2; if (*p == *q): -> the statements left, and the test with the steps where
        the stepped is used, *(p += 2) == *(q += 2).  Every one of them, or None; or only the
        last, when something of the test was loaded before it"""
        c, left, more = b.term[1], list(b.stmts), every
        while left:
            e = left[-1]
            if not (e.op == "pre" or e.op == "o=" and e.f in ("+", "-") and e.a[1].op == "k") or \
                    _isreg(e.a[0]) and not every:
                break
            y = min((y for y in walk(c) if y.op == "ld" and y.at > e.at and
                     same_place(y.a[0], e.a[0])), key=lambda y: y.at, default=None)
            if every and c.op == "c" and c.a[0] is y and c.a[1].op == "k" and not c.a[1].a[0]:
                break                        # dec si; or si,si: --i leaves the flags itself
                #                              (cgexpr.c:117, :607), so this is i--; if (i)
            # what a statement before it loaded, g = *p++; if (p[g]), says nothing
            own = {id(w) for z in walk(c) if z.op == "ref" and any(z.a[0] is q for q in left)
                   for w in walk(z.a[0])}
            if y is None or not more and not any(
                    z.op == "ld" and 0 < z.at < e.at and not same_place(z.a[0], e.a[0]) and
                    id(z) not in own for z in walk(c)):
                break
            c = rebuild(c, lambda z, y=y, e=e: N(e.op, e.a, y.sz, e.f, e.at) if z is y else None)
            left.pop()
            more = True
        return None if every and left else (left, c)

    def _both(self, b, n):
        if n.stmts:
            got = self._steps(n, True)
            if got is None:
                return False
            n = copy.copy(n)
            n.term = n.term[:1] + got[1:] + n.term[2:]
            n.stmts = []
            k = next(k for k, q in enumerate(self.blocks) if q.id == n.id)
            old, self.blocks[k] = self.blocks[k], n
            if self._both(b, n):
                return True
            self.blocks[k] = old
            return False
        if b.stmts:
            b.stmts, c = self._steps(b, False)
            b.term = b.term[:1] + (c,) + b.term[2:]
        c1, t1, f1 = b.term[1:]
        c2, t2, f2 = n.term[1:]
        if t1 == f1 or t2 == f2:
            return False
        if self._switchlike(c1, c2):
            return False
        t = self.raw.get(n.term[3]) or self.raw.get(n.term[2])
        if t and t[-1].start in self.tables:
            return False                     # the range test of a switch
        k = self.blocks.index(n)             # a compare of longs that is not whole yet?
        m = self.blocks[k + 1:k + 3]
        if self._jcc(n) and m and not m[0].done or \
                m and self._jcc(m[0]) and not all(q.done for q in m):
            return False
        if m and not m[0].done and c2.op == "c" and c2.f[0] == "!=" and c2.sz == 2 and \
                n.term[3] == m[0].id and m[0].code and \
                m[0].code[0].ins.mnemonic == _M.CMP:
            return False
        x = f1 if t1 == n.id else t1         # where b goes when it does not go on to n
        if x not in (t2, f2) and self.f.opt.jumps:
            for s in (t2, f2):               # with -O a jump to a jump goes straight there
                j = next((q for q in self.blocks if q.id == s), None)    # (jumpopt.c:147)
                if j is not None and not j.stmts and j.term == ("j", x) and \
                        len(j.code) == 1 and j.code[0].raw[0] in (0xEB, 0xE9):
                    # only a jmp that n falls into, and does not jump over, was a block
                    # that only jumps when the jumps were followed: a jump to one goes on
                    # to where it goes (jumpopt.c:147-149), and a jcc over one takes it in
                    # (:105-117, :209-212).  Any other is what a later pass left of a
                    # block with code, a tail joined to another (cgdriver.c:50-53,
                    # crossjmp.c:99) or a switch's default (cgdriver.c:38): no jump went
                    # through it
                    if self._fell(n, s) and (f2 if s == t2 else t2) != j.code[0].end:
                        # and a jmp to the instruction after it was not there at all when
                        # the jumps were followed: a jump to the next block is removed
                        # (jumpopt.c:179-189).  It is a joined tail's
                        if x != j.code[0].end:
                            x = s
                            break
        if t1 == n.id:
            go, leave = c1, negate(c1)
        else:
            go, leave = negate(c1), c1
        if x == t2:
            c, t, f = _logic("||", leave, c2), t2, f2
        elif x == f2:
            c, t, f = _logic("&&", go, c2), t2, f2
        else:
            return False
        b.term = ("c", c, t, f)
        b.out = n.out
        self.blocks.remove(n)
        return True

    @staticmethod
    def _fell(n, s):
        """n's code ends where the block s begins: n falls into it"""
        return bool(n.code) and n.code[-1].end == s

    def _chain(self, b, n, cnt):
        """cmp ax,1; je A; cmp ax,2; je B; ...: a switch, when one load serves all the tests"""
        if n.term is None or n.term[0] != "c" or n.stmts or cnt.get(n.id) != 1 or \
                b.term[3] != n.id:
            return False
        c2, yes, no = self._equal(n)
        if c2.op != "c" or c2.f[0] != "==" or c2.a[1].op != "k" or c2.sz != 2:
            return False
        if b.term[0] == "c":
            c1 = b.term[1]
            if c1.op != "c" or not self._switchlike(c1, c2):
                return False
            b.term = ("s", c1.a[0], [(_signed(c1.a[1].a[0]), b.term[2])], n.id)
        if not _onevalue(b.term[1], c2.a[0]):
            return False
        b.term = ("s", b.term[1], b.term[2] + [(_signed(c2.a[1].a[0]), yes)], no)
        b.out = n.out
        self.blocks.remove(n)
        return True

    @staticmethod
    def _equal(b):
        """the test that ends b as (test, where it goes when true, when false); je +3; jmp near,
        read as one jne, is == again: a switch's last case"""
        c, yes, no = b.term[1:]
        if c.op == "c" and c.f[0] == "!=" and b.code and len(b.code[-1].raw) == 5:
            return negate(c), no, yes
        return c, yes, no

    def _thru(self, t):
        """past blocks that only jump"""
        for _ in range(9):
            q = next((q for q in self.blocks if q.id == t), None)
            if q is None or q.stmts or q.term is None or q.term[0] != "j" or len(q.code) != 1:
                break
            t = q.term[1]
        return t

    def _tree(self, b, n, cnt, stop):
        """cmp ax,8; je A; jg H; ...: a switch cut in two, its lower cases first"""
        c1, c2 = b.term[1], n.term[1] if n.term and n.term[0] == "c" else None
        if c2 is None or c1.op != "c" or c2.op != "c" or c1.f[0] != "==" or c2.f[0] != ">" or \
                n.stmts or cnt.get(n.id) != 1 or b.term[3] != n.id or c1.a[1].op != "k" or \
                not same(c1.a[1], c2.a[1]) or not _onevalue(c1.a[0], c2.a[0]):
            return False
        ids = {q.id: q for q in self.blocks}
        parts = []
        for t in (n.term[3], n.term[2]):
            q = ids.get(t)
            if q is None or q.id == stop or not q.done or q.stmts or cnt.get(t) != 1 or \
                    q.term[0] not in "cs":
                return False
            if q.term[0] == "s":
                v, cases, d = q.term[1:]
            else:
                c, yes, no = self._equal(q)
                if c.op != "c" or c.f[0] != "==" or c.a[1].op != "k":
                    return False
                v, cases, d = c.a[0], [(_signed(c.a[1].a[0]), yes)], no
            if not _onevalue(c1.a[0], v):
                return False
            parts.append((q, cases, d))
        if self._thru(parts[0][2]) != self._thru(parts[1][2]):
            return False
        b.term = ("s", c1.a[0], parts[0][1] + [(_signed(c1.a[1].a[0]), b.term[2])] + parts[1][1],
                  parts[0][2])
        b.out = n.out
        for q in (n, parts[0][0], parts[1][0]):
            self.blocks.remove(q)
        return True

    @staticmethod
    def _switchlike(c1, c2):
        """compares of one loaded value with one constant after another"""
        def last(c):
            while c.op in ("&&", "||"):
                c = c.a[-1]
            return c
        c1 = last(c1)
        return c1.op == c2.op == "c" and c1.f[0] == c2.f[0] == "==" and c1.a[1].op == "k" and \
            c2.a[1].op == "k" and _onevalue(c1.a[0], c2.a[0])



def _goes(term, old, new):
    """the end of a block with one of the places it goes to changed"""
    if term[0] == "s":
        return ("s", term[1], [(v, new if t == old else t) for v, t in term[2]],
                new if term[3] == old else term[3])
    k = 1 if term[0] == "j" else 2
    return term[:k] + tuple(new if t == old else t for t in term[k:])


class Pushed:
    """a word on the stack: value, the register it was pushed from ('m' memory), where"""
    __slots__ = ("v", "how", "at", "op")

    def __init__(self, v, how, at):
        self.v, self.how, self.at = v, how, at


class Call:
    """what a call node needs beside its arguments: target (a name, or an N: then the node's
    first argument), pascal, how each word was pushed, near ("near": a near function in a model
    of far ones; True: called near, near or far), the words that stand for the
    dots of a pascal f(int, ...), fp: it returns a number of the 8087, though it is not used"""
    __slots__ = ("target", "pascal", "how", "near", "loose", "fp")

    def __init__(self, target, pascal, how, near, loose=0, fp=False):
        self.target, self.pascal, self.how, self.near = target, pascal, how, near
        self.loose, self.fp = loose, fp


def _onevalue(x, y):
    """is y the value x left in a register (not one loaded again)?"""
    if x is y:
        return True
    if x.op == "=" and y.op == "ref":
        return y.a[0].a is x.a or y.a[0].at == x.at
    if x.op == y.op and x.op in ("z", "s"):
        return _onevalue(x.a[0], y.a[0]) and x.a[0].op == "="
    return False


def _alone(x):
    """loop $ goes nowhere: an instruction like any other, no jump"""
    if x.ins.mnemonic == _M.LOOP and x.raw == b"\xe2\xfe":
        x = copy.copy(x)
        x.parts = ()
    return x


def _word(r):
    """the register's word, by name: ax for AX, AL and AH"""
    return R16.get(r) or (R8.get(r) or (None,))[0]


def _isreg(lv):
    return isinstance(lv.base, tuple) and lv.base[0] == "r"


def _eq(x, y):
    return x is y or x is not None and y is not None and same(x, y)


def _logic(op, x, y):
    a = (x.a if x.op == op else (x,)) + (y.a if y.op == op else (y,))
    return N(op, a, 2, None, x.at)


def _signed(v, sz=2):
    n = 1 << 8 * sz
    v &= n - 1
    return v - n if v >= n >> 1 else v


def _sum(terms, off):
    e = None
    for c, t in terms:
        p = t if c == 1 else N("b", (t, K(c)), 2, "*", t.at)
        e = p if e is None else N("b", (e, p), 2, "+", t.at)
    if e is None:
        return K(off)
    if off:
        e = N("b", (e, K(abs(off))), 2, "+" if off > 0 else "-", e.at)
    return e


def _addr(b, terms, off):
    return N("lea", (LV(b, terms, off, 1),))


def pred_of(blocks, pred):
    """the blocks whose test leads to two of pred"""
    ids = {p.id for p in pred}
    return [b for b in blocks if b.term and b.term[0] == "c" and
            b.term[2] in ids and b.term[3] in ids]


_ALU = {_M.ADD: "+", _M.SUB: "-", _M.AND: "&", _M.OR: "|", _M.XOR: "^"}
_SHIFT = {_M.SHL: "<<", _M.SAL: "<<", _M.SHR: ">>u", _M.SAR: ">>s"}
_VALUE = {_M.MOV, _M.CBW, _M.IMUL, _M.MUL, _M.INC, _M.DEC, _M.NEG, _M.NOT, *_ALU, *_SHIFT}
_JCC = {_M.JE: ("==", ""), _M.JNE: ("!=", ""), _M.JB: ("<", "u"), _M.JAE: (">=", "u"),
        _M.JBE: ("<=", "u"), _M.JA: (">", "u"), _M.JL: ("<", "s"), _M.JGE: (">=", "s"),
        _M.JLE: ("<=", "s"), _M.JG: (">", "s"), _M.JS: ("s", "s"), _M.JNS: ("ns", "s"),
        _M.JO: ("o", ""), _M.JNO: ("no", ""), _M.JP: ("p", ""), _M.JNP: ("np", "")}
# the bit of _FLAGS a jump looks at: (mask, set or not)
_FLAG = {("<", "u"): (1, "!="), (">=", "u"): (1, "=="), ("==", ""): (0x40, "!="),
         ("!=", ""): (0x40, "=="), ("s", "s"): (0x80, "!="), ("ns", "s"): (0x80, "=="),
         ("p", ""): (4, "!="), ("np", ""): (4, "=="), ("o", ""): (0x800, "!="),
         ("no", ""): (0x800, "==")}
_CC = {0: _M.JO, 1: _M.JNO, 10: _M.JP, 11: _M.JNP, 2: _M.JB, 3: _M.JAE, 4: _M.JE,
       5: _M.JNE, 6: _M.JBE, 7: _M.JA, 8: _M.JS, 9: _M.JNS,
       12: _M.JL, 13: _M.JGE, 14: _M.JLE, 15: _M.JG}
# rep, repne; movs, cmps, stos, lods, scas: TCC writes none, it calls N_SCOPY@, memcpy...
_STRING = [bytes([c]) for c in (0xF2, 0xF3, *range(0xA4, 0xA8), *range(0xAA, 0xB0))]
_STEP = {_M.MOV: Lifter._mov, _M.PUSH: Lifter._push, _M.POP: Lifter._pop, _M.LEA: Lifter._lea,
         _M.LES: Lifter._les, _M.LDS: Lifter._les, _M.INC: Lifter._incdec,
         _M.DEC: Lifter._incdec, _M.CMP: Lifter._cmp, _M.TEST: Lifter._test,
         _M.NEG: Lifter._neg, _M.NOT: Lifter._neg, _M.MUL: Lifter._mul, _M.IMUL: Lifter._mul,
         _M.DIV: Lifter._div, _M.IDIV: Lifter._div, _M.CBW: Lifter._cbw, _M.CWD: Lifter._cwd,
         _M.XCHG: Lifter._xchg, _M.NOP: Lifter._nop, _M.CALL: Lifter._call,
         _M.INT: Lifter._int, _M.INT3: Lifter._int, _M.CLI: Lifter._irq, _M.STI: Lifter._irq,
         _M.IN: Lifter._port, _M.OUT: Lifter._port, _M.PUSHF: Lifter._pushf,
         _M.ADC: Lifter._carry, _M.SBB: Lifter._carry,
         _M.RCL: Lifter._rotate, _M.RCR: Lifter._rotate}
_M_NAME = {getattr(_M, n.upper()): n for n in (
    "fadd", "faddp", "fsub", "fsubp", "fsubr", "fsubrp", "fmul", "fmulp", "fdiv", "fdivp", "fdivr",
    "fdivrp")}
_STEP.update({m: Lifter._farith for m in _M_NAME})
_STEP.update({_M.FLD: Lifter._fld, _M.FLD1: Lifter._fld, _M.FLDZ: Lifter._fld,
              _M.FILD: Lifter._fild, _M.FST: Lifter._fst, _M.FSTP: Lifter._fst,
              _M.FCHS: Lifter._fchs, _M.FCOMP: Lifter._fcomp, _M.FCOMPP: Lifter._fcomp,
              _M.FNSTSW: Lifter._fstsw})
# MATH.H: they return a double
MATH = {"_" + n for n in """acos asin atan atan2 atof ceil cos cosh exp fabs floor fmod frexp hypot
ldexp log log10 modf poly pow pow10 sin sinh sqrt strtod tan tanh""".split()}
_LONGS = ("LXMUL", "LXLSH", "LXRSH", "LXURSH", "LDIV", "LMOD", "LUDIV", "LUMOD")
# they change nothing: only their value can be what they are called for.  An int, a pointer to data
_TELLS = {"_" + n for n in """strlen strcmp strcmpi stricmp strncmp strncmpi strnicmp strspn strcspn
memcmp memicmp atoi isatty""".split()}
_FINDS = {"_" + n for n in "strchr strrchr strstr strpbrk memchr getenv".split()}
# what TCC writes for no C: only __emit__ gives it
_RAW = (_M.POPF, _M.CLC, _M.STC, _M.CMC, _M.CLD, _M.STD, _M.HLT, _M.LAHF, _M.SAHF, _M.LOOP)
_MACHINE = _RAW + (_M.INT, _M.INT3, _M.CLI, _M.STI, _M.IN, _M.OUT, _M.PUSHF, _M.LDS)
_ASKS = [u for r in UNITS for u in UNITS[r]]
_PSEUDO = {("p", r) for r in _ASKS + list(R16.values()) + ["ds", "flags"]}
_STEP.update({m: Lifter._raw for m in _RAW})
_STEP[_M.SAHF] = Lifter._sahf
_STEP.update({m: Lifter._alu for m in _ALU})
_STEP.update({m: Lifter._shift for m in _SHIFT})
