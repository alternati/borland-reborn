"""Record calls of TCC.EXE functions over the test corpus, for build/replay.

    python3 tools/record.py FUNCTION... [--per-run N] [--max N] [--runs N] [--emu2 PATH]
    python3 tools/record.py --all ...      every function the port declares (include/*.h)

Carried from bc20/port's tools/record.py.  Runs Borland's TCC.EXE (../tcc/toolchain/TC101)
over the corpus of ../tcc/tools/modtest.py in the tracing emu2 with its call recorder on
(EMU2_RECORD), and writes records/FUNCTION.rec: up to --max different calls of each function
(default 500; identical calls are kept once).  --per-run caps the calls kept from one
compile (default 40), so the records come from many inputs; --runs limits the number of
compiles (default all; they are spread evenly over the corpus).

A function is found by its name in the matched tree (../tcc/src, the target tables,
../tcc/symbols.tsv): its first instruction's offset in TCC.EXE, which holds for overlay code
too.  TCC.EXE's layout (its segment table, overlay stubs and modules) is read through
../tcc/tools/link.py, the exact link, where bc20/port read ../bcc/tools/modlink.py.  Inside
each recorded call, the calls it makes to functions the port does not define yet (directly,
or through translated functions) are recorded as its children (EMU2_RECORD_INNER), so replay
can answer them; they follow their parent in the file, named on their CALL lines.  The
overlay manager's work (OVRMGR, OVRLOAD: loading an overlay when one calls into another) is
not recorded (EMU2_RECORD_IGNORE): no translation does it.
TCC runs TASM itself for a source with inline assembly, and TLINK for a step that links,
each in an emu2 process of its own that inherits the recorder's settings; only the records
of the TCC processes are read (their file offsets are TCC.EXE's).
The records hold memory of Borland's program, so records/ is never committed.
"""
import argparse
import hashlib
import os
import re
import shutil
import threading
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

PORT = Path(__file__).resolve().parents[1]
TCC = PORT.parent / "tcc"
sys.path.insert(0, str(TCC / "tools"))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import modtest  # noqa: E402
import genadapters  # noqa: E402
# last: link.py puts bc20/bcc's tools (omfedit) and Exhume's on the path, before ../tcc's
# (bc20/bcc has a modtest.py of its own)
import link     # noqa: E402

WORK = PORT / "build" / f"record-{os.getpid()}"   # one per run: they may be parallel

_LAYOUT = None


def layout():
    """(modules, original): TCC.EXE's modules (each source's piece of a code segment, and
    the gaps no source covers) and its image, segment table and overlay stubs, from
    ../tcc/tools/link.py.  A module's functions are at file offset m.base + offset."""
    global _LAYOUT
    if _LAYOUT is None:
        modules, _ = link.init()
        _LAYOUT = (modules, link.ORIG)
    return _LAYOUT


def stub_entry_offset(original, para, off):
    """the file offset of the code an overlay stub entry (para:off, CD 3F and the offset in
    the overlay) leads to, or None if para:off is not a stub entry"""
    # by the stub's own paragraph, not link.py's para_index: that keeps the first
    # segment-table entry at a paragraph, and an empty entry can share the stub's (entry 51h
    # and ovr053's stub, entry 53h, are both at 078Ch), which left the seven ovr053
    # functions symbols.tsv names by stub at the stub's CD 3F, where no call is recorded
    index = next((i for i, s in original.stub.items() if s["para"] == para), None)
    if index is None or off < 0x20 or (off - 0x20) % 5:
        return None
    entries = original.stub[index]["entries"]
    k = (off - 0x20) // 5
    return original.stub[index]["base"] + entries[k] if k < len(entries) else None


