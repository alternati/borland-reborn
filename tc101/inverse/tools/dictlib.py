"""The inverse dictionary's common part (docs/DICTIONARY.md): an OMF reader that keeps each
fixup's target, the cut of a function into prologue, body and epilogue, and the normalisation
of a run of instructions into the four keys the dictionary is queried by.

Needs iced-x86 (to decode instructions); the probes do not."""
import bisect
import hashlib
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from probe import _idx  # noqa: E402

import iced_x86  # noqa: E402

_FIXSIZE = {0: 1, 1: 2, 2: 2, 3: 4, 4: 1, 5: 2, 9: 2, 11: 6, 13: 4}
_LOC = {0: "b", 1: "o", 2: "s", 3: "p", 4: "h", 5: "o", 9: "o", 11: "p", 13: "p"}


class Fixup:
    __slots__ = ("off", "size", "loc", "rel", "target", "group", "far")

    def __init__(self, off, size, loc, rel, target, group=None, far=False):
        self.off, self.size, self.loc, self.rel, self.target = off, size, loc, rel, target
        self.group = group                   # is the offset one in a group (DGROUP: data)?
        self.far = far                       # the offset of a far function under -Y: the linker
        #                                      may give that of its stub (omfwrite.c:491-496)


class ObjFix:
    """segments {name: bytearray}, fixups {name: [Fixup]}, publics {name: (seg, off)},
    externals (EXTDEF and COMDEF names in index order).  A fixup's target is ('E', name,
    value), ('S', segment, value) or ('G', group, value), value being the offset the bytes
    hold (plus the fixup's displacement): so each distinct address is one target, whether the
    variable is an extern (a long's high word is name+2) or in this file's segment.
    locals {(segment, offset)}: the static functions that have a name (LPUBDEF: under -Y, those
    called before their definition, or whose address is taken)"""
    def __init__(self, d):
        lnames, segs, grps = [""], [], []
        self.segments, self.fixups, self.publics, self.externals = {}, {}, {}, []
        self.locals, self.groups = set(), grps
        threads = {}
        last = None
        p = 0
        while p + 3 <= len(d):
            t = d[p]
            n = struct.unpack_from("<H", d, p + 1)[0]
            b = d[p + 3:p + 3 + n - 1]
            p += 3 + n
            if t == 0x96:
                i = 0
                while i < len(b):
                    lnames.append(b[i + 1:i + 1 + b[i]].decode("latin1"))
                    i += 1 + b[i]
            elif t in (0x98, 0x99):
                attr, i = b[0], 1
                if attr >> 5 == 0:
                    i += 3
                length = struct.unpack_from("<H", b, i)[0]
                sn, _ = _idx(b, i + 2)
                segs.append(lnames[sn])
                self.segments[lnames[sn]] = bytearray(length)
                self.fixups[lnames[sn]] = []
            elif t == 0x9A:
                gn, _ = _idx(b, 0)
                grps.append(lnames[gn])
            elif t in (0xA0, 0xA1):
                si, i = _idx(b, 0)
                off = struct.unpack_from("<H", b, i)[0]
                chunk = b[i + 2:]
                self.segments[segs[si - 1]][off:off + len(chunk)] = chunk
                last = (segs[si - 1], off)
            elif t in (0x90, 0x91, 0xB6, 0xB7):
                _, i = _idx(b, 0)
                s, i = _idx(b, i)
                if s == 0:
                    i += 2
                while i < len(b):
                    ln = b[i]
                    name = b[i + 1:i + 1 + ln].decode("latin1")
                    i += 1 + ln
                    off = struct.unpack_from("<H", b, i)[0]
                    _, i = _idx(b, i + 2)
                    if t >= 0xB6:
                        self.locals.add((segs[s - 1] if s else None, off))
                    else:
                        self.publics[name] = (segs[s - 1] if s else None, off)
            elif t in (0x8C, 0xB0):
                i = 0
                while i < len(b):
                    ln = b[i]
                    self.externals.append(b[i + 1:i + 1 + ln].decode("latin1"))
                    i += 1 + ln
                    _, i = _idx(b, i)
                    if t == 0xB0:
                        kind = b[i]
                        i += 1
                        for _ in range(1 if kind == 0x62 else 2):
                            i += {0x81: 3, 0x84: 4, 0x88: 5}.get(b[i], 1)
            elif t in (0x9C, 0x9D):
                i = 0
                while i < len(b):
                    c = b[i]
                    if not c & 0x80:                       # THREAD
                        meth = (c >> 2) & 7
                        i += 1
                        idx = None
                        if meth < 3:
                            idx, i = _idx(b, i)
                        if not c & 0x40:
                            threads[c & 3] = (meth & 3, idx)
                        continue
                    loc = (c >> 2) & 0xF
                    rel = not c & 0x40
                    off = ((c & 3) << 8) | b[i + 1]
                    i += 2
                    fd = b[i]
                    i += 1
                    group = (fd >> 4) & 7 == 1 if not fd & 0x80 else None
                    if not fd & 0x80 and ((fd >> 4) & 7) < 3:
                        _, i = _idx(b, i)
                    if fd & 0x08:
                        meth, idx = threads.get(fd & 3, (3, None))
                    else:
                        meth, idx = fd & 3, None
                        if meth < 3:
                            idx, i = _idx(b, i)
                    disp = 0
                    if not fd & 0x04:
                        disp = struct.unpack_from("<H", b, i)[0]
                        i += 2
                    if last is None:
                        continue
                    sname, base = last
                    size = _FIXSIZE.get(loc, 2)
                    data = self.segments[sname]
                    at = base + off
                    held = int.from_bytes(data[at:at + 2], "little") if size >= 2 else data[at]
                    if meth == 2:
                        target = ("E", self.externals[idx - 1] if idx else "?",
                                  (held + disp) & 0xFFFF if loc != 3 else 0)
                    elif meth == 0:
                        target = ("S", segs[idx - 1], (held + disp) & 0xFFFF)
                    elif meth == 1:
                        target = ("G", grps[idx - 1], (held + disp) & 0xFFFF)
                    else:
                        target = ("?", meth, idx)
                    self.fixups[sname].append(Fixup(at, size, _LOC.get(loc, str(loc)), rel, target,
                                                     group, loc == 5))
            if t in (0x8A, 0x8B):
                break
        for lst in self.fixups.values():
            lst.sort(key=lambda f: f.off)

    def functions(self, segsuffix="TEXT"):
        """{public name: (segment, start, end)} for the code publics, each to the next"""
        if getattr(self, "_funcs", None) is None:
            out, byseg = {}, {}
            for name, (seg, off) in self.publics.items():
                if seg:
                    byseg.setdefault(seg, []).append((off, name))
            for seg, lst in byseg.items():
                if not seg.endswith(segsuffix):
                    continue
                lst.sort()
                offs = sorted({o for o, _ in lst})
                nxt = dict(zip(offs, offs[1:] + [len(self.segments[seg])]))
                for off, name in lst:
                    out[name] = (seg, off, nxt[off])
            self._funcs = out
        return self._funcs


