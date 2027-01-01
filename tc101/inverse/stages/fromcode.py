"""The code of a function and its fixups as the text visible.py writes for a state B: the input of
undo.py when only an object file is known.

    python3 fromcode.py of T.OBJ              the code text of T.OBJ's one function
    python3 fromcode.py < code.txt            its listing, as visible.py writes it

The code text has the bytes and nothing with a name:

    code version=1
    bytes 558bec...
    fixup 9 57 86 s1            place in the code, the fixup's own fields as in the object, the symbol
                                (and the displacement, when the fixup has one)
    fixup 17 49 84 self         the same, when the target is no symbol but the segment of the code itself

A `switch` with a table has the second kind: for the address of the table in the instruction, `jmp cs:[bx+T]` or
`mov bx,offset T`, and for each label in it.  In the object they are of the target method 0, a segment, with its number 1
(how & 0Bh is 0).  The word at that place in the bytes is the offset from the start of the function: the file has only one.  The
table is after the last instruction, and its bytes are among the others.  A table of values has first all the values, that
have no fixup (of a long the low words, then the high ones), and then the labels.

In the listing a table is one line at its jump: `jumptable 0:3, 1:4`, what is in BX and the block it goes to, or
`scantable 65532:9, 1:6`, the value and the block.

Symbols are numbered as they appear.  A call to the function itself has no fixup; it shows as self.  Only the routines of
the compiler's own library keep their names, N_LXMUL@ and the like (cgexpr.c:EMIT_HELPER_CALL): in a program their code
tells which they are.  With a far code model the function ends in retf; far=1 in the frame says so.

Without -O the listing is the visible B.  With -O it is that of the code after CROSS_JUMP_PASS and
ELIMINATE_REDUNDANT_LOADS, which work after B (after.md), and nothing of them is undone here."""
import re
import sys
from pathlib import Path

import visible

CONDITIONS = {0x2: "jb", 0x3: "jae", 0x4: "je", 0x5: "jne", 0x6: "jbe", 0x7: "ja", 0xC: "jl", 0xD: "jge", 0xE: "jle", 0xF: "jg"}
INVERSE = {"jl": "jge", "jge": "jl", "jg": "jle", "jle": "jg", "jb": "jae", "jae": "jb", "ja": "jbe", "jbe": "ja", "je": "jne",
           "jne": "je"}
SUMS = ("add", "or", "adc", "sbb", "and", "sub", "xor", "cmp")
SHIFTS = {2: "rcl", 3: "rcr", 4: "shl", 5: "shr", 7: "sar"}
SEGMENTS = ("es", "cs", "ss", "ds")
UNARY = {2: "not", 3: "neg", 4: "mul", 5: "imul", 6: "div", 7: "idiv"}
WORDS = (0, 6, 2, 4, 11, 10, 8, 9)              # ax cx dx bx sp bp si di, as visible.WORDS numbers them
BYTES = (0, 6, 2, 4, 1, 7, 3, 5)                # al cl dl bl ah ch dh bh
BASES = (("bx", "si"), ("bx", "di"), ("bp", "si"), ("bp", "di"), ("si",), ("di",), ("bp",), ("bx",))


class Unread(Exception):
    pass


# ---- the object: the code and its fixups, names aside
def index(data, at):
    if data[at] & 0x80:
        return (data[at] & 0x7F) << 8 | data[at + 1], at + 2
    return data[at], at + 1


def code_of(obj):
    """(code bytes, fixups): each target as the order in which it first appears"""
    at, names, segment, base, code, fixups = 0, [], 0, 0, bytearray(), []
    externals = [""]
    while at < len(obj):
        kind, size = obj[at], obj[at + 1] | obj[at + 2] << 8
        data = obj[at + 3:at + 2 + size]
        at += 3 + size
        if kind == 0x8C:
            p = 0
            while p < len(data) - 1:
                externals.append(data[p + 1:p + 1 + data[p]].decode("latin1"))
                _, p = index(data, p + 1 + data[p])
        if kind == 0xA0:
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
                        name = externals[number] if number < len(externals) else ""
                        number = name if name[:2] in ("N_", "F_") and name.endswith("@") else names.index(number)
                    target.append(number)
                if not how & 4:
                    target.append(data[p] | data[p + 1] << 8)
                    p += 2
                fixups.append((base + (where & 0x3FF), where >> 10, *target))
    return bytes(code), fixups


