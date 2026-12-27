"""How many words each pascal function of another file takes (docs/DECOMPILER.md, "Calls").

A pascal function takes its arguments off the stack itself, so a call does not show how many
there are, and what lies below them may be another call's: f(a, g(b)) pushes a and b, calls g,
pushes what it returns and calls f.  But the stack is empty where a statement ends, so along
every path between two such places what the calls take is what was pushed: an equation for each,
over all the functions of the object.  words(ob) solves them; what they do not settle is left
out."""
from collections import Counter
from fractions import Fraction

import iced_x86

_M, _K, _R = iced_x86.Mnemonic, iced_x86.OpKind, iced_x86.Register
_A = iced_x86.OpAccess
INFO = iced_x86.InstructionInfoFactory()
SCRATCH = {_R.AX, _R.AL, _R.AH, _R.BX, _R.CX, _R.CL, _R.DX, _R.DL, _R.ES}
HELPERS = {"SCOPY": 4, "LDIV": 4, "LMOD": 4, "LUDIV": 4, "LUMOD": 4}
STATES = 3000                                # of the walk through one function
ROWS = 400


class _Walk:
    """the equations of one function: {name: times} = words"""

    def __init__(self, f):
        self.f, self.rows, self.sites = f, set(), set()
        self.code = {x.start: x for x in f.body}
        self.targets = {x.start: [v for _, _, kind, v in x.parts if kind == "br"]
                        for x in f.body}

    def run(self):
        todo = [(self.f.body[0].start, 0, ())]
        seen, n = set(), 0
        while n < STATES:
            if not todo:                     # the arms of a switch, what nothing else reaches
                at = next((a for a in self.code if a not in seen and
                           self._starts(a)), None)
                if at is None:
                    break
                todo = [(at, 0, ())]
            state = todo.pop()
            if state in seen:
                continue
            seen |= {state, state[0]}
            n += 1
            todo += self.step(*state)
        return self.rows

    def _starts(self, a):
        """does a block start at a?  (else it is code the walk gave up on)"""
        k = self.f.index[a]
        return k == 0 or self.f.ins[k - 1].raw[0] in (0xEB, 0xE9, 0xFF)

    def end(self, words, calls):
        if calls:
            self.rows.add((tuple(sorted(Counter(calls).items(), key=repr)), words))

    def step(self, at, words, calls):
        x = self.code.get(at)
        if x is None:                        # the epilogue
            self.end(words, calls)
            return []
        m, ins, after = x.ins.mnemonic, x.ins, x.end
        if m == _M.PUSH:
            return [(after, words + 1, calls)]
        if m == _M.POP:
            return [(after, words - 1, calls)]
        if m == _M.ADD and ins.op0_register == _R.SP:
            n = int.from_bytes(x.raw[2:], "little", signed=True)     # below 0: room for a double
            return [(after, words - n // 2, calls)]
        if m == _M.INC and ins.op0_register == _R.SP:
            return [(after, words - Fraction(1, 2), calls)]
        if m == _M.CALL:
            return self.call(x, words, calls)
        if ins.is_jmp_near_indirect or ins.is_jmp_far_indirect:
            self.end(words, calls)
            return []
        out = []
        for t in self.targets[at]:
            if t <= at and not self.midway(t) and self.loops(t, at):
                self.end(words, calls)       # a loop's head is where a statement starts
                out.append((t, 0, ()))
            else:
                out.append((t, words, calls))
        if x.raw[0] not in (0xEB, 0xE9):
            out.append((after, words, calls))
        return out

    def midway(self, t):
        """does the code at t use a register it finds?  Between statements none holds anything:
        it is the end of an earlier statement, that this one shares (crossjmp.c:99-151)"""
        x = self.code.get(t)
        return x is not None and any(
            u.register in SCRATCH and u.access in (_A.READ, _A.READ_WRITE)
            for u in INFO.info(x.ins).used_registers())

    def loops(self, a, z):
        seen, todo = set(), [a]
        while todo:
            q = todo.pop()
            while q in self.code and q not in seen:
                if q == z:
                    return True
                seen.add(q)
                todo += self.targets[q]
                if self.code[q].raw[0] in (0xEB, 0xE9):
                    break
                q = self.code[q].end
        return False

    def call(self, x, words, calls):
        f = self.f
        k = f.index[x.start]
        if x.raw[0] == 0xE8 and k and f.ins[k - 1].raw == b"\x0e":
            words -= 1                       # push cs
        name = f.callee(x)
        if name is not None and "@" in name:
            words -= HELPERS.get(name.split("@")[0].lstrip("_").split("_")[-1], 0)
        elif name is None:
            if f.opt.pascal:
                calls += (("*", x.start),)
        elif f.is_pascal(name) and not self.cleaned(k):
            n = f.words_of(name)
            if n is None:
                self.sites.add((name, words, calls))
                calls += (name,)
            else:
                words -= n
        if self.stored(k):
            self.end(words, calls)
            return [(x.end, 0, ())]
        return [(x.end, words, calls)]

    def cleaned(self, k):
        y = self.f.ins[k + 1] if k + 1 < len(self.f.ins) else None
        return y is not None and (y.raw[:2] in (b"\x83\xc4", b"\x81\xc4") or
                                  y.raw in (b"\x44", b"\x59"))

    def stored(self, k):
        """is the result put in a variable, and not pushed as well?  The end of a statement"""
        s = self.f.ins[k + 1:k + 3]
        if len(s) < 2 or s[0].ins.mnemonic != _M.MOV or any(y.start not in self.code for y in s):
            return False
        ins = s[0].ins
        if ins.op1_kind != _K.REGISTER or ins.op1_register not in (_R.AX, _R.AL):
            return False
        if ins.op0_kind == _K.REGISTER and ins.op0_register not in (_R.SI, _R.DI):
            return False
        return s[1].ins.mnemonic not in (_M.PUSH, _M.OR, _M.CMP, _M.CBW, _M.CWD)


def words(ob):
    """{pascal function that is not in the object: words it takes}"""
    rows, sites = set(), set()
    for f in ob.funcs.values():
        if not f.problem and f.body:
            w = _Walk(f)
            rows.update(w.run())
            sites |= w.sites
    known = {}
    while True:
        _settle(rows, known)
        known.update(_reduce(rows, known))
        most = {}                            # what is left is a guess, but one for all calls:
        for name, n, calls in sites:         # the most that every call of it finds.  Each finds at
                                             # least its own words (cgcall.c:108-190): a bound
            if name not in known and all(c in known for c in calls):
                n -= sum(known[c] for c in calls)
                most[name] = min(n, most.get(name, n))
        most = {c: n for c, n in most.items() if n >= 0 and n == int(n)}
        if not most:
            return {c: n for c, n in known.items() if isinstance(c, str)}
        c = min(most, key=lambda c: (most[c], c))
        known[c] = int(most[c])


def _settle(rows, known):
    """add to known what is the only unknown of an equation, until there is no more"""
    while True:                              # what one unknown is left in
        votes = {}
        for calls, n in rows:
            left = [(c, k) for c, k in calls if c not in known]
            if len(left) == 1:
                v = Fraction(n - sum(known[c] * k for c, k in calls if c in known), left[0][1])
                if v >= 0 and v.denominator == 1:
                    votes.setdefault(left[0][0], set()).add(int(v))
        sure = {c: n for c, v in votes.items() if len(v) == 1 for n in v}
        if not sure:                         # where two equations differ, a guess was wrong
            break
        known.update(sure)


def _reduce(rows, known):
    """what the equations with several unknowns settle together"""
    lines = []
    for calls, n in sorted(rows, key=repr)[:ROWS]:
        left = {c: Fraction(k) for c, k in calls if c not in known}
        if left:
            left[None] = Fraction(n - sum(known[c] * k for c, k in calls if c in known))
            lines.append(left)
    done = []
    while lines:
        p = lines.pop()
        c = next((c for c in sorted(p, key=repr) if c is not None and p[c]), None)
        if c is None:
            if p.get(None):                  # they contradict each other: none is safe
                return {}
            continue
        p = {d: v / p[c] for d, v in p.items() if v}
        for lst in (lines, done):
            for k, q in enumerate(lst):
                if q.get(c):
                    lst[k] = {d: v for d in {*p, *q}
                              if (v := q.get(d, 0) - q[c] * p.get(d, 0))}
        done.append(p)
    out = {}
    for p in done:
        left = [c for c in p if c is not None]
        v = p.get(None, Fraction(0))
        if len(left) == 1 and v >= 0 and v.denominator == 1:
            out[left[0]] = int(v)
    return out