# ---- instructions ----

class Ins:
    """one instruction: start (offset in its segment), raw bytes and its marked parts, each
    (first byte, size, kind, value): kind 'fix' (value the target, and loc/rel), 'frame'
    (value the signed BP displacement), 'imm' (value the bytes), 'br' (value the target)"""
    __slots__ = ("start", "raw", "parts", "_text", "ins", "fields", "cc", "gap")

    def __init__(self, start, raw, parts, text, ins=None, fields=()):
        self.start, self.raw, self.parts, self._text, self.ins = start, raw, parts, text, ins
        self.fields = fields                 # (offset, size) of displacement and immediates
        self.cc = None                       # fuse(): the opcode of the short jump it stands for
        self.gap = 0                         # bytes after it that say nothing: waited()

    @property
    def text(self):
        return self._text or _FMT.format(self.ins)

    @property
    def end(self):
        return self.start + len(self.raw) + self.gap


_FMT = iced_x86.Formatter(iced_x86.FormatterSyntax.MASM)


def decode(code, origin=0, fixups=()):
    """code bytes at segment offset origin -> [Ins]; fixups: Fixup list of the segment"""
    fx = {}
    for f in _within(fixups, origin, origin + len(code)):
        fx[f.off] = f
    dec = iced_x86.Decoder(16, bytes(code), ip=origin)
    out = []
    for ins in dec:
        a = ins.ip
        raw = bytes(code[a - origin:a - origin + ins.len])
        parts = []
        taken = set()
        for k in range(a, a + ins.len):
            f = fx.get(k)
            if f:
                parts.append((k - a, f.size, "fix", (f.target, f.loc, f.rel)))
                taken.update(range(k - a, k - a + f.size))
        co = dec.get_constant_offsets(ins)
        fields = tuple((o, s) for o, s in ((co.displacement_offset, co.displacement_size),
                                            (co.immediate_offset, co.immediate_size),
                                            (co.immediate_offset2, co.immediate_size2)) if s)
        if co.has_displacement and co.displacement_offset not in taken:
            o, s = co.displacement_offset, co.displacement_size
            if ins.memory_base == iced_x86.Register.BP:
                v = int.from_bytes(raw[o:o + s], "little", signed=True)
                parts.append((o, s, "frame", v))
            else:
                parts.append((o, s, "disp", raw[o:o + s].hex()))
            taken.update(range(o, o + s))
        b0 = raw[0]
        if (0x70 <= b0 <= 0x7F or b0 in (0xEB, 0xE0, 0xE1, 0xE2, 0xE3, 0xE9)) and \
                (len(raw) - 1) not in taken:
            s = 2 if b0 == 0xE9 else 1
            parts.append((len(raw) - s, s, "br", ins.near_branch_target))
        elif b0 == 0xE8 and not taken:       # a call within the file has no fixup
            parts.append((1, 2, "fix", (("S", "code", ins.near_branch_target), "o", True)))
        else:
            for o, s in ((co.immediate_offset, co.immediate_size),
                         (co.immediate_offset2, co.immediate_size2)):
                if s and o not in taken:
                    parts.append((o, s, "imm", raw[o:o + s].hex()))
        parts.sort()
        out.append(Ins(a, raw, parts, None, ins, fields))
    return out


