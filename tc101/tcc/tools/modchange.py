"""What tools/link.py --mod needs beyond the exact link: changed sources and where things moved.

The exact link leaves a snapshot (Exhume's tools/modding.py, docs/link.md "The modding build")
in build-source/LINK/base: each object that verified and the hash of its source.  Here:

- compile_changed(): the sources whose hash is not the snapshot's, compiled with their own
  switches into the modding build's build/ directory; the sources compiled with a context
  source in front (/* context: FILE.C */), cut apart by bc20/bcc's tools/modcontext.py, since
  Exhume's compile_context.py needs the original's sizes; and new sources
  (/* link: with STEM */, as in bc20/bcc's tools/modlink.py).
- Mover: where an offset of the matched object is in the changed one, found by the bytes of
  the function it is in.  It stops, naming the label, rather than guess.
- NEAR_CODE, near_code_words(): the near code offsets that the overlay manager's data holds as
  plain words; code_words(): those of DGROUP.ASM (; @code NAME); pad_data(): --pad-data.
- read_map(), patch_words(): TLINK's map, and words written into an assembled object.
"""
import copy
import re
import struct
import sys
from pathlib import Path

import build
import modding
import omfedit
import sources
from srcdeps import source_hash

HOW = "run the gate (exhume/tools/gate.py check) or tools/link.py once while every source matches"


def stop(text):
    raise SystemExit(f"link.py --mod: {text}")


# ---------------------------------------------------------------- the snapshot

def write_snapshot(cfg, base, stems, extra):
    """Keep the snapshot when every object is the one the gate last verified for its source
    as it is now (build-source/check/state.json); otherwise say why there is none.
    extra: {stem: (object, source)} of generated objects kept with it (DGROUP)."""
    import json
    state = Path(cfg.build) / "check" / "state.json"
    known = json.loads(state.read_text())["sources"] if state.exists() else {}
    stale = [s for s, src in stems.items()
             if known.get(s, {}).get("src") != source_hash(src, cfg) or known[s]["obj"] != modding.sha1(cfg.obj(s))]
    if stale:
        print(f"no snapshot for --mod: the gate has not verified {len(stale)} source(s) as they are now "
              f"({', '.join(sorted(stale)[:6])}{' ...' if len(stale) > 6 else ''})")
        return
    objects = {s: (cfg.obj(s), src, None) for s, src in stems.items()}
    objects.update({s: (str(o), str(src), None) for s, (o, src) in extra.items()})
    modding.write_snapshot(cfg, str(base), objects)


# ---------------------------------------------------------------- changed and new sources

def tree_config(cfg, src):
    """cfg with its sources and headers read from src, a copy of src/ with changes."""
    if not src:
        return cfg
    src = Path(src).resolve()
    if not (src / "include").is_dir() or not (src / "data" / "DGROUP.ASM").is_file():
        stop(f"--src {src}: want a whole copy of src/ (it has no include/ or no data/DGROUP.ASM)")
    out = copy.copy(cfg)
    out.src, out.include = str(src), str(src / "include")
    out.includes = [out.include] + list(cfg.includes[1:])
    return out


def compile_changed(cfg, root, base, outdir):
    """({stem: object path} of the changed sources, {new stem: (object path, anchor stem)})."""
    import modcontext
    modcontext.ROOT = root          # its target tables are this project's
    known = modding.load_snapshot(str(base), HOW)["sources"]
    tree = {}
    for p in sources.all_sources(cfg):
        s = sources.stem(p)
        if s != "DGROUP":           # the data segment: the link assembles it itself
            tree[s] = p
    missing = sorted(set(known) - {"DGROUP"} - set(tree))
    if missing:
        stop(f"{cfg.src} lacks {', '.join(missing)}: a matched source cannot be left out")
    for s, p in tree.items():
        matched = Path(root) / known[s][0] if s in known else None
        if matched and matched.exists() and cfg.directives(p)[0] != cfg.directives(str(matched))[0]:
            stop(f"{p}: its target line is not the matched source's")
    context = {s for s, p in tree.items() if p.upper().endswith(".C")
               and modcontext.CONTEXT.search(Path(p).read_text(encoding="latin1"))}
    changed = modding.changed_sources(cfg, str(base), str(outdir),
                                      [tree[s] for s in sorted(tree) if s in known and s not in context], HOW)

    def find(name):
        p = tree.get(Path(name).stem.upper())
        return Path(p) if p else None

    for s in sorted(context & set(known)):
        h = source_hash(tree[s], cfg)
        if h != known[s][1]:
            changed[s] = cached(outdir, s, h, lambda: compile_context(
                cfg, root, modcontext, s, Path(tree[s]), find, changed, base, outdir))
    new = {}
    for s in sorted(set(tree) - set(known)):
        text = modcontext.head(tree[s])
        m = re.search(r"/\*\s*link:\s*with\s+(\w+)\s*\*/", text)
        if not m:
            stop(f"{Path(tree[s]).name} is a new source: say which module's code segment it joins with "
                 "a line /* link: with STEM */")
        if m.group(1).upper() not in known or m.group(1).upper() == "DGROUP":
            stop(f"{Path(tree[s]).name}: /* link: with {m.group(1)} */ names no matched source")
        if s in context or cfg.directives(tree[s])[0]:
            stop(f"{Path(tree[s]).name}: a new source can have no context or target line")
        if len(s) > 8:
            stop(f"{Path(tree[s]).name}: DOS file names are 8.3")
        new[s] = (cached(outdir, s, source_hash(tree[s], cfg), lambda: compile_one(cfg, outdir, s, tree[s])),
                  m.group(1).upper())
    return changed, new


