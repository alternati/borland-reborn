"""CROSS_JUMP_PASS (crossjmp.c:208), forward: what TCC makes of equal ends of blocks.  after.md says what it is for.

    blocks = join(blocks, fast)

It works on anything that is made of blocks: on the ops of a state B, and on the lines of a listing.  What a block
holds is a list; two things in it are the same when they are equal."""
import difflib
import re

from loads import Webs, follows, inside, is_number, parse, reads, writes

INVERSE = {"jl": "jge", "jge": "jl", "jg": "jle", "jle": "jg", "jb": "jae", "jae": "jb", "ja": "jbe", "jbe": "ja", "je": "jne", "jne": "je"}


class Block:
    """kind: of the flow block (backend.h), 0 for code; jump: how it ends, 0 falls and 1 always jumps; goes: a Block"""
    __slots__ = ("kind", "items", "jump", "goes", "marked", "first", "others", "next", "name", "ways")

    def __init__(self, kind=0, items=(), jump=0, goes=None, name=None, ways=()):
        self.kind, self.items, self.jump, self.goes, self.name, self.ways = kind, list(items), jump, goes, name, ways
        self.marked = False                         # CNF_REGS_UNKNOWN
        self.first = self.others = self.next = None


def goes_on(target, falls):
    """where it really goes on (continuation, :182)"""
    while target.next is not None:
        if target.kind in (1, 2):
            target = target.next
            continue
        if target.kind or target.items:
            break
        if target.jump == 0:
            target = target.next
            continue
        if target.jump == 1:
            target, falls = target.goes, False
        break
    return target, falls


def split(left, right):
    """the equal end stays in a block of its own after right, and left jumps to it (SPLIT_COMMON_TAIL, :99).  The new
    block, or None"""
    a, b, n = left.items, right.items, 0
    while n < len(a) and n < len(b) and a[-1 - n] == b[-1 - n]:
        n += 1
    if not n:
        return None
    tail = Block(0, b[len(b) - n:], right.jump, right.goes)
    right.jump, right.goes = 0, None
    del a[len(a) - n:], b[len(b) - n:]
    tail.next, right.next = right.next, tail
    left.goes, tail.marked = tail, True
    return tail


def listed(head):
    while head is not None:
        yield head
        head = head.next


def join(blocks, fast=False, told=None):
    """the blocks after the pass.  They are changed.  fast: with -G (:255); told(left, right, tail) hears of each one"""
    for block, after in zip(blocks, [*blocks[1:], None]):
        block.next = after
    head, again = blocks[0], True
    while again:
        again = False
        for node in listed(head):
            node.first = None
        for node in listed(head):                   # who comes to each place (:219)
            if node.kind or not node.items or node.jump > 1:
                continue
            if node.jump == 1:
                target, falls = goes_on(node.goes, False)
            elif node.next is None:
                continue
            else:
                target, falls = goes_on(node.next, True)
            if not falls:
                node.jump, node.goes = 1, target
            if falls or target.first is None:
                node.others, target.first = target.first, node
            else:
                node.others, target.first.others = target.first.others, node
        for node in listed(head):                   # each with all after it (:253)
            one = node.first
            while one is not None:
                if fast and one.jump:
                    break
                keeps = before = one
                other = one.others
                while other is not None:
                    tail = split(other, keeps)
                    if tail is not None:
                        again |= not other.items or not keeps.items
                        if told:
                            told(other, keeps, tail)
                        keeps = tail
                    if keeps is not one:
                        other = before.others = other.others
                    else:
                        before, other = other, other.others
                one = one.others
    return list(listed(head))


# ---- on a listing ----
NOTHING = "  nothing_w 0"                       # the op of a statement without code: f(x), (void)0
ARM, OTHER, JOINED, RETURN = "arm", "other arm", "joined", "return"     # the ops without code that matter here


def forward(blocks, fast=False, valued=True):
    """A listing (loads.Line in lists, as loads.parse gives it) -> the same after the pass.  The lines are compared as the ops
    are, and where an op has no code its name stands: the value of an arm of a ?: (ARM_VALUE, which says if it is the second one,
    cgexpr.c:324 and :339), the value where the arms meet (JOINED_VALUE, :353) and that of a return (TO_AX_DX, :576).
    valued: the function returns something"""
    last = len(blocks) - 1
    nodes = [Block(name=b) for b in range(last + 1)]
    for b, (node, lines) in enumerate(zip(nodes, blocks)):
        if lines and lines[-1].jump:
            line = lines[-1]
            if line.name == "jmp":
                node.jump, node.goes = 1, nodes[int(line.operands[0]) - 1]
            else:
                node.jump, node.goes, node.ways = 2, nodes[int(line.operands[0]) - 1], (line.name,)
            lines = lines[:-1]
        node.items = ops([line for line in lines if line.kind != ";" and line.kind != "unused"])
    places = hidden(blocks, nodes, valued)
    chain = []                                      # in the order of the code, with the joins that no line shows
    for node in nodes:
        chain += [*places.get(node.name, ()), node]
    return [*join(chain, fast)]