_R = iced_x86.Register
_SWAP = {_R.SI: _R.DI, _R.DI: _R.SI}


def _sidi(ins):
    """SI and DI in the instruction's operands, in operand order"""
    out = [ins.op_register(k) for k in range(ins.op_count)
           if ins.op_kind(k) == iced_x86.OpKind.REGISTER and ins.op_register(k) in _SWAP]
    return out + [r for r in (ins.memory_base, ins.memory_index) if r in _SWAP]


def swapped(x):
    """the instruction with SI and DI exchanged; None when it would change its length"""
    if not x.ins or not _sidi(x.ins):
        return x
    i = x.ins.copy()
    for k in range(i.op_count):
        if i.op_kind(k) == iced_x86.OpKind.REGISTER and i.op_register(k) in _SWAP:
            i.set_op_register(k, _SWAP[i.op_register(k)])
    if i.memory_base in _SWAP:
        i.memory_base = _SWAP[i.memory_base]
    if i.memory_index in _SWAP:
        i.memory_index = _SWAP[i.memory_index]
    enc = iced_x86.Encoder(16)
    enc.encode(i, i.ip)
    raw = enc.take_buffer()
    if len(raw) != len(x.raw):
        return None
    return Ins(x.start, bytes(raw), x.parts, None, i)


def fuse(ins):
    """a conditional jump over a near jump (`je $+5; jmp near X`, what TCC writes for `jne X`
    when X is out of a short jump's reach) as one instruction, when nothing jumps to the near
    jump: how far a jump goes depends on what lies between, not on the statement"""
    targets = {v for x in ins for _, _, k, v in x.parts if k == "br"}
    out, i = [], 0
    while i < len(ins):
        x = ins[i]
        if i + 1 < len(ins) and 0x70 <= x.raw[0] <= 0x7F and x.raw[1] == 3 and \
                ins[i + 1].raw[0] == 0xE9 and ins[i + 1].parts and \
                ins[i + 1].parts[0][2] == "br" and ins[i + 1].start not in targets:
            y = ins[i + 1]
            z = Ins(x.start, x.raw + y.raw, [(1, 4, "br", y.parts[0][3])],
                    f"{x.text}; {y.text}", x.ins)
            z.cc = x.raw[0] ^ 1
            out.append(z)
            i += 2
            continue
        out.append(x)
        i += 1
    return out


def esc(x):
    """is it an instruction of the 8087?"""
    raw = x.raw.lstrip(b"\x26\x2e\x36\x3e")
    return bool(raw) and 0xD8 <= raw[0] <= 0xDF


