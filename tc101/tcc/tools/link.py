"""The exact link: TCC.EXE from the matched objects, linked by TLINK, compared with the original.

    ../../.venv/bin/python tools/gendata.py      (src/data/DGROUP.ASM, when symbols change)
    ../../.venv/bin/python tools/link.py [--tlink TC101|BC20] [--released] [--raw] [--no-run]
                                         [--obj STEM=PATH ...] [--out DIR]
        build-source/LINK/run/TCC.EXE (TCC-TLINK.EXE: TLINK's own output), then exhume's
        tools/exediff.py against toolchain/TC101/BIN/TCC.EXE.  gate.py's exact link ([gate]).
        --obj links another object in a module's place and --out writes elsewhere: the
        liveness test (README, "It is live"), for a change that keeps every length.
    ../../.venv/bin/python tools/link.py --mod [--src DIR] [--out DIR] [--no-run]
        build-source/MODLINK/run/TCC.EXE: the modding build, for sources changed by any size
        ("--mod" below; README, "The modding build").  gate.py's mod_link ([gate]).

Result: TCC.EXE, byte for byte.  TCC.EXE (linked 18 September 1990) was linked by a TLINK
build no release has: every TLINK that links it (3.0 of Turbo C++ 1.00, 3.01 of 1.01, 4.0 and
4.01 of Borland C++ 2.0) gives the same 7277 bytes wrong (--released shows them), 5.0 to 7.00
far more, and 1.0 to 2.0 have no overlays:
- the header's SS:SP, 1240:1800 for 09D9:9E70 (the same address): a released TLINK takes SS
  from the first stack piece's paragraph;
- bit 2 of the 7273 segment words of far calls in overlay code (idx*8+4 in TCC.EXE, idx*8
  in theirs; the overlay manager masks the low bits).
3.01's code still has the test for each (a never-set flag before the stack piece adjustment;
an empty branch for a far pointer fixup), so the link runs a copy of 3.01 that takes the other
side of both (early_tlink(), EARLY_TLINK; never with --released or another --tlink).
TLINK's own output also differs in the relocation table's order and the overlay stream's
(see reorder()).

bc20/bcc's modding build (bc20/bcc/tools/modlink.py, docs/MODDING.md there) carried back to
TCC.EXE and asked for the original's layout exactly: the compiled objects of every source with
a target line, laid out by TLINK in the original's order.  What it adds, generated afresh each
run into build-source/LINK/src (nothing here is committed but this script):

- one code segment name per segment of the original: the modules that shared a segment
  (resident segNNN, overlay ovrNNN) call each other near, so each object's code segment is
  renamed to SEGnnn / OVRnnn (TLINK joins segments by name; names never reach the EXE);
- ORDER.ASM (first in the link, no DOSSEG: the resident segments in the original order, then
  the first segment of the overlay manager's group, of the stubs and of DGROUP's classes, as
  TLINK orders classes and segments by first sight) and OVRORDER.ASM (first overlaid module:
  the overlay segments in stub order, and every overlay's publics);
- GLUE.ASM, the overlay manager's group (segment table entries 44..52, an empty first
  segment OVRHEAD then five pieces and _EXEINFO_: its data from the
  original image, __OVRTRAP__, the _EXEINFO_ segment TLINK fills with the segment table, and
  the segment markers OVRMGR.ASM, OVREXMEM.ASM and C0.ASM take segment values of);
- the region-marker overlays (ovr120, ovr122, ovr135, ovr160, ovr161: one byte, a far entry
  at 0; the driver hands their segments to the heap) and the empty overlays (ovr091, ovr138,
  ovr147, ovr170: no code, no entries);
- src/data/DGROUP.ASM (tools/gendata.py writes it from the original) is assembled as the data
  segment;
- CODE THAT HAS NO SOURCE YET (each listed when the link runs): the original's bytes, as
  data-only TASM modules (Gnnnx.ASM resident, Vnnnx.ASM in an overlay), every relocation a
  `dd NAME` or a segment word, every name other modules use public.  They are taken from
  your TCC.EXE when the link runs and never written into src/;
- in copies of the objects (build-source/LINK/obj; the matched objects are not touched):
  publics for labels other modules use inside a resident module; an overlay object's publics
  are removed and every overlay's entries are listed in OVRORDER.OBJ instead (entry_publics:
  TCC.EXE's overlays were one module each, their entries interleave what are several modules
  here, and TLINK gives every public of an overlay a stub entry, numbered from the last
  listed), names of an overlay that are no entry are reached segment-relative
  (segment_relative), other names for an entry's place are renamed to it (ALIAS), and a few
  fixups get the frame or binding the original's have (target_frames, bind_segments,
  OFFSET_ZERO);
- the link date: SETDATE.COM sets DOS's date to TCC.EXE's __EXEDATE__ before TLINK runs.

--mod (Exhume's docs/link.md, "The modding build").  An exact link that comes out identical
leaves a snapshot, build-source/LINK/base: the objects and their sources' hashes.  --mod works
out everything above from the snapshot's objects, then compiles the sources that are not the
snapshot's (of src/, or of --src DIR, a copy of it) and moves what their sizes move
(apply_changes, tools/modchange.py): each module's offset in its segment, the labels other
modules use inside a changed one, the overlays' entries, the stubs' paragraphs that
bind_segments stores, and the near code offsets that data holds as numbers.  What has no safe
place stops it, by name.  DGROUP may move and grow: DGROUP.ASM is linked before the modules, so
the data of changed and new sources comes after the original's, and every address in it is a
name (docs/LAYOUT.md).  After TLINK, check_layout() compares the program's segment table, stubs
and map with what was worked out, and check_data() DGROUP with the original's, each byte at its
new place.  With nothing changed the EXE is the exact link's.

Two tests of the layout: --pad-data N puts N zero bytes into DGROUP (at the PAD-POINT line of
DGROUP.ASM, before the name --pad-at gives, or at the end with --pad-at END), and --pad-code N
puts N bytes of NOP at the start of every resident code segment and overlay.  The program must
work as before (tools/modtest.py).
"""
import argparse
import bisect
import os
import re
import shutil
import struct
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REPO = ROOT.parents[1]
EXHUME = REPO / "exhume"
sys.path.insert(0, str(EXHUME / "tools"))
sys.path.insert(0, str(REPO / "bc20" / "bcc" / "tools"))   # omfedit.py, bc20/bcc's OMF helpers
import config      # noqa: E402
import omfedit     # noqa: E402
import modchange   # noqa: E402

OUT = ROOT / "build-source" / "LINK"
BASE = OUT / "base"     # the snapshot the modding build starts from
REPLACED = {}   # --obj: stem -> object linked in place of the matched one
CFG = config.load(str(ROOT / "exhume.toml"))

# The region markers: one-byte overlays whose segments the driver passes to the heap
# (INIT_MEMORY_MANAGER in MEMINIT.C, COMPILE_ONE_FILE in OPTIONS.C), and their names.
MARKS = {120: ["INIT_REGION_START_MARK"], 122: ["INIT_END_C_START_MARK", "INIT_END_C_START_MARK_1"],
         135: ["CPP_REGION_START_MARK"], 160: ["C_REGION_END_MARK"], 161: ["CPP_REGION_END_MARK"]}
EMPTY = (91, 138, 147, 170)
MESSAGE_OVERLAY = 92    # the message texts, which MSGGET reads from offset 0

# DGROUP's layout in TCC.EXE: _DATA from 0, _BSS, _BSSEND (what C0 clears ends at
# BSS_CLEAR_END), and the stack up to STACK_TOP, the MZ header's SP
BSS_START, BSS_CLEAR_END, STACK, STACK_TOP = 0x589A, 0x866C, 0x8670, 0x9E70
START_UP_END = 0x22     # the start-up words' end: what is before it cannot move (check_front)

# A second name for a place in an overlay that already has a public: TLINK would give it a
# stub entry of its own, so references to it are renamed to the public name (main fills it).
ALIAS = {}


def unalias(text):
    if not ALIAS:
        return text
    return re.sub(r"[\w@$?]+", lambda m: ALIAS.get(m.group(0), m.group(0)), text)


def w16(b, i):
    return struct.unpack_from("<H", b, i)[0]


# ---------------------------------------------------------------- the original EXE

