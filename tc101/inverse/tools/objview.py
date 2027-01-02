"""An object as the decompiler sees it (docs/DECOMPILER.md): its functions (statics too, which
have no name in an object), the parts of a function's frame, what each fixup points to, and
whether two functions are the same code with the same targets.

    ob = Object(obj_bytes, "-mc -G -O".split())
    f = ob.func("_main")               # Func
    differences(ob, f, ob2, f2, names)  # [] when the same"""
import bisect
import itertools
import re
import struct

import iced_x86

import dictlib

WRITES = (iced_x86.OpAccess.WRITE, iced_x86.OpAccess.COND_WRITE, iced_x86.OpAccess.READ_WRITE,
          iced_x86.OpAccess.READ_COND_WRITE)
STRINGS = {getattr(iced_x86.Mnemonic, m + w) for m in ("LODS", "STOS", "MOVS", "CMPS", "SCAS")
           for w in "BW"}


class Options:
    """what the compiler's options decide about the code: model (t s m c l h), pascal names,
    regs (are SI and DI variables?), align, under (does a C name get an underscore?), data
    (what -zR calls the segment of the file's data)"""
    def __init__(self, opts):
        self.list = [o for o in opts if o]
        self.model, self.pascal, self.regs, self.align = "s", False, True, False
        self.under, self.data = True, None
        self.jumps = "-O" in self.list       # jump optimisation
        self.speed = "-G" in self.list       # a use in a loop counts three times (stmtc.c:64-68)
        self.overlay = "-Y" in self.list
        fast = [o for o in self.list if o in ("-ff", "-ff-")]
        self.casts = fast[-1:] == ["-ff-"]   # (float)d is rounded: stored and loaded again
        self.lines = "-y" in self.list or "-v" in self.list      # RULES.md, N-015
        for o in self.list:
            if re.fullmatch(r"-m[tsmclh]!?", o):
                self.model = o[2]
            elif o in ("-p", "-p-"):
                self.pascal = o == "-p"
            elif o in ("-r", "-r-", "-rd"):
                self.regs = o != "-r-"
            elif o in ("-a", "-a-"):
                self.align = o == "-a"
            elif o in ("-u", "-u-"):
                self.under = o == "-u"
            elif o.startswith("-zR"):
                self.data = o[3:].upper() if o[3:] not in ("", "*") else None

    def is_cdecl(self, name):
        """is a name of the object that of a cdecl thing?  The compiler writes a cdecl name as it
        is, with an underscore before it unless -u-, and a pascal one in capitals, without; -p
        only says which of the two a declaration without a keyword is"""
        return name.startswith("_") or not self.under and name != name.upper()