def cached(outdir, stem, h, make):
    """The object of stem in outdir, made again when its source's hash is not h (as
    modding.changed_sources keeps them)."""
    obj, mark = Path(outdir) / stem / f"{stem}.OBJ", Path(outdir) / stem / "SOURCE.SHA1"
    if not (obj.exists() and mark.exists() and mark.read_text() == h):
        mark.unlink(missing_ok=True)
        make()
        mark.write_text(h)
    return str(obj)


def compile_one(cfg, outdir, stem, path):
    c = copy.copy(cfg)
    c.build = str(outdir)
    print(f"compiling {path} ({cfg.directives(path)[1]})")
    ok, messages = build.build(c, [str(path)])[stem]
    if not ok:
        stop(f"{stem}: build failed\n" + "\n".join(messages))


def compile_context(cfg, root, modcontext, stem, path, find, changed, base, outdir):
    """Compile path with its context sources in front and cut its own part out."""
    helpers = modcontext.helpers_of(path, find)
    staged = Path(outdir) / stem / "COMPOSED" / path.name
    staged.parent.mkdir(parents=True, exist_ok=True)
    # its context lines are hidden from Exhume's build, which would split it by the original's
    # sizes; its switches are the primary's
    text = re.sub(r"/\*\s*context", "/* composed-context", modcontext.compose(path, helpers))
    staged.write_text(f"/* opts: {cfg.directives(str(path))[1]} */ " + text, encoding="latin1")
    compile_one(cfg, outdir, stem, str(staged))
    obj = Path(outdir) / stem / f"{stem}.OBJ"
    owned = [f"{n} bytes in {s}" for s, c, n in omfedit.segments(omfedit.read(obj)) if n and not cfg.is_code_class(c)]
    if owned:
        stop(f"{stem} is compiled with other sources in front (/* context: ... */) and cut from them, which works "
             f"only without data of its own; it defines {', '.join(owned)} (a string, or an initialised, static or "
             "global variable). Define it in another source and declare it extern here")
    objects = [Path(changed.get(h.stem.upper(), Path(base) / f"{h.stem.upper()}.OBJ")).read_bytes() for h in helpers]
    obj.write_bytes(modcontext.split(obj.read_bytes(), path, helpers, objects,
                                     modcontext.body_aliases([cfg.src]), find))


def code_segment(cfg, stem, records):
    """(index, size) of an object's one code segment.  It may define data of its own in
    DGROUP's _DATA and _BSS, which the link puts after DGROUP.ASM's."""
    code = None
    for i, (name, cls, length) in enumerate(omfedit.segments(records), 1):
        if cfg.is_code_class(cls):
            if code:
                stop(f"{stem} has two code segments, {name} and another")
            code = (i, length)
        elif length and (name, cls) not in (("_DATA", "DATA"), ("_BSS", "BSS")):
            stop(f"{stem} defines {length} bytes in {name} (class {cls}): only code, _DATA and _BSS have a place")
    comdef = [k for k, _ in records if k in (0xB0, 0xB8)]
    if comdef:
        stop(f"{stem} defines a communal variable: compile it without -Fc, or give it an initial value")
    if not code:
        stop(f"{stem} has no code segment")
    return code


# ---------------------------------------------------------------- where an offset went

def first_function(path):
    """The name of the first function a C source defines (None for assembly)."""
    if not str(path).upper().endswith(".C"):
        return None
    text = re.sub(r"/\*.*?\*/|^[ \t]*#[^\n]*", " ", Path(path).read_text(encoding="latin1"), flags=re.S | re.M)
    depth, head = 0, ""
    for c in text:
        if c == "{":
            m = re.search(r"(\w+)\s*\([^;{}]*\)\s*$", head)
            if depth == 0 and m:
                return m.group(1)
            depth += 1
        elif c == "}":
            depth -= 1
            head = ""
        elif depth == 0:
            head = "" if c == ";" else head + c
    return None


