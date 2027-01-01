"""The check of the stack that -N puts where a function starts (EMIT_STACK_CHECK, cgexpr.c:802): `cmp LIMIT,sp`, a jump and a
call to the library.  undo.py works without it: taken_out() takes it out of a listing and says what it was, and put_in()
puts the same ops in a state.  Nothing else of the function changes, for the call has no op that says which registers it
destroys (EMIT_HELPER_CALL, cgexpr.c:903), and a parameter stays in CX or DX."""
import re

CALLS = "  call N_OVERFLOW@", "  callf F_OVERFLOW@"
TARGETS = re.compile(r"  j\w+ \d+$|  loop \d+$")


def taken_out(listing):
    """(the listing without the check, the name of the limit or None)"""
    lines = listing.rstrip("\n").split("\n")
    start = lines.index("block 1") if "block 1" in lines else len(lines)
    jump = next((n for n in range(start, len(lines) - 3) if lines[n].startswith("  cmp_w [s") and lines[n].endswith("], sp")), None)
    if jump is not None and lines[jump + 1] == "  ; far":     # so fromcode.py marks a far jump
        del lines[jump + 1]
    if jump is None or "block 2" in lines[start:jump] or lines[jump + 1][:5] not in ("  jb ", "  ja ") \
            or lines[jump + 2] != "block 2" or lines[jump + 3] not in CALLS:
        return listing, None
    check = "__brklvl" if lines[jump + 1][:4] == "  jb" else "_stklen", lines[jump + 3] == CALLS[0]
    loads, rest, to = lines[start + 1:jump], lines[jump + 5:], lines[jump + 1][5:]
    if to != "3" and lines[jump + 4:jump + 6] == [f"  jmp {to}", "block 3"]:    # -O: the function starts with a jump
        loads, rest = [*loads, f"  jmp {int(to) - 1}"], ["block 3", *lines[jump + 6:]]
    elif to != "3" or lines[jump + 4:jump + 5] != ["block 3"]:
        return listing, None

    def numbers(line):
        if TARGETS.match(line):
            return [int(line.split()[1])]
        return [int(n) for n in re.findall(r":(\d+)", line)] if line.startswith(("  jumptable", "  scantable")) else []

    again = bool(loads) and any(3 in numbers(line) for line in rest)        # a loop starts there
    gone = 1 if again or rest[:1] == ["block 3"] else 2

    def moved(line):
        if line.startswith("block "):
            return f"block {int(line.split()[1]) - gone}"
        if TARGETS.match(line):
            return re.sub(r"\d+$", lambda found: str(int(found.group()) - gone), line)
        if numbers(line):
            return re.sub(r":(\d+)", lambda found: f":{int(found.group(1)) - gone}", line)
        return line

    out = [*lines[:start + 1], *loads, *(["block 2"] if again and rest[:1] != ["block 3"] else []), *map(moved, rest)]
    return "\n".join(out) + "\n", check


def put_in(state, check, codes):
    """the state with the check after its first block.  codes: name of an op -> its number"""
    limit, near = check
    plus = {"ops": 4, "return_label": 3, "target": 3, "first": 4, "entry": 3, "parent": 3, "child": 3, "sibling": 3, "scope": 3,
            "block": 3, "var": 2, "left": 4, "right": 4, "selector": 4, "selector_high": 4}
    first_scope = {"entry", "parent", "child", "sibling", "scope"}

    def moved(found):
        name, value = found.group(1), int(found.group(2))
        if name not in plus or not value or name in first_scope and value == 1:
            return found.group()
        return f"{name}={value + plus[name]}"

    head, blocks, others, variables, ops = [], [], [], [], []
    for line in state.rstrip("\n").split("\n"):
        kind = line.split()[0]
        if kind in ("block", "var", "op"):
            number = int(line.split()[1])
            line = re.sub(r"^\w+ \d+", f"{kind} {number + {'block': 3 * (number > 1), 'var': 2, 'op': 4}[kind]}", line)
        line = re.sub(r"\b(\w+)=(\d+)", moved, line)
        {"block": blocks, "case": others, "var": variables, "op": ops, "end": []}.get(kind, head).append(line)
    jump = 4 if limit == "__brklvl" else 5
    call = "N_overflow@" if near else "F_overflow@"
    tail = "offset=0 uses=0 es_weight=0 index_weight=0 shift_uses=0 stamp=0 excluded=0"
    blocks[1:1] = [f"block 2 kind=0 refs=0 first=1 count=3 jump={jump} target=4 flags=0 weight=1",
                   "block 3 kind=0 refs=0 first=4 count=1 jump=0 target=0 flags=0 weight=1",
                   "block 4 kind=3 refs=0 first=1 count=0 jump=0 target=0 flags=0 weight=1"]
    variables[:0] = [f"var 1 name={limit} scope=1 type_kind=18 register=0 preferred=255 symbol_kind=2 flags=100 {tail}",
                     f"var 2 name={call} scope=1 type_kind=18 register=0 preferred=255 symbol_kind=2 flags=53 {tail}"]
    ops[:0] = [f"op 1 code={codes['VAR_W']} flags=8 register=0 class=0 var=1 offset=0",
               f"op 2 code={codes['REG_W']} flags=8 register=0 class=0 word1=11 word2=0",
               f"op 3 code={codes['CMP_W']} flags=0 register=0 class=0 left=1 right=2",
               f"op 4 code={codes['CALL_NEAR' if near else 'CALL_FAR']} flags=0 register=0 class=0 var=2 offset=0"]
    return "\n".join([*head, *blocks, *others, *variables, *ops, "end"]) + "\n"
