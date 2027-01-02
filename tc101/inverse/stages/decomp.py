"""From the bytes of a function to a C that TCC compiles into the same bytes.

    python3 decomp.py -ms [-O] [-N] [-G] [-Z] [-k-] [-f87] < code.txt     (or -mm, -mc, -ml, and -f287) the text of fromcode.py, as undo.py --code reads it

It writes a whole C file with one function.  The C is compiled and compared before it is
written: the same bytes and the same fixups, the names aside.  When there is none, it ends with
1 and says why in one line.  The last line of stderr is always "compilations N".

How: undo.py gives a state A, the ops, blocks and variables that TCC's front end hands to the
register stage; with -O it is O, the one before the jumps are changed, and is written alike.  Here they go back up: ops into expressions (the inverse of cgexpr.c, cgoper.c
and cgcall.c), jumps into if, do and goto (the inverse of flowblk.c and stmtc.c).  Every rule
has the place in tc101/port/src that is its reason.  expressions.md says what is not reached."""
import collections
import decimal
import fractions
import itertools
import re
import struct
import sys

import fromcode
import reals
import stackcheck
import states
import undo

MOST = 12                                       # compiles for one function, all of them
CHAR, UCHAR, INT, UINT, LONG, ULONG, FAR, ARRAY, FUNCTION = 1, 2, 5, 6, 7, 8, 15, 17, 18
TYPES = {"c": "char", "b": "unsigned char", "i": "int", "u": "unsigned", "p": "char far *", "l": "long", "m": "unsigned long",
         "f": "float", "d": "double", "x": "long double"}
KINDS = {CHAR: "c", UCHAR: "b", INT: "i", UINT: "u", FAR: "p", LONG: "l", ULONG: "m", 9: "f", 10: "d", 11: "x"}
REAL = ("f", "d", "x")
PAIRS = (LONG, ULONG, FAR)                      # two words
PAIRED = ("l", "m", "p")
DS, SS = 13, 15                                 # registers.md: what REG_W names
HELPERS = {"LXMUL": ("*", ""), "LXLSH": ("<<", ""), "LXRSH": (">>", "l"), "LXURSH": (">>", "m"),       # cgoper.c:182-250
           "LDIV": ("/", "l"), "LUDIV": ("/", "m"), "LMOD": ("%", "l"), "LUMOD": ("%", "m")}
SIGN = {"ADD": "+", "SUB": "-", "AND": "&", "OR": "|", "XOR": "^", "SHL": "<<", "SHR": ">>", "SAR": ">>"}
RELATIONS = {2: "<", 3: ">", 4: "<", 5: ">", 6: "<=", 7: ">=", 8: "<=", 9: ">=", 10: "==", 11: "!="}    # backend.h, JMP_
INVERSE = {2: 7, 7: 2, 3: 6, 6: 3, 4: 9, 9: 4, 5: 8, 8: 5, 10: 11, 11: 10}
FLAGS = {"ADD", "SUB", "OR", "XOR"}
FIELDS = {                                      # what else is known of an expression
    "row": "(k, 16, i), of t[k][i] of chars before its table is added",
    "late": "(i, p), of a far pointer p that is added to an int made before it: of p[i + 1], without the 1",
    "value": "the number, of a constant", "place": "the address, of what is in memory",
    "base": "the text as an address that is not made an int, with @ for near or far", "step": "what it is an address of: 2, an int",
    "high": "the op of its high word, of a far pointer", "far": "near or far, of the pointer it is read with",
    "scaled": "(x, 4) of x << 2, which can be an index", "loose": "the same, its constant not joined to those around",
    "below": "what c * 12 + i * 2 needs when it is t[c][i]",
    "near": "it has the address of a variable in it", "divided": "(x, '/=', y) of x / y made in the order of x /= y",
    "gathers": "the op whose constant TCC would move out of it", "inner": "the operands, when the second is a constant",
    "alike": "the text of the same op with the other type",
    "upper": "the same as a byte, when it is the upper word of a long",
    "halved": "the long this is the low word of", "e": "the long this is the high word of",
    "flip": "the condition denied, of a comparison used as a value", "wants": "the type of byte that keeps its constant",
    "copied": "x++ is copied in it, as only in a declaration, a return or a comma", "led": "a statement goes before the whole",
    "lvalue": "the text that can be assigned to, when a statement goes before the place of x",
    "plain": "the text where it is made floating all the same, of (double)i",
    "after": "x just set by a statement: (it as an expression, what it needs)", "direct": "the text with that in place of x"}
IN_PLACE, WRITTEN, USED = 2, 4, 8               # codeop.h, COPF_


class Unread(Exception):
    pass


class E:
    """an expression: its text, its type once promoted (i, u) or a byte's (c, b), and the ops it is made of"""
    def __init__(self, text, kind, first, op="", **more):
        self.text, self.kind, self.first, self.op = text, kind, first, op
        for field in FIELDS:
            setattr(self, field, None)
        self.number = None                      # what a long is, when it is a number
        self.need, self.own = 0, 0              # registers, as LABEL_REGISTER_NEED counts them
        self.bare = text                        # the text for a user that makes it a char by itself
        self.other = []                         # the same with another conversion: (text, need)
        self.low = 0                            # its first op
        self.start = 0                          # which of the values made it was, counted from the first
        self.before = []                        # statements made just before it, while other values waited
        self.__dict__.update(more)


class Test:
    """a condition: a comparison, or several joined by && or ||"""
    def __init__(self, parts, word="", jump=0):
        self.parts, self.word, self.jump = parts, word, jump
        self.loop = parts[-1].loop if word else ""      # "while", if it is of one that has to be written so

    def asks(self):
        """what the condition needs"""
        if self.word:
            out = self.parts[0].asks()
            for part in self.parts[1:]:
                out = E("", "", 0, need=needs(1, out, part.asks()), own=1)
            return out
        a, b = self.parts
        a, b = (e.e if e and e.op == "byte" else e for e in (a, b))
        return E("", "", 0, need=needs(1, a, b) if b else max(1, a.need), own=1)

    def text(self, holds=True):
        if self.word:
            word = self.word if holds else {"&&": "||", "||": "&&"}[self.word]
            out = f" {word} ".join(part.text(holds) for part in self.parts)
        else:
            out = compared(*self.parts, self.jump if holds else INVERSE[self.jump])
        return f"({out})"


class Said(str):
    """a statement, and what it needs as an expression"""
    asks, end = None, 0                         # end: the op after it
    sets, initial = None, False                 # (variable, value); it goes in the declaration


def needs(own, left, right):
    """the registers a node of two operands needs (LABEL_REGISTER_NEED, flowblk.c:537)"""
    return max(left.need, right.need, own, min(right.need + left.own, left.need + right.own))


def variants(a, b, sign):
    """other ways to write  a op b  that give the same ops and need other registers, one for each need: the types
    do not always show in the ops, but the order of the operands depends on them.  a and b are (E, text, need, own)"""
    def ways(e, text, need, own):
        out = [(text, need, e.kind, own), *e.other]
        flip = "i" if e.kind == "u" else "u"
        if own > 1:                             # the conversion is a node, and it counts 1
            out.append((cast(e, flip), need, flip, 1))
        if e.alike:                             # the same op with the other type
            out.append((e.alike, need, flip, own))
        if not need and e.value is None:        # x << 0 is counted as a shift, and then it is dropped
            out.append((f"({text} << 0)", 2, e.kind, 2))
        return out

    out = {}
    for x, need, k, own in ways(*a):
        for y, wants, m, count in ways(*b):
            if k != m and "u" in (k, m):
                own, count = (min(1, own), count) if m == "u" else (own, min(1, count))
            all_of = needs(1, E("", "", 0, need=need, own=own), E("", "", 0, need=wants, own=count))
            out.setdefault(all_of, (f"({x} {sign} {y})", all_of, "u" if "u" in (k, m) else "i", 1))
    return list(out.values())[1:]


def under(e, kind="u"):
    """e with a conversion on it that makes no op: a leaf takes the type; over an op it is a node of its own, that
    counts 1 (CONVERT_EXPRESSION_TYPE, exprmake.c:486)"""
    if e.own and e.kind in "iu" and kind in "iu" and e.kind != kind:
        e.own, e.need = 1, max(1, e.need)
    return e


OF_TWO = {TYPES[kind] for kind in "plm"}


def constant(low, size, kind="i"):
    if size == "B":
        low &= 0xFF
        return str(low - 256 if low > 127 and kind != "b" else low)
    if kind in "ub":
        return f"{low}U"
    return "(-32767 - 1)" if low == 0x8000 else str(low - 65536 if low > 32767 else low)


def cast(e, kind):
    """e as a value of this type.  Of the same size, TCC gives the node the other type and makes no op
    (CONVERT_EXPRESSION_TYPE, exprmake.c:486)"""
    if e.value is not None:
        return constant(e.value, "W" if kind in "iu" else "B", kind)
    if e.place and e.kind != kind and (e.kind in "cb") == (kind in "cb") and (e.kind in "plm") == (kind in "plm"):
        return f"*({TYPES[kind]} {e.far or ''}*){e.place}"
    return e.text if e.kind == kind else f"({TYPES[kind]}){e.text}"


def turned(e, size="W"):
    """e unsigned, so that the op it goes into is"""
    text = cast(e, "u") if size == "W" else f"((unsigned){e.bare})"
    e = under(e)
    return E(text, "u", e.first, e.op, value=e.value, scaled=e.scaled, base=e.base, step=e.step, loose=e.loose,
             need=e.need, own=e.own, start=e.start, low=e.low, other=[])


def as_int(e):
    if e.kind != "u" or e.value is not None:
        return e
    text, e = cast(e, "i"), under(e, "i")
    return E(text, "i", e.first, e.op, scaled=e.scaled, base=e.base, step=e.step, loose=e.loose, need=e.need, own=e.own,
             start=e.start, low=e.low, other=[])


def both(a, b):
    """two floating operands: a (double) that C puts by itself is left out.  Beside a float it is not the same: a written one makes a
    double of the float too, and then that one is read first (USUAL_ARITHMETIC_CONVERSIONS, convert.c:268)"""
    def said(one, other):
        return one.plain if one.plain and not other.plain and not (other.kind == "f" and other.first < one.low) else one.text
    return said(a, b), said(b, a)


def compared(left, right, jump):
    """EMIT_COMPARE and EMIT_TEST_ZERO (cgexpr.c:647 and 585)"""
    if left.kind in REAL:
        one, two = both(left, right)
        return f"{one} {RELATIONS[jump]} {two}"
    if right is None:                           # the flags of the op itself, or a TEST
        if left.kind in "plm":                  # its two words with OR
            return f"{left.text} {RELATIONS[jump]} 0"
        if left.op in FLAGS and left.kind == "u":
            left = E(cast(left, "i"), "i", 0)
        if left.op == "test" and jump == 11:    # c & 2 is of two chars, if no ! makes it an int; while (e) is of !e (stmtc.c)
            return f"!!{left.text}"
        if left.text.startswith("(char)(") and jump == 10:      # ! would make an int of it first (exprpars.c:1204)
            return f"{left.text} {RELATIONS[jump]} 0"
        if left.op == "ADD" and left.base and jump in (10, 11):         # the flags of the sum itself, that is a pointer
            return f"{'!' * (jump == 10)}({left.base.replace('@', left.far or '')})"
        return left.text if jump == 11 else f"!{left.text}" if jump == 10 else \
            f"{cast(left, 'u') if jump in (4, 5, 8, 9) else left.text} {RELATIONS[jump]} 0"
    a, b = left, right
    if a.op in FLAGS and a.kind == "i" and b.value == 0:        # only of ints are the flags used (RESULT_SETS_FLAGS, cgexpr.c:117)
        a = E(cast(a, "u"), "u", 0)
    if a.op == "byte":                          # CMP_B: both are bytes
        a, b = (e if e.kind in "cb" or e.value is not None else E(cast(e, "c"), "c", e.first) for e in (a.e, b.e))
        if jump in (4, 5, 8, 9) and "b" not in (a.kind, b.kind):
            a = E(cast(a, "b"), "b", a.first)
        if jump in (2, 3, 6, 7):
            a, b = (E(cast(e, "c"), "c", e.first) if e.value is None else e for e in (a, b))
        return f"{a.text} {RELATIONS[jump]} {b.text if b.value is None else constant(b.value, 'B', a.kind)}"
    if jump in (4, 5, 8, 9):                    # one of the two is unsigned; not a shift or a quotient if it can be
        if a.kind in "plm":
            if "m" not in (a.kind, b.kind):
                a = E(cast(a, "m"), "m", 0)
        elif "u" not in (a.kind, b.kind):
            if a.op in ("SAR", "DIV") and b.op not in ("SAR", "DIV"):
                b = E(cast(b, "u"), "u", 0)
            else:
                a = E(cast(a, "u"), "u", 0)
    elif jump in (2, 3, 6, 7) and a.kind in "plm":
        a, b = (E(cast(e, "l"), "l", 0) if e.kind != "l" else e for e in (a, b))
    elif jump in (2, 3, 6, 7):
        a, b = (E(cast(e, "i"), "i", 0) if e.kind == "u" and e.value is None else e for e in (a, b))
    if a.kind != b.kind and "p" in (a.kind, b.kind):
        a, b = (E(cast(e, "l"), "l", 0) if e.kind == "p" else e for e in (a, b))
    one, other = a.text, b.text
    if a.op == "wide" and b.value == 0 and jump in (10, 11):    # c == 0 is of a char; ! makes an int of it first (exprpars.c:1204)
        return f"!{one}" if jump == 10 else f"!!{one}"
    if a.op == "wide" and b.value is not None and not 255 < b.value < 0xFF80:
        one = f"({one} | 0)"                    # it would be compared as a char; x | 0 is dropped later
    if a.op == b.op == "wide":                  # two bytes compared as words: chars would be compared as bytes
        one = "(int)" + one
    return f"{one} {RELATIONS[jump]} {other}"