PROLOGUES = (b"\x55\x8b\xec", b"\x45\x55\x8b\xec")


class Mover:
    """Where the offsets of a matched object are in the changed one.

    A label is kept at its distance into its function, which is found in the changed object by
    its bytes, as bc20/bcc's modlink.py does (relocate()): a fixup must sit at the same place
    in both and the bytes it fills are not compared.  Nor are two things that change in a
    function nobody edited: the displacement of a near call or jump out of it, when code
    between moves, and the pad byte -a puts before its switch tables, when it moves by an odd
    number.  Of several copies, the one at the shift of the nearest earlier function found
    once is taken."""

    def __init__(self, stem, cfg, old, new, starts, same_first):
        self.stem, self.same_first = stem, same_first
        oi, osize = code_segment(cfg, stem, old)
        ni, self.size = code_segment(cfg, stem, new)
        self.old, self.old_fixed = omfedit.code_image(old, oi)
        self.new, self.new_fixed = omfedit.code_image(new, ni)
        # the target table counts a static function into the public one before it
        starts = set(starts) | {0}
        for p in range(osize):
            if self.old.startswith(PROLOGUES, p) and not (p and self.old.startswith(PROLOGUES[1], p - 1)):
                starts.add(p)
        self.starts = sorted(starts)
        self.ends = dict(zip(self.starts, self.starts[1:] + [osize]))

    def function(self, start, end):
        """(offsets of the displacement bytes of near branches out of the function, the
        offsets just after its returns, where its switch tables can start)."""
        from iced_x86 import Decoder, FlowControl, OpKind
        out, returns = set(), []
        for ins in Decoder(16, self.old[start:end], ip=start):
            if ins.is_invalid:
                continue
            if ins.flow_control == FlowControl.RETURN and ins.next_ip < end:
                returns.append(ins.next_ip)
            if ins.op_count and ins.op0_kind == OpKind.NEAR_BRANCH16 and ins.len >= 3 \
                    and not start <= ins.near_branch_target < end:
                out.update((ins.next_ip - 2, ins.next_ip - 1))
        return out - self.old_fixed, returns

    def copies(self, start, image, fixed):
        """Where the old object's function at start is in an object's code."""
        end = self.ends[start]
        loose, returns = self.function(start, end)

        def equal(first, last, at):
            shift = at - first
            return last + shift <= len(image) and all(
                (i + shift) in fixed if i in self.old_fixed else
                (i + shift) not in fixed and (i in loose or self.old[i] == image[i + shift])
                for i in range(first, last))
        found = [at for at in range(len(image)) if equal(start, end, at)]
        for code in returns if not found else ():
            for skip, pad in ((1, 0), (0, 1)):      # the old pad byte is gone, or there is one now
                found += [at for at in range(len(image)) if equal(start, code, at)
                          and equal(code + skip, end, at + code - start + pad)]
        return found

    def matches(self, start):
        """Where the function is in the new object; nowhere when it has fewer copies there
        than in the old one: one of them was edited, and it could be this one."""
        found = self.copies(start, self.new, self.new_fixed)
        return found if len(found) >= len(self.copies(start, self.old, self.old_fixed)) else []

    def place(self, offset, name):
        starts = [s for s in self.starts if s <= offset]
        start = starts[-1]
        found = self.matches(start)
        if len(found) > 1:
            for earlier in reversed(starts[:-1]):
                unique = self.matches(earlier)
                if len(unique) == 1:    # found once in both
                    found = [f for f in found if f - start == unique[0] - earlier]
                    break
        if len(found) != 1:
            if not found and offset == start == 0 and self.same_first:
                return 0        # the first function, edited, and still the first by its name
            stop(f"{name} is used from outside {self.stem}, in the function at {start:04X}, which "
                 f"{'was changed' if not found else 'cannot be told apart from another'}: it has no safe "
                 "place in the changed module")
        return found[0] + offset - start


# ---------------------------------------------------------------- near code offsets in data

# The near code offsets that data outside DGROUP holds as numbers.  Every near call through
# memory in the program goes through this table, through DGROUP's COMMAND_OPTION_TABLE, the -Q
# option table, DIRECTIVE_TABLE and PRAGMA_TABLE (map/data-pointers.tsv, kind code), through
# the heap's hooks (DS:22..2E of the heap's own segment, which RHINIT fills at run time from
# code) or through a near argument (DRVLINK): found by listing the near indirect calls of every
# object.
# (segment, first record, records, record size, the pointer's place in it, table index of the
# code segment it points into, what it is)
NEAR_CODE = [
    ("OVRSEG3", 0x26, 7, 2, 0, 2, "OVR_EVENT_HANDLERS"),       # __OVRGROUP:0066, OVRMGR.ASM
]