def function_offsets():
    """name -> offset of its first instruction in TCC.EXE.  From ../tcc/symbols.tsv: a
    resident function's segment:offset, an overlay function's stub entry (CD 3F and the
    offset in the overlay), or OVL:index:offset (an offset in the overlay of segment-table
    entry index); then the target tables, whose names most functions have there."""
    modules, original = layout()
    data = original.data
    header = original.hdr
    out = {}
    for line in (TCC / "symbols.tsv").read_text().splitlines():
        parts = line.split("\t")
        ovl = len(parts) >= 2 and re.fullmatch(r"OVL:([0-9A-F]{4}):([0-9A-F]{4})", parts[1])
        if ovl:              # OVL:index:off, an offset in the overlay of that segment
            index, off = (int(x, 16) for x in ovl.groups())
            if index in original.stub:
                out[parts[0]] = original.stub[index]["base"] + off
            continue
        if len(parts) < 2 or not re.fullmatch(r"[0-9A-F]{4}:[0-9A-F]{4}", parts[1]):
            continue
        seg, off = (int(x, 16) for x in parts[1].split(":"))
        at = header + seg * 16
        entry = stub_entry_offset(original, seg, off)
        if entry is not None and data[at + off:at + off + 2] == b"\xcd\x3f":
            out[parts[0]] = entry
        else:
            out[parts[0]] = at + off
        if parts[0].startswith("_") and not parts[0].startswith("__"):
            out.setdefault(parts[0][1:], out[parts[0]])    # a cdecl function's C name
    for m in modules:
        for name, off in m.functions:
            out.setdefault(name, m.base + off)
    # static functions inside another function's row of the target table, at the offset in
    # that row where their frame starts (bc20/port lists 14 for BCC.EXE; TCC.EXE's are added
    # here as translated functions call them, each checked by the assertion below)
    for name, (row, off) in INNER_BODIES.items():
        at = out[row] + off
        assert data[at:at + 3] == b"\x55\x8b\xec" or data[at:at + 4] == b"\x45\x55\x8b\xec", name
        out.setdefault(name, at)
    # a name two sources define as statics: the port's function is the one in this source
    for name, stem in SAME_NAME.items():
        out[name] = next(m.base + off for m in modules if m.stem == stem
                         for n, off in m.functions if n == name)
    return out


# EXPR_REGISTER_NEED: INLINEXP.C's far static (ovr090:04AB, a parameter's index in the map,
# which inlinexp.c translates as param_index and the recorder runs through: RUN_THROUGH) and
# FLOWBLK.C's near one (ovr143:0DDB, a node's register need), the function protos.h and the
# port's adapter name.  The target tables give the name INLINEXP's offset first, so its own
# records held INLINEXP's calls replayed against FLOWBLK's translation (0 of 200, AX FFF4
# where TCC.EXE left 0000 or FFFF): it is recorded at FLOWBLK's
SAME_NAME = {"EXPR_REGISTER_NEED": "FLOWBLK"}


INNER_BODIES = {
    "COPY_TO_END": ("FNSPLIT", 0x1A5),                            # RFNSPLIT.C, after FNSPLIT's retf
    "MAKE_VOID_ZERO_NODE": ("SIMPLIFY_BINARY", 0x2B2),            # SIMPLIFY.C, after the switch table (2.0: 23Fh)
    "SIMPLIFY_BLOCK_ZERO_CONSTS": ("SIMPLIFY_ZERO_CONST_INSNS", 0x2F),  # CODEPASS.C, after its caller (no row)
    "PARAMS_UNCHANGED_BY_PROMOTE": ("SIZE_OF_TYPE_CHECKED", 0xCD),  # TYPEREC.C, ovr133:02B8, static near in 1.01 (no row)
    "INITTYPE": ("C9INIT", 0x0),                                  # INITTYPE.C, ovr062:0000: the row the target table names C9INIT
    "ARRAY_DATA_LENGTH": ("BCC_INTEGER_COERCE", 0xFD),            # TYPEREC.C, ovr133:06FD after the switch table (its comment said 06F0, since corrected), static far (no row)
    "HANDLE_EMS_OPTION": ("DEFINE_COMMAND_LINE_MACROS", 0x60),   # OPTIONS.C, ovr100:0DC2, an option handler (carry.tsv: absent, no row)
    "BEGIN_SOURCE_FILE": ("COMPILE_C_SOURCE", 0x2EA),            # SYMSCANC.C, ovr123:02EA, static (no row), COMPILE_C_SOURCE's near call
    "HANDLE_NEGATED_FLAG_OPTION": ("HANDLE_WARNING_OPTION", -0x3C),  # OPTIONS.C, ovr100:0408 after a switch table (its comment says 03F8), an option handler (no row)
}


def target_sizes():
    """function name -> its size, from the target tables (../tcc/targets)"""
    out = {}
    for path in sorted((TCC / "targets").glob("*.tsv")):
        for line in path.read_text().splitlines()[1:]:
            parts = line.split("\t")
            if len(parts) >= 4 and not line.startswith("#"):
                out.setdefault(parts[0], int(parts[3], 16))
    return out


def ignored_code():
    """the overlay manager's code, as EMU2_RECORD_IGNORE ranges of file offsets"""
    modules, _ = layout()
    ranges = []
    for m in modules:
        if m.stem in ("OVRMGR", "OVRLOAD"):
            ranges.append(f"{m.base:X}-{m.base + m.size - 1:X}")
    return ",".join(ranges)


