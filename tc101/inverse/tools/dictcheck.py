"""`make dictcheck`: build a small dictionary (build/dictcheck.sqlite) and check it.

1. Round trip: some fragments of every kind, start and form are compiled again, each alone in
   its own file.  The key must be the one stored from the batch (functions in one file do not
   influence each other), and looking those bytes up, as the piece of a function they are,
   must give a set that has the fragment's own C and context.  From the stored hex (fixup
   bytes as ??) the loose key must be found too.
2. Cover: the functions of tests/dict/known.c are covered; at least --min-cover of the bytes
   exactly, every exact piece's C must give its bytes when compiled again, and the lines
   marked `want` in known.c must be among the C proposed.
3. Negative control: in a copy of the dictionary a fragment is given a wrong key, another a
   wrong C, and a piece of a cover a wrong constant; each check must catch its own.  The
   dictionary itself is compared before and after.

    python3 tools/dictcheck.py [--limit 24000] [--sample 3] [--keep]"""
import argparse
import hashlib
import random
import re
import shutil
import sqlite3
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import dictlib  # noqa: E402
import fit  # noqa: E402
import gendict  # noqa: E402
import lookup  # noqa: E402
import probe  # noqa: E402
import tcclib  # noqa: E402

DB = HERE.parent / "build" / "dictcheck.sqlite"
KNOWN = HERE.parent / "tests" / "dict" / "known.c"


def round_trip(db, name, rows, say=print):
    """how many of the fragments (id, form, kinds, c, ctx, strict, hex) fail: [same bytes
    alone, own C found, found from hex]"""
    d = lookup.Dictionary(db, name)
    g = d.g
    lib, root = tcclib.Library(), tcclib.default_root()
    bad = [0, 0, 0]
    for fid, form, bit, c, ctx, strict, hexs in rows:
        frag = gendict.from_c(c, ctx)
        body = gendict.compile_regions(g["optsets"][name], [(0, frag)], lib, root, g)[0][1]
        key = None if isinstance(body, str) else dictlib.all_keys(body)["strict"]
        if key is None or dictlib.hash_key(key) != strict:
            say(f"  {name}: {form}: {c} [{ctx}] alone gives {key or body}, not the stored key")
            bad[0] += 1
        found = key and d.kinds("strict", key) & bit and d.con.execute(
            "SELECT COUNT(*) FROM frag WHERE optset=? AND strict=? AND c=? AND ctx=? AND kinds=?",
            (name, dictlib.hash_key(key), c, ctx, bit)).fetchone()[0]
        if not found:
            say(f"  {name}: {form}: {c} [{ctx}] is not found from its own bytes")
            bad[1] += 1
        loose = [dictlib.all_keys(dictlib.fuse(r))["loose"] for r in dictlib.hex_readings(hexs)]
        hit = any(d.con.execute(
            "SELECT COUNT(*) FROM frag WHERE optset=? AND loose=? AND c=? AND ctx=?",
            (name, dictlib.hash_key(k), c, ctx)).fetchone()[0] for k in loose)
        if not hit:
            say(f"  {name}: {form}: {c} [{ctx}] is not found from {hexs}")
            bad[2] += 1
    return bad


def pick(con, name, per, seed=11):
    """per fragments of every (kind and start, form, twin or not)"""
    groups = {}
    for r in con.execute("SELECT id, form, kinds, c, ctx, strict, hex FROM frag WHERE optset=? "
                         "ORDER BY id", (name,)):
        groups.setdefault((r[2], r[1], r[0] & 1), []).append(r)
    rng = random.Random(seed)
    return [r for k in sorted(groups) for r in rng.sample(groups[k], min(per, len(groups[k])))], \
        len(groups)


def known(db, name):
    """[(function, body, units)] of tests/dict/known.c, and {function: [C wanted]}"""
    d = lookup.Dictionary(db, name)
    text = KNOWN.read_text()
    p = probe.Probe(text, d.g["optsets"][name], explain=False)
    obj = dictlib.ObjFix(p.objbytes)
    want, fn = {}, None
    first = "arg_6" if "-mm" in d.g["optsets"][name] else "arg_4"     # a far function's
    for line in text.splitlines():
        m = re.match(r"[a-z].*?(\w+)\(.*\)(?: \{.*)?$", line)
        fn = m[1] if m and not line.rstrip().endswith(";") else fn
        for w in re.findall(r"/\* want (.*?) \*/", line):
            want.setdefault("_" + fn, []).append(w.replace("arg_1st", first))
    out = []
    for f in sorted(obj.functions(), key=lambda n: obj.functions()[n][1]):
        body = dictlib.body_of(obj, f)[0]
        out.append((f, body, d.cover(body)))
    return out, want