class Func:
    """a function: name (as in the object; sub_1a2b for a static one), seg, start, end, ins
    (the code, long conditional jumps fused), index {address: place in ins}, body (ins without
    prologue, epilogue, stack check and loads of register parameters), body_end"""

    def __init__(self, ob, name, seg, start, end):
        self.ob, self.name, self.seg, self.start, self.end = ob, name, seg, start, end
        self.opt = ob.opt
        self.model, self.pascal = ob.opt.model, ob.opt.pascal
        self.stop = dictlib.code_end(ob.obj, seg, start, end)
        raw = [dictlib.Ins(x.start, x.raw, list(x.parts), None, x.ins, x.fields)
               for x in ob.plain(seg, start, self.stop)]     # its own: what follows changes them
        self.padded = False                  # a byte before its switch table: -a from here on
        while raw and raw[-1].raw[0] not in (0xC3, 0xCB, 0xC2, 0xCA):
            raw.pop()                        # the pad before the next function or a table
            self.padded = self.stop < end
        raw, self.waits, self.syncs = dictlib.waited(raw)
        self.ins = dictlib.fuse(raw)
        self.index = {x.start: k for k, x in enumerate(self.ins)}
        self.problem = None
        self.ptrs, self.ints, self.copies = set(), set(), set()
        self._frame()

    def _frame(self):
        c = self.ins
        self.params, self.locals, self.saved, self.regparams = 0, 0, [], {}
        self.checked = self.restores_sp = self.framed = False
        self.regvars, self.returns_in, self.returns, self.maybe = set(), set(), None, 0
        self.capitals = set()                # cdecl names in capitals (-u-): how it calls them
        self.body0, self.whole, self.regparams0 = [], [], {}
        self.held = {}
        self.body, self.body_end = [], self.start
        # what a function that is not read to its end is taken for: no ret tells how it returns
        self.far = self.model in "mlh"
        self.left_first = self.opt.pascal if self.name.startswith("sub_") else \
            not self.name.startswith("_")
        self.marked = self.loads_ds = False
        self.data = None                     # the segment it loads into DS
        self.temp, self.slots, self.temps, self.fshift = 0, [], {}, []
        if not c:
            self.problem = "no ret"
            return
        n = len(c) - 1
        if c[n].raw[0] in (0xC2, 0xCA):
            self.params = int.from_bytes(c[n].raw[1:3], "little") // 2
        self.far = c[n].raw[0] in (0xCB, 0xCA)
        # are the arguments pushed from left to right (pascal)?  A static function has no name
        # to tell by
        self.left_first = not self.name.startswith("_") if not self.name.startswith("sub_") \
            else self.params > 0 or self.opt.pascal and not self.takes_args()
        e = n
        hexes = [x.raw.hex() for x in c]
        i = 0
        if n > 2 and hexes[0] == "45" and hexes[1] == "55" and hexes[e - 1] == "4d":
            i, e = 1, e - 1                  # inc bp: an overlay's function (-Y: near, -Yo: far)
        self.marked = i == 1
        if e and hexes[e - 1] == "c9":
            e -= 1
            self.restores_sp = True
        else:
            if e and hexes[e - 1] == "5d":
                e -= 1
            if e and hexes[e - 1] == "8be5":
                e -= 1
                self.restores_sp = True
        huge = self.opt.model == "h"
        pops = []
        while e and hexes[e - 1] in ("5e", "5f") and len(pops) < 2:
            e -= 1
            pops.append(hexes[e])
        popped = bool(e) and hexes[e - 1] == "1f"
        if hexes[i] == "55" and len(c) > i + 1 and hexes[i + 1] == "8bec":
            i, self.framed = i + 2, True
        elif c[0].raw[0] == 0xC8:
            i, self.framed = 1, True
            self.locals = int.from_bytes(c[0].raw[1:3], "little")
        if i < len(c) and c[i].raw[:2] in (b"\x83\xec", b"\x81\xec"):
            self.locals = int.from_bytes(c[i].raw[2:], "little")
            i += 1
        while i < e and hexes[i] == "4c":
            self.locals += 1
            i += 1
        for push, pop, r in (("56", "5e", "si"), ("57", "5f", "di")):
            if pop in pops:
                if i < e and hexes[i] == push:
                    i += 1
                    self.saved.append(r)
                else:
                    self.problem = "the frame is not TCC's"
        if popped and i + 2 < e and hexes[i] == "1e" and c[i + 1].raw[0] == 0xB8 and \
                hexes[i + 2] == "8ed8" and any(
                    kind == "fix" and v[1] == "s" for _, _, kind, v in c[i + 1].parts):
            self.data = next(v[0][1] for _, _, kind, v in c[i + 1].parts if kind == "fix")
            i += 3                           # push ds; mov ax,the file's data; mov ds,ax
            e -= 1
            self.loads_ds = not huge         # the huge model's every function; else _loadds
        elif huge and popped:
            e -= 1
        if i > e:
            self.problem = "the frame is not TCC's"
            return
        self.body_end = c[e].start
        first = 6 if self.far else 4
        k = i
        loads = {}
        while k < e and c[k].raw[:2] in (b"\x8b\x76", b"\x8b\x7e") and \
                first <= c[k].raw[2] < 0x80 and len(loads) < 2:
            r = "si" if c[k].raw[1] == 0x76 else "di"
            old = list(loads.values())       # they are loaded in the order they are declared
            if r in loads or r not in self.saved or c[k].raw[2] in old or \
                    old and (c[k].raw[2] < old[0]) != self.left_first:
                break
            loads[r] = c[k].raw[2]
            k += 1
        j = k                                # other registers with parameters, before the check
        while j < e and c[j].raw[0] in (0x8A, 0x8B) and len(c[j].raw) == 3 and \
                c[j].raw[1] & 0xC7 == 0x46 and first <= c[j].raw[2] < 0x80:
            j += 1
        while j + 1 < e and c[j].raw[:2] == b"\xdd\x46" and c[j + 1].raw[:2] == b"\xd9\x5e" and \
                c[j].raw[2] == c[j + 1].raw[2] >= first:
            j += 2                           # f(x) float x; { }: x made a float of the double
        more = c[k:j] if self._check(c, j, e, huge) is not None else []
        k += len(more)
        chk = self._check(c, k, e, huge)
        k = k if chk is None else chk
        body = c[k:e]
        if chk is not None:
            for x in list(more):
                r = {0x76: "si", 0x7E: "di"}.get(x.raw[1]) if x.raw[0] == 0x8B else None
                if r in self.saved and r not in loads:
                    loads[r] = x.raw[2]
                    more.remove(x)
            body = more + c[k + 3:e]
            self.checked = True
        elif k > i:                          # a load may be a statement: r = parameter
            used = {v for x in body for _, _, kind, v in x.parts if kind == "frame"}
            targets = {v for x in body for _, _, kind, v in x.parts if kind == "br"}
            back = 0
            for x in reversed(c[i:k]):
                if x.raw[2] in used or x.start in targets:
                    back += 1
                    loads.pop("si" if x.raw[1] == 0x76 else "di")
                else:
                    break
            body = c[k - back:e]
            if len(loads) == 1 and body and body[0].raw[:2] in (b"\x8b\x76", b"\x8b\x7e") and \
                    body[0].raw[2] in loads.values():        # p = q = parameter
                body, loads = c[i:e], {}
        self.regparams = loads
        self.body = self.body0 = self.whole = body
        self.regparams0, self.temp, self.slots = dict(loads), 0, []
        self.temps, self.fshift = {}, []     # see reset(); places moved by cgen (lift.unshift)
        if self.opt.regs:
            self.regvars = set(self.saved)

    def foreign(self):
        """what shows that a function is not C that TCC compiled, but assembler (inline too) or
        another compiler's: [text], each with its first place.  Only what TCC has never been seen to
        make; none of it does not mean that TCC made the function (docs/DECOMPILER.md, "Not
        TCC's code")"""
        c, out = self.ins, []
        if not c:                            # an interrupt function ends in iret
            raw = dictlib.decode(self.ob.obj.segments[self.seg][self.start:self.end], self.start,
                                 self.ob.obj.fixups[self.seg])
            return [] if any(x.raw[0] == 0xCF for x in raw) else ["it has no ret"]
        text = [str(x.ins) for x in c]
        all_saved = text[-11:-1] == [
            "pop " + r for r in "es ds di si bp bx bx dx cx ax".split()]  # _saveregs

        def add(k, what):
            if not any(s.startswith(what + " (") for s in out):
                out.append(f"{what} (at {c[k].start - self.start:x}h)")
        for k, x in enumerate(c):
            t, m = text[k], x.ins.mnemonic
            after = text[k + 1] if k + 1 < len(c) else ""
            to = next((v for _, _, kind, v in x.parts if kind == "br"), None)
            if m in STRINGS or m in (iced_x86.Mnemonic.LOOPE, iced_x86.Mnemonic.LOOPNE,
                                     iced_x86.Mnemonic.JCXZ):
                add(k, t.split(" ")[0] if m not in STRINGS else t)
            elif m == iced_x86.Mnemonic.LOOP and to in self.index and not any(
                    re.search(r",cs:\[bx|^cmp .*cs:\[bx", s) for s in text[self.index[to]:k]):
                add(k, "a loop that is not a switch's")
            elif t.startswith("ret") and after:
                add(k, "a ret that is not at the end")
            elif t == "pop bp" and k and not re.match("ret|iret|dec bp|pop ", after):
                add(k, "the frame left before the end")
            elif t == "pop ds" and not (all_saved or self.loads_ds or self.model in "th"):
                add(k, "DS kept, which TCC does only in the huge model and for _loadds")
            elif self.model not in "th" and re.search(r"cs:\[[0-9A-F]+h?\]", t) and any(
                    kind == "fix" for _, _, kind, _ in x.parts):
                add(k, "a variable among the code")
            elif to is not None and not t.startswith("call") and to not in self.index and \
                    self.start <= to < self.end:
                add(k, "a jump to after its last ret")
            if t.startswith("ret") and not all_saved:
                j = k
                while j and text[j - 1].startswith("pop "):
                    j -= 1
                run = [s[4:] for s in text[j:k]]
                head = itertools.takewhile(lambda s: re.match(
                    "push |mov bp,sp|(sub|add|dec|inc) sp", s), text)
                kept = [r for r in run if r in ("ax", "bx", "dx", "es")]
                if kept:                     # else it is the end of an expression, (long)f() << 16
                    begun = set(head)
                    kept = [r for r in kept if f"push {r}" in begun]
                if kept:
                    add(k, ", ".join(kept).upper() + " kept, which TCC never does")
                elif "si" in run and "di" in run and run.index("si") < run.index("di"):
                    add(k, "SI taken back before DI")
        return out

    @staticmethod
    def _check(c, k, e, huge):
        """where the stack check begins, if it is at k (in the huge model two instructions before
        it load the segment of the limit), or None"""
        if huge and k + 3 < e and c[k + 2].raw[:3] == b"\x26\x39\x26":
            k += 2
        return k if k + 2 < e and c[k].raw.lstrip(b"\x26")[:2] == b"\x39\x26" and \
            c[k + 1].raw[0] in (0x72, 0x77) and c[k + 2].raw[0] in (0xE8, 0x9A) else None

    def reset(self):
        """undo what one reading of the registers changed"""
        self.body = self.body0 = self.whole
        self.regparams = dict(self.regparams0)
        self.temp, self.slots = 0, []        # frame that is no variable: at its bottom, places
        self.temps = {}                      # {where a switch keeps its value: bytes}

    def indirect(self, at):
        """does the instruction at `at` reach the frame through a register?"""
        k = self.index.get(at)
        return k is not None and self.ins[k].ins.memory_base != iced_x86.Register.BP and \
            self.ins[k].ins.memory_index != iced_x86.Register.BP

    def by_bx(self, at):
        """does the instruction at `at` reach its place by [bx] alone?"""
        k = self.index.get(at)
        return k is not None and self.ins[k].ins.memory_base == iced_x86.Register.BX and \
            self.ins[k].ins.memory_index == iced_x86.Register.NONE

    def settled(self, at):
        """did TCC wait for the 8087 after the number stored at `at`, before the 8086 goes on?  It
        does after d = d + e, and not after d += e.  1, -1 for no, 0 when the code does not tell"""
        for x in self.ins[self.index[at] + 1:]:
            if x.start in self.syncs:
                return 1
            if dictlib.esc(x):
                return 0
            if x.ins.memory_base != iced_x86.Register.NONE or x.ins.memory_displ_size or \
                    x.start >= self.body_end or x.raw[0] in (0xE8, 0x9A) or \
                    any(kind == "br" for _, _, kind, _ in x.parts):
                return -1
        return 0

    def next_to(self, a, b):
        """is the instruction at `b` the one after that at `a`?"""
        return a in self.index and self.index.get(b) == self.index[a] + 1

    def after(self, e, at):
        """is the instruction at `at` the one after those of the step e, which can be inc si; inc si?"""
        a, b = self.index.get(e.at), self.index.get(at)
        return a is not None and b is not None and (b == a + 1 or e.op == "pre" and b == a + 2 and
                                                    self.ins[a].raw == self.ins[a + 1].raw)

    def by_way_of_ax(self, at):
        """does the instruction at `at` store AX in a place, from where the one before it loaded
        something else into AX?"""
        k = self.index.get(at)
        if not k:
            return False
        a, b, mov = self.ins[k - 1].ins, self.ins[k].ins, iced_x86.Mnemonic.MOV
        return a.mnemonic == b.mnemonic == mov and a.op0_register == b.op1_register == \
            iced_x86.Register.AX and b.op1_kind == iced_x86.OpKind.REGISTER and \
            iced_x86.OpKind.REGISTER in (a.op1_kind, b.op0_kind)

    def handed_on(self, at, two):
        """the register that gets at once, by a mov, what the store at `at` wrote from another (one
        of two stores, for a long), or None"""
        k = self.index.get(at)
        lst = [x.ins for x in self.ins[k:k + 2 + two]] if k is not None else []
        reg = iced_x86.OpKind.REGISTER
        if len(lst) < 2 + two or any(i.mnemonic != iced_x86.Mnemonic.MOV or i.op1_kind != reg
                                     for i in lst) or lst[-1].op0_kind != reg or \
                lst[-1].op1_register not in [i.op1_register for i in lst[:-1]]:
            return None
        return lst[-1].op0_register

    def scaled(self, a, b, n):
        """how what the instruction at `a` loaded is multiplied by n before the one at `b`: True,
        by n at once, as an index is by the size of an element (exprpars.c:897-902); False, in
        two steps, i * 8 and then by the size; None, not known.  4 bits and more are shifted by
        CL, fewer one by one"""
        i, j = self.index.get(a), self.index.get(b)
        if i is None or j is None or j <= i:
            return None
        M, imm, by, ones = iced_x86.Mnemonic, {}, None, 0
        for x in self.ins[max(0, i - 8):j + 1]:
            y = x.ins
            r = iced_x86.RegisterExt.full_register(y.op0_register) if y.op_count else 0
            if y.mnemonic == M.MOV and y.op0_kind == iced_x86.OpKind.REGISTER:
                imm[r] = y.immediate(1) & 0xFFFF if y.op1_kind in (
                    iced_x86.OpKind.IMMEDIATE8, iced_x86.OpKind.IMMEDIATE16) else None
            elif x.start < a:
                continue
            elif y.mnemonic == M.SHL and y.op0_kind == iced_x86.OpKind.REGISTER:
                if y.op1_kind != iced_x86.OpKind.REGISTER:
                    ones += 1
                    if by is None and 1 << ones == n >= 16:
                        return False
                    if by and by << ones == n:
                        return False
                else:
                    k = imm.get(iced_x86.RegisterExt.full_register(iced_x86.Register.CL))
                    by, ones = 1 << k if k is not None and k < 16 else None, 0
            elif y.mnemonic == M.IMUL and y.op_count == 1 and \
                    y.op0_kind == iced_x86.OpKind.REGISTER:
                by, ones = imm.get(r), 0
            else:
                continue
            if by == n:
                return True
        return None

    def subtracts(self, at):
        """is the instruction at `at` a sub of a number from a register or a place?"""
        k = self.index.get(at)
        return k is not None and self.ins[k].ins.mnemonic == iced_x86.Mnemonic.SUB and \
            self.ins[k].ins.op1_kind in (iced_x86.OpKind.IMMEDIATE16, iced_x86.OpKind.IMMEDIATE8,
                                         iced_x86.OpKind.IMMEDIATE8TO16)

    def loaded_again(self, at):
        """is what the instruction at `at` loads loaded once more by the same one, with nothing
        between that changes the register or the place?  With -O TCC drops the second (peephole.c:
        168-174), unless the register held an expression's value and not the variable's"""
        k = self.index.get(at)
        if k is None or not self.opt.jumps:
            return False
        one, regs = self.ins[k], iced_x86.RegisterExt.full_register
        info = iced_x86.InstructionInfoFactory()
        mine = {regs(u.register) for u in info.info(one.ins).used_registers()
                if u.access in WRITES}
        ways = {v for x in self.ins for _, _, kind, v in x.parts if kind == "br"}
        for x in self.ins[k + 1:]:
            if x.start in ways:
                return False
            if x.raw == one.raw:
                return True
            i = info.info(x.ins)
            if x.ins.flow_control not in (iced_x86.FlowControl.NEXT,
                                          iced_x86.FlowControl.CONDITIONAL_BRANCH) or \
                    any(regs(u.register) in mine and u.access in WRITES
                        for u in i.used_registers()) or \
                    any(m.access in WRITES and (m.base != iced_x86.Register.BP or
                                                m.displacement == one.ins.memory_displacement)
                        for m in i.used_memory()):
                return False
        return False

    def by_halves(self, at):
        """is the offset that `at` loads that of a far pointer whose segment was put in another
        register just before, through ES: push es; mov es,[p+2]; mov ax,es; pop es; mov bx,[p]?
        So is the value of ++p read, whose high word is the operand's own (cgoper.c:238-241); that
        of p itself takes one les"""
        k = self.index.get(at, 0) - 1
        while k > 2 and self.ins[k].raw in (b"\x5b", b"\x07"):      # pop bx, pop es
            k -= 1
        return k > 0 and self.ins[k + 1].raw == b"\x07" and \
            re.fullmatch(r"mov [abcd]x,es", str(self.ins[k].ins)) is not None

    def pushed(self, at):
        """is the instruction at `at` a push?"""
        k = self.index.get(at)
        return k is not None and self.ins[k].ins.mnemonic == iced_x86.Mnemonic.PUSH

    def by_ax(self, at):
        """does the jump at `at` follow a comparison of ax?"""
        k = self.index.get(at, 0) - 1
        i = self.ins[k].ins
        return k >= 0 and i.mnemonic == iced_x86.Mnemonic.CMP and \
            i.op0_kind == iced_x86.OpKind.REGISTER and i.op0_register == iced_x86.Register.AX

    def is_les(self, at):
        k = self.index.get(at)
        return k is not None and 0xC4 in self.ins[k].raw[:2]

    # -- fixups

    def symbol(self, t, edge=False):
        return self.ob.locate(t, edge=edge)[0]

    def offset(self, t, edge=False):
        return self.ob.locate(t, edge=edge)[1]

    def segment(self, t):
        return ("seg", self.ob.segname(t))

    def callee(self, x):
        """the name of what a direct call calls, or None"""
        if x.raw[0] not in (0xE8, 0x9A):
            return None
        for _, _, kind, v in x.parts:
            if kind == "fix":
                name, off = self.ob.locate(v[0], code=True)
                return name if off == 0 else None
        return None

    def is_pascal(self, name):
        if name.startswith("sub_") and name in self.ob.funcs:
            return self.ob.funcs[name].left_first
        return not self.is_cdecl(name)

    def is_cdecl(self, name):
        return self.opt.is_cdecl(name) or name in self.capitals

    def takes_args(self):
        first = 6 if self.far else 4
        return any(kind == "frame" and v >= first for x in self.ins for _, _, kind, v in x.parts)

    def results(self):
        """the functions whose value the 8087 is left with: what follows the call uses it"""
        out, name, depth = set(), None, 0
        for x in self.ins:
            if any(kind == "br" for _, _, kind, _ in x.parts):
                name = None
            elif x.raw[0] in (0xE8, 0x9A):
                if name is not None and depth < 1 and "FTOL@" in str(self.callee(x)):
                    out.add(name)
                name, depth = self.callee(x), 0
            elif name is not None and dictlib.esc(x):
                need, net = fpu(x)
                if need > depth and "@" not in name:
                    out.add(name)
                    name = None
                depth += net
        return out

    def words_of(self, name):
        g = self.ob.funcs.get(name)
        return g.params if g is not None and not g.problem else None

    # -- switches

    def _entries(self, at, n=None):
        """the code addresses of a table at `at` (fixups to this segment, one after another)"""
        out = []
        fx = self.ob.fixat[self.seg]
        while n is None or len(out) < n:
            f = fx.get(at + 2 * len(out))
            if f is None or f.loc != "o" or f.target[0] not in "SG" or \
                    f.target[1] != self.seg or not self.start <= f.target[2] < self.end:
                break
            out.append(self.waits.get(f.target[2], f.target[2]))
        return out

    def jump_table(self, x):
        """[(index, target)] of `jmp cs:[bx+table]`"""
        if x.raw[:3] != b"\x2e\xff\xa7":
            return None
        t = next((v[0][2] for _, _, kind, v in x.parts if kind == "fix"), None)
        k = self.index[x.start]
        for y in self.ins[max(0, k - 3):k]:
            if y.raw[:2] in (b"\x83\xfb", b"\x81\xfb"):
                n = int.from_bytes(y.raw[2:], "little") + 1
                got = self._entries(t, n) if t is not None else []
                if len(got) == n:
                    return list(enumerate(got))
        return None

    def scan(self, code):
        """a switch by a table of values: code ends in `mov cx,n; mov bx,table`, what follows
        is the search -> (register or None, [(value, target)], default, end) or None"""
        if len(code) < 2 or code[-2].raw[0] != 0xB9 or code[-1].raw[0] != 0xBB:
            return None
        t = next((v[0][2] for _, _, kind, v in code[-1].parts if kind == "fix" and
                  v[0][0] in "SG" and v[0][1] == self.seg), None)
        if t is None:
            return None
        n = int.from_bytes(code[-2].raw[1:3], "little")
        k = self.index[code[-1].start] + 1
        s = self.ins[k:k + 8]
        if len(s) < 7:
            return None
        ops = [y.raw for y in s]
        tmp, wide = None, self.ins[k:k + 11]
        if len(wide) == 11 and ops[0] == b"\x2e\x8b\x07" and ops[1][0] == 0x3B and \
                ops[2][0] == 0x75 and wide[3].raw[:2] == b"\x2e\x8b" and wide[4].raw[0] == 0x3B:
            tmp = next((v for _, _, kind, v in s[1].parts if kind == "frame"), None)
            d = next((v for _, _, kind, v in wide[9].parts if kind == "br"), None)
            data = self.ob.obj.segments[self.seg]
            to = self._entries(t + 4 * n, n)
            if tmp is None or d is None or len(to) != n or wide[10].raw[:2] != b"\x2e\xff":
                return None
            self.temp = 4
            self.temps[tmp] = 4
            vals = [int.from_bytes(data[t + 2 * j:t + 2 * j + 2] +
                                   data[t + 2 * (n + j):t + 2 * (n + j) + 2], "little", signed=True)
                    for j in range(n)]
            return tmp, list(zip(vals, to)), d, wide[10].end
        if ops[0] == b"\x2e\x8b\x07" and ops[1][0] == 0x3B:     # mov ax,cs:[bx]; cmp ax,[bp-n]
            tmp = next((v for _, _, kind, v in s[1].parts if kind == "frame"), None)
            s = self.ins[k + 1:k + 8]
            if tmp is None or len(s) < 7:
                return None
            self.temp = 2                    # the frame has a word that is no variable
            self.temps[tmp] = 2
            ops = [ops[0][:1] + b"\x39\x07"] + [y.raw for y in s[1:]]
        if ops[0][:2] != b"\x2e\x39" or ops[1][0] != 0x74 or ops[2] != b"\x43" or \
                ops[3] != b"\x43" or ops[4][0] != 0xE2:
            return None
        reg = {0: "ax", 6: "si", 7: "di", 2: "dx", 1: "cx"}.get(ops[0][2] >> 3 & 7) \
            if tmp is None else tmp
        dflt = s[5]
        last = s[6]
        if last.raw[:2] != b"\x2e\xff" or dflt.raw[0] not in (0xEB, 0xE9):
            return None
        d = next(v for _, _, kind, v in dflt.parts if kind == "br")
        data = self.ob.obj.segments[self.seg]
        vals = [int.from_bytes(data[t + 2 * j:t + 2 * j + 2], "little", signed=True)
                for j in range(n)]
        to = self._entries(t + 2 * n, n)
        if len(to) != n:
            return None
        return reg, list(zip(vals, to)), d, last.end