def corpus_steps():
    """(name, file, switches, modes) for every step of the corpus (../tcc/tools/modtest.py):
    the modes of a step run one after the other in one directory, so a later compile sees
    what an earlier one left.  A mode is -c, -S, `link` (TCC runs TLINK, which stops for
    want of the C libraries) or `alone` (no arguments: the usage text)."""
    out = [(name, path, opts, modes) for name, path, opts, steps in modtest.corpus()
           for modes in steps]
    # the port's own tests (tests/), for paths the corpus does not reach, with modtest's
    # header lines: /* modtest: SWITCHES */ and /* modes: STEP ... */ (default -c, then -S)
    tests = PORT / "tests"
    for path in sorted(p for p in tests.iterdir() if p.suffix.upper() in (".C", ".CPP")) if tests.is_dir() else ():
        head = path.read_bytes()[:1000].decode("latin1")
        found = re.search(r"modtest:\s*([^*\n]*)", head)
        opts = found.group(1).split() if found else ["-ml", "-O", "-G"]
        modes = re.search(r"modes:\s*([^*\n]*)", head)
        steps = [modes.group(1).split()] if modes else [["-c"], ["-S"]]
        out += [(f"port:{path.stem}", path, opts, m) for m in steps]
    return out


def measure_stack(d, offsets, stack):
    """adds one run's EMU2_RECORD_SP lines to stack: drop[callee][caller] and check[function]
    count each SP difference seen, root[function] each entry SP with no recorded caller"""
    names = {}
    for name, off in offsets.items():
        names.setdefault(off, name)
    for f in d.glob("sp.*"):
        for line in f.read_text().splitlines():
            w = line.split()
            if w[0] == "S" and len(w) == 5:
                callee, caller = names.get(int(w[1], 16)), names.get(int(w[2], 16))
                if not callee:
                    continue
                if caller:
                    key = stack["drop"].setdefault(callee, {}).setdefault(caller, {})
                    drop = (int(w[3], 16) - int(w[4], 16)) & 0xFFFF
                else:
                    key = stack["root"].setdefault(callee, {})
                    drop = int(w[4], 16)
                key[drop] = key.get(drop, 0) + 1
            elif w[0] == "K" and len(w) == 4:
                name = names.get(int(w[1], 16))
                if name:
                    key = stack["check"].setdefault(name, {})
                    drop = (int(w[2], 16) - int(w[3], 16)) & 0xFFFF
                    key[drop] = key.get(drop, 0) + 1


def write_stack(path, stack):
    import json
    Path(path).write_text(json.dumps(stack, indent=1, sort_keys=True))


def stage_config(d, path):
    """The include path, in TURBOC.CFG as modtest gives it; a port test NAME.C with a
    NAME.CFG beside it gets that file instead."""
    cfg = path.with_suffix(".CFG")
    if path.parent == PORT / "tests" and cfg.exists():
        shutil.copy(cfg, d / "TURBOC.CFG")
    else:
        modtest.config(d)


def boundary(functions):
    """the functions the port does not define that these reach directly or through
    translated functions, and every untranslated function whose address is taken (it may
    be called through a pointer): what their translations call as stand-ins"""
    import ready
    where, _, graph = ready.call_graph()
    # the statics the port runs as helpers under other names run in the port too: what
    # they call is reached
    done = set(genadapters.prototypes()) | RUN_THROUGH
    out, seen, todo = set(), set(), list(functions)
    # functions called through pointers (callbacks, hook tables) are not in the call graph:
    # every function whose address is taken somewhere may be called that way
    names = set(where)
    taken = set()
    for path in set(where.values()):
        if path.suffix.upper() == ".C":
            text = re.sub(r"/\*.*?\*/", " ", path.read_text(encoding="latin1"), flags=re.S)
            taken |= {m.group(1) for m in re.finditer(r"\b([A-Za-z_]\w*)\b(?!\s*\()", text)
                      if m.group(1) in names}
    # and the code pointers in the data segment's initial values
    dgroup = (TCC / "src" / "data" / "DGROUP.ASM").read_text(encoding="latin1")
    taken |= {m.group(1) for m in re.finditer(r"^\s+dd\s+([A-Za-z_@][\w@]*)", dgroup, re.M)}
    # near code pointers (handler tables), which DGROUP.ASM gives as numbers named in comments
    taken |= {m.group(1) for m in re.finditer(r";\s*@code\s+([A-Za-z_]\w*)", dgroup)} & names
    out |= taken - done
    # a translated function reached through a pointer runs in the port, so what it calls
    # is reached too
    todo += sorted(taken & done)
    while todo:
        f = todo.pop()
        for c in graph.get(f, ()):
            if c in done:
                if c not in seen:
                    seen.add(c)
                    todo.append(c)
            else:
                out.add(c)
    return out - RUN_THROUGH


