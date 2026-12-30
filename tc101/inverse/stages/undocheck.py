"""Checks undo.py over a folder of C files with one function each.

    python3 undocheck.py FOLDER -- -ms          [--jobs N] [--index indice.tsv] [--list]

For each file TCC compiles it and visible.py writes what shows of its state B.  undo.py gets
that text and nothing else, in a process of its own; possible.py gets what undo.py wrote, in
another.  A function counts when

  (a) TCC, started from the state inside the C undo.py wrote, gives the same visible B and the
      same code with the same fixups, names aside;
  (b) possible.py says that some C leads to the state.

With -O the state is O, before the passes that work on the jumps, and without it A.  Every failure has
one cause, and the first of these is taken:

  reading     the ops undo.py wrote are not those TCC had, whatever variables they name
  jumps       they are, and after the passes before A the blocks, the jumps or the marks a jump left
              (CNF_REGS_UNKNOWN, which only passes after B read) are others (with -O)
  registers   at A all is the same, and only the choice of variables gave other code

They are told apart at O and at A with TCC's own states, which undo.py never sees: each variable is
written as the place TCC gave it, and the lists of ops are compared.  When undo.py gives no state
(unread), what it says of the same C without -O decides: if it reads that, the cause is the jumps.
A state that possible.py refuses (impossible) counts by the same causes.  With an index
(indice.tsv, column rasgos) the counts are also given by feature."""
import argparse
import collections
import csv
import difflib
import multiprocessing
import os
import subprocess
import sys
import tempfile
from pathlib import Path

import states
import visible

HERE = Path(__file__).resolve().parent
LIMIT = 120
AUTO, PARAM = 5, 6


# ---- the object: the code and its fixups, names aside
def index(data, at):
    if data[at] & 0x80:
        return (data[at] & 0x7F) << 8 | data[at + 1], at + 2
    return data[at], at + 1


def code_of(obj):
    """(code bytes, fixups): each target as the order in which it first appears"""
    at, names, segment, base, code, fixups = 0, [], 0, 0, bytearray(), []
    segments = []
    while at < len(obj):
        kind, size = obj[at], obj[at + 1] | obj[at + 2] << 8
        data = obj[at + 3:at + 2 + size]
        at += 3 + size
        if kind == 0x98:
            segments.append(index(data, 3)[0])
        elif kind == 0xA0:
            segment, p = index(data, 0)
            base = data[p] | data[p + 1] << 8
            if segment == 1:
                body = data[p + 2:]
                code[base:base + len(body)] = body
        elif kind == 0x9C and segment == 1:
            p = 0
            while p < len(data):
                if not data[p] & 0x80:                                 # a thread
                    method = data[p] >> 2 & 7
                    p += 1
                    if not (data[p - 1] & 0x40 and method >= 4):
                        _, p = index(data, p)
                    continue
                where = data[p] << 8 | data[p + 1]
                how = data[p + 2]
                p += 3
                target = [how]
                if not how & 0x80 and how >> 4 & 7 < 4:
                    _, p = index(data, p)
                if not how & 8:
                    number, p = index(data, p)
                    if how & 3 == 2:                                   # an external
                        if number not in names:
                            names.append(number)
                        number = names.index(number)
                    target.append(number)
                if not how & 4:
                    target.append(data[p] | data[p + 1] << 8)
                    p += 2
                fixups.append((base + (where & 0x3FF), where >> 10, *target))
    return bytes(code), fixups


# ---- the ops, each variable as its place
SILENT = {"LOST_REGS", "ARM_VALUE", "LINE"}


def shape(a, b, f, names, targets=False):
    """the ops of state A in order, variables as the places B and F give them; and the jumps"""
    places, symbols = {}, {}
    slots = {n: fields["bp"] for kind, n, fields in states.parse(f) if kind == "slot"}
    for kind, n, fields in states.parse(b):
        if kind == "var":
            if fields["symbol_kind"] not in (AUTO, PARAM):
                places[n] = ("global", n)
            elif fields["flags"] & 2:
                places[n] = visible.WORDS.get(fields["register"] & ~1 if fields["register"] < 8 else fields["register"])
            else:
                places[n] = f"bp{slots.get(n, 0):+d}"
    return shape_with(a, places, names, targets)