def upper(lines, n):
    """does it load or store the high word of a long, in AX and DX?"""
    line = lines[n]
    for other in lines[max(0, n - 1):n] + lines[n + 1:n + 2]:
        if line.name == other.name == "mov_w":
            for k in (0, 1):
                if {line.operands[k], other.operands[k]} == {"ax", "dx"} and follows(line.operands[1 - k], other.operands[1 - k]):
                    return True
    return False


def to_bx(lines, n):
    """an address that goes to BX for the next instruction, and for that one alone: no variable"""
    if lines[n].text not in ("  mov_w bx, ax", "  mov_w bx, dx", "  mov_w bx, cx") or not any("bx" in inside(operand) for line in lines[n + 1:n + 2] for operand in line.operands):
        return False
    after = next((line for line in lines[n + 2:] if "bx" in reads(line) or "bx" in writes(line) or line.kind == "call"), None)
    return after is None or "bx" not in reads(after)


def ops(lines):
    """the instructions of each op, as one text: what a call leaves in the stack goes with one (emitblk.c:176), and so do a shift by 2
    and by 3 and a step of 2 (emitinsn.c), and a register that is taken back from the stack before its use
    or goes to another (emithist.c:36-50).  The high word of a long has an op of its own (VAR_HIGH_W, IND_HIGH_W)"""
    out, back = [], []
    for n, line in enumerate(lines):
        most = {"pop": 2, "shl": 3, "shr": 3, "sar": 3, "inc": 2, "dec": 2}.get(line.kind, 0) if line.operands[:1] != ["sp"] else 0
        if line.kind == "pop" and line.operands != ["cx"] or line.kind in ("shl", "shr", "sar") and line.operands[1] != "1":
            most = 0
        elif line.kind in ("inc", "dec") and (line.size != "w" or line.operands[0][0] == "["):
            most = 0
        if most and out and not back and out[-1].split("\n")[0] == line.text and out[-1].count("\n") + 2 <= most:
            out[-1] += "\n" + line.text
        elif line.kind == "pop" and line.operands != ["cx"] or to_bx(lines, n):
            back.append(line.text)
        else:
            out.append("\n".join([*back, line.text]) + "\nhigh" * upper(lines, n))
            back = []
    return out + back


def last_op(block):
    """a list of the last op of a block, if it has one"""
    return ops([line for line in block if not line.jump and line.kind not in (";", "unused")])[-1:]


def look(webs, blocks):
    """what left_over has to know: who reads AX and DX"""
    if not hasattr(webs, "used"):
        for name, register in ("used", "ax"), ("others", "dx"):
            setattr(webs, name, {webs.find((b, i, register)) for b, block in enumerate(blocks) for i, line in enumerate(block) if register in reads(line)})


def left_over(block, webs, b):
    """what a block leaves in AX that nobody reads: 0 nothing, 1 what a call gave, 2 a value, which no statement makes"""
    for i in range(len(block) - 1, -1, -1):
        line = block[i]
        if line.jump or line.kind == ";" or "ax" not in writes(line):
            continue
        if line.kind == "call":
            return 1
        if line.kind in ("idiv", "div", "imul", "cwd") and webs.find((b, i, "dx", "new")) in webs.others:
            return 0                                # the remainder was wanted
        if webs.find((b, i, "ax", "new")) not in webs.used:
            return 2
        rest = [other for other in block[i + 1:] if not other.jump and other.kind != ";"]
        number = line.kind == "mov" and is_number(line.operands[1]) or line.kind == "xor" and line.operands[0] == line.operands[1]
        return 2 if number and len(rest) == 1 and rest[0].kind == "mov" and rest[0].operands[1] == line.operands[0] else 0     # x = 7 alone has no use for AX
    return 0