def wrong_pieces(name, funcs):
    """the exact pieces whose first C, compiled again from nothing, gives other bytes"""
    comp, bad, n = fit.Compiler(name), [], 0
    for f, body, units in funcs:
        for u in units:
            if u.level in lookup.EXACT and u.start == "plain":
                n += 1
                frag = fit.unbound(u.cands[0])
                got = comp.regions([frag])[0] if frag else None
                if not got or dictlib.all_keys(got)["canon"] != \
                        dictlib.all_keys(body[u.i:u.j])["canon"]:
                    bad.append((f, u.texts()[0]))
    return bad, n


def digest(db):
    return hashlib.blake2b(Path(db).read_bytes()).hexdigest()


def controls(name, rows, funcs):
    """plant three faults, each to be caught: how many were not"""
    before, missed = digest(DB), 0
    copy = DB.with_suffix(".fault")
    row = next(r for r in rows if r[1] == "copy")
    other = next(r for r in rows if r[1] == "const")
    for what, sql, args in (
            ("a wrong key", "UPDATE frag SET strict=strict+1 WHERE optset=? AND id=?",
             (name, row[0])),
            ("a wrong C", "UPDATE frag SET c=? WHERE optset=? AND id=?",
             (other[3], name, row[0]))):
        shutil.copy(DB, copy)
        con = sqlite3.connect(copy)
        con.execute(sql, args)
        con.commit()
        now = con.execute("SELECT id, form, kinds, c, ctx, strict, hex FROM frag WHERE optset=? "
                          "AND id=?", (name, row[0])).fetchall()
        con.close()
        bad = round_trip(copy, name, now, say=lambda t: None)
        copy.unlink()
        ok = round_trip(DB, name, [row])
        print(f"control {name}: {what} in `{row[3]}`: failures {bad}; the real one {ok}")
        missed += not any(bad) or any(ok)
    f, body, u = next((f, body, u) for f, body, units in funcs for u in units
                      if u.level in lookup.EXACT and re.search(r"\b3;$", u.texts()[0]))
    b = u.cands[0]
    text, b.text = b.text, re.sub(r"\b3;$", "4;", b.text)
    bad, _ = wrong_pieces(name, [(f, body, [u])])
    b.text = text
    ok, _ = wrong_pieces(name, [(f, body, [u])])
    print(f"control {name}: a wrong constant in the cover of {f}: caught {bad}; the real one {ok}")
    missed += not bad or bool(ok)
    if digest(DB) != before:
        print("control: the dictionary changed")
        missed += 1
    return missed


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--limit", type=int, default=24000)
    ap.add_argument("--cap", type=int, default=600)
    ap.add_argument("--sample", type=int, default=3, help="fragments of each kind and form")
    ap.add_argument("--optset", default="bumpyz,uw2")
    ap.add_argument("--min-cover", type=float, default=0.75)
    ap.add_argument("--keep", action="store_true", help="reuse build/dictcheck.sqlite")
    ap.add_argument("--jobs", type=int, default=8)
    a = ap.parse_args(argv)
    optsets = a.optset.split(",")
    t0 = time.time()
    if not (a.keep and DB.exists()):
        st = gendict.build(DB, optsets, a.limit, 7, 2, 200, a.jobs, quiet=True, cap=a.cap)
        for name, s in st["optsets"].items():
            print(f"built {name}: {st['fragments']} fragments, {s['per_s']}/s, status "
                  f"{s['status']}, {s['strict_keys']} strict keys")
    failed = 0
    for name in optsets:
        con = sqlite3.connect(DB)
        rows, groups = pick(con, name, a.sample)
        con.close()
        bad = round_trip(DB, name, rows)
        n = len(rows)
        print(f"round trip {name}: {n} fragments of {groups} kinds and forms: same bytes alone "
              f"{n - bad[0]}/{n}; own C found {n - bad[1]}/{n}; from hex with ?? {n - bad[2]}/{n}")
        failed += any(bad)
        funcs, want = known(DB, name)
        tc = tt = 0
        for f, body, units in funcs:
            size = [sum(len(x.raw) for x in body[u.i:u.j]) for u in units]
            c = sum(s for s, u in zip(size, units) if u.level in lookup.EXACT + ("jump",))
            tc, tt = tc + c, tt + sum(size)
            texts = [t for u in units if u.level in lookup.EXACT for t in u.texts()]
            for w in want.get(f, ()):
                if w not in texts:
                    print(f"  {name}: {f}: wanted `{w}`, got {[u.texts()[:1] for u in units]}")
                    failed += 1
        wrong, m = wrong_pieces(name, funcs)
        for f, t in wrong:
            print(f"  {name}: {f}: `{t}` does not compile to the bytes it explains")
        print(f"cover {name}: known.c {tc} of {tt} bytes ({100 * tc / tt:.0f}%), "
              f"{sum(map(len, want.values()))} statements wanted; {m - len(wrong)} of {m} pieces "
              "compile to their bytes")
        failed += tc < a.min_cover * tt or bool(wrong)
        failed += controls(name, rows, funcs)
    print(f"dictcheck: {'FAIL' if failed else 'ok'} in {time.time() - t0:.1f} s")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