def shape_with(a, places, names, targets=False):
    """the same with the places given; with targets also where each jump goes, as an item of the list, and
    where a block is marked as a jump's target"""
    blocks, ops = [], {}
    for kind, n, fields in states.parse(a):
        if kind == "block":
            blocks.append(fields)
        elif kind == "op":
            ops[n] = fields
    symbols, out, starts, leaves = {}, [], {}, []

    def tree(n):
        fields = ops[n]
        code = names[fields["code"]]
        if "var" in fields:
            place = places.get(fields["var"], "?")
            if place in ("si", "di"):           # they have no low byte: both read the whole register
                code = "VAR_W"
            if isinstance(place, tuple):
                place = "s%d" % symbols.setdefault(place[1], len(symbols) + 1)
            return f"{code}:{place}" + (f"+{fields['offset']}" if fields["offset"] and code != "CALL_NEAR" else "")
        if "low" in fields:
            return f"{code}:{fields['low'] & (0xFF if code == 'CONST_B' else 0xFFFF)}"
        if "left" in fields:
            left, right = fields["left"], fields["right"]
            if code[:4] == "XOR_" and fields["flags"] & 2 and place_of(left) and place_of(left) == place_of(right):
                return f"MOV_{code[4:]}({tree(left)},CONST_{code[4:]}:0)"       # x ^= x and x = 0 give one XOR
            if code[:4] == "SUB_" and not fields["flags"] & 2 and "low" in ops[right]:
                mask = 0xFF if code[4:] == "B" else 0xFFFF                      # x - 1 and x + -1 one DEC
                return f"ADD_{code[4:]}({tree(left)},CONST_{code[4:]}:{-ops[right]['low'] & mask})"
            kids = [tree(x) for x in (left, right) if x]
            if code == "ADD_W" and not fields["flags"] & 2 and all("var" in ops[x] for x in (left, right)):
                kids.sort()                     # an address of two variables does not say which went first
            return code + "(" + ",".join(kids) + ")"
        return code

    def place_of(n):
        """the register of a variable that is in one"""
        place = places.get(ops[n].get("var"), 0)
        return place if isinstance(place, str) and not place.startswith("bp") else None

    def without_trace(n):
        """an assignment of a register to itself: two variables that share it"""
        fields = ops[n]
        if names[fields["code"]] not in ("MOV_W", "MOV_B"):
            return False
        return place_of(fields["left"]) is not None and place_of(fields["left"]) == place_of(fields["right"])

    def load(n):
        """a parameter copied to a register before anything else: a local's assignment, or the parameter's own
        register (EMIT_REGISTER_PARAM_MOVES), which makes no op"""
        fields = ops[n]
        if names[fields["code"]] not in ("MOV_W", "MOV_B") or out or place_of(fields["left"]) is None:
            return False
        source = ops[fields["right"]]
        return str(places.get(source.get("var"), "")).startswith("bp+")

    for number, fields in enumerate(blocks, 1):
        starts[number] = len(out)
        if fields["kind"]:
            continue
        for n in range(fields["first"], fields["first"] + fields["count"]):
            if not {"left", "low"} & set(ops[n]) and names[ops[n]["code"]] != "CALL_NEAR":
                continue                        # a leaf: shown in what uses it, and its turn leaves no trace
            if names[ops[n]["code"]] in ("CONST_W", "CONST_B", "LOST_REGS") or without_trace(n) or load(n):
                continue
            out.append(tree(n))
        if fields["jump"]:
            leaves.append((len(out), fields["target"]))
            out.append("jump %d" % fields["jump"])
    if not targets:
        return out
    marks = {starts[number] for number, fields in enumerate(blocks, 1) if not fields["kind"] and fields["flags"] & 0x10}
    return out, [(at, starts[target]) for at, target in leaves], marks


def places_of(text):
    """the places undo.py meant: its names say them"""
    places = {}
    for kind, n, fields in states.parse(text):
        if kind == "var":
            name = str(fields["name"]).split("_")[0]      # two of one place: rsi, rsi_3
            places[n] = {"r": name[1:], "p": "bp+" + name[1:], "m": "bp-" + name[1:]}.get(name[0], ("global", n))
    return places


def difference(true, ours):
    """the first ops that differ, those of a register that starts as a parameter aside"""
    for tag, i, j, k, m in difflib.SequenceMatcher(None, true, ours, autojunk=False).get_opcodes():
        if tag != "equal":
            return " | ".join(true[i:j][:2]) + "  =>  " + " | ".join(ours[k:m][:2])
    return ""


# ---- one function
def run(program, options, text):
    with tempfile.TemporaryDirectory(dir=os.environ.get("STAGE_TMP")) as empty:
        environment = {name: os.environ[name] for name in ("PATH", "TCC101_LIB") if name in os.environ}
        done = subprocess.run([sys.executable, str(HERE / program), *options], input=text, text=True,
                              capture_output=True, cwd=empty, env=environment, timeout=LIMIT)
    return done.returncode, done.stdout, (done.stderr or done.stdout).strip().splitlines()[-1:]