def tables_of(code, fixups):
    """where the tables of the switches start, after the last instruction (EMIT_SWITCH_TABLES, cgdriver.c:70).  The code
    names them in `jmp cs:[bx+T]` and in `mov bx, offset T` (emitblk.c:168, 250)"""
    starts = []
    for at in sorted(fixups):
        if starts and at >= min(starts):
            break
        if fixups[at][1] == "self" and (code[at - 3:at] == b"\x2E\xFF\xA7" or code[at - 1:at] == b"\xBB"):
            start = code[at] | code[at + 1] << 8
            if at < start < len(code):
                starts.append(start)
    return sorted(set(starts))


def write(obj):
    """the code text of an object file with one function"""
    code, fixups = code_of(obj)
    lines, order = ["code version=1", "bytes " + code.hex()], []
    for at, where, how, *rest in sorted(fixups):
        name = rest[0]
        if how & 0xB == 0 and name == 1:        # of the code itself
            lines.append(" ".join(map(str, ("fixup", at, where, how, "self", *rest[1:]))))
            continue
        if how & 0xB != 2:
            raise Unread("a fixup that is not to an external")
        if isinstance(name, int):
            if name not in order:
                order.append(name)
            name = f"s{order.index(name) + 1}"
        lines.append(" ".join(map(str, ("fixup", at, where, how, name, *rest[1:]))))
    return "\n".join(lines) + "\n"


def parse(text):
    """(the bytes, {place: (relative, symbol, displacement, "seg" or "far" or None, it is the address of a function)})"""
    code, fixups = b"", {}
    for line in text.splitlines():
        words = line.split()
        if words[:1] == ["bytes"] and len(words) == 2:
            code = bytes.fromhex(words[1])
        elif words[:1] == ["fixup"] and len(words) in (5, 6):
            at, where = int(words[1]), int(words[2])
            if where & 0xF not in (1, 2, 3, 5):
                raise Unread("a fixup that is not an offset's or a segment's")
            fixups[at] = (not where & 0x10, words[4], int(words[5]) if len(words) == 6 else 0, {2: "seg", 3: "far"}.get(where & 0xF),
                          where & 0x1F == 0x11 and int(words[3]) & 0x70 == 0x50)      # from its own segment; data, from the group of them all
        elif words and words != ["code", "version=1"]:
            raise Unread("this is no code text: " + line[:40])
    if not code:
        raise Unread("no code")
    return code, fixups