# statics of ../tcc/src the port translates as static helpers of their callers' file under
# another name, protos.h giving theirs to another function: never a boundary of a recording,
# the recorder runs through them as replay runs the helper.  EXPR_REGISTER_NEED: INLINEXP.C's
# far static (ovr090:04AB, the name's offset here; inlinexp.c's param_index), FLOWBLK.C's
# near one (ovr143:0DDB) holding the name in protos.h and having no offset by it.  Stage 10c
# part 5: 1.01 statics with no TCC.EXE symbol at all (carry.tsv's "-"), translated as
# lowercase statics: EXPRDISP.C's C78 helpers (exprdisp.c), INLINEXP.C's COUNT_SYMBOL_USES
# and PARSE_INLINE_IF (inlinexp.c).  boundary() walks through all of these to their callees
RUN_THROUGH = {"EXPR_REGISTER_NEED", "C78_special_symbol", "C78_reconcile_pair",
               "C78_lower_value", "C78_apply_value_type", "COUNT_SYMBOL_USES",
               "PARSE_INLINE_IF",
               # stage 10c part 6: near statics with no TCC.EXE symbol, reached once their
               # callers were translated: CPPSCOPE.C's ALLOC_TYPE_RECORD (cppscope.c's
               # alloc_type_record), CTORBODY.C's CTORBODY (ctorbody_101), CDECL.C's
               # BCC_STMT_CHECK_TYPE_NEAR (cdecl.c's check_type_near_101)
               "ALLOC_TYPE_RECORD", "CTORBODY", "BCC_STMT_CHECK_TYPE_NEAR",
               # stage 10c part 7: IMPLMEMB.C's near static IMPLMEMB (the file's name, no
               # TCC.EXE symbol; implmemb.c's implmemb_101), reached once C12SCAN was
               # translated
               "IMPLMEMB"}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("functions", nargs="*")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--per-run", type=int, default=40)
    ap.add_argument("--max", type=int, default=500)
    ap.add_argument("--runs", type=int, default=0)
    ap.add_argument("--emu2", default=os.environ.get("EMU2_TRACE_BIN",
                    str(modtest.EXHUME / "tools" / "emu2-trace" / "emu2")))
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    ap.add_argument("--only", action="append",
                    help="record only the compiles of this corpus test name (may be repeated)")
    ap.add_argument("--out", help="write the records here instead of records/")
    ap.add_argument("--sp", help="also measure TCC.EXE's stack (EMU2_RECORD_SP) into this JSON "
                    "file: the SP drop from each recorded function to each it calls")
    args = ap.parse_args()

    if args.all:
        args.functions = sorted(genadapters.prototypes())
    if not args.functions:
        raise SystemExit("record: name the functions, or --all")
    offsets = function_offsets()
    missing = [f for f in args.functions if f not in offsets]
    if missing:
        raise SystemExit(f"record: not in the matched tree: {' '.join(missing)}")
    wanted = {offsets[f]: f for f in args.functions}
    # children by offset; where names share an address, the one the port declares (the name
    # replay's stand-in and code_function() use)
    declared = genadapters.definitions()
    inner = {}
    for f in sorted(boundary(args.functions), key=lambda f: f not in declared):
        if f in offsets:
            inner.setdefault(offsets[f], f)
    for name, off in offsets.items():
        if off in inner and name in declared and inner[off] not in declared:
            inner[off] = name
    # an address of a translated function is never a child, whatever name reached it
    translated = {offsets[f] for f in genadapters.prototypes() if f in offsets}
    inner = {off: name for off, name in inner.items() if off not in translated}

    jobs = corpus_steps()
    if args.only:
        jobs = [j for j in jobs if j[0] in args.only]
    if args.runs and args.runs < len(jobs):
        jobs = [jobs[i * len(jobs) // args.runs] for i in range(args.runs)]
    shutil.rmtree(WORK, ignore_errors=True)
    WORK.mkdir(parents=True)
    modtest.headers(WORK)
    shutil.copy(modtest.ORIGINAL, WORK / "TCC.EXE")
    shutil.copy(modtest.ORIGINAL.parent / "TLINK.EXE", WORK / "TLINK.EXE")
    shutil.copy(modtest.TASM, WORK / "TASM.EXE")
    env_at = ",".join(f"{o:X}" for o in wanted)
    env_inner = ",".join(f"{o:X}" for o in inner)
    env_ignore = ignored_code()
    env_unwind = f"{offsets['C45_LONGJUMP']:X}"     # the run-time library's long jump

    stack = {"drop": {}, "check": {}, "root": {}}
    stack_lock = threading.Lock()

    def run(job):
        index, (name, path, opts, modes) = job
        d = WORK / "runs" / f"{index:04d}"
        d.mkdir(parents=True)
        modtest.stage(d, path, WORK)
        (d / "TCC.EXE").symlink_to(WORK / "TCC.EXE")
        (d / "TLINK.EXE").symlink_to(WORK / "TLINK.EXE")    # what TCC runs for `link`
        (d / "TASM.EXE").symlink_to(WORK / "TASM.EXE")      # and for inline assembly
        src = d / modtest.source_name(path)
        src.write_bytes(modtest.source_bytes(path))
        os.utime(src, (modtest.STAMP, modtest.STAMP))
        stage_config(d, path)
        env = dict(os.environ, EMU2_RECORD=str(d / "rec"), EMU2_RECORD_AT=env_at,
                   EMU2_RECORD_UNWIND=env_unwind,
                   EMU2_RECORD_INNER=env_inner, EMU2_RECORD_IGNORE=env_ignore,
                   EMU2_RECORD_MAX=str(args.per_run))
        if args.sp:
            # TCC.EXE's stack checks are cmp sp,892Ch (the recorder's default is BCC's 8F0Ch)
            env.update(EMU2_RECORD_SP=str(d / "sp"), EMU2_RECORD_SP_LIMIT="892C")
        pids = []
        for mode in modes:      # in order, in one directory
            proc = subprocess.Popen([args.emu2, "TCC.EXE", *modtest.command(mode, opts, src.name)],
                                    cwd=d, env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            pids.append(proc.pid)
            try:
                _, err = proc.communicate(timeout=300)
                # the recorder refuses lists it cannot hold; never take that run as no calls
                if b"emu2 record:" in err:
                    raise SystemExit(err.decode(errors="replace").strip())
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.communicate()
        # one text per TCC process: each numbers its calls from 0, and children find their
        # parents by those numbers; a TASM or TLINK process TCC started has a record file of
        # its own, at offsets of its own program, and is left out
        texts = [(d / f"rec.{pid}").read_text() for pid in pids if (d / f"rec.{pid}").exists()]
        if args.sp:
            with stack_lock:
                measure_stack(d, offsets, stack)
        shutil.rmtree(d)
        return texts

    # only each call's hash stays in memory; the bodies go to one spool file per function
    calls = {f: set() for f in args.functions}
    spool = WORK / "spool"
    spool.mkdir()
    out = Path(args.out) if args.out else PORT / "records"
    out.mkdir(exist_ok=True)
    for name in args.functions:     # the new records replace them; free the disk first
        (out / f"{name}.rec").unlink(missing_ok=True)
    with ThreadPoolExecutor(args.jobs) as pool:
        for text in (text for texts in pool.map(run, enumerate(jobs)) for text in texts):
            children = {}
            for rec in re.findall(r"^CALL .*?^END\n", text, re.M | re.S):
                head, body = rec.split("\n", 1)
                off = int(head.split()[1], 16)
                if body.startswith("PARENT "):
                    parents = []    # each parent with its external writes (X lines)
                    while body.startswith("PARENT "):
                        parent, body = body.split("\n", 1)
                        xs = ""
                        while body.startswith("X "):
                            x, body = body.split("\n", 1)
                            xs += x + "\n"
                        parents.append((*parent.split()[1:], xs))
                    for p_off, p_seq, index, xs in parents:
                        children.setdefault((int(p_off, 16), int(p_seq)), []).append(
                            (int(index), f"CALL {off:X} 0 {inner[off]}\nPARENT\n{xs}{body}"))
                    continue
                name = wanted[off]
                kids = "".join(k for _, k in sorted(children.pop((off, int(head.split()[2])), [])))
                if len(calls[name]) < args.max:
                    key = hashlib.sha1((body + kids).encode()).hexdigest()
                    if key not in calls[name]:
                        calls[name].add(key)
                        with open(spool / name, "a") as f:
                            f.write(f"CALL {offsets[name]:X} {len(calls[name]) - 1}\n{body}{kids}")
    if args.sp:
        write_stack(args.sp, stack)
    for name, found in calls.items():
        target = out / f"{name}.rec"
        target.unlink(missing_ok=True)
        if (spool / name).exists():
            shutil.move(spool / name, target)
        else:
            target.write_text("")
        print(f"{name}: {len(found)} different calls from {len(jobs)} compiles "
              f"-> {target.relative_to(PORT) if PORT in target.parents else target}")
    shutil.rmtree(WORK, ignore_errors=True)


if __name__ == "__main__":
    main()