def waited(ins):
    """[Ins] without the waits TCC puts before each instruction of the 8087 and, `nop; wait`,
    before one of the 8086 that needs its result: nothing in the C says them.  -> (the rest, {the
    place of a wait: that of the instruction it is for}, {the instructions that have the second
    sort before them}); jumps to a wait go to the instruction"""
    out, to, k, held, sync = [], {}, 0, [], set()
    while k < len(ins):
        x, y = ins[k], ins[k + 1] if k + 1 < len(ins) else None
        if x.raw == b"\x9b" and y is not None and esc(y):
            held.append(x)
            k += 1
        elif x.raw == b"\x90" and x.parts and y is not None and y.raw == b"\x9b":
            held += [x, y]
            k += 2
        else:
            for w in held:
                to[w.start] = x.start
                if w.raw == b"\x90":
                    sync.add(x.start)
            if held and out:
                out[-1].gap = x.start - out[-1].start - len(out[-1].raw)
            held = []
            out.append(x)
            k += 1
    if to:
        for x in out:
            x.parts = [p if p[2] != "br" else p[:3] + (to.get(p[3], p[3]),) for p in x.parts]
    return out, to, sync


def _is(ins, *hexes):
    return ins.raw.hex() in hexes


def split_frame(ins):
    """[Ins] of a whole function -> (prologue, body, epilogue) as index ranges, or None when
    the function does not have TCC's frame shape (RULES.md, frames): prologue
    `push bp; mov bp,sp; [sub sp,n | dec sp...]; [push si]; [push di]` (for -N's stack
    check see stack_check), epilogue `[pop di]; [pop si];
    [mov sp,bp | leave]; [pop bp]; ret | retf`.  A pop si/di in the epilogue must match a push
    in the prologue."""
    n = len(ins)
    j = n - 1
    if j < 0 or ins[j].raw[0] not in (0xC3, 0xCB):
        return None
    j -= 1
    if j >= 0 and _is(ins[j], "c9"):
        j -= 1
    else:
        if j >= 0 and _is(ins[j], "5d"):
            j -= 1
        if j >= 0 and _is(ins[j], "8be5"):
            j -= 1
    pops = []
    while j >= 0 and _is(ins[j], "5f", "5e") and len(pops) < 2:
        pops.append(ins[j].raw.hex())
        j -= 1
    e = j + 1
    i = 0
    if i < n and _is(ins[i], "55") and i + 1 < n and _is(ins[i + 1], "8bec"):
        i += 2
    elif i < n and ins[i].raw[0] == 0xC8:
        i += 1
    if i < n and ins[i].raw[:2] in (b"\x83\xec", b"\x81\xec"):
        i += 1
    while i < n and _is(ins[i], "4c"):
        i += 1
    for want in ("56", "57"):
        if ("5e" if want == "56" else "5f") in pops:
            if i < n and _is(ins[i], want):
                i += 1
            else:
                return None
    if i > e:
        return None
    return i, e


def stack_check(ins, i, e):
    """-N's check `cmp __stklen,sp; ja +3; call N_OVERFLOW@`: TCC puts it after the loads of
    register parameters (`mov si,[bp+4]`), so it is looked for in the body's first few
    instructions; its index, or None.  The ja need not be +3: jump optimisation sends it on
    when what follows is a jump (a while loop's jump to its test)."""
    for k in range(i, min(i + 4, e - 2)):
        if ins[k].raw[:2] == b"\x39\x26" and ins[k + 1].raw[0] == 0x77 and \
                ins[k + 2].raw[0] in (0xE8, 0x9A):
            return k
    return None


def _within(fixups, a, b):
    """the fixups (sorted by offset) at a..b"""
    lo = bisect.bisect_left(fixups, a, key=lambda f: f.off)
    return fixups[lo:bisect.bisect_left(fixups, b, lo, key=lambda f: f.off)]


def code_end(obj, seg, a, b):
    """where the code of a function at a..b ends: a switch's tables follow its ret in the
    code segment, and its code refers to them by offset"""
    for f in _within(obj.fixups[seg], a, b):
        if f.off < b and f.loc == "o" and not f.rel and f.target[0] in "SG" and \
                f.target[1] == seg and a < f.target[2] < b and f.target[2] > f.off:
            b = f.target[2]
    return b