# ---- the instructions
class Code:
    """reads the 8086's instructions one after another: lines as visible.Listing.lines, and jumps"""
    def __init__(self, code, fixups):
        self.code, self.fixups, self.at = code, fixups, 0

    def byte(self):
        if self.at >= len(self.code):
            raise Unread("the code ends inside an instruction")
        self.at += 1
        return self.code[self.at - 1]

    def word(self):
        """a word; with a fixup, a symbol"""
        fixup, value = self.fixups.get(self.at), self.byte() | self.byte() << 8
        if fixup and fixup[3] == "seg":
            return "seg", fixup[1], 0
        return ("symbol", fixup[1], visible.signed(value + fixup[2])) if fixup else value

    def near(self, short):
        """where a jump or a call goes"""
        away = self.byte() if short else self.byte() | self.byte() << 8
        return self.at + ((away ^ 0x80) - 0x80 if short else visible.signed(away)) & 0xFFFF

    @staticmethod
    def register(number, wide):
        return ("register", (WORDS if wide else BYTES)[number])

    def modrm(self, wide):
        """(the operand, the middle field)"""
        first = self.byte()
        mode, low = first >> 6, first & 7
        if mode == 3:
            return self.register(low, wide), first >> 3 & 7
        registers = () if (mode, low) == (0, 6) else tuple(sorted(BASES[low], key=("bp", "bx", "si", "di").index))
        place = 0
        if mode == 1:
            place = (self.byte() ^ 0x80) - 0x80
        elif mode == 2 or not registers:
            place = self.word()
        if isinstance(place, tuple):
            return ("memory", registers, place, 0, *self.segment), first >> 3 & 7
        return ("memory", registers, None, visible.signed(place), *self.segment), first >> 3 & 7

    def number(self, wide):
        value = self.word() if wide else self.byte()
        if isinstance(value, tuple) and value[0] == "seg":
            return "segment", ("symbol", *value[1:])
        return ("offset", value) if isinstance(value, tuple) else ("number", value)

    segment = ()

    def next(self):
        """(name, operands), or (jump, where it goes)"""
        op = self.byte()
        self.segment = ()
        if op & 0xE7 == 0x26:                   # es:
            self.segment, op = (SEGMENTS[op >> 3 & 3],), self.byte()
        if op & 0xE6 == 6:
            return ("push", "pop")[op & 1], (("register", 12 + (0, 2, 3, 1)[op >> 3]),)
        if op in (0x8C, 0x8E):
            place, middle = self.modrm(1)
            both = place, ("register", 12 + (0, 2, 3, 1)[middle & 3])
            return "mov_w", both[::-1] if op & 2 else both
        if op == 0xC4:
            place, middle = self.modrm(1)
            return "les", (self.register(middle, 1), place)
        if op == 0x9A:
            fixup = self.fixups.get(self.at)
            if not fixup or fixup[3] != "far":
                raise Unread("a far call to a number")
            self.at += 4
            return "callf", (("code", ("symbol", fixup[1], 0)),)
        wide, size = op & 1, "_w" if op & 1 else "_b"
        if op < 0x40 and op & 7 < 6:
            name = SUMS[op >> 3] + size
            if op & 7 > 3:
                return name, (("register", 0), self.number(wide))
            place, middle = self.modrm(wide)
            both = place, self.register(middle, wide)
            return name, both[::-1] if op & 2 else both
        if 0x40 <= op < 0x50:
            return ("inc_w", "dec_w")[op >> 3 & 1], (self.register(op & 7, 1),)
        if 0x50 <= op < 0x60:
            return ("push", "pop")[op >> 3 & 1], (self.register(op & 7, 1),)
        if 0x70 <= op < 0x80 and op & 15 in CONDITIONS:
            return CONDITIONS[op & 15], self.near(True)
        if op in (0x80, 0x81, 0x83):
            place, middle = self.modrm(wide)
            if op == 0x83:
                return SUMS[middle] + size, (place, ("number", (self.byte() ^ 0x80) - 0x80 & 0xFFFF))
            return SUMS[middle] + size, (place, self.number(wide))
        if op in (0x84, 0x85):                  # the first of the two goes in the middle field
            place, middle = self.modrm(wide)
            return "test" + size, (self.register(middle, wide), place)
        if op == 0x87:
            place, middle = self.modrm(1)
            return "xchg", tuple(sorted((place, self.register(middle, 1))))
        if 0x88 <= op < 0x8C:
            place, middle = self.modrm(wide)
            both = place, self.register(middle, wide)
            return "mov" + size, both[::-1] if op & 2 else both
        if op == 0x8D:
            place, middle = self.modrm(1)
            return "lea", (self.register(middle, 1), place)
        if op == 0x8F:
            return "pop", (self.modrm(1)[0],)
        if 0x91 <= op < 0x98:
            return "xchg", tuple(sorted((("register", 0), self.register(op & 7, 1))))
        if op in (0x98, 0x99):
            return ("cbw", "cwd")[wide], ()
        if 0xA0 <= op < 0xA4:
            place = self.word()
            place = ("memory", (), place, 0, *self.segment) if isinstance(place, tuple) else \
                ("memory", (), None, visible.signed(place), *self.segment)
            return "mov" + size, (place, ("register", 0)) if op & 2 else (("register", 0), place)
        if op in (0xA8, 0xA9):
            return "test" + size, (("register", 0), self.number(wide))
        if 0xB0 <= op < 0xC0:
            wide = op >> 3 & 1
            return ("mov_b", "mov_w")[wide], (self.register(op & 7, wide), self.number(wide))
        if op in (0xC6, 0xC7):
            place = self.modrm(wide)[0]
            return "mov" + size, (place, self.number(wide))
        if 0xD0 <= op < 0xD4:
            place, middle = self.modrm(wide)
            if middle in SHIFTS:
                return SHIFTS[middle] + size, (place, ("register", 6) if op & 2 else ("number", 1))
        if op == 0xE8:
            if self.at in self.fixups:
                return "call", (("code", self.word()),)
            place = self.near(False)
            if place:
                raise Unread("a call to another place of the code")
            return "call", SELF
        if op == 0xE2:
            return "loop", self.near(True)
        if op in (0xE9, 0xEB):
            return "jmp", self.near(op == 0xEB)
        if op in (0xF6, 0xF7):
            place, middle = self.modrm(wide)
            if middle == 0:
                return "test" + size, (place, self.number(wide))
            if middle in UNARY:
                return UNARY[middle] + size, (place,)
        if op in (0xFE, 0xFF):
            place, middle = self.modrm(wide)
            if middle < 2:
                return ("inc", "dec")[middle] + size, (place,)
            if op == 0xFF and middle in (2, 3, 6):
                return {2: "call", 3: "callf", 6: "push"}[middle], (place,)
        raise Unread(f"an instruction not known, {op:02X}")