class Original:
    def __init__(self, data=None):
        d = self.data = CFG.exe if data is None else data
        h = struct.unpack_from("<14H", d, 0)
        self.hdr = h[4] * 16
        self.end = (h[2] - 1) * 512 + h[1] if h[1] else h[2] * 512
        self.image = d[self.hdr:self.end]
        self.relocs = [o + s * 16 for o, s in (struct.unpack_from("<HH", d, h[12] + 4 * i) for i in range(h[3]))]
        self.relocset = set(self.relocs)
        _, segtab, nseg = struct.unpack_from("<III", d, self.end + 4)
        self.segs = [struct.unpack_from("<4H", d, segtab + 8 * i) for i in range(nseg)]   # para, max, flags, min
        self.stub = {}       # overlay index -> (para, entries, code, fixups)
        for i, (para, mx, fl, mn) in enumerate(self.segs):
            if fl == 3:
                st = para * 16
                fpos, csize, fsize, n = struct.unpack_from("<IHHH", self.image, st + 4)
                ents = [w16(self.image, st + 0x20 + 5 * k + 2) for k in range(n)]
                base = self.end + 16 + fpos
                code = d[base:base + csize]
                fix = sorted(w16(d, base + csize + 2 * k) for k in range(fsize // 2))
                self.stub[i] = dict(para=para, entries=ents, code=code, fixups=fix, base=base, fpos=fpos)
        self.dgroup_index = next(i for i, s in enumerate(self.segs) if s[2] == 0 and s[1] > 0x8000)
        self.dgroup = self.segs[self.dgroup_index][0] * 16
        self.para_index = {}
        for i, s in enumerate(self.segs):
            self.para_index.setdefault(s[0], i)

    def word(self, linear):
        return w16(self.image, linear)


# ---------------------------------------------------------------- the sources and modules

class Module:
    """A piece of a code segment: a compiled source, or the original's bytes (a gap)."""

    def __init__(self, stem, index, org, size, base, src=None, functions=()):
        self.stem, self.index, self.org, self.size, self.base, self.src = stem, index, org, size, base, src
        self.functions = list(functions)      # (name, offset in the module)
        self.overlay = index in ORIG.stub
        self.gap = src is None

    @property
    def segname(self):
        return f"OVR{self.index:03d}" if self.overlay else f"SEG{self.index:03d}"


def target_head(target):
    head, *body = (ROOT / "targets" / f"{target}.tsv").read_text().splitlines()
    m = re.search(r"segment (\S+) base (0x[0-9A-Fa-f]+) size (0x[0-9A-Fa-f]+) org (0x[0-9A-Fa-f]+)", head)
    fns = []
    for line in body:
        if line and not line.startswith("#"):
            p = line.split("\t")
            fns.append((p[0], int(p[2], 16)))
    return int(m.group(2), 16), int(m.group(3), 16), int(m.group(4), 16), fns


def load_modules():
    import sources
    mods = []
    for src in sources.all_sources(CFG):
        target, _ = CFG.directives(src)
        if not target:
            continue
        base, size, org, fns = target_head(target)
        index = int(target[3:6])
        if index in ORIG.stub:
            org = base - ORIG.stub[index]["base"]
        mods.append(Module(sources.stem(src), index, org, size, base, src, fns))
    # gaps: the bytes of each code segment no source covers
    tables = {}
    for p in (ROOT / "targets").glob("*.tsv"):
        tables[p.stem] = target_head(p.stem)
    by_index = defaultdict(list)
    for m in mods:
        by_index[m.index].append(m)
    gaps = []
    for i, (para, mx, fl, mn) in enumerate(ORIG.segs):
        if fl == 3:
            size = len(ORIG.stub[i]["code"])
            start = 0
            if i in MARKS or i in EMPTY:
                continue
        elif fl == 1:
            start, size = mn, mx
        else:
            continue
        have = sorted((m.org, m.org + m.size) for m in by_index[i])
        cursor, k = start, 0
        for a, b in have + [(size, size)]:
            if a > cursor:
                stem = f"{'V' if fl == 3 else 'G'}{i:03d}{chr(ord('A') + k)}"
                k += 1
                base = (ORIG.stub[i]["base"] + cursor) if fl == 3 else ORIG.hdr + para * 16 + cursor
                fns = []
                for t, (tb, ts, to, tf) in tables.items():
                    if t.startswith(("ovr%03d_" if fl == 3 else "seg%03d_") % i):
                        o = (tb - ORIG.stub[i]["base"]) if fl == 3 else to
                        fns += [(n, o + f - cursor) for n, f in tf if cursor <= o + f < a]
                gaps.append(Module(stem, i, cursor, a - cursor, base, None, fns))
            cursor = max(cursor, b)
    return sorted(mods + gaps, key=lambda m: (m.index, m.org))


# ---------------------------------------------------------------- addresses

class Layout:
    def __init__(self, modules):
        self.modules = modules
        self.by_index = defaultdict(list)
        for m in modules:
            self.by_index[m.index].append(m)

    def at(self, index, offset):
        """(module, offset in it) for an offset of segment index (resident: in its frame)."""
        for m in self.by_index.get(index, ()):
            if m.org <= offset < m.org + max(m.size, 1):
                return m, offset - m.org
        return None, None

    def resident(self, linear):
        for i, (para, mx, fl, mn) in enumerate(ORIG.segs):
            if fl == 1 and para * 16 + mn <= linear < para * 16 + mx:
                return self.at(i, linear - para * 16)
        return None, None

    def far(self, seg, off):
        """(module, offset) a far pointer of the image reaches: overlay code through its stub."""
        i = ORIG.para_index.get(seg)
        if i in ORIG.stub:
            if off == 0:
                return self.at(i, 0)     # the overlay's image itself (BCC_MESSAGE_IMAGE)
            if off < 0x20 or (off - 0x20) % 5:
                return None, None
            return self.at(i, ORIG.stub[i]["entries"][(off - 0x20) // 5])
        return self.resident(seg * 16 + off)

    def address(self, text):
        if text.startswith("OVL:"):
            _, index, off = text.split(":")
            return self.at(int(index, 16), int(off, 16))
        if text.startswith("DS:"):
            return None, None
        seg, off = (int(x, 16) for x in text.split(":"))
        return self.far(seg, off)


def name_at(m, offset, invented):
    for n, o in m.functions:
        if o == offset:
            return n
    label = f"{m.stem}_AT_{offset:04X}"
    invented[label] = (m, offset)
    return label


def symbols():
    out = {}
    for line in (ROOT / "symbols.tsv").read_text().splitlines():
        if line and not line.startswith("#"):
            name, address, *_ = line.split("\t")
            out[name] = address
    return out


# ---------------------------------------------------------------- generated assembly

def db_lines(chunk):
    lines, items, width, text = [], [], 0, ""

    def put(item):
        nonlocal width
        items.append(item)
        width += len(item) + 1
        if width >= 60:
            lines.append("\t\tdb\t" + ",".join(items))
            items.clear()
            width = 0
    for b in chunk:
        if 0x20 <= b < 0x7F and b != 0x27:
            text += chr(b)
            if len(text) >= 40:
                put("'" + text + "'")
                text = ""
            continue
        if text:
            put("'" + text + "'")
            text = ""
        put(f"0{b:02X}h")
    if text:
        put("'" + text + "'")
    if items:
        lines.append("\t\tdb\t" + ",".join(items))
    return lines


class Region:
    """A run of the original's bytes as assembly: labels at offsets, items (dd NAME, dw seg)."""

    def __init__(self, data, labels=None):
        self.data = data
        self.labels = labels or defaultdict(list)
        self.items = {}
        self.externs = set()

    def lines(self, start=0, stop=None):
        stop = len(self.data) if stop is None else stop
        out, cursor = [], start
        inside = {o for m, (n, _) in self.items.items() for o in range(m + 1, m + n)}
        marks = sorted(set(o for o in self.labels if start <= o < stop and o not in inside)
                       | set(o for o in self.items if start <= o < stop))
        for mark in marks + [stop]:
            if mark > cursor:
                out.extend(db_lines(self.data[cursor:mark]))
                cursor = mark
            if mark >= stop:
                break
            out += [f"{n}\tlabel\t{kind}" for n, kind in self.labels.get(mark, ())]
            if mark in self.items:
                length, text = self.items[mark]
                out.append("\t\t" + text)
                cursor = mark + length
                for inner in range(mark + 1, mark + length):
                    for n, kind in self.labels.get(inner, ()):
                        out.append(f"{n}\tequ\t$-{mark + length - inner}")
        return out


def resident_relocations(region, base, layout, invented, segname_of, data=False):
    """Turn the MZ relocations inside image[base:base+len] into items of region.  In data
    (data=True) a segment word of a code segment after an offset inside a module is a far
    pointer; in code only a far call or jump's is."""
    for lin in ORIG.relocs:
        if not base <= lin < base + len(region.data):
            continue
        off = lin - base
        seg = ORIG.word(lin)
        index = ORIG.para_index.get(seg)
        if seg * 16 == ORIG.dgroup:
            region.items[off] = (2, "dw\tDGROUP")
            continue
        prev = ORIG.word(lin - 2) if lin >= 2 else 0
        stub = index in ORIG.stub
        m, at = layout.far(seg, prev) if (stub or ORIG.segs[index][2] == 1) else (None, None)
        if stub or (off >= 2 and m is not None and (data or region.data[off - 3:off - 2] in (b"\x9a", b"\xea"))):
            if m is None:
                raise SystemExit(f"far pointer at {lin - 2:05X} -> {seg:04X}:{prev:04X}: no module")
            name = name_at(m, at, invented)
            region.externs.add(name)
            region.items[off - 2] = (4, f"dd\t{name}")
            continue
        if index is None:
            raise SystemExit(f"segment word at {lin:05X} -> {seg:04X}: no segment")
        region.items[off] = (2, f"dw\t{segname_of(index, seg)}")


def write(name, lines):
    (OUT / "src" / f"{name}.ASM").write_bytes(unalias("\r\n".join(lines) + "\r\n").encode("latin1"))


# ---------------------------------------------------------------- main

ORIG = None


def init():
    """The original and the modules: (modules, layout)."""
    global ORIG
    ORIG = Original()
    modules = load_modules()
    return modules, Layout(modules)


def segname_of(index, seg):
    if index in ORIG.stub:
        return f"OVR{index:03d}"
    if seg == 0x078C:
        return "OVRSTUB0"
    if index == len(ORIG.segs) - 1:
        return "_DGEND"        # DGROUP_END's segment, the paragraph past DGROUP (DGROUP.ASM)
    if seg in GLUE_SEG:
        return GLUE_SEG[seg]
    if ORIG.segs[index][2] == 1:
        return f"SEG{index:03d}"
    raise SystemExit(f"segment word {seg:04X}: no segment name")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--tlink", default="TC101", help="whose TLINK.EXE: TC101 (3.01, default) or BC20 (4.0)")
    ap.add_argument("--no-run", action="store_true", help="write the inputs only")
    ap.add_argument("--raw", action="store_true", help="compare TLINK's output itself (no reorder())")
    ap.add_argument("--released", action="store_true",
                    help="link with the TLINK as shipped, not early_tlink()'s copy (7277 bytes differ)")
    ap.add_argument("--obj", action="append", default=[], metavar="STEM=PATH",
                    help="link PATH in place of STEM's matched object (liveness: a same-length change)")
    ap.add_argument("--mod", action="store_true", help="the modding build: sources changed by any size")
    ap.add_argument("--src", metavar="DIR", help="with --mod: a copy of src/ with changes, instead of src/ itself")
    ap.add_argument("--out", help="output directory instead of build-source/LINK (--mod: build-source/MODLINK)")
    ap.add_argument("--pad-data", type=int, default=0, metavar="N", help="with --mod, a layout test: N bytes in DGROUP")
    ap.add_argument("--pad-at", metavar="NAME", help="with --pad-data: before this name of DGROUP.ASM's, or END")
    ap.add_argument("--pad-code", type=int, default=0, metavar="N",
                    help="with --mod, a layout test: N bytes before the code of every segment and overlay")
    args = ap.parse_args()
    if (args.pad_data or args.pad_code or args.pad_at) and not args.mod:
        ap.error("--pad-data and --pad-code need --mod")
    if min(args.pad_data, args.pad_code) < 0 or args.pad_at and not args.pad_data:
        ap.error("--pad-data N, --pad-code N: N is a number of bytes; --pad-at goes with --pad-data")
    if args.src and not args.mod:
        ap.error("--src needs --mod: the exact link has only the matched sources")
    if args.mod and (args.obj or args.raw or args.released or args.tlink != "TC101"):
        ap.error("--mod goes with --src, --out, --no-run and the padding tests only")
    global OUT
    if args.mod:
        OUT = ROOT / "build-source" / "MODLINK"
    if args.out:
        OUT = Path(args.out).resolve()
    if args.mod and OUT == BASE.parent:
        ap.error("--out: the modding build cannot replace the exact link it starts from")
    for spec in args.obj:
        stem, _, path = spec.partition("=")
        if not path or not Path(path).is_file():
            raise SystemExit(f"--obj {spec}: want STEM=PATH of an object file")
        REPLACED[stem.upper()] = Path(path).resolve()
    tree, changed, new = CFG, {}, {}
    if args.mod:
        for d in ("src", "obj", "run", "tlink"):    # build/ keeps the changed sources' objects
            shutil.rmtree(OUT / d, ignore_errors=True)
        tree = modchange.tree_config(CFG, args.src)
        changed, new = modchange.compile_changed(tree, ROOT, BASE, OUT / "build")
        print("changed sources:", " ".join(sorted(changed)) or "none")
        if new:
            print("new sources:", " ".join(sorted(new)))
    elif OUT.exists():
        shutil.rmtree(OUT)
    for d in ("src", "obj", "run"):
        (OUT / d).mkdir(parents=True)
    modules, layout = init()
    syms = symbols()
    aliases = CFG.raw.get("names", {}).get("extern_aliases", {})
    invented = {}
    glue = glue_regions(layout, invented)

    # ---- gap modules: the original's bytes
    gaps = [m for m in modules if m.gap]
    for m in gaps:
        if m.overlay:
            st = ORIG.stub[m.index]
            data = st["code"][m.org:m.org + m.size]
            region = Region(data)
            for f in st["fixups"]:
                if not m.org <= f < m.org + m.size:
                    continue
                o = f - m.org
                v = w16(st["code"], f)
                tgt = (v - 4) // 8
                off = w16(st["code"], f - 2)
                if tgt in ORIG.stub:
                    tm, at = layout.at(tgt, ORIG.stub[tgt]["entries"][(off - 0x20) // 5]) if off >= 0x20 else (None, None)
                    if tm is None:
                        raise SystemExit(f"{m.stem}: far pointer at {f:04X} -> entry {tgt}:{off:04X}: no module")
                    name = name_at(tm, at, invented)
                    region.externs.add(name)
                    region.items[o - 2] = (4, f"dd\t{name}")
                elif tgt == ORIG.dgroup_index:
                    region.items[o] = (2, "dw\tDGROUP")
                else:
                    tm, at = layout.at(tgt, off)
                    if tm is not None and data[o - 3:o - 2] in (b"\x9a", b"\xea"):
                        name = name_at(tm, at, invented)
                        region.externs.add(name)
                        region.items[o - 2] = (4, f"dd\t{name}")
                    else:
                        region.items[o] = (2, f"dw\t{segname_of(tgt, ORIG.segs[tgt][0])}")
        else:
            region = Region(ORIG.image[m.base - ORIG.hdr:m.base - ORIG.hdr + m.size])
            resident_relocations(region, m.base - ORIG.hdr, layout, invented, segname_of)
        for n, o in m.functions:
            region.labels[o].append((n, "far"))
        m.region = region

    # ---- names: who defines what
    publics, needed = {}, set()
    objects = {}
    for m in modules:
        if m.gap:
            continue
        r = omfedit.read(BASE / f"{m.stem}.OBJ" if args.mod else REPLACED.get(m.stem.upper(), CFG.obj(m.stem)))
        objects[m.stem] = r
        for n, _, _ in omfedit.publics(r):
            publics[n] = m.stem
        needed.update(set(omfedit.externs(r)) - {n for n, _ in SEGMENT_BOUND.get(m.stem, ())})
    for m in gaps:
        for n, o in m.functions:
            publics.setdefault(n, m.stem)
        needed.update(m.region.externs)
    for _, region in glue:
        needed.update(region.externs)
    data_source = Path(tree.src) / "data" / "DGROUP.ASM"
    data_text = data_source.read_bytes().decode("latin1")
    for n in re.findall(r"public\t(\S+)", data_text):
        publics.setdefault(n, "DGROUP")
    needed.update(re.findall(r"extrn\t(\S+):far", data_text))
    glue_names = glue_publics()
    for n in glue_names:
        publics.setdefault(n, "GLUE")
    for i, names in MARKS.items():
        for n in names:
            publics.setdefault(n, f"MRK{i:03d}")

    defines = defaultdict(list)   # stem -> [(name, offset)]
    where = {}
    for m in modules:
        for n, o in m.functions:
            where.setdefault(n, (m, o))
    # what is public at each place of an overlay: a second name for the same place would be a
    # second stub entry, so a reference by another name is renamed to the public one (ALIAS)
    public_at = {}
    for m in modules:
        if not m.overlay:
            continue
        if m.gap:
            for n, o in m.functions:
                public_at.setdefault((m.stem, o), n)
        else:
            for n, _, o in omfedit.publics(objects[m.stem]):
                public_at.setdefault((m.stem, o), n)

    def define(name, m, offset):
        if name in publics:
            return
        if m.overlay and (m.stem, offset) in public_at:
            ALIAS[name] = public_at[(m.stem, offset)]
            return
        if m.overlay:
            public_at[(m.stem, offset)] = name
        if m.gap:
            m.region.labels[offset].append((name, "far"))
            m.region.public_extra = getattr(m.region, "public_extra", []) + [name]
        else:
            defines[m.stem].append((name, offset))
        publics[name] = m.stem

    unresolved = []
    stems = {m.stem: m for m in modules}
    for name in sorted(needed):
        if name in publics:
            continue
        target = aliases.get(name, name)
        if target in publics and target != name:
            # an alias of a public name: defined beside it
            pass
        if target in where:
            define(name, *where[target])
        elif target in syms:
            m, at = layout.address(syms[target])
            if m is None:
                unresolved.append((name, syms[target]))
            else:
                define(name, m, at)
        elif name in invented:
            define(name, *invented[name])
        elif re.fullmatch(r"\w+_AT_[0-9A-F]{4}", name) and name.rsplit("_AT_", 1)[0] in stems:
            stem, off = name.rsplit("_AT_", 1)
            define(name, stems[stem], int(off, 16))
        else:
            unresolved.append((name, None))
    for name, (m, at) in list(invented.items()):
        define(name, m, at)

    # ---- stub entries: every entry of an overlay needs a public at its offset
    entry_names = {}
    for i, st in ORIG.stub.items():
        if i in MARKS or i in EMPTY:
            continue
        names = []
        for off in st["entries"]:
            m, at = layout.at(i, off)
            if m is None:
                raise SystemExit(f"ovr{i:03d}: entry at {off:04X} in no module")
            have = [n for n, s in publics.items() if s == m.stem and offset_of(n, m, objects, defines) == at]
            if (m.stem, at) in public_at:
                names.append(public_at[(m.stem, at)])
            elif have:
                names.append(have[0])
            else:
                n = name_at(m, at, invented)
                define(n, m, at)
                names.append(n)
        entry_names[i] = names

    # ---- where each overlay name is: (overlay index, offset in the overlay segment)
    place = {}
    for m in modules:
        if not m.overlay:
            continue
        if m.gap:
            for o, v in m.region.labels.items():
                for n, _ in v:
                    place[n] = (m.index, m.org + o)
        else:
            for n, _, o in omfedit.publics(objects[m.stem]):
                place[n] = (m.index, m.org + o)
            for n, o in defines.get(m.stem, ()):
                place[n] = (m.index, m.org + o)
    # another name at an entry's place is the entry's name
    chosen = {(i, off): n for i, names in entry_names.items() for n, off in zip(names, ORIG.stub[i]["entries"])}
    for n, where_ in place.items():
        if where_ in chosen and chosen[where_] != n:
            ALIAS[n] = chosen[where_]

    entries = {i: list(zip(names, ORIG.stub[i]["entries"])) for i, names in entry_names.items()}
    stub_paras = {i: st["para"] for i, st in ORIG.stub.items()}
    if args.mod:
        if unresolved or gaps:
            modchange.stop(f"the exact link has names or code without a source: {unresolved} {[m.stem for m in gaps]}")
        moved = apply_changes(modules, layout, objects, changed, new, publics, public_at, where, syms, aliases,
                              defines, entries, glue, data_text, modchange.sources.by_stem(tree), args.pad_code)
        data_text = modchange.pad_data(modchange.code_words(data_text, moved.code), args.pad_data, args.pad_at)
        objects, defines, place = moved.objects, moved.defines, moved.place
        entries, stub_paras = moved.entries, moved.stub_paras
        (OUT / "run" / "ADDED-PUBLICS.TXT").write_text("".join(
            f"{s}\t{n}\t{o:04X}\n" for s in sorted(defines) for n, o in sorted(defines[s], key=lambda x: x[1])))

    write_order(modules, args.pad_code)
    write_glue(glue)
    write_marks()
    for m in gaps:
        write_gap(m, publics=not m.overlay)
    (OUT / "src" / "DGROUP.ASM").write_bytes(unalias(data_text).replace("\r\n", "\n").replace("\n", "\r\n")
                                             .encode("latin1"))
    if ALIAS:
        print("aliases:", ", ".join(f"{a}={b}" for a, b in sorted(ALIAS.items())))
    prepare_objects(modules, objects, defines, entries, place, stub_paras)
    print(f"modules: {sum(1 for m in modules if not m.gap)} compiled, {len(gaps)} from the original's bytes:")
    for m in gaps:
        print(f"  {m.stem}: {'ovr' if m.overlay else 'seg'}{m.index:03d} {m.org:04X}..{m.org + m.size:04X} "
              f"({m.size} bytes) {', '.join(n for n, _ in m.functions[:6])}")
    for item in unresolved:
        print("  unresolved", *item)
    if args.no_run:
        return
    rsp = response(modules, data_first=args.mod)
    tasm = [s.stem for s in (OUT / "src").glob("*.ASM")]
    assemble(tasm)
    entry_publics(entries)
    if args.mod:
        check_front(omfedit.read(OUT / "obj" / "DGROUP.OBJ"))
        move_near_code(moved)
    link(args.tlink, args.tlink == "TC101" and not args.released)
    out = OUT / "run" / "TCC.EXE"
    if args.mod:
        data_hash = modchange.modding.load_snapshot(str(BASE), modchange.HOW)["sources"]["DGROUP"][1]
        own_data = modchange.source_hash(str(data_source), tree) != data_hash
        finish_mod(out, moved, bool(changed or new or args.pad_data or args.pad_code), own_data)
        return
    if out.exists() and not args.raw:
        shutil.copyfile(out, OUT / "run" / "TCC-TLINK.EXE")
        reorder(out)
    if out.exists():
        subprocess.run([sys.executable, str(EXHUME / "tools" / "exediff.py"), str(out), "--config", str(ROOT / "exhume.toml")])
        if OUT == BASE.parent and not REPLACED and out.read_bytes() == ORIG.data:
            modchange.write_snapshot(CFG, BASE, {m.stem: m.src for m in modules if not m.gap},
                                     {"DGROUP": (OUT / "obj" / "DGROUP.OBJ", data_source)})


def offset_of(name, m, objects, defines):
    for n, o in m.functions:
        if n == name:
            return o
    if not m.gap:
        for n, s, o in omfedit.publics(objects[m.stem]):
            if n == name:
                return o
        for n, o in defines.get(m.stem, ()):
            if n == name:
                return o
    return None


# ---------------------------------------------------------------- the overlay manager's group

# Segment table entries 44..50: __OVRGROUP (0714h), 0x780 bytes in six paragraph-aligned
# segments of class OVRINFO, as OVERLAY.LIB's _OVRGROUP_ has them; the last is _EXEINFO_,
# whose segment table TLINK writes.  OVRMGR.ASM, OVREXMEM.ASM name the segments they use.
GLUE_PIECES = [(0x0714, 0x20, "OVRSEG0", ["BCC_SEG_46", "__OVRTRAP__"]),
               (0x0716, 0x10, "OVRSEG1", ["BCC_SEG_47"]),
               (0x0717, 0x10, "OVRSEG2", []),
               (0x0718, 0x120, "OVRSEG3", ["TCC_SEG_48"]),
               (0x072A, 0x50, "OVRSEG4", ["BCC_SEG_50"])]
GLUE_SEG = {0x0714: "OVRSEG0", 0x0716: "OVRSEG1", 0x0717: "OVRSEG2", 0x0718: "OVRSEG3", 0x072A: "OVRSEG4"}


def glue_publics():
    out = ["__SEGTABLE__", "__SEGTABEND__", "__EXENAME__", "__EXEDATE__", "DGROUP_END", "OVRSTUB0", "OVRSTUB1"]
    for _, _, _, names in GLUE_PIECES:
        out += names
    out += [n for n, a in symbols().items() if a.startswith("0714:")]
    return out


def glue_regions(layout, invented):
    syms = symbols()
    names = {n: int(a[5:], 16) for n, a in syms.items() if a.startswith("0714:")}
    out = []
    for para, size, seg, labels in GLUE_PIECES:
        base = para * 16
        region = Region(ORIG.image[base:base + size])
        region.publics = []
        for n in labels:
            region.labels[0].append((n, "far"))
            region.publics.append(n)
        for n, o in names.items():
            if base <= 0x7140 + o < base + size:
                region.labels[0x7140 + o - base].append((n, "byte"))
                region.publics.append(n)
        resident_relocations(region, base, layout, invented, segname_of, data=True)
        out.append((seg, region))
    return out


def declarations(regions, own=()):
    """Empty declarations of the segments and DGROUP that the regions' segment words name."""
    used = set()
    for r in regions:
        for _, text in r.items.values():
            m = re.match(r"dw\t(\S+)$", text)
            if m:
                used.add(m.group(1))
    out = []
    if "DGROUP" in used:
        out += ["DGROUP\t\tgroup\t_DATA", "_DATA\t\tsegment para public 'DATA'", "_DATA\t\tends"]
    for n in sorted(used - {"DGROUP"} - set(own)):
        cls = "CODE" if n.startswith("SEG") else ("DGEND" if n == "_DGEND" else "STUBSEG")
        align = "para" if n == "_DGEND" else "byte"
        out += [f"{n}\tsegment {align} public '{cls}'", f"{n}\tends"]
    return out


def write_glue(glue):
    lines = ["; GLUE.ASM: the overlay manager's group (generated by tools/link.py from the original)."]
    body, externs, publics = [], set(), []
    for seg, region in glue:
        publics += region.publics
        externs |= region.externs
        body.append(f"{seg}\tsegment para public 'OVRINFO'")
        body += region.lines()
        body.append(f"{seg}\tends")
    body += ["_EXEINFO_\tsegment para public 'OVRINFO'",
             "__SEGTABLE__\tlabel\tbyte", "__SEGTABEND__\tlabel\tbyte",
             "__EXENAME__\tlabel\tbyte", "__EXEDATE__\tlabel\tbyte",
             "_EXEINFO_\tends",
             "OVRSTUB0\tsegment para public 'STUBSEG'", "STUB_BASE\tlabel\tfar", "OVRSTUB0\tends",
             "OVRSTUB1\tsegment byte public 'STUBSEG'", "OVRSTUB1\tends"]
    lines.append("_OVRGROUP_\tgroup\tOVRHEAD,OVRSEG0,OVRSEG1,OVRSEG2,OVRSEG3,OVRSEG4,_EXEINFO_")
    lines += declarations([r for _, r in glue], own=list(GLUE_SEG.values()) + ["OVRSTUB0", "OVRSTUB1"])
    # entry 44 (flag 0, the group's size) and entry 45 (flag 4) both at 0714: the group's
    # first segment is empty, as a first segment's entry carries the group
    body = ["OVRHEAD\t\tsegment para public 'OVRINFO'", "OVRHEAD\t\tends"] + body
    lines += [f"\t\textrn\t{n}:far" for n in sorted(externs)]
    lines += [f"\t\tpublic\t{n}" for n in publics + ["__SEGTABLE__", "__SEGTABEND__", "__EXENAME__", "__EXEDATE__"]]
    lines += ["\t\tpublic\tZERO_OFFSET", "ZERO_OFFSET\t=\t0", "\t\tpublic\tSTUB_BASE"]
    lines += body + ["\t\tend"]
    write("GLUE", lines)


def write_marks():
    for i, names in MARKS.items():
        lines = [f"; MRK{i:03d}.ASM: the region marker ovr{i:03d}, one byte (generated by tools/link.py)."]
        lines += [f"\t\tpublic\t{n}" for n in names]
        lines += [f"OVR{i:03d}\tsegment byte public 'CODE'"] + [f"{n}\tlabel\tfar" for n in names]
        lines += ["\t\tdb\t0", f"OVR{i:03d}\tends", "\t\tend"]
        write(f"MRK{i:03d}", lines)
    for i in EMPTY:
        write(f"EMP{i:03d}", [f"; EMP{i:03d}.ASM: the empty overlay ovr{i:03d} (generated by tools/link.py).",
                              f"OVR{i:03d}\tsegment byte public 'CODE'", f"OVR{i:03d}\tends", "\t\tend"])


def write_gap(m, publics=True):
    """An overlay's gap lists no publics: OVRORDER names the overlay's entries (entry_publics)."""
    r = m.region
    lines = [f"; {m.stem}.ASM: {'ovr' if m.overlay else 'seg'}{m.index:03d} {m.org:04X}..{m.org + m.size:04X}, "
             "code that has no source yet: the original's bytes (generated by tools/link.py; not source)."]
    pubs = sorted(set(n for v in r.labels.values() for n, _ in v))
    lines += declarations([r], own=[m.segname])
    lines += [f"\t\textrn\t{n}:far" for n in sorted(r.externs - set(pubs))]
    if publics:
        lines += [f"\t\tpublic\t{n}" for n in pubs]
    lines.append(f"{m.segname}\tsegment byte public 'CODE'")
    lines += r.lines()
    lines += [f"{m.segname}\tends", "\t\tend"]
    write(m.stem, lines)


def resident_alignments():
    """[(table index, TASM alignment)] of the resident code segments, in the original's order."""
    out, prev_end = [], 0
    for i, (para, mx, fl, mn) in enumerate(ORIG.segs):
        if fl != 1 or i in ORIG.stub:
            continue
        if para * 16 + mn >= 0x7140:
            break
        start = para * 16 + mn
        align = "byte"
        if start != prev_end:
            align = "word" if start - prev_end == 1 and start % 2 == 0 else "para"
        out.append((i, align))
        prev_end = para * 16 + mx
    return out


def padded(i):
    """Whether --pad-code pads the code segment with this table index."""
    return i not in ORIG.stub or i not in MARKS and i not in EMPTY and i != MESSAGE_OVERLAY


def write_order(modules, pad=0):
    """pad: bytes of NOP at the start of each code segment (--pad-code); not in an overlay
    without code of its own, nor in the message overlay, which is read from its offset 0."""
    nops = [f"\t\tdb\t{pad} dup (90h)\t; --pad-code test padding"] if pad else []
    # No DOSSEG (as C0 has none): TLINK orders classes and segments by first sight, so this
    # module names them all in the original's order: the resident code, the overlay manager's
    # group, the stub class, DGROUP (_DATA, _BSS, _BSSEND, _STACK) and the end marker after it.
    lines = ["; ORDER.ASM: the original's segment order (generated by tools/link.py)"]
    for i, align in resident_alignments():
        lines += [f"SEG{i:03d}\tsegment {align} public 'CODE'"] + nops + [f"SEG{i:03d}\tends"]
    for seg, cls, align in [("OVRHEAD", "OVRINFO", "para"), ("OVRSTUB0", "STUBSEG", "para"),
                            ("_DATA", "DATA", "para"), ("_BSS", "BSS", "word"), ("_BSSEND", "BSSEND", "byte")]:
        lines += [f"{seg}\tsegment {align} public '{cls}'", f"{seg}\tends"]
    # _STACK and _DGEND: DGROUP.ASM, linked last, is where their classes are first seen
    lines += ["DGROUP\t\tgroup\t_DATA,_BSS,_BSSEND", "\t\tend"]
    write("ORDER", lines)
    ovl = ["; OVRORDER.ASM: the overlay segments in stub order (generated by tools/link.py)"]
    for i in sorted(ORIG.stub):
        ovl += [f"OVR{i:03d}\tsegment byte public 'CODE'"] + (nops if padded(i) else []) + [f"OVR{i:03d}\tends"]
    ovl.append("\t\tend")
    write("OVRORDER", ovl)


# ---------------------------------------------------------------- objects

# References whose offset half must be 0 although the name is in an overlay (as in
# bc20/bcc's modlink.py): MSGGET hands BCC_MESSAGE_IMAGE (the message overlay, ovr092, which
# has no stub entries) to OVR_ENSURE_IMAGE_LOADED as segment:0.  TLINK would send the
# offset half to a stub entry, so it is pointed at ZERO_OFFSET, an absolute 0 (GLUE.ASM).
OFFSET_ZERO = {"MSGGET": [("BCC_MESSAGE_IMAGE", "ZERO_OFFSET")]}

# References whose segment half names an overlay that has no stub entries: a public there
# would make TLINK give it one.  As bc20/bcc's exact link binds BCC_MESSAGE_IMAGE
# (integrate_sources.py, NATIVE_FAR_BINDINGS: __SEGTABLE__ plus a paragraph delta), the
# segment word is bound to a resident name and the paragraphs between them are stored in
# the word, which TLINK adds the frame to: here STUB_BASE (OVRSTUB0, the first stub's
# paragraph) plus the paragraphs to the overlay's stub.  {module: [(name, overlay index)]}
SEGMENT_BOUND = {"MSGGET": [("BCC_MESSAGE_IMAGE", 92)]}

# The same binding for the overlay manager group's segments that the code takes as segments
# of their own (the original's mov bx,072Ah, mov word ptr [bp+8],072Fh): TLINK takes a name
# in a grouped segment relative to the group (0714h), so the segment words are bound to
# STUB_BASE with the paragraphs from there.  {name: index in the segment table}
GROUP_SEGMENTS = {"TCC_SEG_48": 48, "BCC_SEG_50": 49, "__SEGTABLE__": 50}


def bind_segments(records, paras):
    """Point the segment (base) fixups to the externs in paras (name -> paragraph) at
    STUB_BASE, the first stub's paragraph, and store paragraph - STUB_BASE in each word:
    TLINK adds the frame to what the word holds."""
    base = min(st["para"] for st in ORIG.stub.values())
    names = omfedit.externs(records)
    want = {names.index(n) + 1: p for n, p in paras.items() if n in names}
    if not want:
        return records, 0
    if "STUB_BASE" in names:
        new = names.index("STUB_BASE") + 1
    else:
        new = len(names) + 1
        last_ext = max(i for i, (k, _) in enumerate(records) if k in (0x8C, 0xB4))
        records = records[:last_ext + 1] + [(0x8C, b"\x09STUB_BASE\x00")] + records[last_ext + 1:]
    out, patches, last, used = [], [], None, set()
    for kind, body in records:
        if kind == 0xA0:
            seg, j = omfedit.index(body, 0)
            last = (seg, body[j] | body[j + 1] << 8)
        elif kind == 0x9C:
            pieces, cursor = [], 0
            for start, end, locat, method, span in omfedit._fixups(body):
                if not span or method & 3 != 2:
                    continue
                target, _ = omfedit.index(body, span[0])
                if target not in want:
                    continue
                if (locat >> 10) & 0x0F != 2:
                    used.add(target)
                    continue
                patches.append((last[0], last[1] + (locat & 0x3FF), (want[target] - base) & 0xFFFF))
                pieces.append(body[cursor:span[0]] + omfedit.put_index(new))
                cursor = span[1]
            body = b"".join(pieces) + body[cursor:]
        out.append((kind, body))
    for seg, at, value in patches:
        out = omfedit.patch_word(out, seg, at, value)
    return out, len(patches)

def target_frames(records):
    """Give far-pointer fixups to an extern the target's frame (method F5).  Inline asm's
    `dd NAME` in a code segment gets its own segment as frame (F0), which TLINK refuses
    when NAME lies in a lower segment (RHAPI's call to F_LXLSH@); the original's pointer
    carries the target's segment, which is what F5 gives."""
    # The same for a segment frame (F0) whose segment is in a group: TASM gives C0's
    # references to SAVED_INT18_VECTOR, declared in its _BSS, the frame _BSS, which TLINK
    # takes at _BSS's own paragraph (DS:5890); the original has them DGROUP-relative (F1).
    member = {}
    for g, (kind, body) in enumerate([r for r in records if r[0] == 0x9A], 1):
        _, j = omfedit.index(body, 0)
        while j < len(body):
            s, j = omfedit.index(body, j + 1)
            member[s] = g
    out, count = [], 0
    for kind, body in records:
        if kind == 0x9C:
            pieces, cursor = [], 0
            for start, end, locat, method, span in omfedit._fixups(body):
                fixdat = body[start + 2] if body[start] & 0x80 else None
                if fixdat is None or fixdat & 0x80 or (fixdat >> 4) & 7 != 0 or method & 3 != 2:
                    continue
                frame, after = omfedit.index(body, start + 3)        # the frame datum
                if (locat >> 10) & 0x0F == 3:
                    new = bytes([0x50 | (fixdat & 0x0F)])
                elif frame in member:
                    new = bytes([0x10 | (fixdat & 0x0F)]) + omfedit.put_index(member[frame])
                else:
                    continue
                pieces.append(body[cursor:start + 2] + new)
                cursor = after
                count += 1
            body = b"".join(pieces) + body[cursor:]
        out.append((kind, body))
    return out, count


def rename_externs(records, mapping):
    """Rename EXTDEF names: mapping old -> new (ALIAS)."""
    out = []
    for kind, body in records:
        if kind in (0x8C, 0xB4):
            parts, j = [], 0
            while j < len(body):
                n = body[j]
                name = body[j + 1:j + 1 + n].decode("latin1")
                _, k = omfedit.index(body, j + 1 + n)
                name = mapping.get(name, name)
                parts.append(bytes([len(name)]) + name.encode("latin1") + body[j + 1 + n:k])
                j = k
            body = b"".join(parts)
        out.append((kind, body))
    return out


def prepare_objects(modules, objects, defines, overlay_entries, place, stub_paras):
    for m in modules:
        if m.gap:
            continue
        records = rename_externs(objects[m.stem], ALIAS)
        records, count = target_frames(records)
        if count:
            print(f"  {m.stem}: {count} fixup frame(s) changed (target_frames)")
        segs = omfedit.segments(records)
        ci = next(i for i, s in enumerate(segs, 1) if CFG.is_code_class(s[1]))
        records = omfedit.rename_lnames(records, {segs[ci - 1][0]: m.segname})
        for extern_name, absolute in OFFSET_ZERO.get(m.stem, ()):
            records, count = omfedit.retarget_offsets(records, extern_name, absolute)
            if count != 1:
                raise SystemExit(f"{m.stem}: expected one offset reference to {extern_name}, found {count}")
        paras = {n: stub_paras[i] for n, i in SEGMENT_BOUND.get(m.stem, ())}
        if not m.overlay:
            paras.update({n: ORIG.segs[i][0] for n, i in GROUP_SEGMENTS.items()})
        records, count = bind_segments(records, paras)
        # the message overlay must get no public (it would be a stub entry): its extern, no
        # fixup's target any more, is renamed to the absolute ZERO_OFFSET.  (An extern of
        # __SEGTABLE__ is kept: TLINK writes the segment table only when it is referenced.)
        records = rename_externs(records, {n: "ZERO_OFFSET" for n, _ in SEGMENT_BOUND.get(m.stem, ())})
        if count and m.stem not in SEGMENT_BOUND:
            print(f"  {m.stem}: {count} segment word(s) bound to STUB_BASE (GROUP_SEGMENTS)")
        if m.overlay:
            # The overlay's publics are OVRORDER's (entry_publics); a name of this overlay
            # that is no entry (the original had it inside one module) is reached
            # segment-relative instead, as a public would be a stub entry
            entries = {n for n, _ in overlay_entries.get(m.index, ())}
            near = {n: (place[n][1] - m.org) & 0xFFFF for n in omfedit.externs(records)
                    if n in place and place[n][0] == m.index and n not in entries}
            records, count = segment_relative(records, ci, near)
            if count:
                print(f"  {m.stem}: {count} reference(s) to {', '.join(sorted(near))} made segment-relative")
            records = [r for r in records if not names_code(r, ci)]
            omfedit.write(records, OUT / "obj" / f"{m.stem}.OBJ")
            continue
        pubs = [(n, s, o) for n, s, o in omfedit.publics(records)] + [(n, ci, o) for n, o in defines.get(m.stem, ())]
        records = [r for r in records if not names_code(r, ci)]
        records = omfedit.add_publics(records, [(n, s, o) for n, s, o in pubs if s == ci])
        omfedit.write(records, OUT / "obj" / f"{m.stem}.OBJ")


def names_code(record, ci):
    """Whether record is a PUBDEF of the code segment (index ci); those of a changed source's
    own data (--mod) stay in its object."""
    kind, body = record
    return kind in (0x90, 0xB6) and omfedit.index(body, omfedit.index(body, 0)[1])[0] == ci


def segment_relative(records, ci, near):
    """Retarget the fixups to the externs in near (name -> displacement from this object's
    piece of its code segment, segment index ci) at that segment, method T0, with the
    displacement.  An extern frame (F2) becomes the target's (F5)."""
    if not near:
        return records, 0
    names = omfedit.externs(records)
    disp = {names.index(n) + 1: d for n, d in near.items()}
    out, count = [], 0
    for kind, body in records:
        if kind == 0x9C:
            pieces, cursor = [], 0
            for start, end, locat, method, span in omfedit._fixups(body):
                if not span or method & 3 != 2:
                    continue
                target, _ = omfedit.index(body, span[0])
                if target not in disp:
                    continue
                fixdat = body[start + 2]
                frame = b""
                if fixdat & 0x80:
                    newdat = fixdat & 0xF0
                else:
                    method_f = (fixdat >> 4) & 7
                    if method_f < 2:
                        frame = body[start + 3:span[0]]
                    newdat = (0x50 if method_f == 2 else fixdat & 0x70)
                old = 0 if fixdat & 0x04 else body[span[1]] | body[span[1] + 1] << 8
                d = (disp[target] + old) & 0xFFFF
                pieces.append(body[cursor:start] + body[start:start + 2] + bytes([newdat]) + frame
                              + omfedit.put_index(ci) + d.to_bytes(2, "little"))
                cursor = end
                count += 1
            body = b"".join(pieces) + body[cursor:]
        out.append((kind, body))
    return out, count


def entry_publics(entries):
    """Every overlay's publics, in OVRORDER.OBJ (the first, empty, piece of each overlay
    segment, so an offset there is the segment's): TLINK gives each public of an overlay
    segment a stub entry, numbered from the last public listed, so they are listed in the
    reverse of the original's entry order.  The original's overlays were one module each and
    their entries interleave what are several modules here; one list orders them all."""
    path = OUT / "obj" / "OVRORDER.OBJ"
    records = omfedit.read(path)
    index = {name: k for k, (name, _, _) in enumerate(omfedit.segments(records), 1)}
    defs = []
    for i in sorted(entries):
        for name, off in reversed(entries[i]):
            defs.append((name, index[f"OVR{i:03d}"], off))
    omfedit.write(omfedit.add_publics(records, defs), path)


def response(modules, data_first=False):
    """data_first (--mod): DGROUP.ASM before the modules, so that their data follows its own."""
    resident = [m.stem for m in modules if not m.overlay]
    overlaid = [m.stem for m in modules if m.overlay]
    # marks and empties in their stub order
    stubs = []
    for i in sorted(ORIG.stub):
        if i in MARKS:
            stubs.append(f"MRK{i:03d}")
        elif i in EMPTY:
            stubs.append(f"EMP{i:03d}")
        else:
            stubs += [m.stem for m in modules if m.overlay and m.index == i]
    # TCC.EXE's overlay stream starts with the message overlay (ovr092), then 053.. in order
    first = [s for s in stubs if s in {m.stem for m in modules if m.overlay and m.index == MESSAGE_OVERLAY}]
    stubs = first + [s for s in stubs if s not in first]
    c0 = resident.index("C0")
    resident = ["C0"] + resident[:c0] + resident[c0 + 1:]
    objs = ["ORDER"] + resident + ["GLUE"] + ["/o", "OVRORDER"] + stubs + ["/o-", "DGROUP"]
    if data_first:
        objs = ["ORDER", "DGROUP"] + objs[1:-2]
    # /o and /o- stay on one line with the name after them: at a line's end they would cost the
    # line its "+", and TLINK would take the next line for the program's name
    words, lines = [], []
    for o in objs:
        if words and words[-1] in ("/o", "/o-"):
            words[-1] += " " + o
        else:
            words.append(o)
    for k in range(0, len(words), 6):
        lines.append(" ".join(words[k:k + 6]))
    text = "/c /m /s " + " +\r\n".join(lines) + "\r\ntcc.exe\r\ntcc.map\r\n\r\n"
    text = text.replace("+\r\n/o ", "/o ")
    (OUT / "run" / "LINK.RSP").write_bytes(text.encode("latin1"))
    return text


def dos(outdir, args, timeout=900):
    r = subprocess.run(["node", str(EXHUME / "tools" / "dosrun.mjs"), str(outdir), *args, "-t", str(timeout)],
                       capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(r.stdout + r.stderr)


def assemble(stems):
    tasm = ROOT / "toolchain" / "BC20" / "BIN" / "TASM.EXE"
    args = ["--stage", str(tasm)]
    lines = []
    for stem in stems:
        args += ["-f", str(OUT / "src" / f"{stem}.ASM"), "-O", f"{stem}.OBJ", "-o", f"{stem}.TXT"]
        lines += ["-c", f"TASM /ml {stem}.ASM > {stem}.TXT"]
    dos(OUT / "src", args + lines)
    for stem in stems:
        made = OUT / "src" / f"{stem}.OBJ"
        if not made.exists():
            raise SystemExit((OUT / "src" / f"{stem}.TXT").read_text(errors="replace"))
        shutil.move(made, OUT / "obj" / f"{stem}.OBJ")


def reorder(path):
    """Put TLINK's output in TCC.EXE's order, as bc20/bcc's exact link does after TLINK
    (tools/repack_overlay_stream.py there), moving bytes and changing no byte's value:
    - the MZ relocation table: the same entries, in the original's order (TLINK writes them
      module by module and, in a module, in its fixups' order: the original's modules and
      their fixup order are not those of these sources);
    - the overlay stream: the same records (code, then fixup words), at the original's file
      positions (the message overlay, ovr092, first), and each stub's file position word.
    Raises if the entries or the records differ in anything but their order."""
    new = bytearray(Path(path).read_bytes())
    old = ORIG.data
    h = struct.unpack_from("<14H", old, 0)
    count, table = h[3], h[12]
    a = [old[table + 4 * k:table + 4 * k + 4] for k in range(count)]
    b = [bytes(new[table + 4 * k:table + 4 * k + 4]) for k in range(count)]
    if sorted(a) != sorted(b):
        raise SystemExit("reorder: the relocation entries differ")
    new[table:table + 4 * count] = b"".join(a)
    fbov = ORIG.end
    if new[fbov:fbov + 4] != b"FBOV" or len(new) != len(old):
        raise SystemExit("reorder: the overlay stream is not where the original's is")
    size = w16(old, fbov + 4) | w16(old, fbov + 6) << 16
    stream = bytearray(size)
    covered = 0
    for i, st in ORIG.stub.items():
        at = ORIG.hdr + st["para"] * 16
        fpos_old, csize, fsize = struct.unpack_from("<IHH", old, at + 4)
        fpos_new, csize2, fsize2 = struct.unpack_from("<IHH", new, at + 4)
        if (csize, fsize) != (csize2, fsize2):
            raise SystemExit(f"reorder: ovr{i:03d}'s record sizes differ")
        rec = bytearray(new[fbov + 16 + fpos_new:fbov + 16 + fpos_new + csize + fsize])
        # the fixup list: the same words, in the original's order (TLINK lists them as the
        # objects give them; the original's overlay was one module)
        fix_old = old[fbov + 16 + fpos_old + csize:fbov + 16 + fpos_old + csize + fsize]
        words = lambda b: sorted(b[k:k + 2] for k in range(0, len(b), 2))
        if words(fix_old) != words(rec[csize:]):
            raise SystemExit(f"reorder: ovr{i:03d}'s fixup words differ")
        rec[csize:] = fix_old
        stream[fpos_old:fpos_old + csize + fsize] = rec
        covered += csize + fsize
        struct.pack_into("<I", new, at + 4, fpos_old)
    new[fbov + 16:] = stream
    Path(path).write_bytes(bytes(new))
    print(f"reorder: {count} relocations and {len(ORIG.stub)} overlay records in the original's order "
          f"({size - covered} bytes of the stream between records)")


# ---------------------------------------------------------------- the modding build (--mod)

class Moved:
    """The exact link's plan with the changed and new sources in it (apply_changes)."""


def apply_changes(modules, layout, base, changed, new, publics, public_at, where, syms, aliases,
                  defines, entries, glue, data_text, paths, pad=0):
    """Put the changed and new objects into the plan made from the snapshot's objects, and move
    what their sizes move.  modules is brought up to date (org, size, new modules at the end of
    the segment they join); everything else is returned as a Moved.  paths: {stem: source}; pad: --pad-code."""
    out, stop = Moved(), modchange.stop
    out.modules = modules
    by_stem = {m.stem: m for m in modules}
    out.objects = dict(base)
    out.objects.update({s: omfedit.read(p) for s, p in changed.items()})
    movers = {}
    for s in changed:
        first = modchange.first_function(by_stem[s].src)    # in src/
        movers[s] = modchange.Mover(s, CFG, base[s], out.objects[s], [o for _, o in by_stem[s].functions],
                                    first and first == modchange.first_function(paths[s]))
    for stem, (path, anchor) in new.items():
        index = by_stem[anchor].index
        out.objects[stem] = omfedit.read(path)
        by_stem[stem] = Module(stem, index, 0, 0, 0, path)
        modules.insert(max(k for k, x in enumerate(modules) if x.index == index) + 1, by_stem[stem])
    edited = sorted(set(changed) | set(new))

    def at(m, offset, name):
        """Where an offset of the original's module m is now."""
        return movers[m.stem].place(offset, name) if m.stem in movers else offset

    # ---- sizes, and each module's place in its segment (m.org and m.size stay the
    # original's until the end: layout looks addresses up with them)
    members, size, org = defaultdict(list), {}, {}
    for m in modules:
        members[m.index].append(m)
        _, size[m.stem] = modchange.code_segment(CFG, m.stem, out.objects[m.stem])
        if m.stem not in edited and size[m.stem] != m.size:
            stop(f"{m.stem}: the snapshot's object has {size[m.stem]} bytes of code, its target {m.size}")
    out.resident_start, end = {}, 0
    for i, align in resident_alignments():
        unit = {"byte": 1, "word": 2, "para": 16}[align]
        start = out.resident_start[i] = (end + unit - 1) // unit * unit
        end = start + pad + sum(size[m.stem] for m in members[i])
    for i, ms in members.items():
        cursor = out.resident_start.get(i, 0) % 16 + (pad if padded(i) else 0)
        for m in ms:
            org[m.stem] = cursor
            cursor += size[m.stem]
        if cursor > 0xFFF0:
            stop(f"{ms[0].segname} would be {cursor} bytes: a code segment holds 64 KB")

    # ---- names: who defines and who uses what now
    final, owned = {}, {}
    for stem, records in out.objects.items():
        ci, _ = modchange.code_segment(CFG, stem, records)
        for n, s, o in omfedit.publics(records):
            if s == ci:
                if n in final:
                    stop(f"{n} is defined in both {final[n][0]} and {stem}")
                final[n] = (stem, o)
            elif n in owned or publics.get(n) == "DGROUP":
                stop(f"{n} is defined in both {owned.get(n, 'DGROUP.ASM')} and {stem}")
            else:
                owned[n] = stem     # its own data
    for stem in edited:
        had = {n for n, _, _ in omfedit.publics(base[stem])} if stem in base else set()
        for n in sorted({n for n, (s, _) in final.items() if s == stem} - had):
            if n in publics and publics[n] not in by_stem:
                stop(f"{stem} defines {n}, a name of {publics[n]}")
            if n in ALIAS:
                stop(f"{stem} defines {n}, which is another name of {ALIAS[n]} in the original: use a new name")
    users = defaultdict(set)
    for stem, records in out.objects.items():
        for n in omfedit.externs(records):
            users[ALIAS.get(n, n)].add(stem)
    for n in {n for _, region in glue for n in region.externs}:
        users[ALIAS.get(n, n)].add("GLUE")
    for n in re.findall(r"extrn\t(\S+):far", data_text):
        users[ALIAS.get(n, n)].add("DGROUP")

    # ---- labels other modules use that are no public of the object
    out.defines, added = defaultdict(list), {}

    def define(n, m, o):
        added[n] = m.stem
        out.defines[m.stem].append((n, at(m, o, n)))

    for stem, labels in defines.items():
        for n, o in labels:
            if n in final:
                continue
            if n in users or stem not in movers:
                define(n, by_stem[stem], o)
                continue
            try:        # only an entry of the original's, which nothing uses: kept if it is there
                define(n, by_stem[stem], o)
            except SystemExit:
                del added[n]
    for n in sorted(users):     # public in the matched object, not in the changed one
        if publics.get(n) in movers and n not in final and n not in added:
            stem = publics[n]
            o = next((o for x, _, o in omfedit.publics(base[stem]) if x == n), None)
            if o is not None:
                define(n, by_stem[stem], o)
    bound = {n for names in SEGMENT_BOUND.values() for n, _ in names}
    missing = set()
    for stem in edited:
        before = set(omfedit.externs(base[stem])) if stem in base else set()
        for n in omfedit.externs(out.objects[stem]):
            if n not in before and (n in bound or n in GROUP_SEGMENTS and by_stem[stem].overlay):
                stop(f"{stem} uses {n}: only {', '.join(SEGMENT_BOUND) if n in bound else 'resident code'} can "
                     "reach that segment (tools/link.py, SEGMENT_BOUND and GROUP_SEGMENTS)")
            known = ALIAS.get(n, n)
            if n in bound or known in final or known in added or n in owned or n in publics and publics[n] not in by_stem:
                continue
            target, m, o = aliases.get(n, n), None, None    # a name no source used until now
            if target in where:
                m, o = where[target]
            elif target in syms:
                m, o = layout.address(syms[target])
            if m is None:
                missing.add(f"{n} ({stem})")
                continue
            known = public_at.get((m.stem, o)) if m.overlay else None
            if known in final or known in added:
                ALIAS[n] = known
                users[known].add(stem)
            else:
                define(n, m, o)
    if missing:
        stop("nothing defines " + ", ".join(sorted(missing)))

    # ---- the overlays: where each name is, and the stub entries
    out.place = {n: (by_stem[s].index, org[s] + o) for n, (s, o) in final.items() if by_stem[s].overlay}
    out.place.update({n: (by_stem[s].index, org[s] + o) for s, labels in out.defines.items() if by_stem[s].overlay
                      for n, o in labels})
    out.entries = {}
    for i, old in entries.items():
        out.entries[i] = []
        for n, _ in old:
            if out.place.get(n, (None,))[0] == i:
                out.entries[i].append((n, out.place[n][1]))
            else:
                print(f"  ovr{i:03d}: no stub entry for {n}, which the changed sources no longer have there")
    for n in sorted(set(users) & set(out.place) - bound):
        i, o = out.place[n]
        outside = sorted(u for u in users[n] if u not in by_stem or by_stem[u].index != i)
        if outside and n not in {x for x, _ in out.entries[i]}:
            print(f"  ovr{i:03d}: a new stub entry for {n} (used by {', '.join(outside[:4])})")
            out.entries[i].append((n, o))

    # ---- the stubs' paragraphs (bind_segments): a header of 20h bytes and 5 for each entry
    out.stub_paras, para = {}, min(st["para"] for st in ORIG.stub.values())
    for i in sorted(ORIG.stub):
        out.stub_paras[i] = para
        para += (0x20 + 5 * len(out.entries.get(i, ORIG.stub[i]["entries"])) + 15) // 16

    # ---- the near code offsets that data holds as numbers
    out.words = {seg: {} for seg in NEAR_BASE}
    for seg, offset, index, value, what in modchange.near_code_words(lambda s, o: ORIG.word(near_base(ORIG, s) + o)):
        m, o = layout.at(index, value)
        if m is None:
            stop(f"{what} holds {value:04X}, no code of segment {index}")
        name = next((n for n, x in m.functions if x == o), None)
        now = final[name][1] if name in final and final[name][0] == m.stem else \
            at(m, o, f"{name or f'{m.stem}+{o:04X}'} (the near pointer in {what})")
        out.words[seg][offset] = (value, org[m.stem] + now)
    # the functions that DGROUP.ASM's near code pointers name (; @code NAME)
    out.code = {}
    for name in modchange.code_names(data_text):
        if name in final:
            stem, o = final[name]
        else:
            m, o = where.get(name, (None, 0))
            if name in modchange.STATIC_CODE:
                stem, o = modchange.STATIC_CODE[name]
                m = by_stem[stem]
            if m is None:
                stop(f"DGROUP.ASM: ; @code {name}: no such function (a new one cannot be static)")
            stem, o = m.stem, at(m, o, f"{name} (a near pointer in DGROUP.ASM)")
        out.code[name] = org[stem] + o
    for m in modules:
        m.org, m.size = org[m.stem], size[m.stem]
    return out


# the segments of modchange.NEAR_CODE, and the module that holds each
NEAR_BASE = {"OVRSEG3": "GLUE"}


def near_base(exe, seg):
    return exe.segs[GROUP_SEGMENTS["TCC_SEG_48"]][0] * 16


def move_near_code(moved):
    for seg, stem in NEAR_BASE.items():
        path, words = OUT / "obj" / f"{stem}.OBJ", moved.words[seg]
        omfedit.write(modchange.patch_words(omfedit.read(path), seg, words, stem), path)
        count = sum(old != now for old, now in words.values())
        if count:
            print(f"  {stem}: {count} near code offset(s) moved (tools/modchange.py, NEAR_CODE)")


def check_front(new):
    """What DGROUP.ASM has to keep: its segments, and the start-up words at their offsets."""
    old = omfedit.read(BASE / "DGROUP.OBJ")
    if [s[:2] for s in omfedit.segments(new)] != [s[:2] for s in omfedit.segments(old)]:
        modchange.stop("DGROUP.ASM: its segments are not the original's")
    now, was = ({n: o for n, s, o in omfedit.publics(r) if s == 1} for r in (new, old))
    for n, o in was.items():
        if o <= START_UP_END and now.get(n) != o:
            modchange.stop(f"DGROUP.ASM: {n} was at DS:{o:04X} and " + (f"is at DS:{now[n]:04X}" if n in now else "is gone")
                           + f": the start-up words (DS:0000..{START_UP_END - 1:04X}) are numbers in C0.ASM and "
                           "OVRMGR.ASM and cannot move. Add data after them")


def data_moves(exe):
    """(segments, function): where DGROUP.ASM's segments start in exe, and a function that gives
    the new DGROUP offset of one of the original's: it keeps its distance to the nearest name
    at or before it that is still there."""
    old, new = omfedit.read(BASE / "DGROUP.OBJ"), omfedit.read(OUT / "obj" / "DGROUP.OBJ")
    made = modchange.read_map(OUT / "run" / "TCC.MAP")
    base = {}
    for i, (seg, cls, _) in enumerate(omfedit.segments(new), 1):
        para, offset = next((p, o) for p, o, _, m in made[seg, cls] if m == "DGROUP.ASM")
        base[i] = para * 16 + offset - exe.dgroup
    was = {1: 0, 2: BSS_START, 3: BSS_CLEAR_END, 4: STACK}
    now = {n: base[s] + o for n, s, o in omfedit.publics(new)}
    places = {was[s] + o: now[n] for n, s, o in omfedit.publics(old) if s in was and n in now}
    places.update({0: 0})
    for s, start in was.items():
        places.setdefault(start, base[s])
    starts = sorted(places)

    def place(offset):
        start = starts[bisect.bisect_right(starts, offset) - 1]
        return places[start] + offset - start
    return base, place


def check_data(now, moved, own_data):
    """Compare the linked DGROUP with the original's, every byte at its new place: the near
    pointers of map/data-pointers.tsv must have followed what they point at, near code
    pointers hold the offsets worked out, and nothing else may differ (far pointers are TLINK's).
    Where DGROUP.ASM itself is edited, the differences are only counted."""
    stop, old = modchange.stop, ORIG
    base, place = data_moves(now)
    size = w16(now.data, 0x10)
    if now.dgroup != w16(now.data, 0x0E) * 16 or size != place(STACK_TOP):
        stop(f"the stack's top is DS:{place(STACK_TOP):04X} and the program's SP {size:04X}")
    was, new = old.image[old.dgroup:], now.image[now.dgroup:]
    skip, wrong = set(), []
    for r in old.relocs:
        if old.dgroup <= r < old.dgroup + BSS_START:
            at = r - old.dgroup
            skip.update(range(at - 2, at + 2))
            if old.word(r) * 16 == old.dgroup and w16(new, place(at - 2)) != place(w16(was, at - 2)):
                wrong.append(at - 2)
    pointers = 0
    for line in (ROOT / "map" / "data-pointers.tsv").read_text().splitlines():
        if line and not line.startswith("#"):
            at, name, kind, _ = line.split("\t")
            at = int(at, 16)
            want = place(w16(was, at)) if kind == "data" else moved.code.get(name)
            skip.update((at, at + 1))
            pointers += 1
            if w16(new, place(at)) != want:
                wrong.append(at)
    wrong += [i for i in range(BSS_START) if i not in skip and was[i] != new[place(i)]]
    if wrong and not own_data:
        stop(f"DGROUP differs from the original's at {len(wrong)} place(s), the first at DS:{min(wrong):04X} there")
    print(f"DGROUP: {size:04X} bytes (the original's {STACK_TOP:04X}), _BSS at {place(BSS_START):04X}, the stack at "
          f"{place(STACK):04X}; {pointers} near pointers checked" + (
              f"; {len(wrong)} byte(s) or pointers differ, the first at DS:{min(wrong):04X} in the original "
              "(DGROUP.ASM is edited)" if wrong else ""))


def finish_mod(path, moved, edited, own_data):
    """edited: code or layout changed; own_data: DGROUP.ASM itself is edited."""
    text = (OUT / "run" / "LINK.TXT").read_text(errors="replace")
    if not path.exists() or re.search(r"Error|Fatal|Undefined|Warning", text):
        path.unlink(missing_ok=True)
        modchange.stop("TLINK failed:\n" + text[-3000:])
    shutil.copyfile(path, OUT / "run" / "TCC-TLINK.EXE")
    made = path.with_suffix(".NEW")
    path.rename(made)               # TCC.EXE is there only once it has passed the checks
    reorder_mod(made)
    check_layout(made, moved)
    check_data(Original(made.read_bytes()), moved, own_data)
    same = made.read_bytes() == ORIG.data
    if not edited and not own_data and not same:
        modchange.stop(f"no source is changed, and the result is not the exact link's ({made})")
    made.rename(path)
    print(f"modding build: {path}, {path.stat().st_size} bytes (the original: {len(ORIG.data)}"
          f"{', identical' if same else ''})")


def reorder_mod(path):
    """reorder() for a program whose sizes may differ: the overlay records in the original's
    order, each with the room TLINK gave it (its size to the next paragraph, at times one or
    more over), the rest of the room 0 (nothing reads it: Exhume's clear_overlay_padding);
    the relocation table and each overlay's fixup words in the original's order where they are
    the original's, else as TLINK wrote them, since nothing depends on their order."""
    new, old = bytearray(path.read_bytes()), ORIG.data
    now = Original(bytes(new))

    def relocations(d):
        count, table = w16(d, 6), w16(d, 0x18)
        return [bytes(d[table + 4 * k:table + 4 * k + 4]) for k in range(count)]
    if sorted(relocations(new)) == sorted(relocations(old)):
        table = w16(new, 0x18)
        new[table:table + 4 * w16(new, 6)] = b"".join(relocations(old))
    fbov = now.end
    size, = struct.unpack_from("<I", new, fbov + 4)
    if new[fbov:fbov + 4] != b"FBOV" or len(new) != fbov + 16 + size:
        modchange.stop("the overlay stream is not at the end of the program")
    records = lambda exe, i: (exe.stub[i]["code"], [bytes(exe.data[k:k + 2]) for k in range(
        exe.stub[i]["base"] + len(exe.stub[i]["code"]),
        exe.stub[i]["base"] + len(exe.stub[i]["code"]) + 2 * len(exe.stub[i]["fixups"]), 2)])
    order = lambda exe: sorted(exe.stub, key=lambda i: (exe.stub[i]["fpos"], len(exe.stub[i]["code"]) > 0, i))
    ends = [now.stub[i]["fpos"] for i in order(now)[1:]] + [size]
    room = {i: end - now.stub[i]["fpos"] for i, end in zip(order(now), ends)}
    stream = bytearray()
    for i in order(ORIG):
        code, fixups = records(now, i)
        was = records(ORIG, i)[1]
        record = code + b"".join(was if sorted(was) == sorted(fixups) else fixups)
        struct.pack_into("<I", new, now.hdr + now.stub[i]["para"] * 16 + 4, len(stream))
        stream += record + bytes(room[i] - len(record))
    path.write_bytes(bytes(new[:fbov + 16] + stream))


def check_layout(path, moved):
    """Compare what TLINK made with what apply_changes worked out."""
    stop, now = modchange.stop, Original(path.read_bytes())
    if [s[2] for s in now.segs] != [s[2] for s in ORIG.segs]:
        stop("the segment table does not have the original's segments")
    first = min(ORIG.stub)
    distance = lambda exe, i: exe.segs[i][0] - exe.stub[first]["para"]
    for i, st in now.stub.items():
        if st["entries"] != ([o for _, o in moved.entries[i]] if i in moved.entries else ORIG.stub[i]["entries"]):
            stop(f"ovr{i:03d}: its stub entries are not the ones worked out")
        if distance(now, i) != moved.stub_paras[i] - moved.stub_paras[first]:
            stop(f"ovr{i:03d}: its stub is not at the paragraph worked out")
    for i in GROUP_SEGMENTS.values():
        if distance(now, i) != distance(ORIG, i):
            stop(f"segment {i}, of the overlay manager, is not at the original's distance from the stubs")
    made = modchange.read_map(OUT / "run" / "TCC.MAP")
    pieces = defaultdict(list)
    for m in moved.modules:
        pieces[m.index, m.segname].append((m.org, m.size))
    for (i, seg), want in pieces.items():
        head, *got = made.get((seg, ":OVY" if i in ORIG.stub else "CODE"), [(0, 0, 0, "")])
        if [(offset, length) for _, offset, length, _ in got] != want or \
                i not in ORIG.stub and head[0] * 16 + head[1] != moved.resident_start[i]:
            stop(f"{seg}: TLINK's map does not have its modules where they were worked out to be")
    for seg, words in moved.words.items():
        for offset, (_, value) in words.items():
            if now.word(near_base(now, seg) + offset) != value:
                stop(f"{seg}:{offset:04X} does not hold the near code offset {value:04X}")


LINK_DATE = (1990, 9, 18)


# TLINK 3.01 (Turbo C++ 1.01's TLINK.EXE, 53510 bytes) keeps two tests whose outcome no longer
# matters; what TCC.EXE has in the two places it differs from a 3.01 link is what their other
# side gives.  (offset in TLINK.EXE's load image, 3.01's bytes, the bytes that take the
# other side)
# - 5F7C, the stack: `cmp byte ptr [16h],1 / je` chooses SS:SP = the stack segment's
#   paragraph : its length, where a group is one segment to TLINK (DGROUP: 09D9:9E70).  3.01
#   never sets [16h] and goes on to move SS up to the first stack piece (1240:1800).  The je
#   becomes a jmp.
# - 385E, a segment word in overlay code: after `or bl,1` for a segment (base) fixup that
#   needs a thunk comes `test byte ptr [115h],8 / je / jmp` (bit 8: the fixup is a far
#   pointer), both ways to the same place; the same is in TLINK 4.0 (image 42A3).  TCC.EXE
#   has bit 2 set in every far pointer's segment word, so `or bl,4` goes there (inc bx for
#   the or bl,1 makes the room).
EARLY_TLINK = [(0x5F81, "741d", "eb1d"),
               (0x3857, "750580cb01eb29f606150108" "7422eb20", "750143f606150108" "740380cb04eb2190")]


def early_tlink(tlink):
    """A copy of TLINK 3.01 (in build-source/LINK/tlink, never committed) that links as the
    build that linked TCC.EXE did: EARLY_TLINK.  The toolchain's file is never changed."""
    data = bytearray(tlink.read_bytes())
    header = w16(data, 8) * 16
    for at, old, new in EARLY_TLINK:
        old, new = bytes.fromhex(old), bytes.fromhex(new)
        if data[header + at:header + at + len(old)] != old or len(old) != len(new):
            raise SystemExit(f"early_tlink: {tlink} is not TLINK 3.01 at {at:04X} (--released links with it as it is)")
        data[header + at:header + at + len(new)] = new
    out = OUT / "tlink" / tlink.name
    out.parent.mkdir(exist_ok=True)
    out.write_bytes(bytes(data))
    return out


def link(which, early=False):
    program = "TLINK"
    tlink = ROOT / "toolchain" / which / "BIN" / f"{program}.EXE"
    if early:
        tlink = early_tlink(tlink)
    for stale in ("TCC.EXE", "TCC.MAP"):
        (OUT / "run" / stale).unlink(missing_ok=True)
    # TLINK stores the DOS date in __EXEDATE__: TCC.EXE's is 12 09 C6 07, 18 September 1990.
    # SETDATE.COM: mov ah,2Bh / mov cx,1990 / mov dh,9 / mov dl,18 / int 21h / ret
    (OUT / "run" / "SETDATE.COM").write_bytes(bytes([0xB4, 0x2B, 0xB9]) + LINK_DATE[0].to_bytes(2, "little")
                                              + bytes([0xB6, LINK_DATE[1], 0xB2, LINK_DATE[2], 0xCD, 0x21, 0xC3]))
    args = ["--stage", str(tlink), "-f", str(OUT / "run" / "LINK.RSP"), "-f", str(OUT / "run" / "SETDATE.COM")]
    for p in sorted((OUT / "obj").glob("*.OBJ")):
        args += ["-f", str(p)]
    dos(OUT / "run", args + ["-c", "SETDATE", "-c", f"{program} @LINK.RSP > LINK.TXT", "-o", "LINK.TXT",
                             "-O", "TCC.EXE", "-O", "TCC.MAP"])
    print((OUT / "run" / "LINK.TXT").read_text(errors="replace")[-3000:])


if __name__ == "__main__":
    main()