def body_of(obj, fname):
    """(the body's [Ins], the whole function's [Ins], the split) of public fname, or None.
    The body is the function less its prologue, epilogue, -N's stack check and the loads of
    register parameters (`mov si,[bp+4]`), with long conditional jumps fused (fuse)."""
    seg, a, b = obj.functions()[fname]
    b = code_end(obj, seg, a, b)
    code = obj.segments[seg][a:b]
    ins = decode(code, a, obj.fixups[seg])
    cut = split_frame(ins)
    if cut is None:
        return None
    body = ins[cut[0]:cut[1]]
    k = stack_check(ins, *cut)
    if k is not None:                        # before it only loads of register parameters
        body = ins[k + 3:cut[1]]
    else:
        n = 0
        while n < len(body) and body[n].raw[:2] in (b"\x8b\x76", b"\x8b\x7e") and \
                body[n].raw[2] < 0x80 and n < 2:
            n += 1
        body = body[n:]
    return fuse(body), ins, cut


# ---- normalisation ----

def helper(target):
    """a run-time helper keeps its name in the key (N_LXMUL@, F_SCOPY@, ...)"""
    return target[0] == "E" and "@" in target[1]


LEVELS = ("strict", "loose", "canon", "shape")


def hash_key(text):
    """a key as the dictionary stores it: 64 bits"""
    return int.from_bytes(hashlib.blake2b(text.encode(), digest_size=8).digest(), "little",
                          signed=True)


class Tokens:
    """the tokens of a run of instructions that grows at its end (add), as four keys (keys).
    Symbols are numbered by first appearance (<S1o>), a run-time helper keeps its name
    (<$N_LXMUL@or>); in loose all are anonymous (<So>), as in hex with ??.  Frame
    displacements are numbered by first appearance (<F1>; whether an auto or a parameter, the
    sign says) and written as if they fitted in a byte.  A branch is written with the short
    jump's opcode; to an instruction of the run it is <@n>, to just past the run <E>,
    further on <J>, back <B>.  canon is strict with SI and DI exchanged when DI is the first
    of them met.  shape is canon with immediates <K> and other displacements (a member's
    offset, [bx+2], none in [bx]) <D>, whatever their size."""
    def __init__(self):
        self.ins, self.at = [], {}
        self.syms, self.frames = {}, {}
        self.first = None                    # the first of SI, DI met
        self.noswap = False
        self.rows = []                       # per instruction: 4 texts, or (opcode, target)

    def add(self, x):
        self.at[x.start] = len(self.ins)
        self.ins.append(x)
        br = next((p for p in x.parts if p[2] == "br"), None)
        if br:
            b0 = x.cc if x.cc is not None else 0xEB if x.raw[0] == 0xE9 else x.raw[0]
            self.rows.append((b0, br[3]))
            return
        if self.first is None and x.ins:
            r = _sidi(x.ins)
            if r:
                self.first = r[0]
        c = x
        if self.first == _R.DI and not self.noswap:
            c = swapped(x)
            if c is None:
                self.noswap, c = True, x
        s, l, h = self._texts(x)
        if c is not x:
            t, _, h = self._texts(c)
        else:
            t = s
        self.rows.append((s, l, t, h))

    def _texts(self, x):
        s, l, h = [], [], []
        p, raw = 0, x.raw
        hraw = bytearray(raw)
        o0 = 1 if raw[0] == 0x26 else 0                        # es:
        op = raw[o0]
        # shape: the forms with a byte immediate and with a word one are one
        if op in (0x83, 0x6A):
            hraw[o0] = {0x83: 0x81, 0x6A: 0x68}[op]
        rm = None
        if x.ins and x.ins.memory_base in (_R.BX, _R.SI, _R.DI) or \
                x.ins and x.ins.memory_index in (_R.SI, _R.DI):
            fixed = any(k == "fix" for _, _, k, _ in x.parts) and \
                not any(k == "disp" for _, _, k, _ in x.parts)
            rm = o0 + 1
            if fixed and hraw[rm] >> 6 == 2 or hraw[rm] >> 6 == 3:
                rm = None
            else:
                nodisp = hraw[rm] >> 6 == 0
                hraw[rm] = hraw[rm] & 0x3F | 0x40
        for o, size, kind, val in x.parts:
            if kind == "frame" and size == 2 and raw[o - 1] >> 6 == 2:
                hraw[o - 1] = raw[o - 1] & 0x3F | 0x40
                lit = (raw[p:o - 1] + bytes([raw[o - 1] & 0x3F | 0x40])).hex()
            else:
                lit = raw[p:o].hex()
            s.append(lit)
            l.append(lit)
            if rm is not None and p <= rm < o and nodisp:
                h.append(hraw[p:rm + 1].hex() + "<D>" + hraw[rm + 1:o].hex())
            else:
                h.append(hraw[p:o].hex())
            if kind == "fix":
                target, loc, rel = val
                loc = loc + ("r" if rel else "")
                if helper(target):
                    t = f"<${target[1]}{loc}>"
                    s.append(t)
                    l.append(f"<S{loc}>")
                    h.append(t)
                else:
                    k = self.syms.setdefault(target, len(self.syms) + 1)
                    s.append(f"<S{k}{loc}>")
                    l.append(f"<S{loc}>")
                    h.append(f"<S{loc}>")
            elif kind == "frame":
                t = f"<F{self.frames.setdefault(val, len(self.frames) + 1)}>"
                s.append(t)
                l.append(t)
                h.append(t)
            else:
                s.append(val)
                l.append(val)
                h.append("<K>" if kind == "imm" else "<D>")
            p = o + size
        tail = raw[p:].hex()
        s.append(tail)
        l.append(tail)
        if rm is not None and p <= rm and nodisp:
            h.append(hraw[p:rm + 1].hex() + "<D>" + hraw[rm + 1:].hex())
        else:
            h.append(hraw[p:].hex())
        return "".join(s), "".join(l), "".join(h)

    def branch(self, b0, target, hi):
        k = self.at.get(target)
        return f"{b0:02x}" + (f"<@{k}>" if k is not None else "<E>" if target == hi else
                              "<J>" if target > hi else "<B>")

    def keys(self):
        """(strict, loose, canon, shape) of the run so far"""
        hi = self.ins[-1].end
        cols = ([], [], [], [])
        for r in self.rows:
            if len(r) == 2:
                r = (self.branch(r[0], r[1], hi),) * 4
            for c, t in zip(cols, r):
                c.append(t)
        return tuple(" ".join(c) for c in cols)

    def prefix(self):
        """the shape so far, branches as one token: the same for every run that goes on from
        here, so a run whose prefix no fragment has can stop growing"""
        return " ".join(f"{r[0]:02x}<b>" if len(r) == 2 else r[3] for r in self.rows)


