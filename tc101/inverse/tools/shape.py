"""From the graph of blocks (tools/lift.py) to nested statements (docs/DECOMPILER.md,
"Structure").  TCC lays code out in the source's order, so one pass over the blocks in
address order is enough: a test that jumps forward is an if, a jump to a test further on that
jumps back is a while.  What has no structure is a goto.

    body, gotos = Shaper(graph, choose).run()     # [S]

choose(key, n, at) -> 0..n-1 picks among forms that may give the same bytes."""
import lift
from lift import EXIT, N


class S:
    """a statement.  kind, x (expression), body, other:
    e x; if x body other; while x body; do x body; loop body; sw x arms [(labels, body)];
    break; cont; ret x or None; goto id; label id"""
    __slots__ = ("kind", "x", "body", "other", "at")

    def __init__(self, kind, x=None, body=None, other=None, at=0):
        self.kind, self.x, self.body, self.other, self.at = kind, x, body, other, at


def inplace(x):
    """a[i++] = v with i stepped before the store: not a statement of its own, where TCC steps i
    after it, but a for's third part (RULES.md, N-019)"""
    return x is not None and x.op == "=" and any(
        y.op == "old" and y.a[0].op == "pre" and y.a[0].at < x.at for y in lift.walk(x))


class Ctx:
    """where break, continue and the end of the present list of statements go; over: the last
    block of a then part with an else after it, whose jump is TCC's own; out: the index of the
    block where break goes, before the jumps that may be there; on: where continue goes"""
    __slots__ = ("next", "brk", "cont", "used", "over", "out", "on")

    def __init__(self, nxt, brk, cont, used=(), over=None, out=None, on=None):
        self.next, self.brk, self.cont, self.used, self.over = nxt, brk, cont, used, over
        self.out, self.on = out, on

    def to(self, nxt, over=None):
        return Ctx(nxt, self.brk, self.cont, self.used, self.over if over is None else over,
                   self.out, self.on)