class Object:
    """an object file; funcs {name: Func} in address order.

    strings: offsets in the file's data where a string surely begins, for an object put together
    from more than one file, whose strings are not all at the end; None: the object says it all.
    One that the object contradicts is left out, and notices says why.  home: the segment of the
    file's data, _DATA but in the huge model (own_data)"""

    def __init__(self, data, opts, strings=None, constants=None):
        self.opt = opts if isinstance(opts, Options) else Options(opts)
        self.obj = data if isinstance(data, dictlib.ObjFix) else dictlib.ObjFix(data)
        self.fixat = {s: {f.off: f for f in fs} for s, fs in self.obj.fixups.items()}
        self._marks = self._written = self._refs = self._results = None
        self._pools, self._floors, self._first, self._ways = {}, {}, {}, {}
        self._plain, self._own, self._wide = {}, {}, {}      # see plain(), own_data(), refs()
        self._kinds = None                   # see kind()
        self.ends, self.ended = {}, False    # {(segment, offset of a public): its size}, where it
        #                                      is known, and whether to go by it: see locate()
        self.groups = any(f.group for fs in self.obj.fixups.values() for f in fs)
        # under -Y the offset of a far function has a kind of its own (Fixup.far).  TCC names a
        # group in every model but huge: without one, a program made the object from an EXE, and
        # what it does not mark it may not know
        self.marked = self.opt.overlay and (self.opt.model == "h" or bool(self.obj.groups) or any(
            f.far for fs in self.obj.fixups.values() for f in fs))
        self.agreed = self.widths = None     # the types its functions share: cgen.agree
        self.records = None                  # the structs its functions share: cgen.records
        self.capitals = set()                # those of all its functions: Func.capitals
        self.words = {}                      # {pascal function of another file: words it takes}
        self.pubs = {}
        for name, (seg, off) in self.obj.publics.items():
            self.pubs.setdefault(seg, []).append((off, name))
        for lst in self.pubs.values():
            lst.sort()
        self.funcs, self.starts = {}, {}
        for seg, data in self.obj.segments.items():
            if len(data) and self._is_code(seg):
                self._split(seg)
        self.strings, self.notices = set(), []
        self.home = self.own_data(next((s for s, _ in self.starts), "_TEXT"))
        self.constants = {}                  # {offset in home: size}, those of the list
        if strings is not None:
            self._list(strings)
        for off, n in sorted(constants or ()):
            why = self._no_constant(off, n)
            if why:
                self.notices.append(f"no constant of {n} bytes at {off:#x} of {self.home}: {why}")
            else:
                self.constants[off] = n

    def is_cdecl(self, name):
        return self.opt.is_cdecl(name) or name in self.capitals

    def _list(self, strings):
        """strings: those of the given offsets that can be the start of a string"""
        home = self.home
        data = self.obj.segments.get(home, b"")
        n = len(data)
        for off in strings:
            if not 0 <= off < n:
                raise ValueError(f"string at {off:#x}: outside {home}, which has {n:#x} bytes")
        self.pool(home)                      # as without a list
        self.strings = set(strings)
        while True:                          # one that goes can leave another without its end
            bad = {off: why for off in sorted(self.strings) if (why := self._no_string(off))}
            self.notices += [f"no string at {off:#x} of {home}: {why}" for off, why in bad.items()]
            self.strings -= set(bad)
            if not bad:
                break
        for off in sorted(self.strings):
            e = self.piece(home, off)
            if self.listed(home, off) and any(data[e:self.after(home, off)]):
                self.notices.append(f"the string at {off:#x} of {home} is read up to its NUL: "
                                    f"nothing says whose the bytes at {e:#x} are")

    def _no_constant(self, off, n):
        """what the object has against a constant of n bytes at off of the file's data, or None"""
        home = self.home
        data, refs = self.obj.segments.get(home, b""), self.refs(home)
        if n not in (4, 8, 10):
            return "no number of the 8087 has that size"
        if not 0 <= off <= len(data) - n:
            return f"it is not in {home}"
        end = off + n
        name = next((s for o, s in self.pubs.get(home, ()) if off <= o < end), None)
        if name:
            return f"{name} is there"
        if any(s < end and data.find(b"\0", s) >= off for s in self.strings):
            return "a string of the list is there"
        if any(o < end and o + k > off for o, k in self.constants.items()):
            return "another of the list is there"
        if any(o < end and o + k > off for o, k in self.written(home).items()):
            return "it is written to"
        if any(f.off < end and f.off + f.size > off for f in self.obj.fixups.get(home, ())):
            return "there is an address in it"
        if n not in refs.get(off, ()):
            return "nothing reads a number of that size there"
        if any(h != n for h in refs[off]) or any(
                off < o < end or o < off < o + max((h for h in how if isinstance(h, int)),
                                                   default=0) for o, how in refs.items()):
            return "it is used as something else too"
        if not self.formed(data[off:end]):
            return "TCC keeps that number in another form"
        return None

    def _no_string(self, off):
        """what the object has against a string at off of the file's data, or None"""
        home = self.home
        data, how = self.obj.segments[home], self.refs(home).get(off, ())
        e = data.find(b"\0", off)
        name = next((n for o, n in self.pubs.get(home, ()) if off <= o <= max(e, off)), None)
        if name:
            return f"{name} is there"
        if not how:
            return "nothing points to it"
        if set(how) - set("acxd") or set(how) == {"c"}:
            return "it is used as a variable"
        if e < 0 or not self.text(data[off:e]):
            return "that is no text"
        if any(o <= e and o + k > off for o, k in self.written(home).items()):
            return "it is written to"
        if any(f.off <= e and f.off + f.size > off for f in self.obj.fixups.get(home, ())):
            return "there is an address in it"
        if self.variable(home, off):
            return "more than one thing points to it, or into it"
        return None

    def listed(self, seg, off):
        """is it given as the start of a string, away from those at the end?"""
        return seg == self.home and off in self.strings and off < self.pool(seg)

    def _is_code(self, seg):
        return seg.endswith("TEXT") or seg.endswith("_CODE") or seg == "CODE"

    def own_data(self, seg):
        """the segment of the data of the file whose code is in seg: _DATA, or what -zR says.  The
        huge model names it after the file, as it does the code's (segnames.c:233-241), and every
        function loads it into DS (frame.c:203): where the names do not go together it is what
        most of them load"""
        if seg not in self._own:
            name = seg[:-4] + "DATA" if self.opt.model == "h" else "_DATA"
            if self.opt.data:
                name = self.opt.data
            elif self.opt.model == "h" and (name not in self.obj.segments or
                                            not seg.endswith("_TEXT")):
                got = [f.data for f in self.funcs.values() if f.seg == seg and f.data]
                name = max(sorted(set(got)), key=got.count) if got else name
            self._own[seg] = name
        return self._own[seg]

    def lies_in(self, seg, sym):
        """is what a fixup calls a segment (segname) the one where a symbol is?"""
        if seg == sym:
            return True
        at = self.absolute(sym, 0) if seg.startswith("@") else None
        return at is not None and at[0] == seg[1:]

    def _split(self, seg):
        """the functions of a code segment: each public, and what a walk from ret to ret finds
        between them (a static function has no name)"""
        code, fx = self.obj.segments[seg], self.fixat[seg]
        names = {}
        for off, name in self.pubs.get(seg, ()):
            names.setdefault(off, name)
        p, cuts = 0, []
        while p < len(code):
            e = self._walk(code, seg, p, min([o for o in names if o > p] + [len(code)]))
            cuts.append((p, e))
            p = e
            while p < len(code) and p not in names and code[p] == 0 and p not in fx:
                p += 1
        for a, b in cuts:
            name = names.get(a, f"sub_{a:x}")
            f = Func.__new__(Func)
            self.funcs[name] = f
            self.starts[seg, a] = name
            f.__init__(self, name, seg, a, b)

    def plain(self, seg, a, b):
        """[Ins] of the code from a to b, as dictlib.decode gives them, each stretch decoded once.
        For reading only"""
        known = self._plain.setdefault(seg, [])
        for end, lst, at in known:
            if a in at and (b == end or b in at):
                return lst[at[a]:at.get(b)]
        lst = dictlib.decode(self.obj.segments[seg][a:b], a, self.obj.fixups[seg])
        known.append((b, lst, {x.start: k for k, x in enumerate(lst)}))
        return lst

    def _walk(self, code, seg, p, limit):
        """the end of the function at p: past its last ret and its tables"""
        far = p
        end = limit
        tables = []
        for x in self.plain(seg, p, limit):
            for _, _, kind, v in x.parts:
                if kind == "br" and x.start < v < limit:
                    far = max(far, v)
                if kind == "fix" and v[1] == "o" and not v[2] and v[0][0] in "SG" and \
                        v[0][1] == seg and x.end < v[0][2] < limit and \
                        (x.raw[0] == 0x2E or x.raw[0] == 0xBB):
                    tables.append(v[0][2])
            if x.raw[0] in (0xC3, 0xCB, 0xC2, 0xCA) and x.end > far:
                end = x.end
                break
        if tables:
            q = max(tables)
            fx = self.fixat[seg]
            while q < limit and q not in fx:     # a table of values comes before its targets
                q += 2
            while q < limit and q in fx and fx[q].target[1] == seg:
                q += 2
            end = max(end, q)
        return min(end, limit)

    def marks(self, seg):
        """the offsets of a segment where something begins, as far as the object shows: publics,
        and all that a fixup of the object points to; in order"""
        if self._marks is None:
            self._marks = {}
            for fs in self.obj.fixups.values():
                for f in fs:
                    if f.target[0] in "SG" and f.loc != "s":
                        self._marks.setdefault(f.target[1], set()).add(f.target[2])
            for name, (sg, off) in self.obj.publics.items():
                self._marks.setdefault(sg, set()).add(off)
            self._marks = {k: sorted(v) for k, v in self._marks.items()}
        return self._marks.get(seg, [])

    def after(self, seg, off):
        """where the thing at seg:off ends at the latest: the next mark, or the segment's end"""
        lst = self.marks(seg)
        k = bisect.bisect_right(lst, off)
        return lst[k] if k < len(lst) else len(self.obj.segments[seg])

    def results(self):
        """the functions that return a number of the 8087, as far as the object shows"""
        if self._results is None:
            self._results = set().union(*(f.results() for f in self.funcs.values()))
        return self._results

    def constant(self, seg, off, n):
        """could the n bytes at seg:off, that the 8087 reads, be a constant of the C?  TCC puts one
        where it puts strings, and nothing else touches it.  Not after the start of an array or a
        struct, which is indexed or has its address taken and is no text: that is a part of it.
        Nor before a variable.  For one of the list only the last counts, what the number is"""
        data, refs = self.obj.segments.get(seg, b""), self.refs(seg)
        if not self.formed(data[off:off + n]):
            return False
        if seg == self.home and self.constants.get(off) == n:
            return True
        if "BSS" in seg or not self.floor(seg) <= off <= len(data) - n or \
                not all(isinstance(h, int) for h in refs.get(off, ())):
            return False
        known = {o: set(how) - {"c"} for o, how in refs.items()}
        whole = sorted(o for o, how in known.items() if how & {"a", "d", "x", "n"})
        a = max((o for o in whole if o < off), default=None)
        return (a is None or self.alone(seg, a)) and \
            all(self.alone(seg, o) for o in whole if o > off) and \
            not any(o > off and "r" in how for o, how in known.items())

    @staticmethod
    def formed(raw):
        """would TCC keep a constant in these bytes?  What a float can hold it keeps as a float, and
        for 1 it has an instruction"""
        if len(raw) == 10:
            e = int.from_bytes(raw[8:], "little") & 0x7FFF
            return any(raw[:5]) or not 16383 - 126 < e < 16383 + 128
        if len(raw) == 8:
            v = abs(struct.unpack("<d", raw)[0])
            return not 2.0 ** -126 < v < 2.0 ** 128 or any(raw[:3]) or bool(raw[3] & 31)
        return raw != b"\0\0\x80\x3f"

    def alone(self, seg, off):
        """is the place at seg:off, indexed or with its address taken, a string that ends where the
        next thing begins?"""
        data, refs = self.obj.segments[seg], self.refs(seg)
        if set(refs[off]) - set("acdx"):
            return False
        e = data.find(b"\0", off)
        inside = "-d" in self.opt.list       # one string can be the end of another
        # a place behind the whole segment, of t[90] or &t[90], is where nothing begins
        end = min((o for o, how in refs.items() if (e if inside else off) < o <= len(data) and
                   set(how) != {"c"}), default=len(data))
        raw = data[off:end - 1]
        return e >= 0 and self.text(data[off:e]) and data[end - 1] == 0 and (
            e == end - 1 or self.text(raw) and max(raw) < 127)

    def written(self, seg):
        """{offset: size} of the places of a segment an instruction of the object writes to by
        their address: variables, not literals"""
        if self._written is None:
            self._written = {}
            info = iced_x86.InstructionInfoFactory()
            for f in self.funcs.values():
                for x in f.ins:
                    d = displaced(x)
                    t = next((v for o, _, kind, v in x.parts if kind == "fix" and o == d and
                              v[1] == "o" and v[0][0] in "SG"), None)
                    if t is None:
                        continue
                    for m in info.info(x.ins).used_memory():
                        if m.access in WRITES and m.displacement == x.ins.memory_displacement:
                            n = max(1, iced_x86.MemorySizeExt.size(m.memory_size))
                            at = self._written.setdefault(t[0][1], {})
                            at[t[0][2]] = max(n, at.get(t[0][2], 0))
        return self._written.get(seg, {})

    def named(self, sym):
        """is it a name in the object, a public or an external?  Not so sub_1a and @_DATA, by
        which the tools call what has none"""
        return sym in self.obj.publics or sym in self.obj.externals

    def kind(self, sym):
        """is a name of the object one of data or of code?  By where it is defined, or by a use of
        it: called; read, written, an address past its beginning or one together with DS; under -Y
        by the kind of the offset that goes with its segment (Fixup.far).  None if nothing tells"""
        if self._kinds is None:
            self._kinds = {}
            for f in self.funcs.values():
                fx = self.fixat[f.seg]
                far = {v[0][1] for x in f.ins for _, _, how, v in x.parts
                       if how == "fix" and v[0][0] == "E" and v[1] == "s"} if self.marked else ()
                for k, x in enumerate(f.ins):
                    ds = k and re.search("^push ds$|^mov .*,ds$", str(f.ins[k - 1].ins))
                    for o, _, how, v in x.parts:
                        if how == "fix" and v[0][0] == "E" and v[1] != "s":
                            if x.ins.is_call_near or x.ins.is_call_far or \
                                    x.start + o in fx and fx[x.start + o].far:
                                self._kinds[v[0][1]] = "code"
                            elif v[0][2] or ds or v[0][1] in far or \
                                    o == displaced(x) and x.ins.mnemonic != iced_x86.Mnemonic.LEA:
                                self._kinds.setdefault(v[0][1], "data")
        if sym in self.obj.publics:
            return "code" if self._is_code(self.obj.publics[sym][0]) else "data"
        return "code" if sym in self.funcs else self._kinds.get(sym)

    def refs(self, seg):
        """{offset: [how]} of the places of a data segment the object points to: a an address, x the
        base of an indexed place, n that of one of numbers of the 8087, r read, c compared
        with, d from data, and a size: a number the 8087 reads or writes"""
        if self._refs is None:
            self._refs = {}
            none = iced_x86.Register.NONE
            for s, fs in self.obj.fixups.items():
                for f in fs if not self._is_code(s) else ():
                    if f.target[0] in "SG" and f.loc != "s":
                        self._refs.setdefault(f.target[1], {}).setdefault(
                            f.target[2], []).append("d")
            for f in self.funcs.values():
                for x in f.ins:
                    for o, _, kind, v in x.parts:
                        if kind != "fix" or v[2] or v[1] == "s" or v[0][0] not in "SG" or \
                                self._is_code(v[0][1]):
                            continue
                        how = "c" if x.ins.mnemonic == iced_x86.Mnemonic.CMP else "a"
                        if o == displaced(x):
                            m = x.ins
                            how = "x" if m.memory_base != none or m.memory_index != none else "r"
                            if m.mnemonic == iced_x86.Mnemonic.LEA:
                                how = "a" if how == "r" else "x"
                            elif 0xD8 <= x.raw.lstrip(b"\x9b\x26\x2e\x36\x3e")[0] <= 0xDF:
                                how = "n" if how == "x" else iced_x86.MemorySizeExt.size(
                                    m.memory_size)
                        self._refs.setdefault(v[0][1], {}).setdefault(v[0][2], []).append(how)
                        k = v[0][1], v[0][2]
                        self._first[k] = min(f.start, self._first.get(k, f.start))
                        if how == "r":
                            self._wide[k] = max(self._wide.get(k, 0), iced_x86.MemorySizeExt.size(
                                x.ins.memory_size))
        return self._refs.get(seg, {})

    def floor(self, seg):
        """the lowest offset where a string of the C text can be.  TCC puts them (and the numbers
        for the 8087) after all the variables of the file, so not below a public, a place that is
        written to, or an address"""
        if seg not in self._floors:
            self._floors[seg] = max(
                [off + 1 for off, _ in self.pubs.get(seg, ())] +
                [off + n for off, n in self.written(seg).items()] +
                [f.off + f.size for f in self.obj.fixups.get(seg, ())] + [0])
        return self._floors[seg]

    def pool(self, seg):
        """where the strings begin, as far as the object shows; its length if nowhere.  From the end
        back, each place is one the code only takes the address of (once, but for -d), what is
        before it ends with a NUL, and the lowest is text.  Before the lowest there may be the end
        of a variable, but not two letters: that is the middle of a text, &title[6]"""
        if seg in self._pools:
            return self._pools[seg]
        data, floor, best = self.obj.segments.get(seg, b""), self.floor(seg), None
        merged = "-d" in self.opt.list
        end = len(data)
        for off, how in sorted(self.refs(seg).items(), reverse=True):
            if off < floor or "BSS" in seg or off >= len(data):
                break
            size = next((h for h in how if isinstance(h, int)), 0)
            if size:                         # a number: what comes before ends here
                if off + size > end:
                    break
                end = off
                continue
            if set(how) <= {"c"} or set(how) == {"x"} and off and data[off - 1]:
                continue
            if self.letter(seg, off) and off + 2 == end:     # "-"[0], among the strings
                end = off
                continue
            if set(how) - set("acxd") or data[end - 1] or self.variable(seg, off):
                break
            if merged and self.holder(seg, off) is not None and self.text(data[off:end - 1]):
                continue                     # -d: "bc" is the end of "abc"
            if off > 1 and all(32 <= c < 127 for c in data[off - 2:off]):
                break
            if self.text(data[off:end - 1]):
                best = off
            if off and data[off - 1]:        # the end of a variable, or of a number
                size = max((h for h in self.refs(seg).get(off - 4, []) + self.refs(seg).get(
                    off - 8, []) if isinstance(h, int)), default=0)
                if not size:
                    break
            end = off
        self._pools[seg] = len(data) if best is None else best
        return self._pools[seg]

    def letter(self, seg, off):
        """can the place at seg:off be a string of one letter that is only read, "-"[0]?  One place
        of the code reads its byte, and a NUL comes after it, which a char would not have"""
        data = self.obj.segments.get(seg, b"")
        return self.refs(seg).get(off) == ["r"] and self._wide.get((seg, off)) == 1 and \
            32 <= data[off] < 127 and data[off + 1:off + 2] == b"\0" and not self.opt.align

    @staticmethod
    def given(how):
        """is a place's address taken, and nothing but compared with besides?"""
        return bool(set(how) & set("ad")) and not set(how) - set("acd")

    def holder(self, seg, off):
        """the lowest place, only pointed to, of a text that runs on through seg:off, or None.
        Under -d both can be strings: TCC looks for a new one among those it has, and takes the
        end of one if it is there.  Without -d one of the two is no string"""
        data = self.obj.segments.get(seg, b"")
        a = max(data.rfind(b"\0", 0, off) + 1, self.floor(seg))
        return min((o for o, how in self.refs(seg).items() if a <= o < off and
                    self.given(how) and self.text(data[o:off]) and
                    not self.variable(seg, o)), default=None)

    def since(self, seg, a, b):
        """where the first function that points to a place from seg:a to b begins, or None"""
        return min((self._first[seg, o] for o in self.refs(seg)
                    if a <= o <= b and (seg, o) in self._first), default=None)

    def variable(self, seg, off):
        """does the object show that the text at seg:off is no string of the C?  Each string is
        there once for each time it is written, so nothing else points to it or into it.  Under
        -d a string that TCC finds in what it has is not written again: so none after this one
        is in it, and what points only to its end does not come before"""
        data, refs = self.obj.segments.get(seg, b""), self.refs(seg)
        e = data.find(b"\0", off)
        if e < 0:
            return True
        inside = [o for o, how in refs.items() if off < o <= e and self.given(how)]
        if "-d" not in self.opt.list:
            return bool(inside) or sum(h != "c" for h in refs.get(off, ())) > 1
        own = data[off:self.piece(seg, off)]
        if not self.listed(seg, off) and any(    # the list knows: a file after it can have it again
                o > off and not data[o - 1] and self.given(how) and
                data[o:self.piece(seg, o)] in own for o, how in refs.items()):
            return True
        a = data.rfind(b"\0", 0, off) + 1
        if any("d" in how for o, how in refs.items() if a <= o <= off):
            return False
        whole, end = self.since(seg, a, off), self.since(seg, off + 1, e)
        return None not in (whole, end) and end < whole

    def shares(self, seg, off, start, end):
        """does something else that is pointed to begin in seg:start to end, which would be what
        the string at seg:off holds past its first NUL?  Then it is not of the string.  Under -d
        it can be: TCC takes the end of a string it has for another, which is then not older"""
        first = self._first.get((seg, off)) if self.refs(seg) else None
        return any(start <= o < end and set(how) != {"c"} and (
            "-d" not in self.opt.list or first is not None and
            self._first.get((seg, o), first) < first) for o, how in self.refs(seg).items())

    @staticmethod
    def text(raw):
        """could it be a string somebody wrote?  An empty one too; not a table of numbers"""
        return not raw or raw[0] != 0 and all(
            32 <= c < 127 or c in (0, 7, 8, 9, 10, 12, 13, 27) or c > 127 for c in raw)

    def piece(self, seg, off):
        """where the string at seg:off of the pool ends, past its NUL; for a listed one, its first:
        what follows can be a variable that nothing points to"""
        data = self.obj.segments[seg]
        if self.listed(seg, off):
            return data.find(b"\0", off) + 1
        return min([o for o, how in self.refs(seg).items() if o > off and set(how) != {"c"} and
                    (not data[o - 1] or any(isinstance(h, int) for h in how))] + [len(data)])

    def apart(self, seg, off):
        """does the object show that seg:off is no part of the public before it?  It is a string, or
        what looks like one: text after a NUL, that the code only takes the address of.  Past the
        segment's end there is nothing else it could be: t[8] of int t[8]"""
        if off >= len(self.obj.segments.get(seg, b"")):
            return False
        if off >= self.pool(seg) or self.listed(seg, off) or \
                seg == self.home and off in self.constants:
            return True
        how, data = self.refs(seg).get(off, ()), self.obj.segments.get(seg, b"")
        if "BSS" in seg or not 0 < off < len(data) or not how or set(how) - set("ad") or \
                data[off - 1]:
            return False
        e = data.find(b"\0", off)
        return e - off > 1 and self.text(data[off:e])

    def beyond(self, seg, start, off):
        """is seg:off apart from the public at start, or past something that is?"""
        return self.apart(seg, off) or any(
            start < o < off and self.apart(seg, o) for o in self.refs(seg)) or \
            self.opt.model == "h" and self.other_way(seg, start, off)

    def ways(self, seg):
        """{offset: the ways the code of a huge model's object reaches it}, S by its segment and D
        by DS, which has the file's own; in the order of the offsets"""
        if seg not in self._ways:
            at = {}
            for f in self.funcs.values():
                for k, x in enumerate(f.ins):
                    for o, _, kind, v in x.parts:
                        if kind != "fix" or v[1] != "o" or v[0][0] not in "SG" or v[0][1] != seg:
                            continue
                        way = None
                        if o == displaced(x) and x.ins.mnemonic != iced_x86.Mnemonic.LEA:
                            way = {iced_x86.Register.ES: "S", iced_x86.Register.DS: "D"}.get(
                                x.ins.memory_segment)
                            if way == "D" and not x.ins.memory_base == x.ins.memory_index == \
                                    iced_x86.Register.NONE:
                                way = None   # t[i], by DS whatever was declared before t was
                                #              defined (constfld.c:629)
                        elif k:
                            last = f.ins[k - 1]
                            if re.search("^push ds$|^mov .*,ds$", str(last.ins)):
                                way = "D"
                            elif any(p[2] == "fix" and p[3][1] == "s" for p in last.parts):
                                way = "S"
                        if way:
                            at.setdefault(v[0][2], set()).add(way)
            self._ways[seg] = dict(sorted(at.items()))
        return self._ways[seg]

    def indexed_far(self, f, seg, start, end):
        """does this function of a huge model's object reach t[i] by the segment, for a t at
        start..end of the file's own data?  Once t is defined it is by DS (constfld.c:629), so the
        definition comes after the function"""
        for x in f.ins if self.opt.model == "h" else ():
            for o, _, kind, v in x.parts:
                if kind == "fix" and v[1] == "o" and v[0][0] in "SG" and v[0][1] == seg and \
                        start <= v[0][2] < end and o == displaced(x) and \
                        x.ins.memory_segment == iced_x86.Register.ES and \
                        not x.ins.memory_base == x.ins.memory_index == iced_x86.Register.NONE:
                    return True
        return False

    def other_way(self, seg, start, off):
        """does the code reach something from the public at start up to seg:off by its segment and
        the public by DS, or the other way about?  How is a thing of the whole variable, of what
        its declarations say (codepass.c:185-220), so that is another one"""
        first = None
        for o, ways in self.ways(seg).items():
            if start <= o <= off:
                if first is None:
                    first = ways
                elif not first & ways:
                    return True
        return False

    def func(self, name):
        for n in (name, "_" + name, name.upper()):
            if n in self.funcs:
                return self.funcs[n]
        raise KeyError(name)

    def locate(self, t, code=False, edge=False):
        """a fixup's target -> (symbol, offset from it).  A static or a string has no name: its
        symbol is its segment.  What is past a public is taken for part of it unless the object
        shows it is not; edge: it may be the public's end"""
        kind, name, off = t
        if kind == "E":
            return name, _s16(off)
        if kind == "S" and name == "code":   # a near call without a fixup
            seg = next(iter(s for s, _ in self.starts), None) if len(
                {s for s, _ in self.starts}) == 1 else None
            for s, a in self.starts:
                if a == off and (seg is None or s == seg):
                    return self.starts[s, a], 0
            return f"code+{off:x}", 1
        if (name, off) in self.starts:
            return self.starts[name, off], 0
        lst = self.pubs.get(name)
        if lst:
            best = [p for p in lst if p[0] <= off]
            if best and self.ended and off >= best[-1][0] + self.ends.get(
                    (name, best[-1][0]), 1 << 16):
                return "@" + str(name), off
            if best and (best[-1][0] == off or self._is_code(name) or
                         edge and (off == self.pool(name) or self.listed(name, off)) or
                         not self.beyond(name, best[-1][0], off)):
                return best[-1][1], off - best[-1][0]
        return "@" + str(name), off

    def segname(self, t):
        """what a fixup to a segment alone gives: the name of what is there; for that of the data of
        the file, in the huge model, "@" and its own, for many things are in it"""
        if self.opt.model == "h" and t[0] in "SG" and not self._is_code(t[1]) and t[2] == 0:
            return "@" + t[1]
        name, off = self.locate(t)
        return name

    def absolute(self, sym, off):
        """(segment, offset) of a symbol of this object plus off, or None"""
        if sym.startswith("@"):
            return sym[1:], off
        if sym in self.obj.publics:
            seg, o = self.obj.publics[sym]
            return seg, o + off
        if sym in self.funcs:
            f = self.funcs[sym]
            return f.seg, f.start + off
        return None