# Static functions that data points at and targets/ has no line for (the matched source has
# them; the target counts them into the function before): {name: (module, offset in it)}
STATIC_CODE = {"HANDLE_NEGATED_FLAG_OPTION": ("OPTIONS", 0x0408), "HANDLE_EMS_OPTION": ("OPTIONS", 0x0DC2)}


def near_code_words(read):
    """[(segment, offset, code segment's table index, value, table name)]; read(segment,
    offset) gives the original's word.  A zero ends a table (the option tables have several)."""
    out = []
    for seg, first, count, size, field, index, what in NEAR_CODE:
        for k in range(count):
            at = first + k * size + field
            if read(seg, at):
                out.append((seg, at, index, read(seg, at), f"{what}[{k}]"))
    return out


CODE_WORD = re.compile(r"^([ \t]*dw[ \t]+)\w+([ \t]*; @code (\w+))[ \t]*\r?$", re.M)


def code_names(text):
    """The functions that DGROUP.ASM's near pointers into code name: lines dw NUMBER ; @code NAME."""
    names = [m.group(3) for m in CODE_WORD.finditer(text)]
    tagged = [line for line in text.splitlines() if "; @code" in line and not line.lstrip().startswith(";")]
    if len(names) != len(tagged):
        stop("DGROUP.ASM: a near pointer into code is one word by itself, dw NUMBER ; @code NAME: "
             + next(line.strip() for line in tagged if not CODE_WORD.match(line)))
    return sorted(set(names))


def code_words(text, offsets):
    """DGROUP.ASM with those pointers at their new offsets."""
    return CODE_WORD.sub(lambda m: f"{m.group(1)}0{offsets[m.group(3)]:04X}h{m.group(2)}", text)


def pad_data(text, size, at):
    """DGROUP.ASM with size zero bytes at its PAD-POINT line, before the name at, or at the end."""
    if not size:
        return text
    lines = text.replace("\r\n", "\n").split("\n")
    mark = "; PAD-POINT" if not at else "; END-OF-DATA" if at.upper() == "END" else f"{at}\tlabel\tbyte"
    found = [k for k, line in enumerate(lines) if line.startswith(mark) and (line == mark or line[0] == ";")]
    if len(found) != 1:
        stop(f"--pad-data: DGROUP.ASM has {len(found)} lines {mark!r}")
    k = found[0]
    while at and "\tlabel\t" in lines[k - 1]:
        k -= 1      # the other names of the same place
    if [x for x in lines[:k] if x.startswith("_DATA\t\tends")]:
        stop(f"--pad-at {at}: not in _DATA")
    return "\n".join(lines[:k] + [f"\t\tdb\t{size} dup (0)\t; --pad-data test padding"] + lines[k:])


def patch_words(records, segment, words, stem):
    """Write {offset: (old, new)} words into a segment of an assembled object, checking that
    each holds old."""
    index = next(i for i, s in enumerate(omfedit.segments(records), 1) if s[0] == segment)
    todo = {}
    for at, (old, new) in words.items():
        for i in (0, 1):
            todo[at + i] = (old >> 8 * i & 0xFF, new >> 8 * i & 0xFF, at)
    out = []
    for kind, body in records:
        if kind == 0xA0:
            seg, j = omfedit.index(body, 0)
            if seg == index:
                start = body[j] | body[j + 1] << 8
                body = bytearray(body)
                for k in range(j + 2, len(body)):
                    if start + k - j - 2 in todo:
                        old, new, at = todo.pop(start + k - j - 2)
                        if body[k] != old:
                            stop(f"{stem}.ASM: {segment}:{at:04X} is a near code offset that tools/modchange.py "
                                 "(NEAR_CODE) has to move, and it was changed")
                        body[k] = new
                body = bytes(body)
        out.append((kind, body))
    if todo:
        stop(f"{stem}.OBJ holds no data for {segment}:{min(todo):04X}")
    return out


# ---------------------------------------------------------------- TLINK's result

def read_map(path):
    """{(segment name, class): [(paragraph, offset, length, module)]} from the map's detailed
    part.  An overlay is there twice: its stub (STUBSEG) and its code (:OVY)."""
    out = {}
    for para, off, length, cls, seg, module in re.findall(
            r"^ ([0-9A-F]{4}):([0-9A-F]{4}) ([0-9A-F]{4}) C=(\S+)\s+S=(\S+)\s+G=\S+\s+M=(\S+)",
            Path(path).read_text(encoding="latin1"), re.M):
        out.setdefault((seg, cls), []).append((int(para, 16), int(off, 16), int(length, 16), module))
    return out
