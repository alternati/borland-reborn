"""The value of a ?:, an && or an || that nobody uses, as in `c ? f(x) : (y = 1);`.  TCC makes it all the same: each arm leaves
its value in AX, and where they come together nothing reads it (generate_conditional, cgexpr.c:307, whose mode is not looked at).
In the listing a line is put there that reads it, `unused ax`, so that undo.py finds a ?: like any other.

What says that it was no if and else: at the end of an arm AX has a value that no instruction reads and that is not only what a
call gave, or a number that went to its variable through AX, where a statement puts it there at once (cgoper.c:258).  And no way comes there with what AX had for a condition or
for an address: that one ends with a statement.  At the end of the function, without -O, every return has its jump, and the last arm has none."""

AX, DX, VARIABLES = 0, 2, (8, 9)         # SI and DI
CALLS = ("call", "callf", "helper")


STORES = ("mov", "inc", "dec", "add", "sub", "and", "or", "xor", "neg", "not", "shl", "shr", "sar")


def follows(block):
    """the block goes on into the next one"""
    return not (block and block[-1].name in ("jmp", "case", "jumptable", "scantable", "switch"))


def is_number(line):
    if line.name == "mov" and line.size == "b" and line.operands[0].number & 1:     # the high byte of a char
        return False
    return line.name == "mov" and isinstance(line.operands[1], int) or line.name == "xor" \
        and getattr(line.operands[0], "number", None) == getattr(line.operands[1], "number", -1)


def stores(line):
    return line.name in ("mov", "unused") and (line.name == "unused" or hasattr(line.operands[0], "registers")
                                               or getattr(line.operands[0], "number", None) in VARIABLES)


def left_over(blocks, webs, start, b):
    """what AX has at the end of block b, that of an arm which begins at block start.  True: a value that only an arm of a ?:
    leaves there; None: none, or one from before"""
    made = webs.out[b].get(AX)
    if not made or b not in webs.made or any(c < start for c, *_ in made):
        return None
    if all(c != b for c, *_ in made) and any(hasattr(line.operands[0], "registers") and (b, i, AX) not in webs.use
                                             for i, line in enumerate(blocks[b]) if line.name in STORES):
        return None                             # the value is of a statement before this one
    found = False
    for c, i, _ in made:
        line, uses = blocks[c][i], webs.uses_of.get((c, i, AX), ())
        tests = i + 2 == len(blocks[c]) and blocks[c][-1].jump and blocks[c][-1].name != "jmp"
        if not uses and tests or uses and not any(stores(blocks[d][j]) for d, j, *_ in uses):
            return None                         # some way comes here with what a condition or an address had: a statement, and no arm
        if line.name in ("idiv", "div") and webs.uses_of.get((c, i, DX)):       # x % y: what is in AX is nothing
            continue
        if not uses and line.name not in CALLS:
            found = True
        if len(uses) == 1 and is_number(line) and uses[0][0] == c:
            store = blocks[c][uses[0][1]]
            if store.name == "mov" and (hasattr(store.operands[0], "registers") or getattr(store.operands[0], "number", None) in VARIABLES):
                found = True
    return found


def arms(blocks, webs, join, ends):
    """the blocks with the jump at the end of the arms of a ?: whose value is lost at block join; ends: that of the last one"""
    out, last = [], None
    for b in range(ends - 1, -1, -1):
        line = blocks[b][-1] if blocks[b] else None
        if not line or line.name != "jmp" or line.operands[0] != join:
            continue
        # the arm after it is where a condition goes, and its own starts after that
        tests = [n for n, other in enumerate(blocks[:b]) if other and other[-1].jump and other[-1].name not in ("jmp", "case") and other[-1].operands[0] == b + 1]
        if not tests:
            break
        if not out:
            last = left_over(blocks, webs, b + 1, ends)
        here = left_over(blocks, webs, tests[-1] + 1, b)
        arm = [*blocks[tests[-1] + 1:b], *(blocks[b + 1:ends] if not out else ())]
        if any(other and other[-1].jump and other[-1].name not in ("jmp", "case") and join in other[-1].targets() for other in arm):
            break                               # an if in the arm
        if here is None or not out and last is None or not here and not (last and not out):
            break
        out.append(b)
    return out


def put_in(blocks, webs_of, Line, reg, optimized=False):
    """the blocks, with the lines.  webs_of(blocks, void) gives their webs, reg the operand for AX"""
    if not optimized and len(blocks) > 1 and follows(blocks[-2]):       # a return has its jump to the end, and here the last has none
        join = len(blocks) - 1
        webs = webs_of(blocks, range(join))
        found = arms(blocks, webs, join, join - 1) if AX in webs.into[join] else []
        if found and left_over(blocks, webs, found[0] + 1, join - 1):       # else a return, and then statements
            blocks = insert(blocks, join, [Line("unused", [reg])], found)
    webs, join = webs_of(blocks), len(blocks) - 2
    while join > 0:
        found = arms(blocks, webs, join, join - 1) if follows(blocks[join - 1]) and AX in webs.into[join] else []
        if found:
            line = Line("unused", [reg])
            if any(join in jump.targets() for b, block in enumerate(blocks) if b not in found for jump in block[-1:]):
                blocks = insert(blocks, join, [line], found)
            else:
                blocks[join] = [line, *blocks[join]]
            webs = webs_of(blocks)
        join -= 1
    return blocks


def insert(blocks, place, block, arms):
    """a new block at this place, where only these come"""
    for b, old in enumerate(blocks):
        for line in old[-1:]:
            if line.name in ("jumptable", "scantable"):
                line.operands = [(value, to + (to >= place)) for value, to in line.operands]
            elif line.targets() and isinstance(line.operands[0], int):
                to = line.operands[0]
                line.operands = [to + (to > place or to == place and b not in arms), *line.operands[1:]]
    return [*blocks[:place], block, *blocks[place:]]