# mnemonic -> (values it needs on the 8087's stack, how many more there are after it)
_FPU = {iced_x86.Mnemonic.FLD: (0, 1), iced_x86.Mnemonic.FLD1: (0, 1),
        iced_x86.Mnemonic.FLDZ: (0, 1), iced_x86.Mnemonic.FILD: (0, 1),
        iced_x86.Mnemonic.FSTP: (1, -1), iced_x86.Mnemonic.FCOMP: (1, -1),
        iced_x86.Mnemonic.FCOMPP: (2, -2), iced_x86.Mnemonic.FNSTSW: (0, 0)}


def fpu(x):
    """(values an instruction of the 8087 needs on its stack, how many more there are after it)"""
    m = x.ins.mnemonic
    if m in _FPU:
        return _FPU[m]
    return (2, -1) if x.raw[-2:-1] == b"\xde" else (1, 0)     # faddp and its like


def displaced(x):
    """the place in an instruction of its memory operand's address, or None: a fixup elsewhere in
    it is a value (`mov word ptr [p],offset text` has both)"""
    if x.ins is None or not x.ins.memory_displ_size or not x.fields:
        return None
    return x.fields[0][0]


def _s16(v):
    return v - 0x10000 if v >= 0x8000 else v


# ---- the comparison ----