def hidden(blocks, nodes, valued):
    """puts the ops without code where they are: {block: the nodes that stand before it, where nothing of them is seen}"""
    last, webs, out = len(blocks) - 1, Webs(blocks), {}
    look(webs, blocks)
    came, tests = {}, {}
    for b, node in enumerate(nodes):
        if node.jump == 2:
            tests.setdefault(node.goes.name, []).append(b)
        elif node.jump == 1:
            came.setdefault(node.goes.name, []).append(b)
        elif b < last:
            came.setdefault(b + 1, []).append(b)
    ends = {}
    for t in range(last, -1, -1):
        block, ways = blocks[t], sorted(came.get(t, ()))
        bare = [line for line in block if not line.jump and line.kind != ";"]
        said = any(line.kind == "unused" or line.text == "  ; joined" for line in block)
        goes = nodes[t].goes.name if nodes[t].jump == 1 else t + 1 if not nodes[t].jump else None
        joins = len(ways) > 1 and t not in tests and (said or t != last and ("ax" in webs.awaited(t) or not bare and goes in ends))
        if not joins and len(ways) == 2 and t not in tests and ways[1] == t - 1 and ways[0] + 1 in tests:
            kinds = [left_over(blocks[b], webs, b) for b in ways]
            joins = said = 2 in kinds and 0 not in kinds
        if joins and not said and len(webs.into[t].get("ax", ())) < 2:
            joins = False
        if valued and t == last:
            for b in ways:
                if nodes[b].items or len(came.get(b, ())) > 1:
                    nodes[b].items.append(RETURN)
            ends[t] = RETURN
            continue
        if not joins:
            continue
        ends[t] = ARM
        nodes[t].items.insert(0, JOINED)
        falls = ways[-1] == t - 1
        chainof, before = ways[:-1], []
        nodes[ways[-1]].items.append(OTHER)
        for n, b in enumerate(reversed(chainof)):
            nodes[b].items.append(ARM)
            if n + 1 < len(chainof) and falls:      # c ? a : d ? b : e, of which the second is made first
                inner = Block(items=[JOINED, OTHER])
                for user in [b] if nodes[b].jump else []:
                    nodes[user].goes = inner
                before.append(inner)
        out[t] = before
    return out


def code(nodes):
    """what forward gave, as it is compared: a list of lines; the symbols are numbered as they come, a jump says which line it goes to, and
    a conditional jump over a `jmp` is one far jump (SHRINK_JUMPS_AND_EMIT), for the code does not tell them apart"""
    lines, starts, aimed = [], {}, set()
    for node in nodes:
        starts[id(node)] = len(lines)
        lines += [(text, None) for item in node.items if item not in (ARM, OTHER, JOINED, RETURN) for text in item.split("\n") if text not in ("high", NOTHING)]
        if node.jump:
            lines.append((node.ways[0] if node.ways else "jmp", node.goes))
            aimed.add(id(node.goes))
    targets = {starts[one] for one in aimed if one in starts}
    place, out, n, names = {}, [], 0, {}
    while n < len(lines):
        place[n] = len(out)
        name, goes = lines[n]
        if goes is not None and name in INVERSE and n + 1 < len(lines) and lines[n + 1][0] == "jmp" and n + 1 not in targets \
                and starts.get(id(goes)) == n + 2:
            n += 1
            place[n] = len(out)
            name, goes = INVERSE[name], lines[n][1]
        out.append((name, goes))
        n += 1
    place[n] = len(out)
    return [re.sub(r"\bs\d+\b", lambda one: names.setdefault(one[0], f"s{len(names) + 1}"), name) if goes is None
            else f"  {name} @{place[starts[id(goes)]]}" for name, goes in out]


def plain(blocks):
    """a listing as it is, as nodes, for code"""
    nodes = [Block() for _ in blocks]
    for node, lines in zip(nodes, blocks):
        lines = [line for line in lines if line.kind not in (";", "unused")]
        if lines and lines[-1].jump:
            node.jump, node.goes, node.ways = 1, nodes[int(lines[-1].operands[0]) - 1], (lines[-1].name,)
            lines = lines[:-1]
        node.items = [line.text for line in lines]
    return nodes


def gives(text, wanted, fast=False):
    """would the pass make the listing `wanted` of this one?  Whether the function returns something is not known, so either will do"""
    return any(code(forward(blocks_of(text), fast, valued)) == wanted for valued in (True, False))


def wrong(text, wanted, fast=False):
    """in how many places what the pass would make of it is not the listing `wanted`; 0 if it is"""
    least = None
    for valued in (True, False):
        made = code(forward(blocks_of(text), fast, valued))
        if made == wanted:
            return 0
        one, two = ([line.partition("@")[0] for line in lines] for lines in (made, wanted))
        count = sum(kind != "equal" for kind, *_ in difflib.SequenceMatcher(None, one, two, False).get_opcodes()) or 0.5
        least = count if least is None else min(least, count)
    return least


def blocks_of(text):
    blocks = parse(text)[1]
    return [*blocks, []] if blocks[-1] else blocks


def kept(texts, text, fast=False):
    """of the listings that may have been before the pass, those that it makes `text` of; all if there is none, for a few things are not
    known here (dead code, a value of a ?: that nobody uses and that could be two statements)"""
    wanted, others = code(plain(blocks_of(text))), []
    for one in texts:
        if gives(one, wanted, fast):
            others = None
            yield one
        elif others is not None:
            others.append(one)
    yield from others or ()