def ops_of(shape):
    return [item for item in shape if not item.startswith("jump ")]


def cause(true, ours, state, alike):
    """(reading, jumps or registers, what differs) of a state that does not give the code; alike: the visible B is the same"""
    names = states.op_names()
    want, to, marked = shape(true.states["A"], true.states["B"], true.states["F"], names, True)
    places = places_of(state)
    made, goes, marks = shape_with(ours.states["A"], places, names, True)
    if want == made and alike and marks != marked:
        return "jumps", "the marks of jumps taken out"
    if want == made and to == goes:
        return "registers", ""
    if sorted(ops_of(want)) in (sorted(ops_of(made)), sorted(ops_of(shape_with(state, places, names)))):
        return "jumps", difference(want, made) or "the same jumps to other places"
    return "reading", difference(ops_of(want), ops_of(made))


def unread(why, again):
    """the cause when there is no state.  again() says what undo.py says of the same C without -O, or None"""
    if again:
        other = again()
        if other is None:
            return "jumps", f"unread: {why}"
        why = other
    return "registers" if "no choice" in why else "reading", f"unread: {why}"


def judge(library, true, shown, options, source, state, refused):
    """(ok or the cause, why) of undo.py's answer; refused: why possible.py says no, or None"""
    ours = library.compile(source.encode("latin1"), options, start=state)
    if not ours.obj:
        return "reading", "no code: " + (ours.error or ours.console).strip().replace("\n", " ")[-150:]
    try:
        alike = visible.visible(ours.states["B"], ours.states["F"]) == shown
    except visible.Uncovered:
        alike = False
    same = alike and code_of(ours.obj) == code_of(true.obj)
    if same and not refused:
        return "ok", ""
    kind, apart = cause(true, ours, state, alike)
    if refused:
        if same or kind == "registers":         # it gives the code, and is written in a way that no C has
            kind = "jumps" if "-O" in options else "reading"
        return kind, f"impossible: {refused.replace('impossible: ', '')}"
    return kind, ("the same visible B, and other code after it: " if alike else "") + apart


LIBRARY = None


def one(task):
    path, options = task
    global LIBRARY
    LIBRARY = LIBRARY or states.Stages()
    source = Path(path).read_bytes()
    true = LIBRARY.compile(source, options)
    shown = visible.visible(true.states["B"], true.states["F"])
    status, out, said = run("undo.py", options, shown)

    def without():
        plain = [option for option in options if option != "-O"]
        other = LIBRARY.compile(source, plain)
        status, _, said = run("undo.py", plain, visible.visible(other.states["B"], other.states["F"]))
        return " ".join(said) if status else None

    if status:
        return path, *unread(" ".join(said), without if "-O" in options else None)
    status, _, said = run("possible.py", options, out)
    made, _, state = out.partition("=== A\n")
    return path, *judge(LIBRARY, true, shown, options, made, state, " ".join(said) if status else None)


def main():
    line = sys.argv[1:]
    options = line[line.index("--") + 1:] if "--" in line else ["-ms"]
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--index", type=Path)
    parser.add_argument("--list", action="store_true", help="every function that does not count, and why")
    given = parser.parse_args(line[:line.index("--")] if "--" in line else line)
    files = sorted(given.folder.glob("*.[cC]"))
    with multiprocessing.Pool(given.jobs) as pool:
        results = pool.map(one, [(str(path), options) for path in files], 4)
    count = collections.Counter(kind for _, kind, _ in results)
    print(f"{given.folder}: {count['ok']} of {len(results)} functions; "
          + ", ".join(f"{kind} {n}" for kind, n in count.most_common() if kind != "ok"))
    if given.index:
        features = collections.defaultdict(collections.Counter)
        kind_of = {Path(path).name: kind for path, kind, _ in results}
        with open(given.index, newline="") as lines:
            for row in csv.DictReader(lines, delimiter="\t"):
                if row["fichero"] in kind_of and row["opciones"].split() == options:
                    for feature in {*(row["rasgos"] or "").split(","), "all"} - {""}:
                        features[feature][kind_of[row["fichero"]]] += 1
        print(f"{'feature':24}{'all':>6}{'ok':>6}{'reading':>9}{'jumps':>7}{'registers':>11}")
        for feature, n in sorted(features.items(), key=lambda item: -sum(item[1].values())):
            print(f"{feature:24}{sum(n.values()):6}{n['ok']:6}{n['reading']:9}{n['jumps']:7}{n['registers']:11}")
    if given.list:
        for path, kind, why in results:
            if kind != "ok":
                print(Path(path).name, kind, why)
    sys.exit(0 if count["ok"] == len(results) else 1)


if __name__ == "__main__":
    main()