def all_keys(ins):
    """{level: key} of a run of instructions for the four levels the dictionary has"""
    if not ins:
        return dict.fromkeys(LEVELS, "")
    t = Tokens()
    for x in ins:
        t.add(x)
    return dict(zip(LEVELS, t.keys()))


def hex_readings(text, limit=16, origin=0x1000):
    """the ways to read a hex text with ??: a two-byte immediate can be an offset, or the
    base of a segment.  Offsets first, then every choice among the first few of them"""
    first = parse_hex(text, origin)          # not 0: a jump back would wrap around
    yield first
    imm = [f.start + o for f in first for o, s, kind, _ in f.parts
           if kind == "fix" and s == 2 and (f.raw[0] & 0xF8 == 0xB8 or f.raw[0] in (0x68, 0xC7))]
    for mask in range(1, min(1 << len(imm), limit)):
        yield parse_hex(text, origin, segs={o for k, o in enumerate(imm) if mask >> k & 1})


def parse_hex(text, origin=0, segs=()):
    """hex text (spaces allowed; '??' a fixup byte, unknown target) -> [Ins]; segs: where the
    fixup is a segment's base"""
    t = "".join(text.split())
    raw, fix = bytearray(), []
    for k in range(0, len(t), 2):
        pair = t[k:k + 2]
        if pair == "??":
            raw.append(0)
            fix.append(k // 2)
        else:
            raw.append(int(pair, 16))
    unknown = set(fix)
    fixups = []
    # a fixup is a field of an instruction (displacement, immediate, call target) that is
    # all ??: a far call's is one 4-byte far pointer, a near call's self-relative
    for x in decode(raw, origin):
        a = x.start - origin
        b0 = x.raw[0]
        if b0 in (0xE8, 0xE9, 0x9A):
            fields = [(1, len(x.raw) - 1)]
        else:
            fields = x.fields
        for o, s in fields:
            if all(a + o + k in unknown for k in range(s)):
                loc = "s" if x.start + o in segs else {1: "b", 2: "o", 4: "p"}.get(s, "o")
                fixups.append(Fixup(x.start + o, s, loc, b0 in (0xE8, 0xE9),
                                    ("?", x.start + o)))
    return decode(raw, origin, fixups)