def frame_of(code):
    """(the frame, where the body starts, where it ends): EMIT_PROLOGUE and EMIT_EPILOGUE (emitfunc.c)"""
    at, frame = 0, {"made": 0, "locals": 0, "saved": 0}
    if code[:3] == b"\x55\x8B\xEC":
        at, frame["made"] = 3, 1
        if code[at:at + 2] == b"\x83\xEC":
            frame["locals"], at = code[at + 2], at + 3
        elif code[at:at + 2] == b"\x81\xEC":
            frame["locals"], at = code[at + 2] | code[at + 3] << 8, at + 4
        else:
            while code[at:at + 1] == b"\x4C":           # dec sp
                frame["locals"], at = frame["locals"] + 1, at + 1
    for push, bit in ((b"\x56", 0x100), (b"\x57", 0x200)):  # si and di: nothing can push them before they are saved
        if code[at:at + 1] == push:
            frame["saved"], at = frame["saved"] | bit, at + 1
    last = (b"\x5F" if frame["saved"] & 0x200 else b"") + (b"\x5E" if frame["saved"] & 0x100 else b"") + \
        (b"\x8B\xE5" if frame["locals"] else b"") + (b"\x5D" if frame["made"] else b"") + code[-1:]
    frame["far"] = int(code[-1:] == b"\xCB")
    if code[-1:] not in (b"\xC3", b"\xCB") or not code.endswith(last) or at > len(code) - len(last):
        raise Unread("the end of the code is not that of its start")
    return frame, at, len(code) - len(last)


CS, SELF = 14, (("code", ("symbol", "self", 0)),)


