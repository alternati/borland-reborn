"""Compile a C snippet with TCC 1.01 (libtcc101, in-process) and take it apart: each public
function's code bytes (with a fixup mask), its assembly as TCC writes it with -S, the
segments' bytes, the publics and the explain lines.

    python3 tools/probe.py [-o "-mc -G -O"] FILE.C [FUNC]     # prints asm, bytes, explain

From Python:  p = Probe(src, opts); p.asm("f"), p.code("f"), p.size("f"), p.seg("_DATA")"""
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import tcclib  # noqa: E402

_LIB = None


def library():
    global _LIB
    if _LIB is None:
        _LIB = tcclib.Library()
    return _LIB


# ---- OMF: enough of it for one TCC object ----

def _idx(b, i):
    v = b[i]
    if v & 0x80:
        return ((v & 0x7F) << 8) | b[i + 1], i + 2
    return v, i + 1


_FIXSIZE = {0: 1, 1: 2, 2: 2, 3: 4, 4: 1, 5: 2, 9: 2, 11: 6, 13: 4}


class Obj:
    """segments {name: (class, bytes, mask)}, publics {name: (segment name, offset)},
    record types in order, extdefs, comdefs"""
    def __init__(self, d):
        self.records, lnames, segs = [], [""], []
        data, mask = {}, {}
        self.publics, self.extdefs, self.comdefs = {}, [], []
        last = None
        p = 0
        while p + 3 <= len(d):
            t = d[p]
            n = struct.unpack_from("<H", d, p + 1)[0]
            b = d[p + 3:p + 3 + n - 1]
            p += 3 + n
            self.records.append(t)
            if t == 0x96:
                i = 0
                while i < len(b):
                    ln = b[i]
                    lnames.append(b[i + 1:i + 1 + ln].decode("latin1"))
                    i += 1 + ln
            elif t in (0x98, 0x99):
                attr, i = b[0], 1
                if attr >> 5 == 0:
                    i += 3
                length = struct.unpack_from("<H", b, i)[0]
                i += 2
                sn, i = _idx(b, i)
                cn, i = _idx(b, i)
                segs.append((lnames[sn], lnames[cn], attr))
                data[len(segs)] = bytearray(length)
                mask[len(segs)] = bytearray(length)
            elif t in (0xA0, 0xA1):
                si, i = _idx(b, 0)
                off = struct.unpack_from("<H", b, i)[0]
                chunk = b[i + 2:]
                data[si][off:off + len(chunk)] = chunk
                last = (si, off)
            elif t == 0xA2:
                last = None                       # LIDATA: not met in the probes' code
            elif t in (0x90, 0x91):
                g, i = _idx(b, 0)
                s, i = _idx(b, i)
                if s == 0:
                    i += 2
                while i < len(b):
                    ln = b[i]
                    name = b[i + 1:i + 1 + ln].decode("latin1")
                    i += 1 + ln
                    off = struct.unpack_from("<H", b, i)[0]
                    i += 2
                    _, i = _idx(b, i)
                    self.publics[name] = (segs[s - 1][0] if s else None, off)
            elif t in (0x8C, 0xB0):
                i = 0
                while i < len(b):
                    ln = b[i]
                    name = b[i + 1:i + 1 + ln].decode("latin1")
                    i += 1 + ln
                    (self.extdefs if t == 0x8C else self.comdefs).append(name)
                    _, i = _idx(b, i)
                    if t == 0xB0:
                        kind = b[i]
                        i += 1
                        for _ in range(1 if kind == 0x62 else 2):
                            v = b[i]
                            i += {0x81: 3, 0x84: 4, 0x88: 5}.get(v, 1)
            elif t in (0x9C, 0x9D) and last:
                i = 0
                while i < len(b):
                    c = b[i]
                    if c & 0x80:
                        loc = (c >> 2) & 0xF
                        off = ((c & 3) << 8) | b[i + 1]
                        i += 2
                        si, base = last
                        for k in range(_FIXSIZE.get(loc, 2)):
                            if base + off + k < len(mask[si]):
                                mask[si][base + off + k] = 1
                        fd = b[i]
                        i += 1
                        if not fd & 0x80 and ((fd >> 4) & 7) < 3:
                            _, i = _idx(b, i)
                        if not fd & 0x08 and (fd & 3) < 3:
                            _, i = _idx(b, i)
                        if not fd & 0x04:
                            i += 2
                    else:
                        meth = (c >> 2) & 7
                        i += 1
                        if meth < 3:
                            _, i = _idx(b, i)
            if t in (0x8A, 0x8B):
                break
        self.segments = {}
        self.segorder = []
        for k, (name, cls, attr) in enumerate(segs, 1):
            self.segments[name] = (cls, bytes(data[k]), bytes(mask[k]))
            self.segorder.append((name, cls, attr, len(data[k])))


