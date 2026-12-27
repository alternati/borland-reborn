"""The structs that the functions of an object share, s1, s2...: one definition of each in all
their texts, and all of them in one file (tools/deccheck.py)."""
import re


def definitions(text):
    """{name: its members} of the object's structs, s1, s2..., that a text defines"""
    return {m[1]: m[2] for m in re.finditer(r"^struct (s\d+) \{\n(.*?)^\};", text, re.M | re.S)}


def several(texts):
    """({name: members}, [names that are not the same struct in all the texts of an object])"""
    out, bad = {}, set()
    for t in texts:
        for n, body in definitions(t).items():
            if out.setdefault(n, body) != body:
                bad.add(n)
    return out, sorted(bad)


def together(structs):
    """the definitions in one file, each after those it contains"""
    out = {}

    def put(n):
        if n not in out:
            for m in re.findall(r"^    struct (s\d+) \w+[\[;]", structs[n], re.M):
                if m in structs:
                    put(m)
            out[n] = f"struct {n} {{\n{structs[n]}}};\n"
    for n in sorted(structs):
        put(n)
    return "".join(out.values())