def listing(text, far=False):
    """the listing of a code text.  far: a line `; far` before each jump that was written as two, for with -O it could also be two"""
    code, fixups = parse(text)
    tables = tables_of(code, fixups)
    after = [*tables, len(code)]
    frame, start, end = frame_of(code[:after[0]])
    reader, found, scanned = Code(code[:end], fixups), [], None

    def words(at, count):
        if at + 2 * count > len(code):
            raise Unread("a table that is cut short")
        return [code[n] | code[n + 1] << 8 for n in range(at, at + 2 * count, 2)]

    reader.at = start
    while reader.at < end:
        at = reader.at
        if tables and code[at:at + 1] == b"\xBB" and at + 1 in fixups and fixups[at + 1][1] == "self":
            scanned = words(at + 1, 1)[0]
        if tables and code[at:at + 3] == b"\x2E\xFF\xA7" and at + 3 in fixups:       # labels, indexed by the selector
            place, = words(at + 3, 1)
            reader.at += 5
            count = (after[after.index(place) + 1] - place) // 2 if place in tables else 0
            found.append((at, "jumptable", list(enumerate(words(place, count))), reader.at))
            continue
        if scanned and (code[at:at + 3] == b"\x2E\xFF\x67" or code[at:at + 3] == b"\x2E\xFF\xA7"):
            near = code[at + 2] == 0x67         # values, and then their labels
            size = code[at + 3] if near else words(at + 3, 1)[0]
            reader.at += 4 if near else 5
            whole = after[after.index(scanned) + 1] - scanned if scanned in tables else 0
            count, wide = whole - size >> 1, 2 * size == whole
            if not wide and 3 * size != 2 * whole:
                raise Unread("a table of values that is not known")
            values = words(scanned, count)
            if not wide:
                values = [low | high << 16 for low, high in zip(values, words(scanned + 2 * count, count))]
            found.append((at, "scantable", list(zip(values, words(scanned + size, count))), reader.at))
            continue
        found.append((at, *reader.next(), reader.at))
    # `je $+5; jmp near X` is what SHRINK_JUMPS_AND_EMIT writes for `jne X` when X is too far
    aimed = [what for _, name, what, _ in found if name == "jmp" or name in INVERSE]
    lines, jumps, many, starts, n = [], {}, {}, {}, 0
    while n < len(found):
        at, name, what, after = found[n]
        starts[at] = len(lines)
        if code[at:at + 2] == b"\x44\x44":        # add sp, 2, with -G (emitblk.c:176)
            n += 1
            starts[found[n][0]] = len(lines)
            name, what = name.replace("inc", "add"), (what[0], ("number", 2))
        if name in INVERSE and n + 1 < len(found) and found[n + 1][1] == "jmp" and code[after] == 0xE9 and \
                what == found[n + 1][3] and after not in aimed:
            n += 1
            name, what = INVERSE[name], found[n][2]
            if far:
                lines.append(("; far", ()))
        if name == "push" and what == (("register", CS),) and n + 1 < len(found) and found[n + 1][1:3] == ("call", SELF):
            n += 1                              # a far call to what is in the same segment: to itself
            name, what = "callf", SELF
        if isinstance(what, int):
            jumps[len(lines)] = what
            what = None
        if name in ("jumptable", "scantable"):
            many[len(lines)] = what
        lines.append((name, what))
        n += 1
    starts[end] = len(lines)
    if any(place not in starts for place in [*jumps.values(), *(place for table in many.values() for _, place in table)]):
        raise Unread("a jump into an instruction")
    shown = visible.Listing.__new__(visible.Listing)
    shown.symbols, shown.function = {}, "self"
    out = visible.render(frame, lines, {line: starts[place] for line, place in jumps.items()}, shown.show,
                         {line: [(value, starts[place]) for value, place in table] for line, table in many.items()}).split("\n")
    functions = sorted({shown.symbols[fixup[1]] for fixup in fixups.values() if fixup[4] and fixup[1] in shown.symbols})
    if functions:
        out[1] += " functions=" + ",".join(f"s{number}" for number in functions)
    return "\n".join(out)


if __name__ == "__main__":
    try:
        if len(sys.argv) == 3 and sys.argv[1] == "of":
            sys.stdout.write(write(Path(sys.argv[2]).read_bytes()))
        elif len(sys.argv) == 1:
            sys.stdout.write(listing(sys.stdin.read()))
        else:
            sys.exit(__doc__)
    except Unread as error:
        sys.exit(f"fromcode.py: {error}")