# ---- a compiled snippet ----

def _norm(line):
    return re.sub(r"\s+", " ", line.strip())


class Probe:
    """src: C text (T.C) or {name: text}, the first named being compiled; opts: list of
    switches.  Compiles twice, -c and -S."""
    def __init__(self, src, opts, explain=True):
        files = {"T.C": src} if isinstance(src, str) else dict(src)
        main = next(iter(files))
        files = {k: v.encode("latin1") for k, v in files.items()}
        stem = main.rsplit(".", 1)[0]
        root = tcclib.default_root()
        r = library().compile(["-c"] + list(opts) + [main], files, root=root, explain=explain)
        self.status, self.console, self.explain = r.status, r.console, r.explain
        objname = next((k for k in r.outputs if k.upper().endswith(".OBJ")), None)
        self.asmtext = ""
        if objname is None:          # a failed compile: only console checks apply
            self.obj = None
            return
        self.objbytes = r.outputs[objname]
        self.obj = Obj(self.objbytes)
        s = library().compile(["-S"] + list(opts) + [main], files, root=root)
        asmname = next((k for k in s.outputs if k.upper() == stem.upper() + ".ASM"), None)
        self.asmtext = s.outputs[asmname].decode("latin1") if asmname else ""

    def asm_lines(self, fn):
        out, inside = [], False
        for line in self.asmtext.splitlines():
            n = _norm(line)
            if re.match(rf"_?{re.escape(fn)} proc\b", n):
                inside = True
                continue
            if inside and re.match(rf"_?{re.escape(fn)} endp\b", n):
                break
            if inside and n and not n.startswith(";") and not n.startswith("assume") \
                    and not n.startswith("?debug"):
                out.append(n)
        return out

    def asm(self, fn):
        return "\n".join(self.asm_lines(fn))

    def _func_range(self, fn):
        name = fn if fn in self.obj.publics else "_" + fn
        seg, off = self.obj.publics[name]
        ends = sorted(o for s, o in self.obj.publics.values() if s == seg and o > off)
        end = ends[0] if ends else len(self.obj.segments[seg][1])
        return seg, off, end

    def code(self, fn):
        seg, a, b = self._func_range(fn)
        return self.obj.segments[seg][1][a:b]

    def masked(self, fn):
        seg, a, b = self._func_range(fn)
        _, data, mask = self.obj.segments[seg]
        return bytes(0 if m else x for x, m in zip(data[a:b], mask[a:b]))

    def size(self, fn):
        seg, a, b = self._func_range(fn)
        return b - a

    def seg(self, name):
        return self.obj.segments[name][1]


def disasm(code, origin=0):
    try:
        import iced_x86
    except ImportError:
        return [code.hex()]
    dec = iced_x86.Decoder(16, code, ip=origin)
    fmt = iced_x86.Formatter(iced_x86.FormatterSyntax.MASM)
    out = []
    for ins in dec:
        raw = code[ins.ip - origin:ins.ip - origin + ins.len].hex()
        out.append(f"{ins.ip:04X} {raw:<14} {fmt.format(ins)}")
    return out


def main(argv):
    opts = ["-mc", "-G", "-O"]
    if len(argv) > 2 and argv[1] == "-o":
        opts = argv[2].split()
        argv = argv[:1] + argv[3:]
    src = Path(argv[1]).read_text(encoding="latin1")
    p = Probe(src, opts)
    print(p.console.strip())
    fns = [argv[2]] if len(argv) > 2 else [n.lstrip("_") for n in p.obj.publics
                                           if p.obj.publics[n][0] and p.obj.publics[n][0].endswith("TEXT")]
    for fn in fns:
        print(f"== {fn}: {p.size(fn)} bytes")
        print("\n".join("  " + x for x in p.asm_lines(fn)))
        print("\n".join("  " + x for x in disasm(p.code(fn))))
    for name, (cls, data, _) in p.obj.segments.items():
        if not name.endswith("TEXT") and data:
            print(f"== {name} ({cls}): {data.hex()}")
    print("\n".join("# " + x for x in p.explain))


if __name__ == "__main__":
    main(sys.argv)