class Shaper:
    DUP = 8                                  # statements of a tail copied rather than jumped to

    def __init__(self, g, choose=lambda key, n, at=0: 0):
        self.g, self.choose = g, choose
        self.blocks = list(g.blocks)
        self.pos = {b.id: k for k, b in enumerate(self.blocks)}
        self.labels, self.ends = set(), set()            # ends: where the switches end
        self.ret = g.func.returns
        self.gotos = 0
        self.copied = 0
        self.seam = None                     # lift.seams(), when it is asked for
        self.undo, self.back_to = [], []     # blocks written again; (block, its term) to restore
        for b in self.blocks:
            if self.ret and b.ret is lift.UNSET and b.term[0] == "j" and self._out(b.term[1]):
                v = self._retval(b)          # return c ? x : y; by way of another's last jump
                if v is not None:
                    b.ret, b.term = v, ("j", EXIT)
        came = {s for b in self.blocks for s in b.succ()}
        for b in self.blocks[1:]:            # what came to it returns by itself
            if self.ret and b.id not in came and b.ret is not None and (
                    b.term == ("j", EXIT) or self._out(b.term[1])) and not b.stmts and \
                    len(b.code) == 1 and b.code[0].raw[0] in (0xEB, 0xE9):
                b.ret = None
        for b in self.blocks:                # a returned value is part of the last block
            if b.ret is lift.UNSET:
                b.ret = self._retval(b) if EXIT in b.succ() else None
        g.lifter.bitfields(self.blocks)
        self.thread = {}
        self.lone()
        for k, b in enumerate(self.blocks):
            if not b.stmts and b.term[0] == "j" and b.term[1] != b.id and b.ret is None and not (
                    self.stays(k) and any(b.id in q.succ() for q in self.blocks[k:])):
                self.thread[b.id] = b.term[1]        # not a loop's body that begins with continue
        self.returns()
        if self.unmerge():
            self.returns()

    def returns(self):
        self.back = {}                       # loop head -> [index of the blocks that jump back]
        self.into = None                     # see comers()
        for k, b in enumerate(self.blocks):
            for t in b.succ():
                if not self.g.func.opt.jumps and self.pos.get(t, k + 1) > k:
                    continue                 # to a jump back, and not back
                t = self.go(t)
                if t in self.pos and self.pos[t] <= k and (self.loops(t, b.id) if
                        self.g.func.opt.jumps else self.closes(self.pos[t], k)):
                    self.back.setdefault(t, set()).add(k)

    def closes(self, h, k):
        """without -O: is block k's jump back to block h a loop's, or a `goto`?  A loop's ends the
        body, so no if and no switch that starts in it goes on after it.  A long jump of a test
        says nothing: it may be if (c) break; as well"""
        ends = {x.start + len(x.raw): x for q in self.g.lifter.raw.values() for x in q[-1:]}
        for j in range(h, k):
            b = self.blocks[j]
            if b.term[0] == "s":
                far = [t for _, t in b.term[2]]
            elif b.term[0] == "c" and j + 1 < len(self.blocks) and self.blocks[j + 1].code:
                x = ends.get(self.blocks[j + 1].code[0].start)
                far = b.term[2:4] if x is not None and len(x.raw) == 2 else ()
            else:
                far = ()
            if any(self.pos.get(t, len(self.blocks)) > k for t in far):
                return False
        return True

    def unmerge(self):
        """if (c) { ...; S; } while (d) { ...; S; }: with -O TCC keeps one of the two S, the
        loop's, and the then part jumps to it and by it to the loop's test (crossjmp.c:99-151).
        No C statement ends inside a later loop: write S again where the jumps come from"""
        done = False
        for h in list(self.back) if self.g.func.opt.jumps else ():
            lp = self.loop_at(self.pos[h], len(self.blocks), ())
            if lp is None or lp[0] != "while":
                continue
            before = self.blocks[:self.blocks.index(self.blocks[self.pos[h]])]
            tail, reached = {}, {s for b in self.blocks for s in b.succ()}
            for p in before:
                t = p.term[1] if p.term[0] == "j" and p.id in reached else None
                if t in self.pos and self.pos[h] < self.pos[t] <= lp[1] and t != lp[2] and \
                        self.through(t) == lp[2]:
                    way = [t]                # the longest of the tails that are jumped to
                    while self.go(self.blocks[self.pos[way[-1]]].term[1]) != lp[2]:
                        way.append(self.go(self.blocks[self.pos[way[-1]]].term[1]))
                    if len(way) > len(tail):
                        tail = {u: self.blocks[self.pos[u]] for u in way}
            if not tail or sum(len(t.stmts) for t in tail.values()) > self.DUP:
                continue
            memo, new, came = {}, [], [p for p in before if p.term[0] == "j" and p.term[1] in tail]
            for u, t in tail.items():
                new.append(lift.Block(("again", u), t.code))
                new[-1].stmts, new[-1].ret = [lift.clone(x, memo) for x in t.stmts], None
                new[-1].out, new[-1].term = t.out, ("j", lp[2])
            for p, q in zip(new, new[1:]):
                p.term = ("j", q.id)
            self.back_to += [(p, p.term) for p in came]
            for p in came:
                p.term = ("j", ("again", p.term[1]))
                if p.id in self.thread:
                    self.thread[p.id] = p.term[1]
            k = self.blocks.index(came[-1]) + 1
            self.blocks[k:k] = new
            self.blocks = [p for p in self.blocks if p not in came or p.id not in self.thread]
            self.pos = {b.id: k for k, b in enumerate(self.blocks)}
            self.into = None
            done = True
        return done

    def loops(self, a, z):
        """can control get from block a to block z?  A jump back to where it cannot is to a tail
        that was merged into an earlier copy of it, not a loop's"""
        seen, todo = set(), [a]
        while todo:
            q = todo.pop()
            q = q if q in self.pos else self.go(q)
            if q == z:
                return True
            if q not in seen and q in self.pos:
                seen.add(q)
                todo += self.blocks[self.pos[q]].succ()
        return False

    def lone(self):
        """jne L; jmp T; L: -- TCC writes a jump over a jump as one, so this jump was a copy of
        the tail at T, merged with it (RULES.md, N-012).  Write the tail again"""
        cnt = {}
        tested = set()                       # where conditional jumps go
        for b in self.blocks:
            for s in b.succ():
                cnt[s] = cnt.get(s, 0) + 1
            if b.term[0] == "c":
                tested |= {b.term[2], b.term[3]}
        for k, b in enumerate(self.blocks[:-1]):
            p = self.blocks[k - 1]
            if not self.g.func.opt.jumps:    # without -O it is only a jump
                break
            if b.stmts or b.term[0] != "j" or not k or len(b.code) != 1 or b.ret is not None or \
                    b.code[0].raw[0] not in (0xEB, 0xE9):
                continue
            # so is one that a test jumps to: TCC makes a jump to a jump go straight there
            if not (cnt.get(b.id) == 1 and p.term[0] == "c" and p.term[3] == b.id and
                    p.term[2] == self.blocks[k + 1].id) and not (
                        b.id in tested and p.term[0] == "j"):
                continue
            t = self.blocks[self.pos[b.term[1]]] if b.term[1] in self.pos else None
            if t is None or t.id == b.id or t.term[0] != "j" or \
                    self.pos[t.id] <= k and self.loops(t.id, b.id) or \
                    not t.stmts and t.ret is None or \
                    self.pos.get(t.term[1], 1 << 30) <= k or \
                    self.choose(("lone", b.id), 2, b.id):
                continue
            memo = {}
            b.stmts, b.term = lift.clone(t.stmts, memo), t.term
            b.ret = lift.clone(t.ret, memo) if t.ret is not None else None
            self.undo.append(b)
            if b.id in tested and p.term == ("j", t.id):
                p.term = ("j", b.id)
                self.back_to.append((p, ("j", t.id)))

    def _out(self, t):
        """does t only jump to the function's end, by one jump or several?"""
        for _ in range(9):
            b = self.blocks[self.pos[t]] if t in self.pos else None
            if b is None or b.stmts or b.term[0] != "j" or len(b.code) != 1 or \
                    b.code[0].raw[0] not in (0xEB, 0xE9):
                return False
            t = b.term[1]
            if t == EXIT:
                return True
        return False

    def go(self, t):
        """past empty blocks that only jump on"""
        n = 0
        while t in self.thread and n < 50:
            t, n = self.thread[t], n + 1
        return t

    def _retval(self, b):
        if not self.ret or b.out is None:
            return None
        x = b.code[-1] if b.code else None
        if not self.g.func.opt.jumps and x is not None and x.raw[0] not in (0xEB, 0xE9) and \
                x.start + len(x.raw) == self.g.lifter.end:
            return None                      # each return leaves its jump (stmtc.c:816)
        st = b.out
        if lift.isfp(self.ret):
            if not st.fs and st.fcall is None:
                return None
            v = st.fs[-1] if st.fs else N("rv", (st.fcall,), self.ret, None, st.fcall.at)
        elif self.ret == 1:
            v = st.byte("ax", 0)
        elif self.ret == 2:
            v = st.word("ax")
        else:
            v = self.g.lifter.whole4(st.word("dx"), st.word("ax"))
        if v.op == "in" or v.op == "bw" and v.a[0].op == "in" or \
                v.op == "j" and any(x.op == "in" for x in v.a) or v.op == "x":
            return None
        if self.g.lifter.cfg.get("bare") and b.stmts and v.at < b.stmts[-1].at:
            return None                      # what was in AX for something else: return;
        if b.term[0] == "j":
            self.g.lifter.pull(b, v)
            v = self.g.lifter.lost(self.g.lifter.embed(b, v))
        return v

    # -- positions

    def at(self, t):
        """the place of the statement that starts at block t: a while loop starts at its test"""
        return self.pos.get(t, 1 << 30)

    def loop_at(self, i, end, used):
        """the loop whose body starts at block i: (kind, index of its last block, entry)"""
        h = self.blocks[i].id
        ends = [k for k in self.back.get(h, ()) if k < end and (h, k) not in used]
        if not ends:
            return None
        latch = max(ends)
        b = self.blocks[latch]
        entry = None
        if b.term[0] == "c" and b.id != h:   # for (;;) { while (c) ...: a jump back to a loop
            more = [k for k in self.back.get(b.id, ()) if latch < k < end and
                    (b.id, k) not in used]   # goes to its test
            if more:
                z = max(more)
                if self.blocks[z].term[0] == "c" and any(
                        self.blocks[z].id in q.succ() for q in self.blocks[:i]):
                    return "while", z, self.blocks[z].id
                return "do" if self.blocks[z].term[0] == "c" else "loop", z, b.id
        if b.term[0] == "c":                 # while: entered at the test
            t = b.id
            outside = any(not i <= k <= latch for k in self.comers(t))
            falls = i > 0 and self._falls(i - 1, h)
            if t != h and outside and not falls:
                entry = t
            if t == h and not any(k != latch for k in ends):
                # a body of one block, tested at its end: while when it does nothing else, and
                # without -O when it begins with the jump to the test (stmtc.c)
                if not b.stmts and (self.g.func.opt.jumps or i and self.stays(i - 1) and
                                    self.goes(self.blocks[i - 1]) == h):
                    return "while", latch, h
            return ("while" if entry else "do"), latch, entry or h
        # without -O `continue` goes on to the jump back (stmtc.c:586-594): each jump back is a loop
        return "loop", self.last_arm(i, latch, end) if self.g.func.opt.jumps else latch, h

    def last_arm(self, i, latch, end):
        """the last block of a loop: the arms of its switch may all return after its last jump
        back, and its own jump, which nothing reaches, is then gone"""
        if end == len(self.blocks) and any(
                b.term[0] == "s" and any(self.pos.get(t, 0) > latch for t in
                                         [t for _, t in b.term[2]] + [b.term[3]])
                for b in self.blocks[i:latch + 1]) and not any(
                    self.pos.get(t, 0) > latch for b in self.blocks[:i] for t in b.succ()):
            return end - 1
        return latch

    def late(self, t, k, s, end):
        """a case of the switch in block s, at block k, t, that the code before it falls into:
        the jump further on, which nothing else reaches, that was its own place, before TCC
        merged the two; or None"""
        p = self.blocks[k - 1]
        if not self.g.func.opt.jumps or p.term != ("j", t) or not p.code or \
                p.code[-1].raw[0] in (0xEB, 0xE9):
            return None
        for u in range(k + 1, end):
            q = self.blocks[u]
            if len(q.code) == 1 and q.code[0].raw[0] in (0xEB, 0xE9) and t == next(
                    v for _, _, kind, v in q.code[0].parts if kind == "br") and \
                    not any(q.id in b.succ() for b in self.blocks if b is not s) and \
                    not self.choose(("late", t), 2, t):
                return u
        return None

    def _falls(self, k, h):
        """does something before the loop enter it at its first block?"""
        return any(j <= k for j in self.comers(h)[:1])

    def comers(self, t):
        """the indexes of the blocks that go to t, past the empty ones, in order.  Kept: only
        __init__ changes the blocks and where they go, and what does so there clears it"""
        if self.into is None:
            self.into = {}
            for k, b in enumerate(self.blocks):
                for u in {self.go(s): 0 for s in b.succ()}:
                    self.into.setdefault(u, []).append(k)
        return self.into.get(t, ())

    def entry(self, i, end, ctx):
        """the block where control arrives when the statement at i starts"""
        if i >= end:
            return ctx.next
        lp = self.loop_at(i, end, ctx.used)
        if lp:
            return lp[2]
        b = self.blocks[i]
        return self.go(b.id)

    # -- lists of statements

    def run(self):
        if not self.blocks:
            return [], 0
        out = self.seq(0, len(self.blocks), Ctx(EXIT, None, None))
        self.truth(out)
        self.arms(out)
        out = self.place_labels(out)
        self.jumps(out, True)
        while out and out[-1].kind == "ret" and out[-1].x is None and not self.stays(-1):
            out.pop()
        for b in self.undo:                  # the graph is used again with other choices
            t = next(v for _, _, kind, v in b.code[0].parts if kind == "br")
            b.stmts, b.ret, b.term = [], None, ("j", t)
        for b, t in self.back_to:
            b.term = t
        return out, self.gotos

    def truth(self, out):
        """if (c) return 1; return 0; at the end: return c;"""
        lst = [s for s in out if s.kind != "label"]
        if len(lst) < 2 or lst[-2].kind != "if" or lst[-2].other or lst[-1].kind != "ret":
            return
        yes, no = [s for s in lst[-2].body if s.kind != "label"], lst[-1]
        if len(yes) != 1 or yes[0].kind != "ret" or any(
                s.x is None or s.x.op != "k" for s in (yes[0], no)) or \
                (yes[0].x.a[0], no.x.a[0]) != (1, 0) or \
                self.choose(("truth", lst[-2].at), 2, lst[-2].at):
            return
        if self.joined(out, lst[-2], yes[0]):
            return
        k = out.index(lst[-2])
        c = lst[-2].x
        while out and out[k:]:
            out.pop()
        out.append(S("ret", N("?", (c, yes[0].x, no.x), yes[0].x.sz, None, c.at), at=c.at))

    def joined(self, out, test, yes):
        """is a return of `if (c) return 1; return 0;` the tail of another one too?  The arms
        of a comparison's value, c ? 1 : 0 (cgexpr.c:547), are not a return's operations, and
        equal tails are joined by their operations (crossjmp.c:71-90, :99): so where another
        return jumps into one of the two, or this one was left as a jump to code before the
        test, they were two returns"""
        def every(lst):
            for s in lst:
                yield s
                for b in ([s.body] if s.body else []) + (
                        [s.other] if s.kind == "if" and s.other else []) + (
                        [b for _, b in s.other] if s.kind == "sw" and s.other else []):
                    yield from every(b)
        if yes.at and test.at and yes.at < test.at:
            return True
        mine = {s.x for s in test.body if s.kind == "label"} | {
            s.x for s in out[out.index(test) + 1:] if s.kind == "label"}
        return any(s.kind == "goto" and s.x in mine for s in every(out))

    def twice(self, x):
        """is the jump after this returned value followed by one that nothing reaches?  The
        value was an arm of c ? x : y"""
        f = self.g.func
        k = f.index.get(x.at)
        while k is not None and k + 1 < len(f.ins) and (
                f.ins[k + 1].raw[:2] == b"\x83\xc4" or f.ins[k + 1].raw == b"\x59"):
            k += 1                           # the arguments of a call
        if k is None or k + 2 >= len(f.ins):
            return False
        p, q = f.ins[k + 1:k + 3]
        jumps = {v for y in f.ins for _, _, kind, v in y.parts if kind == "br"}
        return all(y.raw[0] in (0xEB, 0xE9) for y in (p, q)) and q.start not in jumps

    def arms(self, lst):
        """if (c) return x; return y;  -> return c ? x : y; where the code shows it was that"""
        for s in lst:
            for q in [s.body, s.other] if s.kind != "sw" and s.kind != "while" else \
                    [s.body] + ([b for _, b in s.other] if s.kind == "sw" else []):
                if isinstance(q, list):
                    self.arms(q)
        real = [s for s in lst if s.kind != "label"]
        for s, t in zip(real, real[1:]):     # if (c) { x = 0; return; } x = 1;: x = c ? 0 : 1;
            yes = [q for q in s.body if q.kind != "label"] if s.kind == "if" else []
            if t.kind == "e" and not s.other and len(yes) == 2 and yes[0].kind == "e" and \
                    yes[1].kind == "ret" and yes[1].x is None and self.by_ax(yes[0].x) and \
                    self.by_ax(t.x) and lift.same_place(yes[0].x.a[0], t.x.a[0]) and \
                    self.choose(("arms", s.at), 2, s.at) == 0:
                u, v = yes[0].x.a[1], t.x.a[1]
                t.x = N("=", (t.x.a[0], N("?", (s.x, u, v), u.sz, None, s.x.at)), t.x.sz, None,
                        t.x.at)
                del lst[next(k for k, q in enumerate(lst) if q is s)]
        real = [s for s in lst if s.kind != "label"]
        for s, t in zip(real, real[1:]):
            if s.kind != "if" or t.kind != "ret" or t.x is None:
                continue
            yes = [q for q in s.body if q.kind != "label"]
            if s.other or len(yes) != 1 or yes[0].kind != "ret" or yes[0].x is None or \
                    yes[0].x.sz != t.x.sz and not lift.isfp(t.x.sz):
                continue
            u, v = yes[0].x, t.x
            if self.choose(("arms", s.at), 2, s.at) != (0 if self.twice(u) or self.twice(v) or
                                                        t is real[-1] and self.kept(v) else 1):
                continue
            t.x = N("?", (s.x, u, v), u.sz, None, s.x.at)
            del lst[next(k for k, q in enumerate(lst) if q is s)]

    def kept(self, v):
        """return 0; far before a function's last return 0: TCC would have made it a jump there.
        The two stand, so the last one is no statement but part of return c ? -1 : 0"""
        ends = [b for b in self.blocks if b.succ() == [EXIT] and b.ret is not None and
                b.ret.op == v.op == "k" and b.ret.a[0] == v.a[0] and b.code and
                len(b.code) > (b.code[-1].raw[0] in (0xEB, 0xE9))]
        return self.g.func.opt.jumps and len(ends) > 1 and ends[-1] is self.blocks[-1] and \
            ends[-1].ret.at == v.at and ends[0].code[-1].raw[0] in (0xEB, 0xE9)

    def by_ax(self, x):
        """is a constant stored from AX?  As the only thing assigned it is in the instruction"""
        f = self.g.func
        return x.op == "=" and x.a[1].op == "k" and x.at in f.index and \
            f.ins[f.index[x.at]].raw.lstrip(b"\x26")[0] in (0xA2, 0xA3, 0x88, 0x89)

    def jumps(self, lst, last=False, cont=False):
        """the forms of an if whose body is a jump.  last: the function ends after lst; cont: lst
        is a loop's body"""
        for s in lst:
            if s.kind == "sw":
                for _, q in s.other:
                    self.jumps(q)
                continue
            loop = s.kind in ("while", "loop", "do")
            for q in (s.body, s.other):
                if isinstance(q, list):
                    self.jumps(q, cont=loop)
        k = 0
        while k < len(lst):
            s, k = lst[k], k + 1
            if s.kind != "if" or s.other:
                continue
            yes = [q for q in s.body if q.kind != "label"]
            if self.g.func.opt.lines and k < len(lst) and yes and \
                    yes[-1].kind in ("break", "cont", "goto", "ret") and \
                    not any(q.kind == "label" for q in lst[k:]) and \
                    self.choose(("else", s.at), 2, s.at):
                s.other = lst[k:]            # an else has a line mark of its own: N-015
                del lst[k:]
                self.jumps(s.other, last, cont)
                break
            jump = yes[0] if len(yes) == 1 and (
                yes[0].kind in ("break", "cont", "goto") or yes[0].kind == "ret" and
                (yes[0].x is None or yes[0].x.op == "k")) else None
            if jump is None:
                # a char that is widened, with no ! on it in if (c): with -O leapt() has seen to it
                seen = not self.g.func.opt.jumps and s.x.op == "c" and lift.widened(s.x) == {"!="}
                if k == len(lst) and yes and (last or cont) and \
                        self.choose(("guard", s.at), 2, s.at) != seen:
                    lst[k:] = s.body         # if (c) { ... } at the end: if (!c) return; ...
                    s.x, s.body = lift.negate(s.x), [S("ret" if last else "cont")]
                continue
            end = lst[-1]
            if k < len(lst) - 1 and self.alike(end, jump) and lst[k].kind != "label" and \
                    self.choose(("tail", s.at), 2, s.at) == 0:
                s.x, s.body = lift.negate(s.x), lst[k:-1]        # if (c) J; ...; J;
                lst[k:] = [end]
            elif s.x.op == "||" and len(s.x.a) == 2 and self.choose(("split", s.x.at), 2, s.x.at):
                p, q = s.x.a
                s.x = p
                lst.insert(k, S("if", q, [S(jump.kind, jump.x, at=jump.at)], None, q.at or s.at))
                k -= 1

    @staticmethod
    def alike(a, b):
        return a.kind == b.kind and (a.x is None and b.x is None or a.kind == "goto" and
                                     a.x == b.x)

    def leave(self, t, ctx, b, depth=0):
        """[S] that goes to t from the end of the present list"""
        t = self.go(t)
        if t == EXIT:
            v = b.ret
            if v is not None:
                return [S("ret", v, at=v.at)]
            if ctx.next == EXIT:
                return []
            if ctx.brk == EXIT:
                return [S("break")]
            return [S("ret")]
        if t == ctx.next:
            return []
        if t == ctx.brk:
            return [S("break")]
        if t == ctx.cont:
            return [S("cont")]
        got = self.copy(t, ctx, depth)
        if got is not None and self.choose(("dup", t, b.id), 2, b.code[0].start if b.code
                                           else 0) == 0:
            self.copied += 1
            return got
        self.labels.add(t)
        self.gotos += 1
        return [S("goto", t)]

    def copy(self, t, ctx, depth):
        """the statements from t on, when they are few and lead where a jump can go: a tail
        TCC merged with another copy of it"""
        out, seen = [], set()
        while t not in (EXIT, ctx.next, ctx.brk, ctx.cont):
            b = self.blocks[self.pos[t]] if t in self.pos else None
            if b is None or b.term[0] != "j" or t in seen or depth > 2 or t in self.back:
                return None
            seen.add(t)
            memo = {}
            out += [S("e", lift.clone(x, memo), at=x.at) for x in b.stmts]
            if len(out) > self.DUP:
                return None
            t = self.go(b.term[1])
            last = b
        if not seen or not out and t != EXIT:
            return None
        if t == EXIT and last.ret is not None:
            return out + [S("ret", lift.clone(last.ret, memo), at=last.ret.at)]
        return out + self.leave(t, ctx, last, depth + 1)

    def seq(self, i, end, ctx):
        out = []
        while i < end:
            lp = self.loop_at(i, end, ctx.used)
            if lp:
                if lp[0] == "while":         # what jumps to the test starts the loop
                    out.append(S("label", lp[2]))
                got, i = self.loop(i, end, ctx, lp)
                out += got
                continue
            b = self.blocks[i]
            own = self.stays(i) and i != ctx.over and not any(       # the loop's: straight to h
                k == i and self.goes(b) == h
                for h, k in ctx.used)
            if b.id in self.thread and i + 1 <= end and self.unreached(i) and not own:
                i += 1                       # a jump nothing reaches, left by a merged tail
                continue
            out.append(S("label", b.id))
            out += [S("e", x, at=x.at) for x in b.stmts]
            t = b.term
            got = self.again(b, i, ctx) if t[0] == "j" else None
            if got:
                out += got
                i += 1
            elif t[0] == "j":
                got = self.leave(t[1], self.past(b, ctx).to(self.entry(i + 1, end, ctx)), b)
                if not got and own and self.go(t[1]) in (EXIT, ctx.cont, ctx.brk):
                    got = self.leave(t[1], self.past(b, ctx).to(None), b)
                out += got
                i += 1
            elif t[0] == "c":
                got, i = self.branch(i, end, ctx)
                out += got
            elif t[0] == "s":
                got, i = self.switch(i, end, ctx)
                out += got
            else:
                i += 1
        return out

    @staticmethod
    def goes(b):
        """where the jump at the end of b's code goes, which may be to another jump"""
        return next((v for _, _, kind, v in b.code[-1].parts if kind == "br"), None)

    def stays(self, i):
        """does block i end in a jump that is a statement's own?  Without -O TCC leaves each one it
        writes, also to the next instruction (cgdriver.c:33-36, stmtc.c:764, :779)"""
        b = self.blocks[i]
        return not self.g.func.opt.jumps and bool(b.code) and b.code[-1].raw[0] in (0xEB, 0xE9)

    def past(self, b, ctx):
        """ctx for the jump that ends b: without -O one that does not go straight to where break
        goes is no break, though both come to one place: a return, or a continue"""
        if self.g.func.opt.jumps or ctx.out is None or not b.code or \
                b.code[-1].raw[0] not in (0xEB, 0xE9):
            return ctx
        k = self.pos.get(self.goes(b), len(self.blocks))
        if k != ctx.out:
            return Ctx(ctx.next, None, ctx.cont if k == ctx.on else None, ctx.used, ctx.over,
                       on=ctx.on)
        return ctx

    def lone_jump(self, i, end, ctx):
        """if (c) break;, continue; or return;, as TCC writes it without -O: a test that jumps
        over one jump, and that one straight to where the statement goes"""
        b, n = self.blocks[i], len(self.blocks)
        if self.g.func.opt.jumps:
            return None
        c, x = b.term[1], None
        if i + 1 < n and self.blocks[i + 1].code:        # the test's last jump, of a && too
            z = self.blocks[i + 1].code[0].start
            x = next((x for q in self.g.lifter.raw.values() for x in q[-1:]
                      if x.start + len(x.raw) == z), None)
        if x is not None and x.cc is not None and len(x.raw) > 3:    # far: read as one jump
            k = next((self.pos.get(t, n) for t in b.term[2:4] if self.pos.get(t, n) != i + 1), n)
            past = k == ctx.out and ctx.on is not None and ctx.on < k    # the loop's jump back
            on = c if self.pos.get(b.term[2], n) == k else lift.negate(c)
            t = b.term[2] if on is c else b.term[3]
            if ctx.on is not None and k != ctx.on and self.go(t) == ctx.cont:
                # straight to the loop's top: `continue` goes to the jump back (stmtc.c:586-594)
                got = self.leave(t, Ctx(None, None, None, ctx.used), b)
                return [S("if", on, got, None, c.at)], i + 1
            if k <= end and not past or k not in (ctx.out, ctx.on, n):
                return None
            if k == ctx.on != ctx.out:
                got = [S("cont")]
            elif k == ctx.out:
                got = self.leave(t, ctx.to(None), b)
            else:
                got = self.leave(t, Ctx(None, None, None, ctx.used), b)
            return [S("if", on, got, None, c.at)], i + 1
        if i + 1 >= end or not self.stays(i + 1):
            return None
        q = self.blocks[i + 1]
        k = self.pos.get(self.goes(q), n)
        if len(q.code) != 1 or q.stmts or q.id not in b.term[2:4] or \
                k not in (ctx.out, ctx.on, n) or \
                any(q.id in p.succ() for p in self.blocks if p is not b):
            return None
        on = c if b.term[2] == q.id else lift.negate(c)
        if self.pos.get(b.term[3] if on is c else b.term[2], n) != i + 2:
            return None
        if k == ctx.on != ctx.out:
            got = [S("cont")]
        else:
            got = self.leave(q.id, self.past(q, ctx).to(None), b)
        return [S("if", on, got, None, c.at)], i + 2

    def idle_else(self, k, body, away, ctx):
        """the block before k jumps to the next instruction: the else is there and leaves no
        code, (void)0, which with -O too keeps the jump over it (jumpopt.c:371-386, R-198)"""
        n = len(self.blocks)
        b, lp = self.blocks[k - 1], self.loop_at(k, n, ctx.used) if k < n else None
        if lp and lp[0] == "while" and b.id in self.thread and k > 1:
            b = self.blocks[k - 2]           # that one is the while's own, to its test
        if not b.code or b.code[-1].raw[0] not in (0xEB, 0xE9) or b.term[0] != "j" or \
                self.go(b.term[1]) != away or b.ret is not None:
            return None
        if self.g.func.opt.jumps:
            here = self.goes(b) == b.code[-1].start + len(b.code[-1].raw)
        else:
            here = k - 1 != ctx.over and away not in (ctx.cont, ctx.brk, EXIT) and \
                k not in self.ends           # the last break; of a switch
        return [S("none")] if here and not (
            body and body[-1].kind in ("ret", "break", "cont", "goto")) else None

    def onward(self, i):
        """is block i's jump one to the next instruction?  The next block is then the copy that
        TCC kept of a tail written twice (RULES.md, R-171)"""
        b = self.blocks[i]
        return 0 <= i < len(self.blocks) - 1 and self.g.func.opt.jumps and b.term[0] == "j" and \
            b.term[1] == self.blocks[i + 1].id and b.code and b.code[-1].raw[0] in (0xEB, 0xE9)

    def again(self, b, i, ctx):
        """the tail after such a jump, written here too, where it leaves the list: or None"""
        if b.ret is not None or not self.onward(i) or b.term[1] in self.back:
            return None
        labels, gotos, copied = set(self.labels), self.gotos, self.copied
        got = self.copy(self.go(b.term[1]), ctx.to(None), 0)
        if got and got[-1].kind in ("ret", "break", "cont") and self.gotos == gotos and \
                self.choose(("again", b.id), 2, b.code[0].start) == 0:
            return got
        self.labels, self.gotos, self.copied = labels, gotos, copied
        return None

    def unreached(self, i):
        t = self.blocks[i].id
        return not any(s == t for b in self.blocks for s in b.succ())

    def where(self, t, i, end, ctx):
        """the index in [i, end] where t starts a statement, end when it is what follows the
        list, or None"""
        if t == ctx.next:
            return end
        k = self.pos.get(t)
        if k is None or not i <= k < end:
            return None
        # the entry of a while loop is its test: find the loop's first block
        for h in range(i, k):
            if self.blocks[h].id in self.back:
                lp = self.loop_at(h, end, ctx.used)
                if lp and lp[2] == t and (lp[1] == k or lp[0] != "while"):
                    return h
        return k

    def branch(self, i, end, ctx):
        b = self.blocks[i]
        _, c, yes, no = b.term
        yes, no = self.go(yes), self.go(no)
        got = self.lone_jump(i, end, ctx)
        if got is not None:
            return got
        nxt = self.entry(i + 1, end, ctx)
        at = c.at
        if yes == no:
            off = lift.negate(c)
            k = self.where(yes, i + 2, end, ctx) if not self.g.func.opt.jumps and i + 2 < end \
                and self.unreached(i + 2) and self.blocks[i + 1].id in self.thread else None
            if k is not None and k > i + 2:              # if (c && 0)
                e = self.other(i + 2, k, end, ctx)
                nx = ctx.next if (e or k) == end else self.entry(e or k, end, ctx)
                on = N("&&", (off.a if off.op == "&&" else (off,)) + (lift.K(0),), 2, None, at)
                return [S("if", on, self.seq(i + 2, k, ctx.to(nx)),
                          self.seq(k, e, ctx.to(nx)) if e else None, at)], e or k
            if yes == EXIT and b.ret is None:
                end_ = [] if ctx.next == EXIT and i + 1 >= end else [S("ret")]
                return [S("if", off, [S("ret")], None, at)] + end_, i + 1
            return [S("if", off, [], None, at)] + self.leave(yes, ctx.to(nxt), b), i + 1
        q = self.blocks[i + 1] if i + 1 < end else None
        if q is not None and q.id in self.thread and b.term[3] == q.id and len(q.code) == 1 and \
                not any(q.id in p.succ() for p in self.blocks if p is not b):
            if not self.g.func.opt.jumps and i + 2 <= end and \
                    yes == self.entry(i + 2, end, ctx):
                here = self.leave(no, self.past(q, ctx).to(None), b)
                return [S("if", lift.negate(c), here, None, at)], i + 2
            if not self.g.func.opt.jumps and i + 3 < end and self.unreached(i + 2) and \
                    self.blocks[i + 2].id in self.thread and \
                    yes == self.entry(i + 3, end, ctx):      # and a jump past the else
                w = self.where(self.go(self.blocks[i + 2].id), i + 3, end, ctx)
                if w is not None and w > i + 3:
                    here = self.leave(no, self.past(q, ctx).to(None), b)
                    rest = self.seq(i + 3, w, ctx.to(ctx.next if w == end else
                                                     self.entry(w, end, ctx)))
                    return [S("if", lift.negate(c), here, rest, at)], w
            if yes != self.entry(i + 2, end, ctx) and no != self.entry(i + 2, end, ctx) and \
                    not self.onward(i + 1):  # jne A; jmp B: if (==) goto B; goto A
                away = self.leave(yes, ctx.to(None), b)
                here = self.leave(no, ctx.to(None), b)
                if len(b.code[-1].raw) == 5 and away and away[-1].kind == "ret":
                    return [S("if", c, away, None, at)] + here, i + 2
                return [S("if", lift.negate(c), here, None, at)] + away, i + 2
            if self.g.func.opt.jumps and i + 2 == end and yes == ctx.next and yes != no and \
                    len(q.code) == 1 and q.code[0].raw[0] in (0xEB, 0xE9) and \
                    not self.onward(i + 1):  # the same at the end of a then part: past goto B
                away = self.leave(no, ctx, b)  # comes the jump over the else
                return [S("if", lift.negate(c), away, None, at)], end
            if self.g.func.opt.jumps and i + 2 < end and len(q.code) == 1 and \
                    q.code[0].raw[0] in (0xEB, 0xE9) and yes not in (self.blocks[i + 2].id, no) and \
                    yes == self.entry(i + 2, end, ctx) and not self.onward(i + 1):
                # jne T; jmp B before a loop whose test is at T: if (==) goto B; while.  Of an if
                # (!=) around the loop the first jump goes to B, and jmp T is there (jumpopt.c:147).
                # An if (!=) gives the same where the loop is left in other ways, and reads better:
                # this is for when nothing else is exact (Decompiler.search)
                self.g.lifter.past = True
                if self.g.lifter.cfg.get("past"):
                    here = self.leave(no, ctx.to(None), b)
                    return [S("if", lift.negate(c), here, None, at)], i + 2
        got = self.jumped(i, end, ctx)
        if got is not None:
            return got
        if self.g.func.opt.jumps and q is not None and q.id in self.thread and i + 2 < end and \
                b.term[3] == q.id and b.term[2] == self.blocks[i + 2].id and len(q.code) == 1 and \
                q.code[0].raw[0] in (0xEB, 0xE9) and not any(
                    q.id in p.succ() for p in self.blocks if p is not b):
            w = self.where(no, i + 2, end, ctx)      # jne A; jmp B; A: with -O a jump over a jump
            if w is not None and w > i + 2:          # is one, but for a then part of (void)0
                nx = ctx.next if w == end else self.entry(w, end, ctx)
                return [S("if", lift.negate(c), [S("none")],
                          self.seq(i + 2, w, ctx.to(nx)), at)], w
        if yes == nxt:
            on, away = c, no
        elif no == nxt:                      # the usual: the test jumps when it fails
            on, away = lift.negate(c), yes
        else:
            return [S("if", c, self.leave(yes, ctx.to(None), b), None, at)] + \
                self.leave(no, ctx.to(nxt), b), i + 1
        off = lift.negate(on)
        k = self.where(away, i + 1, end, ctx)
        if not self.g.func.opt.jumps:        # as written: straight to where the then part ends
            z = self.pos.get(b.term[2] if yes == away else b.term[3], len(self.blocks))
            k = z if i + 1 < z <= end else k
        elif k is None:                      # the jump it goes to is where the then part ends
            k = self.pos.get(b.term[2] if self.go(b.term[2]) == away else b.term[3])
            if k is None or not i + 1 < k < end or self.blocks[k].id not in self.thread or \
                    self.choose(("over", at), 2, at):
                k = None
        if k is not None and i + 1 < k < end and self.crossed(i + 1, k, away):
            k = None
        if k is None or k == i + 1 and k != end:
            if self.held(i, end, on) and self.choose(("held", at), 2, at) == 0:
                other, q = self.leave(away, ctx.to(None), b), self.blocks[end - 1]
                if other[-1].kind != "ret" and q.term[0] == "j" and \
                        self.go(q.term[1]) == away and self.choose(("joins", at), 2, at) == 0:
                    body, rest = self.parted(i + 1, self.seq(i + 1, end, ctx.to(away)))
                    if rest:                     # S goes there too: if (on) S; break;
                        rest += self.leave(away, ctx.to(None), b)
                        return [S("if", on, body, other, at)] + rest, end
                    return [S("if", on, body, None, at)] + other, end
                body, rest = self.parted(i + 1, self.seq(i + 1, end, ctx))
                return [S("if", on, body, other, at)] + rest, end
            return [S("if", off, self.leave(away, ctx.to(None), b), None, at)], i + 1
        # then: [i+1, k); is there an else?
        e = self.other(i + 1, k, end, ctx)
        last = self.blocks[k - 1].term           # the last test is other()'s, falls
        into = next((q.code[-1].start for q in self.blocks[i + 1:k - 1] if q.term[0] == "c" and
                     q.code and self.blocks[k].id in q.term[2:4]), None) if e is not None and not (
            last[0] == "c" and self.blocks[k].id in last[2:4]) else None
        if into is not None and self.choose(("skips", at), 2, into):
            e = None                         # a test in the then part goes there: it may be no else,
        if e is None:                        # but what follows, if (a) { if (b) return x; else .. }
            over = self.leapt(i, k, end, on, away, ctx)
            if over is not None:
                return over
            body, rest = self.seq(i + 1, k, ctx.to(away)), []
            if k == end and away in (ctx.cont, EXIT) and b.ret is None and self.g.func.opt.jumps:
                body, rest = self.parted(i + 1, body)
            if rest and self.choose(("held", at), 2, at) == 0:       # else continue; else return;
                other = [S("ret" if away == EXIT else "cont")]
                return [S("if", on, body, other, at)] + rest, k
            body += rest
            last = [S("ret", b.ret, at=at)] if k == end and away == ctx.next == EXIT and \
                lift.is_pseudo(b.ret) else []    # if (_FLAGS & 1) return -1; return _AX;
            return [S("if", on, body, self.idle_else(k, body, away, ctx), at)] + last, k
        nx = ctx.next if e == end else self.entry(e, end, ctx)
        body = self.seq(i + 1, k, ctx.to(nx, k - 1))
        other = self.seq(k, e, ctx.to(nx))
        return [self.either(on, body, other, at)], e

    def held(self, i, end, on):
        """with -O, does the code show that what follows the test at the end of block i is its
        then part, if (on) S; else break;, and not what an if (!on) break; jumps over?  In the
        second TCC has a label before S, and forgets there what the registers hold, also when
        the jump to it goes (jumpopt.c:273, :107-118; peephole.c:142-143): S then begins with
        nothing in them.  And a char is widened to be compared with 0 only by a ! on it:
        !c is c == 0 on an int, c alone and c != 0 are tests of the byte (RULES.md, R-116)"""
        if not self.g.func.opt.jumps or i + 1 >= end:
            return False
        b, q, lf = self.blocks[i], self.blocks[i + 1], self.g.lifter
        if q.id not in b.term[2:4] or q.id not in lf.live or q.id in self.back or \
                sum(q.id in p.succ() for p in self.blocks) != 1:
            return False
        if lf.carried(q.id) - {"cf"}:
            return True
        return self.addr(q) not in self.seams() and lift.widened(on) == {"=="}

    def leapt(self, i, k, end, on, away, ctx):
        """the then part [i + 1, k) of a test at the end of block i, where the code shows that the
        C jumped over it, if (!c) break; S or if (!c) goto L; S; L: -> (the statements, the index
        after them), or None.  It is what held() says, the other way round: S loads again what a
        register had, or the char that is widened has no ! on it in if (c) S.  Where that char
        comes after another test, if (a && c) S, the jump is inside: if (a) { if (!c) break; S }"""
        b, q = self.blocks[i], self.blocks[i + 1]
        if not self.g.func.opt.jumps or q.id not in b.term[2:4] or b.ret is not None:
            return None
        terms = on.a if on.op == "&&" else (on,)
        m = next((m for m, x in enumerate(terms) if "!=" in lift.widened(x)), None)
        if m is not None and any(lift.widened(x) - {"!="} for x in terms[m:]):
            m = None
        widened = m is not None
        if not widened and (sum(q.id in p.succ() for p in self.blocks) != 1 or
                            not self.reloads(q)):
            return None
        go = "ret" if away == EXIT else "cont" if away == ctx.cont else "break" \
            if away == ctx.brk else None
        over = [S(go)] if go and k == end else None
        if self.choose(("leapt", on.at), 2, on.at) != (0 if widened and over else 1):
            return None
        if over is None:                     # also to a return k; that others share: one written
            if away == EXIT:                 # here too would leave a jump over a jump
                return None
            self.labels.add(away)
            self.gotos += 1
            over = [S("goto", away)]
        if not m:
            return [S("if", lift.negate(on), over, None, on.at)], i + 1
        outer, inner = (N("&&", x, 2, None, x[0].at) if len(x) > 1 else x[0]
                        for x in (terms[:m], terms[m:]))
        body = [S("if", lift.negate(inner), over, None, inner.at)]
        return [S("if", outer, body + self.seq(i + 1, k, ctx.to(away)), None, on.at)], k

    def reloads(self, q):
        """does block q load what a register had before the test that leads to it?"""
        first = self.addr(q)
        mine = {x.start for x in self.g.lifter.raw.get(q.id, ())}
        return any(y in mine and x < first <= y for y, x in self.seams().items())

    def parted(self, i, lst):
        """the statements that start at block i -> (those of a then part that begins there, those
        after it): all of them, but for a load that TCC would have dropped with no label
        before it (lift.seams)"""
        b, lf = self.blocks[i], self.g.lifter
        first, held = self.addr(b), lf.carried(b.id) if b.id in lf.live else ()
        mine = {x.start for x in lf.raw.get(b.id, ())}       # up to the next test: an if (d)
        cut = min((y for y, x in self.seams().items() if first < y and y in mine and (  # return;
            x >= first or held)), default=1 << 30)           # there has a label after it too
        k = next((k for k, s in enumerate(lst) if k and s.at >= cut), len(lst))
        return lst[:k], lst[k:]

    def seams(self):
        """lift.seams() of the function, worked out once"""
        if self.seam is None:
            self.seam = lift.seams(self.g.func)
        return self.seam

    def crossed(self, i, k, t):
        """if (c) return -1; far before the copy of that return which TCC kept, at block k: what
        lies between is no part of the if when the code after k jumps back into it"""
        b = self.blocks[k]
        return b.id == t and not b.stmts and b.ret is not None and b.ret.op == "k" and \
            b.succ() == [EXIT] and t not in self.back and any(
                i < self.pos.get(s, 0) < k for q in self.blocks[k + 1:] for s in q.succ())

    def jumped(self, i, end, ctx):
        """jne T; jmp B, and a while loop after it.  TCC starts a while with a jump to its test,
        and a test that goes there goes straight to it: the jump left is what comes first in the
        C: to the loop's test, if (c) while ... else B; to B, if (c) B; else while ..."""
        b = self.blocks[i]
        _, c, yes, no = b.term
        q = self.blocks[i + 1] if i + 2 < end else None
        if q is None or not self.g.func.opt.jumps or q.id not in self.thread or no != q.id or \
                len(q.code) != 1 or yes == no or \
                any(q.id in p.succ() for p in self.blocks if p is not b):
            return None
        lp = self.loop_at(i + 2, end, ctx.used)
        if lp is None or lp[0] != "while" or lp[2] not in (self.go(yes), self.go(no)):
            return None
        at, z = c.at, lp[1] + 1
        if lp[2] == self.go(no):             # the default reading is right when nothing is left
            away = self.go(yes)
            if self.where(away, z, end, ctx) is not None:
                return None
            after = self.entry(z, end, ctx) if z < end else ctx.next
            body = self.seq(i + 2, z, ctx.to(after))
            return [S("if", lift.negate(c), body, self.leave(away, ctx.to(after), b), at)], z
        away = self.go(no)
        if away == EXIT and b.ret is None:
            return [S("if", lift.negate(c), [S("ret")], None, at)], i + 2
        k = self.where(away, z, end, ctx)
        if k is None or self.other(i + 1, k, end, ctx) is not None:
            return None
        if k < end and len(self.blocks[k].succ()) == 1 and self.blocks[k].succ()[0] == EXIT and \
                not self.blocks[k].stmts and self.blocks[k].ret is not None:
            got = self.leave(away, ctx.to(None), b)
            return [S("if", lift.negate(c), got, None, at)], i + 2
        return [S("if", lift.negate(c), [], self.seq(i + 2, k, ctx.to(away)), at)], k

    def either(self, c, body, other, at):
        """if/else, or c ? x : y; when both arms leave a value for nothing (RULES.md, R-198)"""
        p, q = ([s for s in x if s.kind != "label"] for x in (body, other))
        if len(p) == len(q) == 1 and p[0].kind == q[0].kind == "e":
            u, v = p[0].x, q[0].x
            seen = all(x.at in self.g.lifter.valued for x in (u, v)) or \
                any(x.at in self.g.lifter.surely for x in (u, v))
            pick = self.choose(("tern", at), 4 if u.op == v.op == "call" else 2, at)
            if pick == (0 if seen else 1) or pick > 1:
                self.g.lifter.valued.add(at)
                if pick == 2:                # c ? f() : (g(), (void)0): R-198
                    v = N("nil", (v,), 2, None, v.at)
                elif pick == 3:
                    u = N("nil", (u,), 2, None, u.at)
                return S("e", N("?", (c, u, v), u.sz, None, at), at=at)
        return S("if", c, body, other, at)

    def other(self, i, k, end, ctx):
        """the end of the else that starts at k, when the blocks [i, k) before it jump over it"""
        if k >= end:
            return None
        if not self.g.func.opt.jumps:        # the then part's last jump, straight there, and no
            e = self.pos.get(self.goes(self.blocks[k - 1]), len(self.blocks)) \
                if self.stays(k - 1) else k              # test in it goes past that jump
            if e == ctx.out and ctx.on is not None and ctx.on < e:
                return None                  # break; past the loop's jump back
            return e if k < e <= end and self.blocks[k - 1].ret is None and not any(
                self.blocks[k].id in p.succ() for p in self.blocks[i:k]) else None
        start = self.entry(k, end, ctx)
        best, ways = None, set()
        for q in range(i, k):
            for t in self.blocks[q].succ():
                t = self.go(t)
                if t == start or t == ctx.brk or t == ctx.cont and t != ctx.next:
                    continue
                if t == EXIT and (ctx.next != EXIT or self.blocks[q].ret is not None):
                    continue
                w = self.where(t, k, end, ctx)
                if w is not None and w > k:
                    ways.add(w)
                if w is not None and w > k and (best is None or w > best):
                    if q == k - 1 or best is None:
                        best = w
        if len(ways) > 1:
            p, q = self.blocks[max(k - 2, i)], self.blocks[k - 1]        # if (c) goto B; and if
            w = self.where(self.go(p.term[2]), k, end, ctx) if (  # (c) return 0; at the end of the
                p.term[0] == "c" and p.term[3] == q.id and (      # then part: branch()
                    q.id in self.thread or q.succ() == [EXIT])) else None
            on = [w if w in ways else best, min(ways)]
            on += [best] * (best not in on)
            best = on[self.choose(("short", start), len(on), self.blocks[i].id)]
        if best is not None:
            last = self.blocks[k - 1]
            if last.term[0] == "j" and self.go(last.term[1]) == start:
                return None                  # it falls into what follows: no else
            if last.term[0] == "c" and last.term[2] != last.term[3] and \
                    self.blocks[k].id in last.term[2:4] and \
                    self.choose(("falls", start), 2, last.id):
                return None                  # so does a last if (c) return;, or it is a goto
        return best

    def through(self, t):
        """where the tail at t goes, when nothing turns off on the way (crossjmp.c:99-151)"""
        for _ in range(self.DUP):
            b = self.blocks[self.pos[t]] if t in self.pos else None
            if b is None or b.term[0] != "j":
                break
            t = self.go(b.term[1])
        return t

    def loop(self, i, end, ctx, lp):
        kind, latch, entry = lp
        b = self.blocks[latch]
        h = self.blocks[i].id if kind == "while" else entry
        used = tuple(ctx.used) + ((h, latch),)
        out = []
        if kind == "loop":
            if self.g.func.opt.jumps:
                used = tuple(ctx.used) + tuple((h, k) for k in self.back[h] if k <= latch)
            after = self.entry(latch + 1, end, Ctx(ctx.next, ctx.brk, ctx.cont, ctx.used))
            body = self.seq(i, latch + 1, Ctx(h, after, h, used, out=latch + 1, on=latch))
            return [S("loop", None, body, at=self.addr(b))], latch + 1
        _, c, yes, no = b.term
        yes, no = self.go(yes), self.go(no)
        if h not in (yes, no) and kind == "while":       # its body starts with a loop
            h = yes if self.pos.get(yes, 1 << 30) <= latch else no
            used += ((h, latch),)
        if yes != h:
            c, yes, no = lift.negate(c), no, yes
        after = self.entry(latch + 1, end, ctx)
        rest = []
        if no != after:                      # leaves the loop for somewhere further
            rest = self.leave(no, ctx.to(after), b)
        inner = Ctx(b.id, no if no != EXIT or not self.ret else after, b.id, used, out=latch + 1,
                    on=latch)
        if kind == "while":
            if b.stmts:                      # the test does more than test
                how = self.choose(("comma", b.id), 3 if len(b.stmts) <= 2 else 2, c.at)
                if how == 0:
                    c = N(",", tuple(b.stmts) + (c,), 2, None, b.stmts[0].at)
                elif how == 2:               # for (S; c; S): TCC wrote the two as one
                    memo = {}
                    out += [S("e", lift.clone(x, memo), at=x.at) for x in b.stmts]
                    body = self.seq(i, latch, inner)
                    out.append(S("while", c, body, (list(b.stmts),), c.at))
                    return out + rest, latch + 1
                else:
                    inner = Ctx(b.id, inner.brk, b.id, used, out=latch + 1, on=latch)
                    body = [S("e", x, at=x.at) for x in b.stmts]
                    body.append(S("if", lift.negate(c), [S("break")], None, c.at))
                    more = self.seq(i, latch, inner)
                    return [S("loop", None, body + more, at=c.at)] + rest, latch + 1
            steps, end2, cont = self.steps(i, latch, c)
            body = None
            if cont is not None and self.g.func.opt.jumps and any(x.op == "call" for x in steps):
                old = set(self.labels), self.gotos, self.copied      # a call before the step is
                body = self.seq(i, latch, inner)                     # the body's, if it can be
                if self.gotos > old[1] or self.copied > old[2] or self.goes_on(body):
                    self.labels, self.gotos, self.copied = old
                    body = None
                else:
                    steps = []
            if cont is not None and body is None:            # `continue` goes to the step
                inner = Ctx(cont, inner.brk, cont, used, out=latch + 1, on=self.pos.get(cont))
            body = self.seq(i, end2, inner) if body is None else body
            if not steps and body and body[-1].kind == "e" and not self.goes_on(body) and \
                    (self.tested(body[-1].x, c) or inplace(body[-1].x)):
                steps = [body.pop().x]
            out.append(S("while", c, body, (steps,), c.at))
        else:
            if latch == i:
                body = [S("label", h)]
            else:
                body = self.seq(i, latch, inner)
                body.append(S("label", b.id))
            if latch == i and i and b.stmts and self.onward(i - 1) and \
                    self.choose(("rotate", b.id), 2, c.at) == 0:
                memo = {}                    # S; while (c) S;
                out += [S("e", lift.clone(x, memo), at=x.at) for x in b.stmts]
                out.append(S("while", c, [S("e", x, at=x.at) for x in b.stmts], ([],), c.at))
                return out + rest, latch + 1
            body += [S("e", x, at=x.at) for x in b.stmts]
            out.append(S("do", c, body, None, c.at))
        return out + rest, latch + 1

    def steps(self, i, latch, c):
        """the end of a while's body that steps what the test looks at, for's third part:
        (statements, end of the rest of the body, where `continue` goes or None)"""
        if latch - 1 < i:
            return [], latch, None
        b = self.blocks[latch - 1]
        t = self.blocks[latch].id
        if b.term != ("j", t) and not (b.term[0] == "j" and self.go(b.term[1]) == t) or \
                b.id in self.back and latch - 1 > i:
            return [], latch, None

        if any(t in q.succ() for q in self.blocks[i:latch - 1]):
            return [], latch, None           # a way back that does not step
        inner = [(self.pos[h], k) for h, ks in self.back.items() for k in ks
                 if i <= self.pos[h] <= k == latch - 2]      # the way out of a loop is no continue
        jumped = latch - 1 > i and sum(s == b.id for k, q in enumerate(self.blocks[:latch - 1])
                                       if k >= i and not any(p <= k <= z for p, z in inner)
                                       for s in q.succ()) > 0
        goes = any(self.stays(k) and self.goes(q) == b.id and (    # without -O a jump to the next
            k == latch - 2 or len(q.code) == 1 and not q.stmts and           # place, or one that
            self.blocks[k - 1].term[0] == "c" and                            # a test jumps over
            self.blocks[k + 1].id in self.blocks[k - 1].term[2:4])
            for k, q in enumerate(self.blocks[:latch - 1]) if k >= i)
        if jumped and 1 <= len(b.stmts) <= 3 and \
                (goes or any(self.tested(x, c) for x in b.stmts)) and \
                all(x.op in ("=", "pre", "o=", "call", "port") for x in b.stmts):
            return list(b.stmts), latch - 1, b.id
        return [], latch, None

    @classmethod
    def goes_on(cls, lst):
        """is there a `continue` of this loop in lst?"""
        for s in lst:
            if s.kind == "cont":
                return True
            if s.kind == "sw" and any(cls.goes_on(q) for _, q in s.other) or s.kind == "if" and \
                    (cls.goes_on(s.body) or cls.goes_on(s.other or [])):
                return True
        return False

    @staticmethod
    def tested(x, c):
        """does x change something the test c looks at?"""
        return x.op in ("=", "pre", "o=") and any(
            y.op in ("ld", "=", "pre", "o=") and lift.same_place(y.a[0], x.a[0])
            for y in lift.walk(c))

    @staticmethod
    def addr(b):
        return b.code[0].start if b.code else 0

    def breaks(self, i, end, raw, cases, ctx):
        """without -O: (the block of a `default: break;`, the block after the switch), either None
        when it is not known here, and where the default goes.
        TCC puts the label of a missing default and the breaks' label
        at one place, the first instruction after the switch (stmtc.c:747-756), and leaves every
        jump as written (cgdriver.c:33-36): a jump that the tests go to and the breaks do not is
        a default's, and one that both go to is of what is around the switch"""
        n, first = len(self.blocks), i + 1
        if self.pos.get(raw) == i + 1 and self.stays(i + 1) and \
                len(self.blocks[i + 1].code) == 1 and \
                self.goes(self.blocks[i]) not in (None, raw):    # neither a search nor a table:
            raw, first = self.goes(self.blocks[i + 1]), i + 2    # the jump after the compares
        d = self.pos.get(raw, n)
        at = {self.pos.get(t, n) for _, t in cases}
        top = max(at)
        while i + 1 < first < min(at | {d}) and self.stays(first) and \
                self.goes(self.blocks[first]) == raw:
            first += 1                       # with many cases there are several (switch.c:217)
        if not i < d <= end or not all(i < k <= end for k in at):
            return None, None, d
        out = [self.pos.get(self.goes(self.blocks[k]), n) for k in {*range(first, top), d - 1}
               if k >= first and self.stays(k) and self.blocks[k].ret is None]   # past the arms
        out = [k for k in out if max(top, d) <= k <= end]
        lone = d < n and raw in self.thread
        near = next((k for k in range(max(top, d) + 1, min(out + [end]) + 1) if self.stays(k - 1)
                     and self.pos.get(self.goes(self.blocks[k - 1]), n) == k and
                     self.blocks[k - 1].ret is None and not any(k <= q for h in self.back
                     if top < self.pos[h] < k for q in self.back[h])), None)
        if out and (near is None or min(out) not in (ctx.on, n)):
            z = min(out)                     # what goes farther is a return, a continue
        elif near is not None and (out or d <= top):
            z = near                         # the last arm's, to the next instruction
        elif lone:
            z = self.pos.get(self.goes(self.blocks[d]), n)
            if not top <= z <= end or d >= top and z != d + 1:
                z = d
        elif d == top:
            z = d                            # all that is known: where the last case is, too
        else:                                # no arm breaks: to where nothing comes from it
            z = next((k for k in range(top + 1, end) if d < top and self.stays(k - 1) and
                      self.unreached(k)), None)
            if z is None:
                return None, None, d
            if z - 1 == ctx.over or self.pos.get(self.goes(self.blocks[z - 1]), n) < z:
                z -= 1                       # that jump is of what is around the switch
        return d if lone and d < z else None, z, d

    def switch(self, i, end, ctx):
        b = self.blocks[i]
        _, v, cases, dflt = b.term
        raw, dflt = dflt, self.go(dflt)
        own, over, d = (None,) * 3 if self.g.func.opt.jumps else self.breaks(i, end, raw, cases,
                                                                             ctx)
        to, bare, same = {}, {}, []
        for val, t in cases:                 # TCC leaves out a case that only breaks: one that is
            if self.pos.get(t, len(self.blocks)) == d:
                same.append(val)             # case 9: default: ..., or the last one, and empty
                continue
            q = self.pos.get(t, -1) if t in self.thread else -1
            if q <= i or q >= end or self.g.func.opt.jumps and any(
                    t in p.succ() for p in self.blocks if p is not b):
                q = -1                       # else: a jump of its own, all that is left of it
            if self.go(t) == dflt and not self.onward(q) and (    # there has a statement without
                    t != raw or b.code[-1].start not in self.g.lifter.tables):             # code
                bare.setdefault(q if q > 0 else end, []).append(val)
            else:
                to.setdefault(t if q > 0 else self.go(t), []).append(val)
        spots, lates = {}, {}
        for t in list(to) + [dflt]:
            if t in self.thread:             # its tail was merged with a copy of it
                spots[t] = self.pos[t]
                if self.g.func.opt.jumps:
                    lates[spots[t]] = self.go(t)
                continue
            k = self.where(t, i + 1, end, ctx)
            u = self.late(t, k, b, end) if k is not None and i + 1 < k < end else None
            if u is not None:
                k = u
                if self.blocks[u].id in self.thread:
                    lates[u] = t
            spots[t] = k
        inside = sorted({k for t, k in spots.items() if k is not None and k < end and t in to})
        last = max(inside, default=i)
        # where the arms' breaks go
        outs = {}
        dk = spots[dflt]
        top = max([last] + ([dk] if dk is not None and dk < end else []))
        for q in range(i + 1, end):
            if q >= top and dk is not None and dk > last and q >= dk:
                break
            if self.blocks[q].id in self.thread and self.unreached(q):
                continue                     # a jump left over from the tests
            for t in self.blocks[q].succ():
                t = self.go(t)
                w = self.where(t, i + 1, end, ctx)
                if w is None or w <= last or t == EXIT and (ctx.next != EXIT or
                                                            self.blocks[q].ret is not None):
                    continue
                if q == last and w == q + 1 and w < end and len([p for p in self.blocks if
                                                                 t in p.succ()]) == 1:
                    continue                 # the last arm goes on
                if q < last or q == last and self.blocks[q].term[0] == "j" or w == end:
                    outs[t] = outs.get(t, 0) + 1
        if dflt in outs or not outs:
            stop = dflt if dk is not None else None
        else:
            stop = max(outs, key=lambda t: (outs[t], -self.where(t, i + 1, end, ctx)))
        if stop is None:                     # nothing leaves it: the arms end by themselves
            stop = ctx.next
        if over is not None:
            stop = self.go(self.blocks[over].id) if over < len(self.blocks) else EXIT
        e = self.where(stop, i + 1, end, ctx) if over is None else over
        if e is None:
            e, stop = end, ctx.next
        marks = {}                           # index -> labels
        extra = []
        for t, vals in to.items():
            k = spots[t]
            if k is None or k >= e and t != stop:
                extra.append((vals, t))      # a case that is only a jump elsewhere
            elif t == stop:
                extra.append((vals, t))
            else:
                marks.setdefault(k, []).extend(vals)
        if own is not None and own < e:      # default: break;, or one that starts with a jump
            marks.setdefault(own, []).append("default")
        elif dflt != stop and (over is None or d < e):
            if dk is None or dk >= e:
                extra.append((["default"], dflt))
            else:
                marks.setdefault(dk, []).append("default")
        if same and d < e:
            marks.setdefault(d, []).extend(same)
        self.ends.add(e)
        if bare and dflt == stop:
            marks.update((k, vals) for k, vals in bare.items() if k < e and k not in marks)
            bare = {k: vals for k, vals in bare.items() if marks.get(k) is not vals}
        for vals in bare.values():
            extra.append((vals, dflt))
        order = sorted(marks)
        arms = []
        inner = Ctx(None, stop, ctx.cont, ctx.used, out=e, on=ctx.on)
        for n, k in enumerate(order):
            z = order[n + 1] if n + 1 < len(order) else e
            nx = self.entry(z, e, inner.to(stop)) if z < e else stop
            if self.g.func.opt.jumps and dflt == stop and k < e and \
                    self.blocks[k].id in self.thread and k not in lates and \
                    self.go(self.blocks[k].id) == stop and "default" not in marks[k]:
                arms.append((marks[k], [S("none"), S("break")] + self.seq(k + 1, z, inner.to(nx))))
                continue
            if k in lates:
                got = None
                if self.blocks[k].id in to and self.onward(k):       # a copy of what comes next
                    got = self.copy(lates[k], Ctx(None, None, ctx.cont, ctx.used), 0)
                got = got or self.leave(lates[k], inner.to(None), self.blocks[k])
                if len(got) == 1 and got[0].kind == "break" and self.blocks[k].id in to:
                    got.insert(0, S("none"))
                arms.append((marks[k], got + self.seq(k + 1, z, inner.to(nx))))
                continue
            arms.append((marks[k], self.seq(k, z, inner.to(nx))))
        if extra and arms and not (arms[-1][1] and arms[-1][1][-1].kind in
                                   ("break", "ret", "goto", "cont", "loop")):
            arms[-1][1].append(S("break"))   # its end is the switch's: not into what comes now
        for vals, t in extra:
            none = [S("none")] if t == dflt == stop and "default" not in vals else []
            arms.append((vals, none + self.leave(t, inner, b)))
        if same and d >= e:
            arms.append((same, [S("none")]))
            if arms[1:] and not arms[-2][1]:
                arms[-2:] = [(arms[-2][0] + same, arms[-1][1])]
        pre = []
        if order and order[0] > i + 1:       # code no case reaches
            for q in range(i + 1, order[0]):
                if self.blocks[q].id not in self.thread:
                    pre = self.seq(i + 1, order[0], inner.to(None))
                    break
        self.g.lifter.cases[v.at] = [k for k, _ in b.term[2]]
        return pre + [S("sw", v, None, arms, v.at)], e

    # -- labels

    def place_labels(self, out):
        """keep the labels that a goto uses"""
        def go(lst):
            new = []
            for s in lst:
                if s.kind == "label" and s.x not in self.labels:
                    continue
                if s.body is not None:
                    s.body = go(s.body)
                if s.kind == "if" and s.other is not None:
                    s.other = go(s.other)
                if s.kind == "sw":
                    s.other = [(v, go(b)) for v, b in s.other]
                new.append(s)
            return new
        return go(out)
