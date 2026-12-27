"""Runs every probe in tests/*.toml and prints PASS or FAIL for each; exit status 1 if any
fails.  python3 tools/rulecheck.py [-v] [PROBE-ID ...]

A probe (tests/README.md has the format) compiles one or more variants of a snippet and
checks properties of the result: a function's assembly matches or does not match a
pattern, its object code (hex) matches a pattern, its size, the size difference or byte equality of two variants, explain lines,
segment bytes, console text."""
import re
import sys
import tomllib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from probe import Probe  # noqa: E402

HERE = Path(__file__).resolve().parents[1]


def variants(probe):
    base_opts = probe.get("opts", [])
    vs = probe.get("variants")
    if not vs:
        return {"A": (probe["src"], base_opts)}
    return {name: (v.get("src", probe.get("src")), v.get("opts", base_opts)) for name, v in vs.items()}


def check(c, built):
    """None if check c holds, else a message"""
    v = c.get("v", "A")
    fn = c.get("fn")
    if "asm" in c:
        text = built[v].asm(fn)
        if not re.search(c["asm"], text, re.M):
            return f"{v}.{fn}: no /{c['asm']}/ in\n{text}"
    elif "noasm" in c:
        text = built[v].asm(fn)
        if re.search(c["noasm"], text, re.M):
            return f"{v}.{fn}: /{c['noasm']}/ found in\n{text}"
    elif "code" in c:
        text = built[v].masked(fn).hex()
        if not re.search(c["code"], text):
            return f"{v}.{fn}: no /{c['code']}/ in the object code {text}\n{built[v].asm(fn)}"
    elif "nocode" in c:
        text = built[v].masked(fn).hex()
        if re.search(c["nocode"], text):
            return f"{v}.{fn}: /{c['nocode']}/ found in the object code {text}"
    elif "size" in c:
        n = built[v].size(fn)
        if n != c["size"]:
            return f"{v}.{fn}: size {n}, expected {c['size']}"
    elif "sizediff" in c:
        a, b = c["sizediff"]
        d = built[a].size(fn) - built[b].size(fn)
        if d != c["eq"]:
            return f"{fn}: size {a} - size {b} = {d}, expected {c['eq']}"
    elif "same" in c:
        a, b = c["same"]
        if built[a].masked(fn) != built[b].masked(fn):
            return f"{fn}: {a} and {b} differ:\n{built[a].asm(fn)}\n---\n{built[b].asm(fn)}"
    elif "differ" in c:
        a, b = c["differ"]
        if built[a].masked(fn) == built[b].masked(fn):
            return f"{fn}: {a} and {b} are the same"
    elif "explain" in c:
        text = "\n".join(built[v].explain)
        if not re.search(c["explain"], text, re.M):
            return f"{v}: no /{c['explain']}/ in explain:\n{text}"
    elif "hex" in c:
        data = built[v].seg(c["seg"]).hex()
        if data != c["hex"]:
            return f"{v}: {c['seg']} is {data}, expected {c['hex']}"
    elif "console" in c:
        if not re.search(c["console"], built[v].console, re.M):
            return f"{v}: no /{c['console']}/ in console:\n{built[v].console}"
    elif "noconsole" in c:
        if re.search(c["noconsole"], built[v].console, re.M):
            return f"{v}: /{c['noconsole']}/ in console:\n{built[v].console}"
    elif "public_order" in c:
        names = [n for n in built[v].obj.publics]
        if names != c["public_order"]:
            return f"{v}: publics {names}, expected {c['public_order']}"
    elif "public_at" in c:
        name, seg, off = c["public_at"]
        got = built[v].obj.publics.get(name)
        if got != (seg, off):
            return f"{v}: {name} at {got}, expected {(seg, off)}"
    elif "segments" in c:
        got = [s[0] for s in built[v].obj.segorder]
        if got != c["segments"]:
            return f"{v}: segments {got}, expected {c['segments']}"
    elif "asmfile" in c:
        if not re.search(c["asmfile"], "\n".join(
                re.sub(r"\s+", " ", x.strip()) for x in built[v].asmtext.splitlines()), re.M):
            return f"{v}: no /{c['asmfile']}/ in the assembly file"
    elif "extdefs" in c:
        if built[v].obj.extdefs != c["extdefs"]:
            return f"{v}: EXTDEF {built[v].obj.extdefs}, expected {c['extdefs']}"
    elif "no_comdef" in c:
        if built[v].obj.comdefs:
            return f"{v}: COMDEF {built[v].obj.comdefs}"
    else:
        return f"unknown check {c}"
    return None


def main(argv):
    verbose = "-v" in argv
    wanted = [a for a in argv[1:] if a != "-v"]
    probes = []
    for f in sorted((HERE / "tests").glob("*.toml")):
        for p in tomllib.loads(f.read_text(encoding="utf-8")).get("probe", []):
            p["_file"] = f.name
            probes.append(p)
    passed = failed = 0
    for p in probes:
        if wanted and p["id"] not in wanted:
            continue
        try:
            built = {name: Probe(src, opts) for name, (src, opts) in variants(p).items()}
            errors = [e for e in (check(c, built) for c in p["checks"]) if e]
        except Exception as e:  # a compile that writes nothing, a missing function
            errors = [f"{type(e).__name__}: {e}"]
        rules = ",".join(p.get("rules", []))
        if errors:
            failed += 1
            print(f"FAIL {p['id']} {rules}  {p.get('title', '')}")
            for e in errors:
                print("    " + e.replace("\n", "\n    "))
        else:
            passed += 1
            print(f"PASS {p['id']} {rules}  {p.get('title', '')}")
            if verbose:
                for name, b in built.items():
                    print(f"  [{name}] " + b.console.strip().replace("\n", " | "))
    print(f"{passed} passed, {failed} failed, {passed + failed} probes")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