# ---------------------------------------------------------------- the state
class Reader:
    """the ops of a state, block after block, into the items of the C: ("do", text), ("label", block),
    ("if", Test, block), ("goto", block), ("open", block), ("close", block)"""
    def __init__(self, text, large=False, optimized=False, fast=False):
        self.fast = fast                        # with -G what a switch looks for has a sign (switch.c:248)
        names = states.op_names()
        self.large, self.near = large, "near " if large else ""
        self.optimized = optimized
        self.structs = set()                    # how many bytes those that are copied have
        self.passed = {}                        # what each function gets: the types, for each call
        self.turned = {}                        # the floating - and / whose second operand was made first
        self.returns = {}                       # the functions that give a far pointer, or a floating value; 0 is this one
        self.literals = {}                      # the floating constants
        self.named = {}                         # those that are a static variable
        self.blocks, self.vars, self.ops = [None], [None], [None]
        for kind, number, fields in states.parse(text):
            if kind in ("block", "var", "op"):
                {"block": self.blocks, "var": self.vars, "op": self.ops}[kind].append(fields)
            elif kind == "case":                # they come after the blocks
                self.blocks[fields["block"]].setdefault("cases", []).append(
                    ((fields["high"] ^ 0x8000) - 0x8000 << 16 | fields["value"], fields["target"]))
            elif kind == "const":
                self.literals[fields["offset"]] = fields["bytes"].replace(":", "")
        for block in self.blocks[1:]:
            for n in filter(None, (block["selector"], block["selector_high"]) if block["kind"] == 4 else ()):
                self.ops[n]["flags"] |= USED    # a switch takes it, and no op
        for op in self.ops[1:]:
            op["name"] = names.get(op["code"], "?")
        self.end = len(self.blocks) - 1
        self.uses()

    # ---- how each variable is seen: the types its declaration must have
    def uses(self):
        self.sizes = [set() for _ in self.vars]
        self.parts, self.bytes, self.step = set(), set(), {}
        for n, op in enumerate(self.ops[1:], 1):
            if self.of_8087(n):
                continue
            if op["name"] in ("CALL_NEAR", "CALL_FAR") and n + 1 < len(self.ops) and self.ops[n + 1]["name"] == "FPU_RESULT":
                self.returns[op["var"]] = "d"
            if "var" in op and op["name"] not in ("CALL_NEAR", "CALL_FAR", "VAR_HIGH_W", "ADDR_SEG"):
                self.sizes[op["var"]].add(op["name"].rpartition("_")[2] if op["name"] != "ADDR_OFF" else "&")
                if op["offset"]:
                    self.parts.add(op["var"])
                elif op["name"] == "VAR_W" and op["flags"] & WRITTEN and self.vars[op["var"]]["type_kind"] in PAIRS and not any(
                        other["name"] == "VAR_HIGH_W" and other["var"] == op["var"] for other in self.ops[max(1, n - 1):n + 2]):
                    self.parts.add(op["var"])       # one word of it gets a value: it is a struct of two
            if op["name"] in ("CALL_NEAR", "CALL_FAR") and "var" in op and not self.helper(op) \
                    and any(next["name"] == "FROM_DX" for next in self.ops[n + 1:n + 2]):
                self.returns[op["var"]] = "l"
            if op["name"] == "VAR_B" and op["flags"] & WRITTEN and self.vars[op["var"]]["type_kind"] not in (CHAR, UCHAR):
                self.bytes.add(op["var"])
            if op["name"] == "COPY_W" and self.ops[n + 1]["flags"] & IN_PLACE:
                step = self.ops[self.ops[n + 1]["right"]].get("low", 1)         # p++ (cgexpr.c:977)
                if step > 1:
                    self.step.setdefault(self.key(op["left"]), step)

    def of_8087(self, n):
        """it is a place in the temporary of the 8087, or a constant"""
        return "var" in self.ops[n] and self.vars[self.ops[n]["var"]]["name"] in ("-", "s@")

    def key(self, n):
        op = self.ops[n]
        return (op["var"], op["offset"]) if "var" in op else None

    def kind(self, v):
        return KINDS.get(self.vars[v]["type_kind"], "i")

    def outside(self, v):
        return self.vars[v]["symbol_kind"] not in (5, 6)

    def whole(self, v):
        """a global that is declared as an array of char, because its parts are used, or both its sizes"""
        return self.vars[v]["type_kind"] == ARRAY or self.outside(v) and (v in self.parts or "&" in self.sizes[v] or v in self.bytes)

    def name(self, v):
        var = self.vars[v]
        return f"{var['name']}.c" if var["type_kind"] == ARRAY and var["symbol_kind"] == 6 else str(var["name"])     # a struct

    # ---- the expressions
    def read(self):
        self.items, self.values, self.waiting = [], {}, []      # waiting: op numbers, and marks (a list) of LOST_REGS
        self.pending, self.set = [], (0, None, "", None)
        self.high = None                        # the op of a high word, until its low one comes
        self.half, self.halves = 0, []          # the op that compares the high words of two pairs; the jumps after it
        self.given = {}                         # what TO_AX_DX, TO_BX_CX and TO_CL give to a helper
        self.marks()
        self.byte = False
        self.targets = {block["target"] for block in self.blocks[1:] if block["kind"] in (0, 4) and block["jump"]}
        self.targets |= {target for block in self.blocks[1:] for _, target in block.get("cases", ())}
        self.moved, self.reached, self.initial, self.target, after = set(), {}, {}, None, 1
        for number, block in enumerate(self.blocks[1:], 1):
            if block["kind"] == 1:
                if number > 1:
                    self.items.append(("open", number))
            elif block["kind"] == 2:
                if block["entry"] != 1:
                    self.items.append(("close", block["entry"]))
            elif block["kind"] == 3:
                self.reached[number] = after
                self.items.append(("label", number))
            else:
                self.block, self.number = block, number
                n, after = block["first"], block["first"] + block["count"]
                self.test = None
                self.gone = False
                self.last = after - 1
                while n < after:
                    if n in self.moved:
                        n += 1
                        continue
                    last = self.items[-1:]
                    n = self.one(n, self.ops[n]["name"])
                    if self.items and self.items[-1] is not (last or [None])[0] and isinstance(self.items[-1][1], Said):
                        self.items[-1][1].end = self.items[-1][1].end or n
                if block["kind"] == 4:
                    self.items.append(self.switch(block))
                elif self.half and (self.half == self.last or not block["count"]):    # the low words are compared in the next block
                    self.halves.append(block["jump"])           # (cgexpr.c:671-710)
                elif block["jump"] > 1:
                    if not self.test:
                        raise Unread(f"block {number} jumps and compares nothing")
                    self.items.append(("if", self.test, block["target"]))
                elif block["jump"] == 1 and not self.gone:
                    self.items.append(("goto", block["target"]))
        if self.waiting:
            raise Unread("a value that nobody uses")
        return self.items

    def switch(self, block):
        if block["selector_high"]:
            self.join(self.values[block["selector"]], block["selector_high"])
        e, = self.take(block["selector"])
        self.items += [("do", before) for before in self.carried]
        return "switch", self.long(e).bare if e.high else cast(e, "i") if e.kind in PAIRED else (
            cast(e, "u") if block["flags"] & 0x200 else as_int(e).bare if self.fast else e.bare), block["cases"], block["target"]

    def marks(self):
        """a LOST_REGS starts a call (cgcall.c:389) or a ?: (cgexpr.c:316)"""
        self.starts, opened = {}, []
        for block in self.blocks[1:]:
            if block["kind"] not in (0, 4):
                continue
            for n in range(block["first"], block["first"] + block["count"]):
                name = self.ops[n]["name"]
                if name == "LOST_REGS":
                    opened.append(n)
                elif name in ("CALL_NEAR", "CALL_IND_NEAR", "CALL_FAR", "CALL_IND_FAR") and opened \
                        and self.helper(self.ops[n]) not in ("LXMUL", "LXLSH", "LXRSH", "LXURSH", "SPUSH", "FTOL"):
                    self.starts[opened.pop()] = "copy" if self.helper(self.ops[n]) == "SCOPY" else "call"
                elif name == "JOINED_VALUE" and opened:
                    self.starts[opened.pop()] = "choice"
        for n in opened:
            self.starts[n] = "nothing"

    def say(self, text):
        """a statement; while other values wait it is the left side of a comma"""
        if self.waiting and not (isinstance(self.waiting[-1], dict) and self.waiting[-1]["what"] == "choice"):
            self.pending.append(text)
        else:
            self.items.append(("do", text))

    def declared(self, said):
        """the statement can go into the declaration of its variable, with all those before it in the scope"""
        if not said.sets or self.waiting:
            return False
        i = len(self.items)
        while i and self.items[i - 1][0] != "open":
            i -= 1
        scope = self.items[i - 1][1] if i else 1
        if any(item[0] != "do" or not getattr(item[1], "sets", None) for item in self.items[i:]):
            return False
        every = [*(item[1] for item in self.items[i:]), said]
        order = [one.sets[0] for one in every]
        if order != sorted(set(order)) or any(self.vars[v]["symbol_kind"] != 5 or self.vars[v]["scope"] != scope for v in order):
            return False
        for one in every:
            one.initial = True
            self.initial[one.sets[0]] = one.sets[1]
        return True

    def push(self, n, e):
        e.before, self.pending = self.pending + e.before, []
        e.start = n
        e.low = e.low or n
        self.values[n] = e
        self.waiting.append(n)

    def put(self, base, far=False):
        """an address, with near or far where its @ are"""
        return base.replace("@", "far " if far else self.near)

    def next(self, n, name):
        return n < self.last and self.ops[n + 1]["name"] == name

    def segment(self, n):
        """the address made by op n is far: the segment register comes after it"""
        if self.next(n, "REG_W") and self.ops[n + 1]["word1"] in (DS, SS) and not self.next(n + 1, "ADDR_OFF"):
            return n + 1
        return None

    def pushed_segment(self):
        """a segment register is on the stack, and its low word is not there yet"""
        after = self.ops[self.high + 1] if self.high and self.high < self.last else None
        return after and self.ops[self.high]["name"] == "REG_W" and after["name"] == "PUSH_W" and after["left"] == self.high

    def helper(self, op):
        """the name of what multiplies, divides and shifts a long, N_name@ or F_name@, or None"""
        name = self.name(op["var"]) if "var" in op else ""
        return name[2:-1].upper() if name[-1:] == "@" else None

    def join(self, e, high):
        """e is the low word of what has the op high as its other word, or it is not known here"""
        if e.high == high:
            return
        other = self.values.get(high)
        if e.high or other is None or (e.value if other.value is None else e.value is None and other.value):
            raise Unread(f"op {high} is not the high word of {e.text}")
        carried, self.carried = getattr(self, "carried", []), []
        self.take(high)
        self.carried = carried
        upper = e.op == "upper"
        if other.value is None and e.value is None:
            raise Unread(f"op {high} is not the high word of {e.text}")
        if other.value is None:                 # << 16 (generate_long_shift, cgoper.c)
            e.text, e.need, e.own = f"({other.halved or '((long)' + cast(other, 'u') + ')'} << 16)", max(2, other.need), 2
        elif upper:                             # >> 16
            e.text, e.need, e.own = f"({cast(e.e, 'm')} >> 16)", max(2, e.need), 2
        elif e.value is None:                   # a word with no sign made a long (CONVERT_VALUE, cgexpr.c)
            e.text, e.need, e.own = f"((long){cast(e, 'u')})", max(2, e.need), 2
        else:
            value = other.value << 16 | e.value
            value = value - (1 << 32) if value >> 31 else value
            e.text = f"{value}L" if value >= 0 else f"({value}L)" if value > -1 << 31 else "(-2147483647L - 1)"
            e.number = value
        e.high, e.kind, e.value, e.bare, e.op = high, "m" if upper else "l", None, e.text, "long"
        e.place = e.base = e.scaled = e.loose = e.gathers = e.inner = e.alike = None
        e.other = []

    def pointer(self, e):
        """a pair where an address is wanted"""
        if e.kind in "lm" and e.high:
            e.text = e.bare = f"({cast(e, 'p')})"
            e.kind, e.base = "p", None
        return e

    def long(self, e):
        if e.kind == "p":
            e.text = e.bare = cast(e, "l") if e.place else f"({cast(e, 'l')})"
            e.kind = "l"
        return e

    def take(self, *numbers):
        """the values that these ops made, no longer waiting.  What was said before one goes with it, or
        with the whole when it is the first"""
        out = []
        for n in numbers:
            if n not in self.waiting:
                raise Unread(f"op {n} does not wait")
            out.append((self.waiting.index(n), self.values[n]))
            self.waiting[self.waiting.index(n)] = None
        self.waiting = [n for n in self.waiting if n is not None]
        self.carried, self.low, self.copying = [], min(e.low for _, e in out), any(e.copied for _, e in out)
        first = min(out, key=lambda pair: pair[0])[1]
        for _, e in out:
            if e.before:
                if e is first:
                    self.carried, e.led = e.before, True
                else:
                    if e.after:
                        e.direct = "(" + ", ".join([*e.before[:-1], e.after[0]]) + ")"
                    e.text, e.bare = ("(" + ", ".join([*e.before, text]) + ")" for text in (e.text, e.bare))
                    e.lvalue = self.place_after(e, ", ".join(e.before))
                    e.value = e.place = e.base = e.scaled = None
                e.before = []
        return [e for _, e in out]

    def make(self, n, text, kind, op="", carried=None, low=0, **more):
        """the op n gives this value, or it is a statement"""
        e = E(text, kind, n, op, **more)
        e.before = self.carried if carried is None else carried
        e.low = self.low if carried is None else low
        e.copied = e.copied or carried is None and self.copying
        self.carried = []
        if e.high and op != "=" and self.ops[e.high]["flags"] & USED and not self.ops[n]["flags"] & USED:
            whole, n = self.long(e), e.high     # only the high word: a long >> 16
            e = E(f"((int)({cast(whole, 'm')} >> 16))", "i", n, "upper", need=e.need, own=e.own, e=whole)
            e.before, e.low, e.copied, whole.before = whole.before, whole.low, whole.copied, []
            self.push(n, e)
        elif self.ops[n]["flags"] & USED:
            if e.high and op != "=" and not self.ops[e.high]["flags"] & USED:       # only the low word: an int of it
                e.text, e.bare, e.halved = f"((int){e.text})", f"((int){e.text})", e.text
                e.kind, e.high, e.base = "i", None, None
            self.push(n, e)
        elif n == self.last and self.block["jump"] > 1:         # its flags are tested (cgexpr.c:584)
            self.test = led(Test([e, None], jump=self.block["jump"]), self.flush(e))
        else:
            for before in e.before:
                self.say(before)
            simple = op in ("", "wide", "word") and e.value is None             # `x;` makes no code
            if simple and n == self.last and self.block["jump"] == 1 and self.after_this(self.block["target"]):
                text, self.gone = f"switch ({text}) {{}}", True                 # one without cases goes to its end (switch.c)
            elif self.optimized and simple:     # of a switch where all goes to one
                text = f"switch ({text}) {{ case 1: default:; }}"  # place the selector is left (jumpopt.c:273)
            said = Said(text[1:-1] if text[0] + text[-1] == "()" and op == "=" else text)
            said.asks = e
            if op == "=":
                said.sets, self.target = self.target, None
            # x = y++ alone is x = y and y up (HOIST_SIDE_EFFECTS, constfld.c:91).  This one gave a value to a variable
            # where it is declared.  In a ?: that is known, y++ stays: it is looked for before the ?: is folded (:43)
            if e.copied and not self.declared(said):
                sure = Said(f"1 ? (void){text} : (void)0")
                sure.asks, sure.sets = said.asks, said.sets
                said = sure
            self.say(said)

    def after_this(self, target):
        """this block comes right after the one in hand"""
        n = self.number + 1
        while n < target and self.blocks[n]["kind"] in (2, 3):
            n += 1
        return n == target

    def flush(self, e):
        before, e.before = self.pending + e.before, []
        self.pending = []
        return before

    def one(self, n, name):
        op = self.ops[n]
        left, right = op.get("left", 0), op.get("right", 0)
        size, base = name[-1], name[:-2]
        after = self.real_op(n, op, name, left, right)
        if after:
            return after
        if name in ("VAR_HIGH_W", "IND_W_NEXT", "ADDR_SEG"):
            self.high = n if op["flags"] & USED else None
        elif name == "REG_W" and op["word1"] in (DS, SS):
            if not (self.waiting and self.waiting[-1] == n - 1 and self.values[n - 1].high == n):
                self.high = n
        elif name[:4] == "VAR_" and size == "W" and (self.vars[op["var"]]["type_kind"] in PAIRS and (self.high or op["var"] not in self.parts)
                                                     or self.high and self.ops[self.high]["name"] != "REG_W"):
            self.far(n, op)
        elif name[:4] == "VAR_":
            text, kind = self.variable(op, size)
            after = None
            if size == "W" and self.block["first"] <= self.set[0] < n and self.key(n) == self.set[1] \
                    and not any(op["flags"] & IN_PLACE for op in self.ops[self.set[0] + 1:n]):
                after = self.set[2:]
            self.make(n, text, kind, "word" if size == "W" else "", carried=[], after=after,
                      halved=text.replace("*(int ", "*(long ", 1) if size == "W" and self.whole(op["var"]) else None)
        elif name == "ADDR_OFF":
            v, text = op["var"], self.name(op["var"])
            text = f"(char @*)&{text}" if not self.whole(v) and self.vars[v]["type_kind"] != FUNCTION else \
                f"(char @*){text}" if self.large else text
            text = f"({text} + {op['offset']})" if op["offset"] else text
            high = None                         # one that was pushed already is of all the argument (cgcall.c:127)
            if not self.pushed_segment() or self.next(n, "PUSH_W"):
                high, self.high = self.high or self.segment(n), None
            far = text if "@" in text else f"(char @*){text}"
            self.make(n, f"((int){self.put(text)})" if not high else f"({self.put(far, True)})", "p" if high else "i", "&", carried=[],
                      base=text, need=int(not self.outside(v)), own=2 if high else 1, high=high)
        elif name[:6] == "CONST_":
            if name == "CONST_W" and n < self.last and self.ops[n + 1]["name"] == "TO_AX_DX" \
                    and self.ops[n + 1]["right"] == n and not self.ops[n + 1]["left"]:          # the high word of an unsigned (cgoper.c:200)
                return self.divide(n + 2)
            self.make(n, constant(op["low"], "W" if op["high"] else size), "i", value=op["low"], carried=[])
        elif name == "LOST_REGS":
            if self.starts[n] == "nothing":
                raise Unread("a ?: that gives no value")
            self.waiting.append({"what": self.starts[n], "from": len(self.items), "low": n, "before": self.pending,
                                 "pushed": [], "needs": [5], "kinds": [], "values": []})
            self.pending = []
        elif name == "PUSH_W" and self.next(n, name) and next((mark["what"] for mark in reversed(self.waiting) if isinstance(mark, dict)), "") == "copy" \
                and isinstance(self.waiting[-1], int) and isinstance(self.waiting[-2], dict):
            place = self.struct(self.ops[n + 1]["left"], left)
            self.waiting[-1]["pushed"].append(place)
            return n + 2
        elif base == "PUSH" and left not in self.waiting and \
                (left == self.high or isinstance(self.waiting[-1], int) and self.values[self.waiting[-1]].high == left):
            pass                                # the high word goes first (cgcall.c:127)
        elif name == "PUSH_W" and self.next(n, name) and self.ops[n + 1]["left"] in self.waiting:
            self.join(self.values[self.ops[n + 1]["left"]], left)       # both words are made before the first push
        elif base == "PUSH":
            e, = self.take(left)
            mark = self.waiting[-1] if self.waiting else None
            if not isinstance(mark, dict):
                raise Unread(f"op {n} pushes outside a call")
            mark["kinds"].insert(0, TYPES["b" if e.wants == "b" else "c"] if size == "B" else TYPES[e.kind] if e.high else "int")
            mark["needs"].append(e.need)
            mark["values"].append(e)
            text = e.text if size == "W" else e.bare
            if size == "W" and self.pushed_segment():
                if not e.base or e.high:
                    raise Unread(f"op {n} pushes a segment and something else")
                # an address that an array gives: TCC knows its segment before it works out where it is
                text, self.high = f"*(char (far *)[1]){self.put(e.base, True)}", None
                mark["kinds"][0] = TYPES["p"]
            mark["pushed"].insert(0, "(" + ", ".join([*self.carried, text]) + ")" if self.carried else text)
        elif name in ("CALL_NEAR", "CALL_FAR") and self.helper(op):
            return self.helped(n, self.helper(op))
        elif name in ("CALL_NEAR", "CALL_FAR"):
            mark = self.waiting.pop() if self.waiting else None
            if not isinstance(mark, dict):
                raise Unread(f"op {n} calls without LOST_REGS")
            words = len(mark["pushed"])
            self.passed.setdefault(op["var"], []).append(mark["kinds"])
            high = n + 1 if self.next(n, "FROM_DX") else None
            real = self.next(n, "FPU_RESULT")
            if high:
                self.returns[op["var"]] = "l"
            if self.name(op["var"]) == "f":     # its own prototype: a pair is passed as what the parameter is
                own = [KINDS.get(var["type_kind"]) for var in self.vars[1:] if var["symbol_kind"] == 6]
                for k, (kind, e) in enumerate(zip(own, reversed(mark["values"]))):
                    if kind in PAIRED and e.kind in PAIRED and e.kind != kind and mark["pushed"][k] == e.text:
                        mark["pushed"][k] = cast(e, kind)
            text = f"{self.name(op['var'])}({', '.join(mark['pushed'])})"
            if not high and not real and op["var"] in self.returns and op["flags"] & USED:
                text = f"((int){text})"
            self.make(n + real, text, "d" if real else "l" if high else "i", "call", mark["before"], mark["low"],
                      need=max(mark["needs"]), own=5, high=high)
            n = high or n + real
            if words and self.next(n, "ADD_SP"):
                return n + 2
        elif name == "CALL_REGS":               # a call by a pointer (cgcall.c:210)
            pass
        elif name in ("CALL_IND_NEAR", "CALL_IND_FAR"):
            e, = self.take(left)
            if name == "CALL_IND_FAR":
                self.join(e, right)
                self.pointer(e)
            mark = self.waiting.pop() if self.waiting else None
            if not isinstance(mark, dict):
                raise Unread(f"op {n} calls without LOST_REGS")
            high = n + 1 if self.next(n, "FROM_DX") else None
            real = self.next(n, "FPU_RESULT")
            far = "far " if name[-3:] == "FAR" else ""
            pair = "p" if self.large else "l"
            self.make(n + real, f"(({TYPES[pair] if high else 'double' if real else 'int'} ({far}*)({', '.join(mark['kinds']) if {TYPES['b'], TYPES['c'], TYPES['f']} & {*mark['kinds']} else ''})){e.text})"
                      f"({', '.join(mark['pushed'])})", pair if high else "d" if real else "i", "call", mark["before"] + self.carried, mark["low"],
                      need=needs(5, e, E("", "", 0, need=max(mark["needs"]))), own=5, high=high)
            n = high or n + real
            if mark["pushed"] and self.next(n, "ADD_SP"):
                return n + 2
        elif name == "ARM_VALUE":
            high = self.values[left].high if left in self.values else None
            if left in self.values and not high and self.next(n, "ARM_VALUE") and self.ops[n + 1]["left"] in self.waiting:
                high = self.ops[n + 1]["left"]
                self.join(self.values[left], high)
            self.arm(n, left, right)
            if high:
                return n + 2                    # the arm of the high word
        elif name == "JOINED_VALUE":
            mark = self.waiting.pop()
            test, (one, first), (two, second) = mark["test"], mark["arms"][0], mark["arms"][1]
            kind = "x" if "x" in (first.kind, second.kind) else "d" if first.kind in REAL else "u" if "u" in (first.kind, second.kind) else \
                first.kind if first.kind == second.kind and first.kind in "cb" else "i"
            if first.op == second.op == "wide":         # of two chars the whole would be a char, made an int after it
                one = "(int)" + one
            text = f"({test} ? {one} : {two})"
            truth = [self.ops[self.ops[op[side]]["left"]] for side in ("left", "right")]
            # a comparison as a value is ?1:0 of ints, whoever uses it (cgexpr.c:500)
            whole = [(arm["name"], arm.get("low")) for arm in truth] == [("CONST_W", 1), ("CONST_W", 0)]
            choice, bare = E("", "", 0, need=needs(1, first, second), own=1), f"({test} ? {' : '.join(mark['bare'])})"
            asks = mark["asks"]
            if whole:                           # c ? 1 : 0 needs what a ?: does, and c what a comparison
                more = {"other": [(text, needs(0, asks, choice), "i", 0)], "flip": mark["truth"][1]}
                text = mark["truth"][0]
            else:
                more = {"bare": bare}
            near = first.base and second.base and not first.high and not second.high
            if near:
                bare = f"({test} ? {first.base} : {second.base})"
            high = self.segment(n) if near else None
            if high:                            # two arrays: the whole is near, and is made far; (char near *) would lose the SS of a local one
                self.make(n, f"((char far *){self.put(bare, self.ops[high]['word1'] == SS)})", "p", "?", mark["before"],
                          mark["low"], high=high, need=needs(0, asks, choice), own=0)
                return n + 2
            high = n + 1 if first.high else None
            if near:                            # an arm of another one
                more["base"] = bare
            if high:
                kind, more = "p" if "p" in (first.kind, second.kind) else "m" if "m" in (first.kind, second.kind) else "l", {}
                if first.kind != second.kind and kind == "p":
                    text = f"({test} ? {cast(first, kind)} : {cast(second, kind)})"
            self.make(n, text, kind, "?", mark["before"], mark["low"], **more, high=high,
                      need=asks.need if whole else needs(0, asks, choice), own=1 if whole else 0)
            if high:
                return n + 2
        elif base == "IND":
            e, = self.take(left)
            if right:
                self.join(e, right)
                self.pointer(e)
            elif e.high:
                raise Unread(f"op {n} reads with no segment")
            far, high, self.high = "far " if right else self.near, self.high, None
            kind = "c" if size == "B" else "i" if not high else "p" if self.large else "l"
            place = self.put(e.base, right) if e.base else e.text
            text = f"*({TYPES[kind]} {far}*){place}"    # a word made a char is read as one (exprmake.c:268)
            self.make(n, text, kind, "*", place=place, halved=f"*(long {far}*){place}" if size == "W" else None, bare=f"*(int {far}*){place}" if e.step == 2 else text,
                      need=max(1 + bool(high), e.need), own=1 + bool(high), far=far, high=high,
                      other=[] if high else [(f"*({TYPES[kind]} {far}*){other}", max(1, need), kind, 1) for other, need, _, _ in e.other if e.near])
        elif name in ("CBW", "MOV_W_B"):
            if name == "CBW" and n < self.last and self.ops[n + 1]["name"] == "NEG_W" and self.ops[n + 1]["left"] == left:
                return self.no(n + 1, left)
            e, = self.take(left)
            if e.value is not None:
                kind = "c" if name == "CBW" else "b"
                e.text = f"({TYPES[kind]}){constant(e.value, 'B', kind)}"
                self.firm(e)
                self.make(n, e.text, "i", "wide", need=max(1, e.need), own=1)
                return n + 1
            self.make(n, cast(e, "c" if name == "CBW" else "b"), "i", "wide", need=max(1, e.need), own=1)
        elif name in ("ADD_LOW_W", "SUB_LOW_W") or name in ("AND_W", "OR_W", "XOR_W", "NOT_W") and self.next(n, name) \
                and n not in (self.ops[n + 1]["left"], self.ops[n + 1].get("right")):       # the high words (cgoper.c:104)
            return self.long_op(n, base if base[-4:] != "_LOW" else base[:3], left, right)
        elif name == "NEG_W" and left not in self.waiting:      # the high word, the low one, and the borrow (cgoper.c:348)
            low = self.ops[n + 1]["left"]
            e, = self.take(low)
            self.long(e)
            self.make(n + 1, f"(-{e.text})", e.kind, "long", need=max(2, e.need), own=2, high=n + 3)
            return n + 4
        elif name == "SHL_W" and self.next(n, "RCL"):
            self.join(self.values[left], self.ops[n + 1]["left"])
            return self.long_shift(n, left, right, "<<", self.values[left].kind, n, n + 1)
        elif name in ("SAR_W", "SHR_W") and self.next(n, "RCR"):
            self.join(self.values[self.ops[n + 1]["left"]], left)
            return self.long_shift(n, self.ops[n + 1]["left"], right, ">>", "lm"[name[2] == "R" and name[1] == "H"], n + 1, n)
        elif name == "CWD" and self.next(n, "FROM_DX"):
            e, = self.take(left)
            if e.value is not None:
                self.firm(e)
            text = f"({cast(e.e, 'l')} >> 16)" if e.op == "upper" else f"((long){'(int)' if e.op == 'wide' else ''}{cast(e, 'i')})"
            if self.ops[n + 1]["flags"] & USED:
                self.make(n, text, "l", "long", need=max(2, e.need), own=2, high=n + 1)
            else:                               # the low word alone is what goes up in << 16
                start = f"*({TYPES['i']} {e.far or self.near}*)"
                place = e.text[len(start):] if e.op == "word" and e.text.startswith(start) else e.place      # of a global, or through a pointer
                whole = place and e.kind == "i" and f"*(long {e.far or self.near}*)((char {e.far or self.near}*){place} - 2) >> 16"
                self.make(n, f"((int)({whole}))" if whole else f"((int){text})", "i", "", need=max(2, e.need), own=2, halved=text, upper=self.upper(e, "l"))
            return n + 2
        elif name == "NEG_W" and n + 1 <= self.last and self.ops[n + 1]["name"] == "SBB_W":
            return self.no(n, left)
        elif base in ("NEG", "NOT"):
            e, = self.take(left)
            if e.value is not None:
                self.firm(e)
            text = f"({'-' if base == 'NEG' else '~'}{e.text})"
            self.make(n, text if size == "W" else f"((char){text})", e.kind if size == "W" else "c", base, bare=text,
                      need=max(1, e.need), own=1)
        elif name in ("TO_BX_CX", "TO_CL") or name == "TO_AX_DX" and n < self.last:
            self.given[name] = left, right
        elif name == "TO_AX_DX":
            if right:
                self.join(self.values[left], right)
                e = self.values[left]
                if self.returns.setdefault(0, e.kind) != e.kind:
                    e.text = e.bare = cast(e, self.returns[0])
            e, = self.take(left)
            for before in self.carried:
                self.items.append(("do", before))
            self.items.append(("do", f"return {'(unsigned char)' if e.wants == 'b' else ''}{e.bare}"))
            made = self.ops[left]["name"]       # a byte is returned only by a char function
            self.byte = self.byte or made[-2:] == "_B" and made != "MOV_W_B"
            self.gone = True
        elif name == "CMP_W" and n == self.last and self.low_words(n):
            low = self.low_words(n)
            self.join(self.values[low["left"]], left)
            self.join(self.values[low["right"]], right)
            self.half, self.halves = n, []
        elif name == "OR_W" and right not in self.waiting and self.values[left].high == right and not op["flags"] & USED:
            e, = self.take(left)                # if (p) (cgexpr.c:585)
            self.test = led(Test([e, None], jump=self.block["jump"]), self.carried)
        elif base in ("CMP", "TEST"):
            a, b = self.take(left, right)
            if self.half:                       # > and >= are of the first jump, and < and <=
                jump, first, self.half = self.block["jump"], self.halves[0], 0
                if jump not in (10, 11):
                    jump = {5: {3: 3, 5: 5}, 9: {3: 7, 5: 9}, 4: {2: 2, 4: 4}, 8: {2: 6, 4: 8}}[jump][first]
                self.test = led(Test([a, b], jump=jump), self.carried)
                return n + 1
            if base == "TEST":
                one, other, jump = a.text, b.text, self.block["jump"]
                if size == "W" and jump in (4, 5, 8, 9) and "u" not in (a.kind, b.kind):    # of (unsigned)(x & y) the flags
                    one, other = (cast(a, "u"), other) if b.value is None else (one, cast(b, "u"))      # are not used
                elif size == "W" and jump in (2, 3, 6, 7):
                    one, other = (cast(e, "i") if e.kind == "u" else e.text for e in (a, b))
                both = [E(f"({one} & {other})", "u" if size == "W" and jump in (4, 5, 8, 9) else "i", n), None]
                if size == "W" and "wide" in (a.op, b.op):
                    both[0].op = "test"
                if size == "B":
                    both[0].text = "(char)" + both[0].text
            else:
                if a.need < b.need and not b.value and b.op != "&" or a.value is not None and b.op != "&":
                    # it would be turned round (EMIT_COMPARE, cgexpr.c:653)
                    said = self.comma(a, a.op in ("", "word") and min(a.low, b.low))
                    if said:
                        self.bind(a, said, needs(0, said[1], a))
                    elif a.value is not None:
                        self.firm(a)
                if size == "W" and b.value == 0 and self.block["jump"] in (10, 11) and a.kind + a.op == "i=" and self.stepped(left):
                    a.text = cast(a, "u")       # of an int its flags would be used (RESULT_SETS_FLAGS, cgexpr.c:117)
                both = [a, b] if size == "W" else [E("", "", 0, "byte", e=a), E("", "", 0, "byte", e=b)]
            self.test = led(Test(both, jump=self.block["jump"]), self.carried)
        elif name == "CWD":
            return self.divide(n + 1)
        elif base == "COPY":
            return self.copy(n, size, left)
        elif name == "IMUL_W":
            a, b = self.take(left, right)
            if b.op == "IMUL":
                a, b = turned(a), as_int(b)
            while self.settle(n, 2, a, b):
                pass
            self.make(n, f"({a.text} * {b.text})", "u" if "u" in (a.kind, b.kind) else "i", "IMUL", need=needs(2, a, b), own=2,
                      alike=f"({cast(a, 'u')} * {b.text})" if "u" not in (a.kind, b.kind) else None)
        elif base == "MOV" and op["flags"] & IN_PLACE:
            high = self.values[left].high if left in self.values else None
            if high:                            # two words: the low one goes first (cgoper.c:408)
                if not self.next(n, "MOV_W") or self.ops[n + 1]["left"] != high:
                    raise Unread(f"op {n} sets half a pair")
                self.join(self.values[right], self.ops[n + 1]["right"])
                self.assign(n, left, right, "=")
                return n + 2
            self.assign(n, left, right, "=")
        elif base in SIGN and op["flags"] & IN_PLACE:
            self.assign(n, left, right, SIGN[base] + "=", base)
            if self.reads_it(n, left):
                return n + 3
        elif base in SIGN:
            a, b = self.take(left, right)
            self.binary(n, base, size, a, b)
        else:
            raise Unread(f"{name} is not known here")
        return n + 1

    def real_op(self, n, op, name, left, right):
        """an op of the 8087: the one after it, or None when it is no such op"""
        base, _, size = name.rpartition("_")
        kind = {"FLT": "f", "DBL": "d", "LDBL": "x"}.get(size)
        if self.of_8087(n):
            if kind and self.vars[op["var"]]["name"] == "s@":
                value, text = self.literals[op["offset"]], None
                if not is_literal(value):
                    text, _ = self.named.setdefault(op["offset"], (f"k{len(self.named) + 1}", f"static {TYPES[kind]} k{len(self.named) + 1} = {real_text(value)};"))
                self.make(n, text or real_text(value), kind if text else "d" if kind == "f" else kind, "real", carried=[])
            return n + 1                        # the temporary: what goes there is in self.loaded
        if name == "MOV_W" and op["flags"] & IN_PLACE and self.of_8087(left):
            return self.load(n, self.ops[left]["offset"], right)
        if name in ("FILD_W", "FILD_DW", "FILD_QW"):
            e, carried, low, unsigned = self.loaded
            kind = "m" if name == "FILD_QW" else "l" if name == "FILD_DW" and not unsigned else "u" if unsigned else "i"
            text = cast(e, kind) if e.kind != kind and not (kind == "i" and e.kind in "cb") else e.text
            self.make(n, f"(double){text}", "d", "real", carried, low, need=e.need, own=1, plain=text)
        elif name in ("FWAIT", "ARG_SLOT") or name == "ADD_SP" and self.next(n, "ARG_SLOT"):
            pass
        elif name in ("FLDZ", "FLD1"):
            self.make(n, "0.0" if name == "FLDZ" else "1.0", "d", "real", carried=[])
        elif name == "FCHS":
            e, = self.take(left)
            self.make(n, f"(-{e.text})", "x" if e.kind == "x" else "d", "real", need=e.need, own=1)
        elif name == "FPU_ARG":
            e, = self.take(left)
            if not (n < self.last and self.ops[n + 1]["name"] in ("CALL_NEAR", "CALL_FAR") and self.helper(self.ops[n + 1]) == "FTOL"):
                self.returns[0] = "x" if e.kind == "x" else "d"
                for before in self.carried:
                    self.items.append(("do", before))
                self.items.append(("do", f"return {e.plain or e.text}"))
                self.gone = True
                return n + 1
            high = n + 3 if self.next(n + 2, "FROM_DX") else None
            self.make(n + 2, f"({TYPES['l' if high else 'i']}){e.text}", "l" if high else "i", "ftol", need=5, own=5, high=high)
            return (high or n + 2) + 1
        elif kind and base in ("FADD", "FSUB", "FSUBR", "FMUL", "FDIV", "FDIVR"):
            sign = {"FADD": "+", "FSUB": "-", "FSUBR": "-", "FMUL": "*", "FDIV": "/", "FDIVR": "/"}[base]
            a, b = self.take(left, right)
            if op["flags"] & IN_PLACE:          # of two types it is x = x op y (EXPAND_COMPOUND_ASSIGN, exprmake.c:195)
                by = b.text if b.kind == a.kind else f"({TYPES[a.kind]}){b.plain or b.text}"
                self.make(n, f"({a.lvalue or a.text} {sign}= {by})", a.kind, "=", need=max(a.need, b.need), own=1)
                return n + 1
            if base[-1] == "R" and base != "FDIV":      # the second one was made first (GEN_FPU_BINARY_OP, saveregs.c:201)
                a, b = b, a
            one, two = both(a, b)
            self.make(n, f"({one} {sign} {two})", "x" if "x" in (a.kind, b.kind) else "d", "real", need=max(a.need, b.need), own=1)
            if base[-1] == "R":
                self.turned[n] = a, sign, b
        elif kind and base == "FSTP" and self.ops[left]["name"] == "ARG_SLOT":
            e, = self.take(right)
            mark = self.waiting[-1] if self.waiting else None
            if not isinstance(mark, dict):
                raise Unread(f"op {n} gives an argument outside a call")
            text = e.text if kind == "f" or (e.kind == "x") == (kind == "x") else f"({TYPES[kind]}){e.text}"
            mark["kinds"].insert(0, TYPES[kind])
            mark["needs"].append(e.need)
            mark["values"].append(e)
            mark["pushed"].insert(0, "(" + ", ".join([*self.carried, text]) + ")" if self.carried else text)
        elif kind and base == "FSTP":
            a, b = self.take(left, right)
            x, sign, y = self.turned.get(right) or (None, "", None)
            if x and x.text == a.text and a.place:       # y was made first: it is *p -= y (EXPAND_COMPOUND_ASSIGN, exprmake.c:195)
                self.make(n, f"({a.lvalue or a.text} {sign}= {y.plain or y.text})", a.kind, "=", need=max(a.need, b.need), own=1)
                return n + 1
            self.make(n, f"({a.lvalue or a.text} = {b.plain or b.text})", a.kind, "=", need=max(a.need, b.need), own=1)
        elif kind and base == "FLD":            # x++ (GEN_FLOAT_POSTINC_DEC, saveregs.c:110)
            e, = self.take(left)
            up = next(m for m in range(n + 1, self.last + 1) if self.ops[m]["name"] in ("FADD_LDBL", "FSUB_LDBL"))
            end = next(m for m in range(up + 1, self.last + 1) if self.ops[m]["name"] == "FSTP_" + size and self.ops[m]["right"] == up)
            self.make(n, f"(({e.text}){'++' if self.ops[up]['name'] == 'FADD_LDBL' else '--'})", e.kind, "++", need=e.need, own=1)
            return end + 1
        elif kind and base == "FCOMP":
            a, b = self.take(left, right)
            while self.ops[n]["name"] != "SAHF":
                n += 1
            if n != self.last or self.block["jump"] < 2:
                raise Unread(f"op {n}: a comparison of floating values that nobody reads")
            self.test = led(Test([a, b], jump=self.block["jump"]), self.carried)
        elif kind and base == "VAR":
            text, kind = self.variable(op, size)
            self.make(n, text, kind, "real", carried=[])
        elif kind and base == "IND":
            e, = self.take(left)
            if right:
                self.join(e, right)
                self.pointer(e)
            elif e.high:
                raise Unread(f"op {n} reads with no segment")
            far = "far " if right else self.near
            place = self.put(e.base, right) if e.base else e.text
            self.make(n, f"*({TYPES[kind]} {far}*){place}", kind, "real", place=place, need=max(1, e.need), own=1, far=far)
        else:
            return None
        return n + 1

    def load(self, n, offset, right):
        """a word goes to the temporary that FILD reads (the conversions at cgoper.c:391)"""
        if offset:
            if right in self.waiting:           # a 0 above an unsigned
                self.take(right)
                if offset == 2:
                    self.loaded = (*self.loaded[:3], True)
            return n + 1
        above = next((op for op in self.ops[n + 1:n + 4] if op["name"] == "MOV_W" and self.of_8087(op["left"]) and self.ops[op["left"]]["offset"] == 2), None)
        if above and above["right"] < n:
            self.join(self.values[right], above["right"])
        e, = self.take(right)
        self.loaded = e, self.carried, self.low, False
        self.carried = []
        return n + 1

    def variable(self, op, size):
        v, name = op["var"], self.name(op["var"])
        kind = self.kind(v)
        step = self.step.get((v, op["offset"]))
        real = {"FLT": "f", "DBL": "d", "LDBL": "x"}.get(size)
        if real and (kind != real or op["offset"] or self.whole(v)):    # a part of a struct or an array
            place = name if self.whole(v) else f"(char {self.near}*)&{name}"
            return f"*({TYPES[real]} {self.near}*)" + (f"({place} + {op['offset']})" if op["offset"] else place), real
        if real:
            return name, kind
        if self.whole(v):
            kind = "c" if size == "B" else "i"
            if size == "B" and self.vars[v]["type_kind"] == UCHAR:
                kind = "b"
            text = f"*({TYPES[kind]} {self.near}*)" + (f"({name} + {op['offset']})" if op["offset"] else name)
            return text, kind
        if self.vars[v]["type_kind"] in PAIRS and v in self.parts and not self.outside(v):
            kind, unit = ("c", 1) if size == "B" else ("i", 2)
            if op["offset"] % unit:
                raise Unread("a part of a local variable")
            return f"*(({TYPES[kind]} @*)&{name}" .replace("@", self.near) + (f" + {op['offset'] // unit})" if op["offset"] else ")"), kind
        if op["offset"]:
            raise Unread("a part of a local variable")
        if step or kind == "p":
            return f"((int){name})" if kind == "p" else f"(int){name}", "i"
        return name, kind

    def far(self, n, op):
        """a far pointer that is a variable, or a part of one"""
        v, name = op["var"], self.name(op["var"])
        high, self.high = self.high, None
        step = self.step.get((v, op["offset"]))
        kind = KINDS[self.vars[v]["type_kind"]] if self.vars[v]["type_kind"] in PAIRS else "p" if self.large else "l"
        if self.vars[v]["type_kind"] not in PAIRS or self.whole(v):
            if not self.whole(v):
                raise Unread("two words of a local variable")
            place = f"({name} + {op['offset']})" if op["offset"] else name
            text = f"*({TYPES[kind]} {self.near}*){place}"
            self.make(n, text, kind, "far", carried=[], base=text if kind == "p" else None, high=high, place=place, far=self.near)
        elif op["offset"]:
            raise Unread("a part of a local variable")
        elif kind != "p" and (high or op["flags"] & 1):
            self.make(n, name, kind, "far", carried=[], high=high)
        elif not high and not op["flags"] & 1:  # the low word alone: (int)p, or p < q (cgexpr.c:647)
            self.make(n, f"((int){name})", "i", "", carried=[], halved=name)
        else:
            self.make(n, f"({TYPES['p']}){name}" if step else name, "p", "far", carried=[], base=f"(char @*){name}" if step else name, high=high)

    def low_words(self, n):
        """the op that compares the low words, in a block after the one of the high words (cgexpr.c:647): it makes nothing"""
        block = next((block for block in self.blocks[self.number + 1:] if block["count"]), None)
        low = block and self.ops[block["first"]]
        return low if low and low["name"] == "CMP_W" and max(low["left"], low["right"]) < n else None

    def of_high(self, high):
        """the value that waits and has this high word"""
        return next((n for n in self.waiting if isinstance(n, int) and self.values[n].high == high), None)

    def long_op(self, n, base, left, right):
        """an op of longs: the low words, and the high ones with the carry (cgoper.c:104-125)"""
        op, above = self.ops[n], self.ops[n + 1]
        if base == "NOT":
            e, = self.take(left)
            self.long(e)
            self.make(n, f"(~{e.text})", e.kind, "long", need=max(2, e.need), own=2, high=n + 1)
            return n + 2
        assignment = bool(op["flags"] & IN_PLACE)
        # p - q: both 0 of the upper words are made after the two operands (cgoper.c:383); of an unsigned, as soon as it is a long
        apart = self.large and base == "SUB" and not assignment and (above["left"] > right or not above["flags"] & USED) and all(self.ops[above[side]]["name"] == "CONST_W" for side in ("left", "right")) \
            and [self.pointed(self.values[low]) for low in (left, right)]
        self.join(self.values[left], above["left"])
        self.join(self.values[right], above["right"])
        a, b = (self.long(e) for e in self.take(left, right))
        if apart and all(apart):                # the low words alone, as if they had no sign
            self.make(n, f"({apart[0]} - {apart[1]})", "l", "long", need=needs(2, a, b), own=2, high=n + 1)
            return n + 2
        while self.settle(n, 2, a, b, assignment):
            pass
        kind = "m" if "m" in (a.kind, b.kind) else "l"
        sign = SIGN[base]
        if base == "SUB" and not assignment and b.number is not None:       # x - 5L is x + -5L (constfld.c)
            b.text, kind = f"{b.number & 0xFFFFFFFF}UL", "m"
        if assignment:
            self.target = None
            if b.kind != a.kind:                # of two types it is x = x op y (EXPAND_COMPOUND_ASSIGN, exprmake.c:195)
                b.text = cast(b, a.kind)
            self.make(n, f"({a.text} {sign}= {b.text})", a.kind, "=", need=needs(2, a, b), own=2, high=a.high,
                      copied=a.copied or b.copied)
        else:
            self.make(n, f"({a.text} {sign} {b.text})", kind, "long", need=needs(2, a, b), own=2, high=n + 1)
        return n + 2

    def pointed(self, e):
        """a far pointer whose low word this is"""
        if e.value is None and e.halved:
            return f"(char far *){e.halved}"
        if e.value is None and e.place:
            return f"*(char far * {e.far or self.near}*){e.place}"
        if e.value is None and e.base and (e.near or e.op == "&"):
            return f"(char far *){self.put(e.base)}"            # an array
        if e.value is None and e.text.isidentifier():
            return f"*(char far * near *)&{e.text}"
        return f"(char far *)(char near *){e.text}" if e.value is None and not e.high else None       # p + 3 - q: of any pointer the low word is read

    def long_shift(self, n, low, count, sign, kind, made, high):
        """by 1, a shift and a rotation (generate_long_shift, cgoper.c)"""
        a, b = self.take(low, count)
        self.long(a)
        self.make(made, f"({cast(a, kind if kind != 'p' else 'l')} {sign} {b.bare})", "l" if kind == "p" else kind, "long",
                  need=needs(5, a, b), own=5, high=high)
        return n + 2

    def struct(self, low, high):
        """the struct that is at this far address, made from a near one or not: what writes it, once its size is known"""
        near = self.ops[high]["name"] in ("REG_W", "ADDR_SEG")
        if not near:
            self.join(self.values[low], high)
        e, = self.take(low)
        place = self.put(e.base, not near) if e.base else e.text if near else self.pointer(e).text
        self.high, before = None, self.carried
        self.carried = []

        def text(size):
            whole = f"*(struct s{size} {self.near if near else 'far '}*){place}"
            return "(" + ", ".join([*before, whole]) + ")" if before else whole
        return text

    def helped(self, n, name):
        """a multiplication, a division or a shift of longs by a helper: its name says which (cgoper.c:182-250)"""
        if name in ("SCOPY", "SPUSH"):
            left, right = self.given.pop("TO_BX_CX")
            size, = self.take(right)
            size = size.value + (size.value & 1 if name == "SPUSH" else 0) - (name == "SPUSH" and size.value == 4)     # 4 would be a long
            self.structs.add(size)
            if name == "SCOPY":
                mark = self.waiting.pop()
                if not isinstance(mark, dict) or len(mark["pushed"]) != 2:
                    raise Unread(f"op {n} copies something else")
                for text in mark["before"]:
                    self.say(text)
                self.say(Said(" = ".join(place(size) for place in mark["pushed"])))
            else:
                place = self.struct(*self.given.pop("TO_AX_DX"))
                mark = self.waiting[-1]
                mark["kinds"].insert(0, f"struct s{size}")
                mark["needs"].append(5)
                mark["values"].append(E(place(size), "i", n))
                mark["pushed"].insert(0, place(size))
            return n + 2                        # and CALLEE_POPPED
        if name not in HELPERS:
            raise Unread(f"{name} is not known here")
        sign, kind = HELPERS[name]
        n += 1
        while self.ops[n]["name"] in ("CALLEE_POPPED", "ADD_SP"):
            n += 1
        high = n + 1 if self.next(n, "FROM_DX") else None
        if name[:2] != "LX":
            mark = self.waiting.pop() if self.waiting else None
            if not isinstance(mark, dict) or len(mark["values"]) != 2:
                raise Unread(f"op {n} divides something else")
            b, a = mark["values"]
            carried, low = mark["before"], mark["low"]
            if mark["pushed"][1] != b.text:     # with what was said before it
                b = E(mark["pushed"][1], b.kind, b.first, need=b.need, own=b.own)
            a, b = self.long(a), self.long(b)
        else:
            left, right = self.given["TO_AX_DX"], self.given.get("TO_BX_CX") or self.given["TO_CL"]
            for low, high_ in (left, right):
                if high_:
                    self.join(self.values[low], high_)
            a, b = (self.long(e) if e.high else e for e in self.take(left[0], right[0]))
            if name == "LXMUL" and a.start > b.start:       # the first one made goes to BX:CX if it is the left one
                a, b = b, a
            carried, low = None, 0
            self.given = {}
            if b.op == "word":
                b = self.after(n, b) or b
        one, two = a.text if a.kind == kind or not kind else cast(a, kind), b.text if name[:2] != "LX" or name == "LXMUL" else b.bare
        if kind == "l" and name[:2] != "LX" and b.kind == "m":
            two = cast(b, "l")
        kind = kind or ("m" if "m" in (a.kind, b.kind) and name == "LXMUL" else a.kind)
        back = name in ("LXLSH", "LXRSH", "LXURSH") and a.start > b.start
        lhs, by = (two, one) if name == "LXMUL" and (b.number is None or b.number & b.number - 1) else (one, two)
        back = back or name == "LXMUL" or name[:2] != "LX" and (
            b.number == 1 or b.number and name[:4] in ("LUDI", "LUMO") and not b.number & b.number - 1)     # x / 1L is x (constfld.c), x /= 1L is not
        self.make(n, f"({one} {sign} {two})", kind if high else "i", "long", carried, low, need=needs(5, a, b), own=5, high=high,
                  divided=(lhs, sign + "=", by) if back else None)
        return (high or n) + 1

    def binary(self, n, base, size, a, b):
        """GENERATE_OPERATOR (cgoper.c:54).  An op of bytes is a conversion to char that went down into the
        tree (RETYPE_EXPR_TREE, exprmake.c:268)"""
        if a.value is not None and b.value is not None:
            self.firm(a)
        if (size == "B" or base[:2] in ("SH", "SA")) and (b.op in ("word", "*") or b.upper):
            b = self.after(n, b) or self.upper(b) or b
        if size == "B" and (a.op in ("word", "*") or a.upper):
            a = self.after(n, a) or self.upper(a) or a
        one, two, scaled, loose = a.text, b.text, None, None
        if size == "B":
            one, two = a.bare, b.bare
        if b.op == base and base in ("ADD", "AND", "OR", "XOR"):
            # a op (b op c) of one type is made (b op c) op a (REASSOCIATE_OPERANDS, constfld.c:663); a conversion
            # between the two ops stops it, of the sum if the other is a far pointer
            a, b = (a, turned(b, size)) if a.high else (turned(a, size), as_int(b))
            one, two = (a.text, b.text) if size == "W" else (a.bare, b.bare)
        group = "ADD" if base == "SUB" else base
        if group in (a.gathers, b.gathers) and None in (a.value, b.value):
            # (a op 1) op b of one type is made (a op b) op 1 (REASSOCIATE_OPERANDS): not if a conversion is between
            inner, plain = a.inner if base in ("ADD", "AND", "OR", "XOR") else None, as_int(b)
            a, b = (as_int(a), turned(b, size)) if a.gathers == group or a.high else (turned(a, size), as_int(b))
            one, two = (a.text, b.text) if size == "W" else (a.bare, b.bare)
            if size == "B" and inner:           # of bytes the conversion is dropped first: the C had a op (1 op b)
                one, two = f"((unsigned){inner[0]})", f"({inner[1]} {SIGN[base]} {plain.bare})"
        if size == "W" and a.op == b.op == "wide" and base in ("AND", "OR", "XOR"):
            one = f"({one} + 0)"                # it would be done in bytes (NARROWEST_EXPR_KIND, exprmake.c:320)
        gathers = group if b.value is not None or base == "SUB" and a.value is not None else None
        if size == "B" and b.value is not None and base in ("ADD", "SUB") and b.value < 256:
            two = f"{b.value or 256}U" if base == "SUB" else str(b.value)      # x + -1 is a DEC, x + 255 is not
        if b.value == 0 and (size == "B" or base[:2] in ("SH", "SA")) and base[:3] != "SUB":
            two = b.bare = "256"                # x + 0 and x << 0 are dropped: it is the low byte of another number
        if base in ("ADD", "SUB") and size == "W":
            # of ints, x - c is made x + -c, and the c of x + c and c - x goes up to the sum it is in
            # (SIMPLIFY_ADD and SIMPLIFY_SUBTRACT, simplify.c:434 and 512).  Where it did not, that sum is unsigned
            if b.value is not None and base == "SUB":
                two = constant(b.value, "W", "u") if b.value else "(0U, 0U)"
                b, gathers = E(two, "u", b.first, start=b.start, low=b.low), None
            elif b.value is not None:
                two = two if b.value else "(0, 0)"      # x * 0 is a 0 that is not joined to the rest (simplify.c)
                loose = f"({one} + {constant(b.value, 'W', 'u')})"
            elif a.value is not None and base == "SUB":
                loose = f"({constant(a.value, 'W', 'u')} - {two})"
        if base in ("SHL", "SHR", "SAR"):
            kind = {"SHR": "u", "SAR": "i"}.get(base, "u" if a.kind == "u" else "i")
            if base != "SHL" and (a.kind == "u") != (kind == "u"):
                one = cast(a, kind)
            two = b.bare                        # a count is a char (exprmake.c:268)
            if base == "SHL" and size == "W" and b.value and b.value < 13:
                scaled = (a.loose or a.text, 1 << b.value)
        elif base in ("ADD", "SUB") and size == "W" and (b.scaled or a.scaled and base == "ADD"):
            if b.scaled:
                by, count = b.scaled[1], f"{SIGN[base]} {b.scaled[0]}"
                address = f"(({pointer(by)}){a.base or a.text} {count})"
            else:
                by = a.scaled[1]
                address = f"({a.scaled[0]} + ({pointer(by)}){b.base or b.text})"
            near = a.near or b.near or "&" in (a.op, b.op)
            text = f"((int){self.put(address)})" if near else f"({one} {SIGN[base]} {two})"
            high = a.high or b.high or near and self.segment(n) or None
            own = 2 if high else 1
            if self.settle(n, own, a, b):
                return self.binary(n, base, size, a, b)
            if high:
                self.make(n, f"((char far *){self.put(address, True)})", "p", "ADD", base=address, step=by, near=near, need=needs(own, a, b), own=own, high=high)
                return
            row = (*a.scaled, b.text) if base == "ADD" and a.scaled and not (b.scaled or b.base or b.high) else None
            kind, need = "u" if "u" in (a.kind, b.kind) else "i", needs(1, a, b)
            more = {}
            if not near and b.scaled:           # t[c][i]: the row has t added to it before i, and a sum of a pointer is 1 where a product is 2
                more["below"] = needs(1, E("", "", 0, need=a.need, own=min(1, a.own)), b)   # (REGISTER_NEED_TABLE, flowblk.c:519)
            self.make(n, text, kind, "ADD", base=address, step=by, near=near, need=need, own=1, row=row, **more)
            return
        elif size == "W" and [self.pointer(a), self.pointer(b)] and (base == "ADD" and (a.base or b.base) or base in ("ADD", "SUB") and (a.high or b.high)):
            text = f"({f'(char @*){a.base}' if a.base else a.text} {SIGN[base]} " \
                   f"{f'(char @*){b.base}' if b.base and not a.base else b.text})"
            near = a.near or b.near or "&" in (a.op, b.op)
            if b.op == "&" and a.row:           # t[i][j] of chars: what is added to the row goes before the table (REASSOCIATE_OPERANDS)
                index, by, more = a.row
                text = f"((char @*)(({pointer(by)}){b.base} + {index}) + {more})"
            high = a.high or b.high or near and self.segment(n) or None
            own, late = 2 if high else 1, None
            if a.late and b.value is not None:
                text = f"({a.late[1]} + ({a.late[0]} {SIGN[base]} {b.text}))"
            elif base == "ADD" and b.high and not (a.high or near):       # p + (i + 1) is made (i + p) + 1
                late = a.text, f"(char @*){b.base}" if b.base else b.text
            if not late and self.settle(n, own, a, b):
                return self.binary(n, base, size, a, b)
            need, more = needs(1, a, b), {}
            if near and a.base and a.below and not high:    # t[c][i], where the row counts as t + c * 12
                least = needs(1, E("", "", 0, need=a.below, own=a.own), b)
                if least < need:
                    more["other"] = [(f"((int){a.text} + (int){b.text})", need, "i", 1)]
                    need = least
            if high:
                self.make(n, self.put(text, True), "p", "ADD", base=text, near=near, need=needs(own, a, b), own=own, high=high, late=late)
                return
            self.make(n, f"((int){self.put(text)})" if near else f"({one} + {two})", "i" if near or "u" not in (a.kind, b.kind) else "u", "ADD",
                      base=text, near=near, need=need, own=1, **more)
            return
        else:
            kind = "u" if "u" in (a.kind, b.kind) else "i"
            pairs = (a, one, a.need, a.own), (b, two, b.need, b.own)
            if size == "W":
                a, b = under(a, kind), under(b, kind)
            else:                               # what makes a word a char is a node too
                a.own, b.own = min(1, a.own), min(1, b.own)
        own = 2 if base[:2] in ("SH", "SA") and size == "W" else 1
        if self.settle(n, own, a, b):
            return self.binary(n, base, size, a, b)
        wants = a.wants or b.wants
        if size == "B" and b.value and (base == "SUB" or base == "ADD" and b.value > 127):
            wants = "b" if b.value < 256 else "c"       # of a signed char x - 7 is x + -7, and x + 255 is x + -1
        # x + 256 of a char is x + 0, that is dropped, but not in the value of a declaration
        more = {"need": needs(own, a, b), "own": own, "wants": wants, "gathers": gathers}
        more["copied"] = size == "B" and b.value == 0 and base in ("ADD", "SUB", "OR", "XOR")
        if gathers and b.value is not None and base != "SUB":
            more["inner"] = (one, two)
        if size == "W" and own == 1:
            more["other"] = variants(*pairs, SIGN[base])
        if size == "W" and base == "SHL":
            more["alike"] = f"({cast(a, 'i' if kind == 'u' else 'u')} << {two})"
        text = f"({one} {SIGN[base]} {two})"
        if size == "W":
            if base == "SUB" and b.value is None:       # where a byte is read, only pointers are subtracted as words
                more["bare"] = f"((char {self.near}*){a.text} - (char {self.near}*){b.text})"
            self.make(n, text, kind, base, scaled=scaled, loose=loose, **more)
        else:
            kind = "b" if wants == "b" else "c"
            self.make(n, f"(({TYPES[kind]}){text})", kind, base, bare=text, **more)

    def settle(self, n, own, a, b, assignment=False):
        """the operand that needs more is made first; when they need the same, the left one, or the right one in an
        assignment (flowblk.c:581).  When the ops say another order, the C had something else there: the statement
        before was the left side of a comma, or a conversion made a call count less.  True when a or b has changed"""
        def right(x, y):
            return (x.need > y.need or x.need == y.need and not assignment) == (x.start < y.start)

        if right(a, b):
            return False
        first = a if a.start < b.start else b
        said = None if assignment and first is a else self.comma(first)
        if said:
            need = needs(0, said[1], first)
            other = b if first is a else a
            if need > other.need or need == other.need and (first is a) != assignment:
                self.bind(first, said, need)
                return True
        for e in (a, b):
            for text, need, kind, count in e.other:
                old, e.need = e.need, need
                if right(a, b):
                    e.text, e.bare, e.kind, e.own, e.other = text, text, kind, count, []
                    e.base = e.scaled = e.loose = None
                    return True
                e.need = old
        return False

    def stepped(self, n):
        """op n is ++x or x op= y whose flags are of its result"""
        return self.ops[n]["name"] in ("ADD_W", "SUB_W", "AND_W", "OR_W", "XOR_W")

    def comma(self, first, low=0):
        """the statement just before the first op of a value: (its text, what it needs), or None"""
        if self.carried:
            return ", ".join(self.carried), getattr(self.carried[-1], "asks", None) or E("", "", 0), -1
        low = low or first.low
        i = self.behind(low)
        if i >= 0 and getattr(self.items[i][1], "end", 0):
            end = self.items[i][1].end
            while end < low and self.ops[end]["name"] == "LOST_REGS":       # it gives no code: undo.py does not know its place
                end += 1
            if end == low:
                return self.items[i][1], self.items[i][1].asks, i
        return None

    def behind(self, low):
        """the last statement, with only labels after it where nothing jumps, or those of a ?:, which came when op
        low was made"""
        i = len(self.items) - 1
        while i >= 0 and self.items[i][0] == "label" and (self.reached[self.items[i][1]] > low or self.items[i][1] not in self.targets):
            i -= 1
        return i if i >= 0 and self.items[i][0] == "do" else -1

    def firm(self, e):
        """a constant that TCC did not work out with the rest: it was the right side of a comma (SIMPLIFY_BINARY,
        simplify.c:1180, drops the left side, but the parser has folded before)"""
        said = self.comma(e)
        if said:
            self.bind(e, said, needs(0, said[1], e))
        else:
            e.text = e.bare = f"(0, {e.text})"
            e.value = None

    def place_after(self, e, said):
        """what is in memory as a text that can be assigned to, after a statement: a comma gives no such thing"""
        return e.place and e.kind in TYPES and f"*({TYPES[e.kind]} {e.far or self.near}*)({said}, {e.place})"

    def bind(self, e, said, need):
        """e becomes (statement, e)"""
        if self.carried:
            self.carried = []
        else:
            del self.items[said[2]]
            for mark in self.waiting:
                if isinstance(mark, dict) and mark["from"] > said[2]:
                    mark["from"] -= 1
        plain = e.text == e.bare
        e.text = f"({said[0]}, {e.text})"
        e.bare = e.text if plain else f"({said[0]}, {e.bare})"
        e.need, e.own, e.op = need, 0, "comma"
        e.lvalue = self.place_after(e, said[0])
        e.value = e.place = e.base = e.scaled = e.step = e.loose = e.gathers = e.inner = e.divided = None
        e.plain = e.plain and f"({said[0]}, {e.plain})"
        e.other = []

    def upper(self, e, kind="m"):
        """a word in memory where a byte is read, and no x++: the upper word of a long >> 16, for an int would be read as a byte (exprmake.c:268)"""
        if e.upper:
            return e.upper
        if not e.text or self.ops[e.first]["name"] not in ("VAR_W", "IND_W") or e.high or e.value is not None:
            return None
        start = f"*({TYPES['i']} {e.far or self.near}*)"
        if e.op == "word":
            place = e.text[len(start):] if e.text.startswith(start) else f"(char *)&{e.text}" if e.text.isidentifier() else None
        else:
            place = e.place
        if not place:
            return None
        return E(f"((unsigned char)(*({TYPES[kind]} {e.far or self.near}*)({place} - 2) >> 16))", "b", e.first, "*", need=max(2, e.need), own=2,
                 start=e.start, low=e.low)

    def after(self, n, b):
        """a word variable where a byte is read is x++ or x = y, whose value is x itself.  x++ goes up when the
        statement is done (HOIST_SIDE_EFFECTS, constfld.c:91); x = y was done just before"""
        read, m = self.key(b.first), n
        while m < self.last and not (self.ops[m]["flags"] & IN_PLACE and not self.ops[m]["flags"] & USED):
            m += 1
        ups = [k for k in range(m + 1, self.last + 1) if self.ops[k]["name"] != "VAR_HIGH_W" or self.ops[k]["flags"] & USED]
        for m in ups[:len(ups) - 2:3]:
            by, place, op = (self.ops[k] for k in ups[ups.index(m):ups.index(m) + 3])
            if not op["flags"] & IN_PLACE or op["flags"] & USED or op["name"][:-1] not in ("ADD_", "SUB_") \
                    or (op["left"], op["right"]) != (m + 1, m) or "var" not in place:
                break
            if self.key(m + 1) == read and by.get("low") == self.step.get(read, 1) and m not in self.moved:
                self.moved |= {m, m + 1, m + 2}
                sign = "++" if op["name"][:3] == "ADD" else "--"
                text = f"({self.name(read[0])}{sign})" if read in self.step else f"(({b.text}){sign})"
                return E(text, b.kind, b.first, "++", need=1 + (op["name"][-1] == "B"), own=1, start=b.start, low=b.low)
        if not b.after:
            return None
        text, asks = b.after
        if b.led:
            self.carried.pop()
        elif b.direct:
            text = b.direct
        elif self.carried:
            if self.carried[-1] != text[1:-1]:
                return None
            self.carried.pop()
        elif self.items and self.items[-1][0] == "do":
            self.items.pop()
        return E(text, b.kind, b.first, "=", need=asks.need, own=asks.own, start=b.start, low=b.low)

    def divide(self, n):
        """n is the division; CWD, or 0 and TO_AX_DX, went before (cgoper.c:191-203)"""
        op, name = self.ops[n], self.ops[n]["name"]
        back = self.waiting.index(op["left"]) > self.waiting.index(op["right"]) \
            if {op["left"], op["right"]} <= {w for w in self.waiting if isinstance(w, int)} else False
        a, b = self.take(op["left"], op["right"])
        sign = "%" if "REM" in name else "/"
        if a.value is not None and b.value is not None:
            self.firm(a)
        if name[0] == "I":
            one, two, kind = *(cast(e, "i") if e.kind == "u" else e.text for e in (a, b)), "i"
        else:
            one, two, kind = a.text, b.text, "u"
            if "u" not in (a.kind, b.kind):
                one = cast(a, "u")
        by = cast(b, "u") if name[0] == "D" and "u" not in (a.kind, b.kind) else b.text
        self.make(n, f"({one} {sign} {two})", kind, "DIV", divided=(a.text, sign + "=", by) if back else None,
                  need=needs(2, a, b), own=2)
        return n + 1

    def no(self, n, left):
        """!x: NEG, SBB of itself, INC (cgoper.c:332)"""
        e, = self.take(left)
        # !(x < y) is made x >= y, but of !!(x >= y) only the inner one is
        self.make(n + 2, f"(!(!{e.flip}))" if e.flip else f"(!{e.text})", "i", "!", need=max(1, e.need), own=1)
        return n + 3

    def copy(self, n, size, left):
        """x++ (cgexpr.c:977), and x *= y, x /= y and x %= y worked out in a register (cgoper.c:258-290)"""
        after = self.ops[n + 1]
        if self.ops[left]["name"] == "VAR_HIGH_W" and after["name"] == "COPY_ANY_W":      # *--p: p, after it was changed
            self.high = n
            self.far(n + 1, self.ops[after["left"]])
            return n + 2
        if after["flags"] & IN_PLACE:
            step = after["right"]
            place, by = self.take(left, step)
            size_of = self.step.get(self.key(left)) if "var" in self.ops[left] else by.value if size == "W" else 1
            if by.value != (size_of or 1):
                raise Unread("a variable that goes up by two steps")
            sign = "++" if after["name"][:3] == "ADD" else "--"
            text = self.name(self.ops[left]["var"]) if "var" in self.ops[left] and size_of else place.text
            if "var" in self.ops[left] and self.whole(self.ops[left]["var"]):
                text = place.text
            elif place.place and by.value > 1:
                text = f"*({self.put(pointer(by.value, place.far + '*'), place.kind == 'p')})({place.place})"
            elif place.place:
                text = f"*({TYPES[place.kind]} {place.far}*)({place.place})"
            if place.kind == "p" and text[:1] == "*":
                text = f"({text})"
            if place.kind == "p":
                self.make(n, f"((char far *)({text}{sign}))" if by.value > 1 else f"({text}{sign})", "p", "++", high=place.high,
                          need=place.need + 2, own=2, copied="var" in self.ops[left])
                return n + 2
            self.make(n, f"({text}){sign}" if by.value == 1 or place.place else f"((int)({text}{sign}))", place.kind, "++",
                      need=place.need + 1, own=1, copied="var" in self.ops[left])
            return n + 2
        m = n + 1
        while not self.ops[m]["flags"] & IN_PLACE:
            m += 1
            if m > self.last:
                raise Unread(f"op {n} copies for nothing")
        names = [op["name"] for op in self.ops[n + 1:m]]
        divisor = next(op["right"] for op in self.ops[n + 1:m] if op["name"][:4] in ("IMUL", "IDIV", "DIV_"))
        sign = "*=" if names[0][:4] == "IMUL" else "%=" if names[-1] == "REG_B" else "/="
        a, b = self.take(left, divisor)
        how = next((name[0] for name in names if name[:4] in ("IDIV", "DIV_")), None)
        if how and a.place:
            kind = ("c" if how == "I" else "b") if size == "B" else "i" if how == "I" else "u"
            a = E(cast(a, kind), a.kind, a.first, need=a.need, own=a.own)
        by = cast(b, a.kind) if size == "B" and b.kind in "iu" and a.kind in "cb" and b.value is None else b.text
        self.make(m, f"({a.lvalue or a.text} {sign} {by})", a.kind, "=", need=needs(2 if size == "W" else 1, a, b), own=2 if size == "W" else 1)
        return m + 1

    def reads_it(self, n, left):
        """of a far p, *(p += n): after it was changed its words are copied (GEN_DEREF_FAR_ADD_ASSIGN, cgexpr.c:197)"""
        after = self.ops[n + 1:n + 3]
        return [op["name"] for op in after] == ["COPY_W", "COPY_ANY_W"] and after[1]["left"] == left and n + 2 <= self.last

    def assign(self, n, left, right, sign, base="", both=None):
        a, b = both or self.take(left, right)
        op, size = self.ops[left], self.ops[n]["name"][-1]
        if a.high and a.kind != b.kind and "p" in (a.kind, b.kind):
            b.text = b.bare = cast(b, a.kind)
            b.kind = a.kind
        step = self.step.get(self.key(left)) if "var" in op else None
        kind, place, value = a.kind, a.lvalue or a.text, b.bare if size == "B" or base[:2] in ("SH", "SA") else b.text
        if step and not self.whole(op["var"]):
            place = self.name(op["var"])
            if sign == "=":
                value = f"({self.put(pointer(step), kind == 'p')}){value}"
            elif base in ("ADD", "SUB") and b.value is not None and not b.value % step:
                value = str(b.value // step)
            elif base in ("ADD", "SUB") and b.scaled and b.scaled[1] == step:
                value = b.scaled[0]
            else:
                raise Unread("a variable that is a pointer and is not")
        if not step and size == "W" and sign != "=" and kind == "i" and b.kind == "u" and base not in ("SHL", "SHR", "SAR"):
            value = cast(b, "i")                # of two types it is x = x op y (EXPAND_COMPOUND_ASSIGN, exprmake.c:195)
        if base in ("SHR", "SAR") and (a.place or kind != ("ui" if size == "W" else "bc")[base == "SAR"]):
            kind = ("ui" if size == "W" else "bc")[base == "SAR"]
            place = f"*({TYPES[kind]} {a.far or self.near}*){a.place or '&' + place}"
        if sign == "=" and b.divided and b.divided[0] in (a.text, a.kind == "p" and cast(a, "l")):
            place, sign, value = b.divided      # made in the order of x /= y (EXPAND_COMPOUND_ASSIGN, exprmake.c:195)
        elif sign == "=" and b.divided and a.kind in "lp" and b.divided[0] == cast(a, "m"):     # an unsigned long's shift
            place, sign, value = b.divided
            place = f"*(unsigned long {a.far or self.near}*){a.place or '&' + a.text}"
        if (size == "B" or base[:2] in ("SH", "SA")) and (b.op in ("word", "*") or b.upper):
            b = self.after(n, b) or self.upper(b) or b
            value = b.text
        if size == "B" and sign[0] not in "=/%" and b.value is None and base not in ("SHL", "SHR", "SAR"):
            value = cast(b, kind)               # of two types it is x = x op y (EXPAND_COMPOUND_ASSIGN, exprmake.c:195)
        if size == "B" and b.value not in (None, 1) and sign[0] in "+-&|^":     # of an int it would be x = x + 5
            value = f"({TYPES[kind]}){value}"
        if size == "B" and b.wants and b.wants != kind and sign == "=":
            value = f"({TYPES[b.wants]}){value}"
        own = 2 if base[:2] in ("SH", "SA") and size == "W" or kind in "plm" else 1
        if size == "B" and sign == "=" and b.start < a.start and b.need <= a.need < 2 and self.ops[b.first]["name"] == "VAR_B" and "var" not in op:
            up = self.after(n, b)               # *p = x++ of another type: the conversion is still there, and it is worked out first
            if up:
                b, value = up, up.text
                if b.kind == kind:
                    kind = "c" if kind == "b" else "b"
                    place = f"*({TYPES[kind]} {a.far or self.near}*){a.place or '&' + place}"
        if self.settle(n, own, a, b, True):
            return self.assign(n, left, right, sign, base, (a, b))
        if sign == "=" and a.high and b.high and (a.place or "var" in op) and (b.place or "var" in self.ops[right]) and (b.need >= a.need) != (b.start < a.start):
            # two structs of 4 bytes: an address of one needs less than that of a long (LABEL_REGISTER_NEED, flowblk.c:537)
            self.structs.add(4)
            place, value = (f"*(struct s4 {e.far or self.near}*){e.place or '&' + e.text}" for e in (a, b))
        tested = n == self.last and self.block["jump"] > 1 and sign != "="
        reads = bool(base) and self.reads_it(n, left)
        used = self.ops[n]["flags"] & USED or reads
        if tested and kind in "ub":             # only of ints and chars are the flags used (RESULT_SETS_FLAGS, cgexpr.c:117)
            kind = "i" if kind == "u" else "c"
            place, step = f"*({TYPES[kind]} {a.far or self.near}*){a.place or '&' + place}", None
        text = f"({place} {sign} {value})"
        if base in ("ADD", "SUB") and value == "1":     # of bytes, only x++ and x-- are done in place (cgexpr.c:977)
            # one of bytes whose value is used is x++ all the same: in the arm of a ?: that nobody uses
            text = f"{SIGN[base] * 2}{place}" if tested or size == "W" and used else f"({place}){SIGN[base] * 2}"
        # ++x and x += y of a variable are taken out of a statement as x++ is, but before it (constfld.c:91)
        inner = used and base in ("ADD", "SUB") and "var" in op
        copied = a.copied or b.copied or bool(inner)
        self.target = (op["var"], value) if "var" in op and sign == "=" and not op["offset"] else None
        text = text if not step else f"(({TYPES['p' if kind == 'p' else 'i']}){text})" if used else text
        self.make(n + 2 if reads else n, text, kind, "=",
                  need=needs(own, a, b), own=own, copied=copied, high=kind in "plm" and (n + 1 if sign == "=" or reads else a.high) or None)
        if not used and "var" in op:
            word = f"({SIGN[base] * 2}{place})" if value == "1" and base in ("ADD", "SUB") else text
            self.set = (n, self.key(left), f"((int){word})" if step else word, E("", "", 0, need=needs(own, a, b), own=own))

    def arm(self, n, left, right):
        """a ?: (cgexpr.c:307): its condition jumps to the second arm; the first one jumps over it"""
        e, = self.take(left)
        mark = self.waiting[-1] if self.waiting else None
        if not isinstance(mark, dict) or mark["what"] != "choice":
            raise Unread(f"op {n}: an arm outside a ?:")
        inside = self.items[mark["from"]:]
        del self.items[mark["from"]:]
        if "test" not in mark:
            last = max((i for i, item in enumerate(inside) if item[0] in ("if", "goto")), default=-1)
            before = [item[1] for item in inside[last + 1:] if item[0] == "do"]
            alternate = self.number + 1
            test = one_test(inside[:following(inside, last + 1)], alternate)
            mark["test"], mark["asks"], mark["flip"] = test.text(False), test.asks(), test.text()
            mark["truth"] = [mark["test"], mark["flip"]]
            if not test.word and test.parts[1] is None and test.jump in (10, 11) and test.parts[0].kind not in "plm":
                mark["truth"] = [f"({test.parts[0].text} {sign} 0)" for sign in ("!=", "==")[::1 if test.jump == 10 else -1]]     # x & 1 is no 0 or 1
            mark["arms"] = []
            self.gone = True
        else:
            before = [item[1] for item in inside if item[0] == "do"]
            if any(item[0] not in ("do", "label") for item in inside):
                raise Unread(f"op {n}: jumps in the arm of a ?:")
        before += self.carried
        text = "(" + ", ".join([*before, e.text]) + ")" if before else e.text
        mark["arms"].append((text, e))
        # where a byte is wanted a variable is read again, and the value of an assignment is not (exprmake.c:268)
        given = before and e.after and before[-1] == e.after[0][1:-1]
        mark.setdefault("bare", []).append("(" + ", ".join([*before[:-1], e.after[0]]) + ")" if given else
                                           e.bare if e.op == "?" and not before else text)


def is_literal(value):
    """are these bytes those of a number in an expression?  0 and 1 are FLDZ and FLD1, and it is a float if that is exact (EMIT_FLOAT_CONSTANT,
    saveregs.c:264)"""
    data = bytes.fromhex(value)
    if len(data) == 10:
        return True
    number, = struct.unpack("<f" if len(data) == 4 else "<d", data)
    return number not in (0, 1) and (len(data) == 4 or abs(number) > 3e38 or struct.unpack("<f", struct.pack("<f", number))[0] != number)


def real_text(value):
    """the shortest number that is exactly these bytes, in hexadecimal and in the order of the file"""
    data = bytes.fromhex(value)
    if len(data) == 10:
        number, high = struct.unpack("<QH", data)
        exact = fractions.Fraction(number) * fractions.Fraction(2) ** ((high & 0x7FFF) - 16383 - 63)
        if fractions.Fraction(near := float(exact)) == exact:       # a double that was made one, 0.1 and not 0.1L
            return f"(long double){'-' * (high >> 15)}{near!r}"
        with decimal.localcontext(decimal.Context(prec=21)):
            text = str(decimal.Decimal(exact.numerator) / decimal.Decimal(exact.denominator))
        text = ("-" if high >> 15 else "") + (text if "." in text or "E" in text else text + ".0") + "L"
    else:
        number = struct.unpack("<f" if len(data) == 4 else "<d", data)[0]
        text = repr(number)
        if len(data) == 4:
            text = next(text for text in (repr(float(f"{number:.{n}g}")) for n in range(1, 10)) if struct.pack("<f", float(text)) == data)
            if float(text) != number:           # a double that was made one
                return f"(float){text}"
    return f"({text})" if text[0] == "-" else text


def pointer(step, more=""):
    """a pointer to what has this size; where it says near or far there is a @"""
    return f"int @*{more}" if step == 2 else f"char (@*{more})[{step}]"


# ---------------------------------------------------------------- the conditions
def targets_of(items):
    """the labels that these items use"""
    used = {item[-1] for item in items if item[0] in ("if", "goto", "switch", "jump")}
    return used | {label for item in items if item[0] == "switch" for _, label in item[2]}


def join(items, everything=False, optimized=False):
    """two tests one after the other are one, with && or || (EMIT_COND_JUMP_TRUE and _FALSE, flowblk.c:208 and 253):
    x to T and y to T is  x || y  to T;  x to after y and y to T is  !x && y  to T"""
    items, again = list(items), True
    while again:
        again = False
        used = targets_of(items)
        items = [item for item in items if item[0] != "label" or item[1] in used]
        tests = [i for i, item in enumerate(items) if item[0] == "if"]
        for i, j in zip(tests, tests[1:]):
            between = items[i + 1:j]
            if any(item[0] != "do" or item[1][:7] == "return " for item in between):
                continue
            (_, x, to), (_, y, there) = items[i], items[j]
            after = {items[k][1] for k in range(j + 1, following(items, j + 1))}
            if optimized and ("label", there) in items[:i]:     # out of a loop, and on to where the jump after it goes (jumpopt.c:148)
                after |= {item[1] for item in items[following(items, j + 1):][:1] if item[0] == "goto"}
            word = "&&" if to in after and to != there else "||" if to == there and (everything or not between) else ""
            if not word:
                continue
            y = led(y, [item[1] for item in between])
            parts = [negated(x) if word == "&&" else x, y]
            items[i:j + 1] = [("if", Test(parts, word), there)]
            again = True
            break
    return items


def one_label(items):
    """labels one after another are the same place, and only the last one is used"""
    last = {}
    for item, after in zip(reversed(items), [("end",), *reversed(items)]):
        if item[0] == "label":
            last[item[1]] = last[after[1]] if after[0] == "label" else item[1]
    items = [("switch", item[1], [(value, last.get(label, label)) for value, label in item[2]], item[3]) if item[0] == "switch"
             else item for item in items]
    return [(*item[:-1], last.get(item[-1], item[-1])) if item[0] in ("if", "goto", "switch", "jump") else item for item in items]


def negated(test):
    if test.word:
        return Test([negated(part) for part in test.parts], {"&&": "||", "||": "&&"}[test.word])
    return Test(test.parts, "", INVERSE[test.jump])


def led(test, before):
    """the test, with statements before it: they go in the operand that is made first, because x == x alone is
    known without a test (SIMPLIFY_COMPARISON, simplify.c:621)"""
    first = test
    while first.word:
        first = first.parts[0]
    if before:
        e = first.parts[0]
        if e.op == "byte":
            e = e.e
        elif first.parts[1] is None and e.text.startswith("(char)"):
            e.kind = "c"
        e.text = "(" + ", ".join([*before, e.text]) + ")"
        e.value = e.place = e.base = None
    return test


def following(items, i):
    while i < len(items) and items[i][0] in ("label", "mark"):
        i += 1
    return i


def one_test(items, target):
    """the only test left of these; it holds when it jumps to the second arm"""
    # a jump that is always taken is the end of 0 && x or of 1 || x
    items = [("if", Test([E("0", "i", 0), None], jump=10) if item[1] == target else Test([E("1", "i", 0), None], jump=11), item[1])
             if item[0] == "goto" else item for item in items]
    start = next((i for i, item in enumerate(items) if item[0] == "if"), 0)
    last = max((i for i, item in enumerate(items) if item[0] == "if"), default=0)
    lead = [item[1] for item in items[:start] if item[0] == "do"]
    whole = [item for item in join(items[start:], True) if item[0] != "label"]
    if len(whole) == 1 and whole[0][0] == "if" and whole[0][2] != target:     # x || 1: the second arm is never reached
        whole = [item for item in join([*items[start:last + 1], ("if", Test([E("1", "i", 0), None], jump=10), target),
                                        *items[last + 1:]], True) if item[0] != "label"]
    if len(whole) != 1 or whole[0][0] != "if" or whole[0][2] != target:
        raise Unread("the condition of a ?: is not one test")
    test = whole[0][1]
    return led(test, lead)


# ---------------------------------------------------------------- the statements
class Crossed(Unread):
    pass


def layout(items, end):
    """where the braces of each test open and close"""
    where = {item[1]: i for i, item in enumerate(items) if item[0] == "label"}
    where.setdefault(end, len(items))
    inside, stack = [], []                      # the scopes open at each item
    for item in items:
        if item[0] == "close":
            stack.pop()
        inside.append(tuple(stack))
        if item[0] == "open":
            stack.append(item[1])
    inside.append(())
    opens, closes = {}, {}
    spans = []
    for i, item in enumerate(items):
        if item[0] == "switch":
            at = body(items, i, where, inside, min((b for a, b, kind in spans if kind == "switch" and a < i < b), default=len(items)))
            spans.append((i, at, "switch"))
            closes.setdefault(at, []).append(i)
    for i, item in enumerate(items):
        if item[0] == "open":
            spans.append((i, next(k for k in range(i, len(items)) if items[k] == ("close", item[1])), "scope"))
        if item[0] != "if":
            continue
        at = where[item[2]]
        low = high = at                         # places with no code between them are the same place
        while low and items[low - 1][0] in ("label", "mark", "open", "close"):
            low -= 1
        while high < len(items) and items[high][0] in ("label", "mark", "open", "close"):
            high += 1
        same = [k for k in range(low, high + 1) if inside[k] == inside[i]]
        ends = max((b for a, b, kind in spans if kind == "switch" and i < a < b <= high), default=0)
        same = [k for k in same if k >= ends] or same       # after a switch that ends there too
        if same:
            at = min(same, key=lambda k: abs(k - at))
        if at > i:
            spans.append((i, at, "if"))
            closes.setdefault(at, []).append(i)
        else:
            spans.append((at, i, "do"))
            opens.setdefault(at, []).append(i)
    for a, b, one in spans:
        for c, d, other in spans:
            if a < c < b < d:
                raise Crossed("two jumps cross", [(x, y, kind) for x, y, kind in ((a, b, one), (c, d, other)) if kind in ("if", "do")])
    return opens, closes


def body(items, i, where, inside, limit):
    """where the braces of the switch at item i close: after its last label, or where its breaks go, when that is a place
    where they can.  limit: where those of the switch around it do; with -O the breaks go on to where that one's go"""
    _, _, cases, default = items[i]
    last = max(where[label] for _, label in cases)
    after = [where[item[1]] for item in items[i:max(last, where[default])] if item[0] == "goto" and where.get(item[1], 0) > last]
    least = max(last + 1, where[default])
    ways = [at for at in sorted(set(after), key=lambda at: (-after.count(at), at)) if at >= least]
    outer = [where[label] for item in items[:i] if item[0] == "switch" for label in (*(label for _, label in item[2]), item[3])]
    spans = [(k, where[item[2]]) if k < where[item[2]] else (where[item[2]], k + 1) for k, item in enumerate(items) if item[0] == "if"]
    spans += [(k, max(where[label] for _, label in item[2])) for k, item in enumerate(items) if item[0] == "switch" and k > i]
    crossing = []
    for at in [*ways, *range(least, limit + 1)]:
        if at > limit or any(i < label < at for label in outer) or inside[at] != inside[i]:
            continue
        if any(a < i < b < at and any(item[0] not in ("label", "mark") for item in items[b:at]) for a, b in spans):
            continue
        out = [(a, b) for a, b in spans if i < a < at < b]
        if not out:
            return at
        if all(items[a][0] == "if" and where[items[a][2]] == b for a, b in out):
            crossing.append(out)
    if crossing:                                # `if (x) break;`, which with -O goes on to where the code after the switch goes
        raise Crossed("two jumps cross", [(a, b, "if") for a, b in min(crossing, key=len)])
    raise Unread("a switch without an end")


def crossed(items, end, loose):
    """the items, with tests written as if (x) goto y until no two jumps cross.  Which of the two: loose 1, the if and
    not the loop, whose variables count more for the registers, and of two ifs the inner one, as a break; loose 2, of
    two ifs the outer one; loose 3, the loop"""
    items = list(items)
    while True:
        try:
            layout(items, end)
            return items
        except Crossed as error:
            if not error.args[1]:
                raise Unread("a switch and a block of the C cross") from None
            spans = sorted(error.args[1], key=lambda span: ((span[2] == "do") == (loose < 3), span[0] * (-1 if loose == 1 else 1)))
            a, b, kind = spans[0]
            at = b if kind == "do" else a
            items[at] = ("jump", *items[at][1:])


def jumps_out(items, end):
    """With -O a `break` or a `return` right after a case leaves nothing: the case goes to where they went (jumpopt.c:148), and
    that can be out of the statement that the switch is in.  The jump is written again, where the braces open"""
    items = list(items)
    for i in reversed([i for i, item in enumerate(items) if item[0] == "switch"]):
        where, place = {end: len(items)}, len(items)
        for n in range(len(items) - 1, -1, -1):         # labels that are together are one place
            place = place if items[n][0] in ("label", "mark") else n
            if items[n][0] == "label":
                where[items[n][1]] = place
        _, value, cases, default = items[i]
        limits, open_ = [], 0
        for k, item in enumerate(items):
            if item[0] == "if" and k < i < where[item[2]]:
                limits.append(where[item[2]] - 1)
            elif item[0] == "if" and where[item[2]] <= i < k:
                limits.append(k)
            elif item[0] == "switch" and k < i:
                limits += [where[label] for _, label in (*item[2], (0, item[3])) if where[label] > i]
            elif k > i and item[0] in ("open", "close"):
                open_ += 1 if item[0] == "open" else -1
                if open_ < 0:
                    limits.append(k)
                    open_ = 0
        limit, new = min(limits, default=len(items)), {}
        for _, label in (*cases, (0, default)):
            if not i < where[label] <= limit:
                new.setdefault(label, -1000 * (i + 1) - len(new))
        if new:
            items[i] = "switch", value, [(number, new.get(label, label)) for number, label in cases], new.get(default, default)
            items[i + 1:i + 1] = [one for label, name in new.items() for one in (("label", name), ("goto", label))]
    return items


def loops(items, kinds):
    """With -G it counts which statement a loop is (weights.py): kinds, by the number of its label.  A for (;;) is between
    ("open", ("ever", label)) and its close, a jump that is no loop is a "jump", and the test of a `while` says so"""
    where = {item[1]: i for i, item in enumerate(items) if item[0] == "label"}
    items = [[item] for item in items]
    for label, kind in kinds.items():
        back = [i for i, (item, *_) in enumerate(items) if item[0] in ("if", "goto") and item[-1] == label and i > where[label]]
        for i in back:
            if kind == "goto" and items[i][0][0] == "if":
                items[i][0] = ("jump", *items[i][0][1:])
            elif kind == "while" and items[i][0][0] == "if":
                items[i][0][1].loop = "while"
        if kind == "ever" and back:
            top, last = where[label], back[-1]
            items[top].append(("open", ("ever", label)))
            items[last][0] = ("close", ("ever", label))
            for i, (item, *_) in enumerate(items):          # a `break`, or a jump into it
                if item[0] == "if" and (top < i < last) != (top <= where.get(item[2], len(items)) <= last):
                    items[i][0] = ("jump", *item[1:])
    return [item for group in items for item in group]


def nest(items, end, loose=0, marks=False, optimized=False):
    """jumps into if and do: a test that jumps on is the if of what it jumps over; one that jumps back is
    the while of a do (stmtc.c:494-661).  The rest is goto.  marks: the labels nobody jumps to are written too"""
    items = one_label(items)
    if marks:
        used = targets_of(items)
        items = [("mark", item[1]) if item[0] == "label" and item[1] not in used else item for item in items]
    items = join(items, optimized=optimized)
    if optimized:
        items = jumps_out(items, end)
    if loose:
        items = crossed(items, end, loose)
    opens, closes = layout(items, end)
    labels = {item[-1] for item in items if item[0] in ("goto", "jump")}
    if (targets_of(items) | labels) - {item[1] for item in items if item[0] == "label"} - {end}:
        raise Unread("a jump into the middle of an expression")
    out, depth = [], 1
    named, shut, around, whiles = {}, {}, [], set()     # label -> what its switch calls it; the ends of loops and switches; those open
    for i, item in enumerate(items):
        if item[0] == "switch":
            shut[i] = next(at for at, group in closes.items() if i in group)
            for value, label in item[2]:
                named.setdefault(label, []).append(f"case {value}:" if -0x8000 <= value <= 0xFFFF else f"case {value}L:")
            if any(one == ("label", item[3]) for one in items[i:shut[i] - 1]):      # at the very end it needs no name
                named.setdefault(item[3], []).append("default:")

    def line(text):
        out.append("    " * depth + text)

    def leaves(label):
        """a goto that is a break"""
        place = shut.get(around[-1]) if around else None
        return place is not None and label in {one[1] for one in items[place:following(items, place)]}

    for i, item in enumerate([*items, ("end",)]):
        for k in closes.get(i, ()):
            depth -= 1
            line("}")
            if k in shut:
                around.remove(k)
        if item[0] == "label" and item[1] in named:
            depth -= 1
            for name in named[item[1]]:
                line(name)
            depth += 1
        for number, k in enumerate(sorted(opens.get(i, ()), reverse=True)):
            into = next((n for n in range(k - 1, i, -1) if items[n][0] not in ("label", "mark")), i)
            enters = bool(out) and any(out[-1].strip() == f"goto L{one[1]};" for one in items[into:k] if one[0] == "label")
            if not number and items[k][1].loop and (enters or optimized and into == i):
                if enters:
                    out.pop()                   # the jump to the condition, that -O takes out when it jumps over nothing
                line(f"while {items[k][1].text()} {{")
                whiles.add(k)
            else:
                line("do {")
            around.append(None)
            depth += 1
        if item[0] == "label" and item[1] in labels:
            line(f"L{item[1]}:;")
        elif item[0] == "mark":
            line(f"L{item[1]}:;")
        elif item[0] == "do" and getattr(item[1], "initial", False):
            continue
        elif item[0] == "do":
            line(item[1] + ";")
        elif item[0] == "goto":
            line("break;" if leaves(item[1]) else "return;" if item[1] == end else f"goto L{item[1]};")
        elif item[0] == "jump":
            after = next((one for one in items[i + 1:] if one[0] not in ("label", "open", "close")), ("end",))
            before = next((one if one[0] != "close" else one[1] for one in reversed(items[:i])
                           if one[0] not in ("open", "close") or one[0] == "close" and isinstance(one[1], tuple)), ("end",))
            to = ["return;" if one == end else f"goto L{one};" for one in (item[2], after[-1])]
            if before[0] in ("goto", "ever") or before[0] == "do" and before[1][:7] == "return ":     # nobody comes here: only that a jump refers to its target counts
                line(f"5; {to[0]}")
            elif after[0] == "goto":            # if (x) goto y; before a jump would have both turned round (jumpopt.c:197)
                line(f"if {item[1].text(False)} {to[1]}")
                line(to[0])
            else:
                line(f"if {item[1].text()} {to[0]}")
        elif item[0] == "open" and isinstance(item[1], tuple):
            line("for (;;) {")
            depth += 1
            around.append(None)
        elif item[0] == "open":
            line("{")
            depth += 1
            line(f"@{item[1]}")
        elif item[0] == "switch":
            line(f"switch ({item[1]}) {{")
            depth += 1
            around.append(i)
        elif item[0] == "close":
            depth -= 1
            line("}")
            if isinstance(item[1], tuple):
                around.pop()
        elif item[0] == "if":
            if any(i in group for group in closes.values()):
                line(f"if {item[1].text(False)} {{")
                depth += 1
            else:
                depth -= 1
                around.pop()
                line("}" if i in whiles else f"}} while {item[1].text()};")
    gone = {f"L{label}:;" for label in labels if not any(f"goto L{label};" in text for text in out)}     # a break went there
    out = [text for text in out if text.strip() not in gone]
    return [text + ";" * (text[-1] == ":" and after.strip()[:1] == "}") for text, after in zip(out, [*out[1:], "}"])]


# ---------------------------------------------------------------- the whole C
def write(state, about, loose=0, marks=False, large=False, optimized=False, fast=False):
    """the C of a state.  about (undo.About): the sizes of the arrays in the frame, the prototypes and the type of the
    function, which the state does not hold"""
    reader = Reader(state, large, optimized, fast)
    body = nest(loops(reader.read(), about.loops), reader.end, loose, marks, optimized)
    outside, parameters, inside = [], [], {}
    for v, var in enumerate(reader.vars[1:], 1):
        name, kind, where = str(var["name"]), var["type_kind"], var["symbol_kind"]
        if name in ("-", "s@"):                 # of the 8087
            continue
        step = reader.step.get((v, 0))
        declared = f"char {name}[]" if kind == ARRAY else f"{TYPES[KINDS.get(kind, 'i')]} {name}"
        if kind == ARRAY and where == 5:        # its size is not in the state, only in the frame
            declared = f"char {name}[{about.sizes[v]}]"
        if kind == ARRAY and where == 6:
            declared = f"struct s{about.sizes[v]} {name}"
            reader.structs.add(about.sizes[v])
        if step and kind != ARRAY:
            declared = reader.put(f"int @*{name}" if step == 2 else f"char (@*{name})[{step}]", kind == FAR)
        if var["flags"] & 8:
            declared = "register " + declared
        if where == 6:
            parameters.append(declared)
        elif where == 5:
            inside.setdefault(var["scope"], []).append(declared + (f" = {reader.initial[v]};" if v in reader.initial else ";"))
        elif kind == FUNCTION:
            if where != 1 and name[-1] != "@":
                known = list(about.prototypes.get(v, ()))
                for k, one in enumerate(known):     # a pair is a pointer or a long: what it is in the calls
                    got = {kinds[k] for kinds in reader.passed.get(v, ()) if k < len(kinds)}
                    if one in OF_TWO and len(got) == 1 and got <= OF_TWO:
                        known[k], = got
                    elif one == TYPES["c"] and TYPES["b"] in got:       # x - 1 of it is x + 255 and no DEC
                        known[k] = TYPES["b"]
                gives = TYPES[reader.returns.get(v, 'i')]
                outside.append(undo.empty(f"{gives} {name}", known) if name in about.defined else f"extern {gives} {name}({', '.join(known)});")
        else:
            outside.append(f"extern {f'char {name}[]' if reader.whole(v) else declared};")
    kind = "char" if reader.byte else TYPES[reader.returns[0]] if 0 in reader.returns else about.returns
    outside += [declared for _, declared in reader.named.values()]
    lines = [*(f"struct s{size} {{ char c[{size}]; }};" for size in sorted(reader.structs)), *outside, f"{kind} f({', '.join(parameters) or about.nothing})", "{", *("    " + x for x in inside.get(1, ()))]
    for one in body:
        if one.strip()[:1] == "@":
            lines += [one[:len(one) - len(one.lstrip())] + x for x in inside.get(int(one.strip()[1:]), ())]
        else:
            lines.append(one)
    return "\n".join([*lines, "}"]) + "\n"


class Asked(undo.AskedForCode):
    """counts the compiles"""
    def __init__(self, text, options, library=None):
        super().__init__(text, options, library)
        self.runs, self.good = 0, False
        self.literals = ()                      # the names of those of its externals that are a string of the C (wholefile.py),
        self.dropped = False                    # and was a reading passed over for them?

    def count(self):
        if self.runs >= MOST:
            raise Unread(f"{MOST} compilations, and none gives the bytes")
        self.runs += 1

    def __call__(self, source, state):
        self.count()
        good = super().__call__(source, state)
        self.good = self.good or good
        return good

    def compiles(self, source):
        """TCC gives the same code from this C, with no state"""
        self.count()
        run = self.library.compile(source.encode("latin1"), self.options, dump=False)
        if not run.obj:
            return False
        try:
            return fromcode.write(run.obj) == self.text
        except fromcode.Unread:
            return False


def decompile(text, options, asked):
    listing, check = fromcode.listing(text, "-O" in options), None
    if "-N" in options:
        listing, check = stackcheck.taken_out(listing)
    listing = undo.asked_for(listing, options)
    if "-O" in options:
        before = listing
        listing = (one for one in undo.before_the_passes(listing, "-G" in options, "-Z" in options) if not more_literals(one, before, asked))
    found, why = [], []

    def serves(answer):
        """a state can be right and have no C, or none that we know: another reading may have it"""
        try:
            found.extend(itertools.islice((source for source in options_of(*answer[1:], "-O" in options, undo.far_data(options), "-G" in options)
                                           if asked.compiles(source)), 1))
        except Unread as error:
            if asked.runs >= MOST:
                raise
            why.append(error)
        return bool(found)

    answer = undo.answer(listing, undo.op_codes(), asked, "-O" in options, undo.far_data(options), check, serves,
                         "-G" in options, "-Z" in options)
    if not found and not asked.good:
        serves(answer)
    if found:
        return found[0]
    raise why[0] if why else Unread("the C gives other bytes" if asked.good else "undo.py has no state that gives the bytes")


def more_literals(one, other, asked):
    """has a listing one of the strings more often than the other?  Written twice in the C it is two strings, at two places (strlit.c:2, but for
    -d), so TCC did not join two ends that name it (crossjmp.c:37)"""
    counts = [collections.Counter(re.findall(r"\bs\d+\b", text)) for text in (one, other) if asked.literals]
    more = any(counts[0][name] > counts[1][name] for name in asked.literals)
    asked.dropped |= more
    return more


def options_of(state, about, optimized=False, large=False, fast=False):
    """the C to try, in order.  There is more than one only when two jumps cross, and with -O when a label that nobody
    jumps to parts two blocks: they are moved and taken out one by one (jumpopt.c:64 and 152), and at the end of a block comes the FWAIT
    that waited (emitblk.c:390)"""
    try:
        plain = write(state, about, large=large, optimized=optimized, fast=fast)
        yield plain
        loose = 0
    except Crossed:
        for loose in 1, 2, 3:
            plain = write(state, about, loose, large=large, optimized=optimized, fast=fast)
            yield plain
        loose = 1
    if "ever" in about.loops.values():          # a jump back to the end that several share is no loop
        about.loops = {label: "goto" if kind == "ever" else kind for label, kind in about.loops.items()}
        try:
            yield write(state, about, loose, large=large, optimized=optimized, fast=fast)
        except Crossed:
            loose = 1
            yield write(state, about, loose, large=large, optimized=optimized, fast=fast)
    marked = write(state, about, loose, True, large, optimized, fast)
    if marked != plain:
        yield marked


def main():
    options = [option for option in sys.argv[1:] if option != "-c"]
    if "-ff-" in options:
        sys.exit("decomp.py: not done with -ff-: the code has more stores and loads than the C says")
    if len(options) != len(set(options)) or [o for o in options if o not in ("-O", "-N", "-G", "-Z", "-k-", "-f87", "-f287")] not in (["-ms"], ["-mm"], ["-mc"], ["-ml"]):
        sys.exit(__doc__)
    text = sys.stdin.read()
    asked = Asked(text, options)
    try:
        source, why = decompile(text, options, asked), None
    except (Unread, undo.Unread, fromcode.Unread) as error:
        source, why = "", str(error)
    except Exception as error:                  # a form nobody wrote a rule for
        source, why = "", f"not known here: {type(error).__name__} {error}"
    if why:
        print("decomp.py:", " ".join(why.split()), file=sys.stderr)
    print("compilations", asked.runs, file=sys.stderr)
    sys.stdout.write(source)
    return 1 if why else 0


if __name__ == "__main__":
    sys.exit(main())