class Real(int):
    """the size of a number that the 8087 reads"""


class Compare:
    """compares a compiled function (Object b, Func g) with the original (Object a, Func f).
    names: {name in the compiled object: (symbol, offset)}, the places of the original that have
    no name there (statics) and the names the C gives them

    What has a name in the original is compared by it, letter by letter: the linker joins by
    name.  What the C does not name (a string, the values a local array
    or struct begins with, a number of the 8087) is compared by content with the original's data
    at the same place of the code, on every byte the code shows it uses: see literal().
    alone: the C is of this function alone, so a variable that it gives a place itself, `int n;`
    and not `extern int n;`, has to hold what the original's holds: nothing else says it"""

    def __init__(self, a, f, b, g, names, alone=False):
        self.a, self.f, self.b, self.g, self.names = a, f, b, g, names
        self.alone, self.whole = alone, {}
        self.uses, self.grouped = self._uses(), set()
        self.pairs, self.placed, self._strays = [], [], None
        self.x = self._tokens(a, f, self._orig)
        self.y = self._tokens(b, g, self._mine)

    def _tokens(self, ob, f, resolve):
        """[(raw with the fixups and jumps out, [targets])], one an instruction, then one for
        what follows the code (switch tables)"""
        out = []
        code = ob.obj.segments[f.seg]
        end = f.ins[-1].end if f.ins else f.end
        for x in ob.plain(f.seg, f.start, end):
            raw, tg = bytearray(x.raw), []
            for o, s, kind, v in x.parts:
                self.now = x, o
                if kind == "fix":
                    raw[o:o + s] = bytes(s)
                    fx = ob.fixat[f.seg].get(x.start + o)
                    tg.append((o, self._sort(fx) if fx else "r" if v[2] else v[1]) +
                              resolve(v[0], v[1], f))
                    if fx is not None and fx.group and o != displaced(x):
                        self.grouped.add((ob is self.b, x.start, o))
                elif kind == "br":           # the jump's length counts, its place is relative
                    tg.append((o, "j", v - f.start))
            out.append((bytes(raw), tuple(tg), x.start))
        p, fx, self.now = end, ob.fixat[f.seg], None
        while p < f.end:
            t = fx.get(p)
            if t is not None:
                out.append((bytes(t.size), ((0, self._sort(t)) + resolve(t.target, t.loc, f),), p))
                p += t.size
            else:
                out.append((bytes(code[p:p + 1]), (), p))
                p += 1
        return out

    def _sort(self, f):
        """the kind of a fixup, a part of what has to be the same: a segment, an offset, both; from
        the place itself (r); and under -Y the offset of a far function (F), which a variable's or
        a near function's is not (omfwrite.c:491-496).  That one does not count if the original is
        made from an EXE and marks none (Object.marked)"""
        return "r" if f.rel else "F" if f.far and self.a.marked else f.loc

    def _uses(self):
        """{(address in g, place in it): how many bytes} of the unnamed data an instruction of
        the compiled function reads by its address, or gives to the copying helper with a count
        in CX"""
        out = {}
        ins = self.g.ins
        for k, x in enumerate(ins):
            at = [o for o, _, kind, v in x.parts if kind == "fix" and v[1] == "o" and not v[2]]
            d = displaced(x)
            if d in at and x.ins.memory_base == x.ins.memory_index == iced_x86.Register.NONE:
                n = iced_x86.MemorySizeExt.size(x.ins.memory_size)
                if n:
                    out[x.start, d] = Real(n) if dictlib.esc(x) else n
            at = [o for o in at if o != d]
            if not at:
                continue
            n = None
            for y in ins[max(0, k - 6):k + 7]:
                if y.raw[0] == 0xB9 and not any(p[2] == "fix" for p in y.parts):
                    n = int.from_bytes(y.raw[1:3], "little")
                if y.start > x.start and y.raw[0] in (0xE8, 0x9A):
                    if n and "SCOPY@" in (self.g.callee(y) or ""):
                        out[x.start, at[0]] = n
                    break
                if y.start < x.start and y.raw[0] in (0xE8, 0x9A, 0xEB, 0xE9):
                    n = None
        return out

    def _orig(self, t, loc, f):
        return self._canon(self.a, t, loc, f)

    def _canon(self, ob, t, loc, f):
        if t[0] in "SG" and t[1] in (f.seg, "code") and f.start <= t[2] < f.end:
            return "self", t[2] - f.start
        sym, off = ob.locate(t)
        if loc == "s":
            off = 0
        at = ob.absolute(sym, off)
        if at is not None:
            return ("at",) + ((at[0], "seg") if loc == "s" else self._wrap(at))
        return "ext", sym, off

    @staticmethod
    def _wrap(at):
        """a place of a segment: its offset has 16 bits, so the four bytes below a table at 0,
        t[i - 1], are at 0FFFCh in the original's fixup and at 0 - 4 by the C's name for it"""
        return at[0], at[1] & 0xFFFF

    def _mine(self, t, loc, f):
        if t[0] in "SG" and t[1] in (f.seg, "code") and f.start <= t[2] < f.end:
            return "self", t[2] - f.start
        if loc == "s" and self.b.opt.model == "h" and t[0] in "SG" and t[2] == 0 and \
                t[1] == self.b.own_data(f.seg):      # the file's own data: the original's
            return "at", self.a.own_data(self.f.seg), "seg"
        sym, off = self.b.locate(t)
        if loc == "s":
            off = 0
            if sym.startswith("@"):          # a segment of the file, by its name
                return "at", sym[1:], "seg"
        if not sym.startswith("@") and not self.b.named(sym):
            return "static", sym, off        # nothing says which of the original's it is
        s, o = (sym, 0) if self.a.named(sym) else self.names.get(sym, (None, 0))
        if s is not None:
            at = self.a.absolute(s, o + off)
            if at is not None and loc != "s" and self.now and not self.a.named(s):
                self.placed.append((*self.a.absolute(s, o), self.now[0].start))
            if at is not None and loc != "s" and o + off and self.a.named(s) and \
                    self._past(*at, self.a.absolute(s, 0)[1]):
                return "past", s, o + off    # a string's place, by the name of something else
            if at is not None and loc != "s" and (
                    not self.a.named(s) and self._text(*at) or
                    self.alone and not self._held(sym, *self.a.absolute(s, o))):
                return "past", s, o + off    # a variable for a string, or with other bytes
            if at is not None:
                return ("at",) + ((at[0], "seg") if loc == "s" else self._wrap(at))
            return "ext", s, (o + off if loc != "s" else 0)
        if sym.startswith("@"):              # a literal of the C: compared by what it holds
            return "text", sym[1:], off
        return "ext", sym, off

    def _text(self, seg, off):
        """does the object show that the unnamed place is a string of the C?  Then a variable that
        the C has for it, static or not, does not say what is there.  Under -d a variable can lie
        among the strings"""
        a = self.a
        return "BSS" not in seg and "-d" not in a.opt.list and a.pool(seg) <= off < len(
            a.obj.segments[seg]) and a.given(a.refs(seg).get(off, ())) and \
            not a.variable(seg, off)

    def _held(self, sym, seg, off):
        """a variable that the C itself gives a place, sym: are its bytes, up to the next thing of
        the compiled file, those of the original's at seg:off, addresses too?  One that is only
        declared says nothing of them"""
        at = self.b.obj.publics.get(sym)
        if at is None or self.b._is_code(at[0]):
            return True
        if sym not in self.whole:
            self.whole[sym] = True           # one that points to itself
            now, self.now = self.now, None
            n = min(self.b.after(*at), min((o for o, _ in self.b.pubs.get(at[0], ()) if o > at[1]),
                                           default=1 << 17)) - at[1]
            self.whole[sym] = self.data(seg, off, *at, n)
            self.now = now
        return self.whole[sym]

    def _past(self, seg, off, start):
        """does the object show that seg:off is out of the public at start?  The end of a variable,
        which a pointer is compared with, may be where the strings begin"""
        a, (x, o) = self.a, self.now or (None, None)
        if off < start:
            return False
        if seg == a.home and off in a.constants:
            return True
        if x is not None and x.ins.mnemonic == iced_x86.Mnemonic.CMP and (
                off == a.pool(seg) or a.listed(seg, off)):
            return False
        if x is not None and o == displaced(x) and off < len(a.obj.segments[seg]) and \
                not x.ins.memory_base == x.ins.memory_index == iced_x86.Register.NONE:
            return (off >= a.pool(seg) or a.listed(seg, off)) and \
                not a.obj.segments[seg][off - 1]
        return a.beyond(seg, start, off)

    def _alike(self, p, q):
        """are two instructions the same: bytes, and what each fixup points to?  An address in
        DGROUP, where data is, is not one in a segment of its own, a function's.  The other way
        round does not count: an object made from a program has lost what the groups were"""
        if any((False, p[2], s[0]) in self.grouped and (True, q[2], t[0]) not in self.grouped
               for s, t in zip(p[1], q[1])):
            return False
        return p[0] == q[0] and len(p[1]) == len(q[1]) and all(
            s == t or self.literal(s, t, self.uses.get((q[2], t[0]))) for s, t in zip(p[1], q[1]))

    def literal(self, s, t, n=None, deep=0):
        """may t, unnamed data of the compiled file, stand for the original's place s?  With n
        (the code reads or copies n bytes) the n bytes have to be the same.  Without, the code
        only takes the address, of a string: then all of the compiled file's string has to be
        there, and the original's place must not show that it is something else: a public or
        anything before one, a variable (no value of its own, or written by its address), or more
        than that string before the next thing the object points to"""
        if s[:2] != t[:2] or s[2] != "at" or t[2] != "text" or s[4] == "seg" or deep > 4:
            return False
        seg, off, seg2, off2 = s[3], s[4], t[3], t[4]
        p, q = self.a.obj.segments.get(seg), self.b.obj.segments.get(seg2)
        if p is None or q is None or not 0 <= off < len(p) or not 0 <= off2 < len(q) or \
                "BSS" in seg or "BSS" in seg2 or \
                any(at == off for at, _ in self.a.pubs.get(seg, ())):
            return False
        size, listed = n, self.a.listed(seg, off)
        if n is None and (off < self.a.floor(seg) and not listed or self.a.variable(seg, off)):
            return False
        if n is None:
            e = q.find(b"\0", off2)
            if e < 0:
                return False
            size = max(e + 1, off2 + len(q[off2:self.b.after(seg2, off2)].rstrip(b"\0"))) - off2
            if any(p[off + size:self.a.after(seg, off)]) and not listed:
                return False
            if self.a.shares(seg, off, off + e + 1 - off2, off + size):
                return False
        if any(at < off + size and at + k > off for at, k in self.a.written(seg).items()):
            return False
        if isinstance(n, Real) and not self.a.constant(seg, off, n):
            return False                     # a variable, by where it is or how it is kept
        if not self.data(seg, off, seg2, off2, size, deep):
            return False
        if n == 1 and not isinstance(n, Real):       # "-"[0]: a letter is read, all is there
            s = q[off2:self.b.after(seg2, off2)].rstrip(b"\0")
            if p[off:off + len(s) + 1] != q[off2:off2 + len(s) + 1]:
                return False
        self.pairs.append(((seg, seg2), off, off2, size, n))
        return True

    def data(self, seg, off, seg2, off2, n, deep=0):
        """are n bytes of data the same in both objects, their fixups too?"""
        p, q = self.a.obj.segments[seg][off:off + n], self.b.obj.segments[seg2][off2:off2 + n]
        if len(p) != n or len(q) != n:
            return False
        fp = {o - off: f for o, f in self.a.fixat[seg].items() if off - f.size < o < off + n}
        fq = {o - off2: f for o, f in self.b.fixat[seg2].items() if off2 - f.size < o < off2 + n}
        if set(fp) != set(fq):
            return False
        skip = set()
        for o, f in fp.items():
            g = fq[o]
            s = (0, self._sort(f)) + self._orig(f.target, f.loc, self.f)
            t = (0, self._sort(g)) + self._mine(g.target, g.loc, self.g)
            if f.size != g.size or f.group and not g.group or \
                    s != t and not self.literal(s, t, None, deep + 1):
                return False
            skip |= set(range(o, o + f.size))
        return all(p[k] == q[k] for k in range(n) if k not in skip)

    def strays(self):
        """the instructions whose unnamed data is right by itself but not next to the others',
        one for each two that do not agree.  What the C does not name lies in the original as in
        the compiled file: one place is one place, two are two, and what is a part of something
        is the same part of it.  And no string comes before a variable, but for a listed one:
        the object says that of files put together, and a constant after it may be read as one"""
        if self._strays is None:
            got, out, last = {}, [], []
            for p, q in zip(self.x, self.y):
                self.pairs = []
                self._alike(p, q)
                for new in self.pairs:
                    got.setdefault(new, p[2])
                if last and self.pairs and self._torn(last[-1], self.pairs[-1]):
                    out.append(p[2])         # the halves of one value, from two places
                last = self.pairs
            seen = list(got)
            for k, v in enumerate(seen):
                out += [got[v] for u in seen[:k] if self._cross(u, v, seen)]
            at = {q[2]: p[2] for p, q in zip(self.x, self.y)}
            for seg, off, start in dict.fromkeys(self.placed):
                out += [at.get(start, self.x[-1][2]) for v in seen if v[0][0] == seg and
                        v[1] <= off and (not v[4] and not self.a.listed(seg, v[1]) or
                                         off < v[1] + v[3])]
            self._strays = sorted(out)
        return self._strays

    @staticmethod
    def _torn(u, v):
        """do two instructions, one after the other, read words that lie together in the compiled
        file and not in the original?"""
        return u[4] in (1, 2) and v[4] in (1, 2) and u[0] == v[0] and \
            v[2] - u[2] in (u[4], -v[4]) and v[1] - u[1] != v[2] - u[2]

    def _cross(self, u, v, seen):
        """do two pairs of places (segments, the original's, the compiled file's, size, count)
        share bytes in one file, and not the same ones in the other?  -d can do that to two
        strings: which of them is the end of another depends on what the file had before"""
        if u[0] != v[0] or u[1] - u[2] == v[1] - v[2]:
            return False
        orig = u[1] < v[1] + v[3] and v[1] < u[1] + u[3]
        mine = u[2] < v[2] + v[3] and v[2] < u[2] + u[3]
        if not orig and not mine:
            return False
        if "-d" not in self.a.opt.list or u[4] or v[4] or orig and mine or u[3] == v[3]:
            return True
        k = 1 if orig else 2
        if u[k] + u[3] != v[k] + v[3]:
            return True
        long, short = (u, v) if u[3] > v[3] else (v, u)
        # apart in the compiled file: the long one was there before, in a function or a variable;
        # in the original: the short one was there, before the long one
        return not self._early(long, seen) if orig else \
            short[1] > long[1] or not self._early(short, seen)

    def _early(self, u, seen):
        """does something before the function point to the string at u's place, or to one that it
        is the end of?"""
        seg, off = u[0][0], u[1]
        a = self.a.obj.segments[seg].rfind(b"\0", 0, off) + 1
        since = self.a.since(seg, a, off)
        if since is not None and since < self.f.start:
            return True
        return any(f.target[0] in "SG" and f.target[1] == seg and a <= f.target[2] <= off and
                   not any(v[4] and v[0][0] == s and v[1] <= f.off < v[1] + v[3] for v in seen)
                   for s, fs in self.a.obj.fixups.items() if not self.a._is_code(s)
                   for f in fs)

    def alike(self):
        return len(self.x) == len(self.y) and all(self._alike(p, q)
                                                  for p, q in zip(self.x, self.y))

    def same(self):
        return self.alike() and not self.strays()

    def ops(self):
        """difflib's opcodes over the instructions, jumps by opcode only"""
        import difflib

        def key(tok):
            raw, tg, _ = tok
            if tg and tg[-1][1] == "j":
                n = raw[0]
                if len(raw) > 2 and raw[0] == 0x0F:
                    n = raw[1]
                return ("j", 0xEB if n == 0xE9 else n)
            return raw, tuple(t if t[2] != "text" else ("text",) for t in tg)
        x, y = [key(t) for t in self.x], [key(t) for t in self.y]
        # an unnamed thing of the C counts as the original's place it can stand for
        mine = {(t, self.uses.get((v[2], t[0]))) for v in self.y for t in v[1] if t[2] == "text"}
        for k, t in enumerate(self.x):
            if any(s[2] == "at" for s in t[1]):
                x[k] = (t[0], tuple(("text",) if s[2] == "at" and any(
                    self.literal(s, u, n) for u, n in mine) else s for s in t[1]))
        return difflib.SequenceMatcher(None, x, y, autojunk=False).get_opcodes()

    def score(self):
        """(bytes that differ, the original's address where they first do, [(orig from, to)]
        ranges that differ); 0 bytes only if same()"""
        if self.alike():
            out = self.strays()
            return len(out), out[0] if out else None, [(p, p + 1) for p in dict.fromkeys(out)]
        n, first, where = 0, None, []
        for op, i1, i2, j1, j2 in self.ops():
            if op == "equal":
                continue
            p = sum(len(t[0]) for t in self.x[i1:i2])
            q = sum(len(t[0]) for t in self.y[j1:j2])
            n += max(p, q)
            at = self.x[i1][2] if i1 < len(self.x) else self.x[-1][2]
            if first is None:
                first = at
            e = self.x[i2 - 1][2] + len(self.x[i2 - 1][0]) if i2 > i1 else at
            where.append((at, e))
        if n == 0:                           # only a jump's length or place differs
            for p, q in zip(self.x, self.y):
                if not self._alike(p, q):
                    n, first = 1, p[2]
                    where.append((first, first + len(p[0])))
                    break
            else:
                n, first = 1, self.x[-1][2]
        return n, first, where
