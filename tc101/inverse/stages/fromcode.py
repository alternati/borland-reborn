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
    real s2 0000203f            a floating constant: the bytes that are at the symbol, in the order of the file

A `switch` with a table has the second kind: for the address of the table in the instruction, `jmp cs:[bx+T]` or
`mov bx,offset T`, and for each label in it.  In the object they are of the target method 0, a segment, with its number 1
(how & 0Bh is 0).  The word at that place in the bytes is the offset from the start of the function: the file has only one.  The
table is after the last instruction, and its bytes are among the others.  A table of values has first all the values, that
have no fixup (of a long the low words, then the high ones), and then the labels.

One function of several in an object gives the same text as it would alone.  A variable, a string or a function of the
same file is written as one of another file: the fixup gets the target method 2 and the symbol, and the word in the bytes is what
is added to the symbol.  A near call to another function of the file has no fixup in the object; here it has one, `fixup 9 33 86 s1`,
and 0 in the bytes.  With a far code model TCC calls a function defined before in the same file with `push cs` and a near call
(any other with a far one), so `0e e8 0000` with that fixup says that s1 is defined before; `defined=s1` in the listing.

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

import reals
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


# the emulator's fixups, on the bytes of an 8087 instruction (asmcode.c:453): on the FWAIT in front, by the segment of
# the operand, and on the byte of the segment itself
EMULATED = {None: ("FIDRQQ", None), "ds": ("FIARQQ", "FJARQQ"), "es": ("FIERQQ", None), "ss": ("FISRQQ", "FJSRQQ"),
            "cs": ("FICRQQ", "FJCRQQ")}
WAIT = "FIWRQQ"
EMULATOR = {WAIT, *(name for pair in EMULATED.values() for name in pair if name)}
SIZES = {0xD8: "_flt", 0xDC: "_dbl"}
REALS = ("fadd", "fmul", None, "fcomp", "fsub", "fsubr", "fdiv", "fdivr")
MOVES = {(0xD9, 0): "fld_flt", (0xD9, 2): "fst_flt", (0xD9, 3): "fstp_flt", (0xDD, 0): "fld_dbl", (0xDD, 2): "fst_dbl",
         (0xDD, 3): "fstp_dbl", (0xDB, 5): "fld_ldbl", (0xDB, 7): "fstp_ldbl", (0xDF, 0): "fild_w", (0xDB, 0): "fild_dw",
         (0xDF, 5): "fild_qw", (0xDF, 3): "fistp_w", (0xDB, 3): "fistp_dw", (0xDF, 7): "fistp_qw", (0xDD, 7): "fstsw"}
ON_STACK = {0xC1DE: "faddp", 0xE9DE: "fsubp", 0xE1DE: "fsubrp", 0xC9DE: "fmulp", 0xF9DE: "fdivp", 0xF1DE: "fdivrp",
            0xD9DE: "fcompp", 0xE0D9: "fchs", 0xE1D9: "fabs", 0xEED9: "fldz", 0xE8D9: "fld1", 0xE4D9: "ftst", 0xC9D9: "fxch"}


class Unread(Exception):
    pass


# ---- the object: the code and its fixups, names aside
def index(data, at):
    if data[at] & 0x80:
        return (data[at] & 0x7F) << 8 | data[at + 1], at + 2
    return data[at], at + 1


def code_of(obj, named=False):
    """(code bytes, fixups): each target as the order in which it first appears, or with its name"""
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
                        name = externals[number] if number < len(externals) else ""
                        if number not in names:
                            names.append(number)
                        number = name if name[:2] in ("N_", "F_") and name.endswith("@") or name in EMULATOR else ("E", name) if named else names.index(number)
                    target.append(number)
                if not how & 4:
                    target.append(data[p] | data[p + 1] << 8)
                    p += 2
                fixups.append((base + (where & 0x3FF), where >> 10, *target))
    return bytes(code), fixups


def publics_of(obj, of=1):
    """{place: name} of what has a name in the segment of that number: 1, the code; 3, _BSS"""
    at, out = 0, {}
    while at < len(obj):
        kind, size = obj[at], obj[at + 1] | obj[at + 2] << 8
        data = obj[at + 3:at + 2 + size]
        at += 3 + size
        if kind == 0x90:
            _, p = index(data, 0)
            segment, p = index(data, p)
            while segment == of and p < len(data):
                name = data[p + 1:p + 1 + data[p]].decode("latin1")
                p += 1 + data[p]
                out[data[p] | data[p + 1] << 8] = name
                _, p = index(data, p + 2)
    return out


def calls_of(code, fixups):
    """[(where the word is, where it goes)] of the near calls of a function that have no fixup"""
    known = {at: (0, "self" if how & 0xB == 0 and number == 1 else number if number in EMULATOR else "", 0, {2: "seg", 3: "far"}.get(where & 0xF), False)
             for at, where, how, number, *_ in fixups}
    reader, out, end = Code(code, known), [], min([*tables_of(code, known), len(code)])
    reader.told = out
    try:
        while reader.at < end:
            jump = code[reader.at:reader.at + 3]
            if jump in (b"\x2E\xFF\x67", b"\x2E\xFF\xA7"):        # a switch
                reader.at += 4 if jump[2] == 0x67 else 5
            elif jump[0] in (0xC3, 0xCB):
                reader.at += 1
            else:
                reader.next()
    except Unread:
        pass                                    # listing() will not read it either
    return out


def part_of(code, fixups, start, end, place):
    """the code and the fixups of the function from start to end, as if all the rest were of other files"""
    out, mine, latest = [], bytearray(code[start:end]), {}
    for at, where, how, number, *rest in sorted(fixups):
        if not start <= at < end:
            continue
        if how & 0xB:
            out.append((at - start, where, how, number, *rest))
            continue
        word, segment = code[at] | code[at + 1] << 8, where & 0xF == 2
        if segment:                             # of what: in `mov [p+2], seg f` that of the offset before it, elsewhere that of the next one
            word = latest.get(number, 0)
            if 0xC7 not in code[at - 4:at - 1]:
                word = next((code[place] | code[place + 1] << 8 for place, where, how, other, *_ in sorted(fixups)
                             if at < place < end and how & 0xB == 0 and other == number and where & 0xF == 1), word)
        latest[number] = word
        if number == 1 and start <= word < end:
            key, more = None, word - start      # a table of this function, or itself
        else:
            key, more = place(number, word, at)
        mine[at - start:at - start + 2] = (0 if segment else more & 0xFFFF).to_bytes(2, "little")
        out.append((at - start, where, how, number, *rest) if key is None else (at - start, where, how | 2, key, *rest))
    for at, goes in calls_of(bytes(mine), out):
        if goes:
            mine[at:at + 2] = bytes(2)
            out.append((at, 33, 86, place(1, goes + start & 0xFFFF, at + start)[0]))
    return bytes(mine), out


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


def constants_of(obj, code, fixups):
    """{place in the code: the bytes} of each operand of the 8087 that is a constant: it is among the initialized data, has no name, and
    nothing but the 8087 reads it (EMIT_FLOAT_CONSTANT, saveregs.c:264)"""
    at, data, named = 0, bytearray(), publics_of(obj, 2)
    while at < len(obj):
        kind, size = obj[at], obj[at + 1] | obj[at + 2] << 8
        if kind == 0xA0:
            segment, p = index(obj, at + 3)
            if segment == 2:
                base, body = obj[p] | obj[p + 1] << 8, obj[p + 2:at + 2 + size]
                data[len(data):] = bytes(max(0, base - len(data)))
                data[base:base + len(body)] = body
        at += 3 + size
    found, others = {}, set()
    for at, where, how, number, *_ in fixups:
        if how & 0xB or number != 2:
            continue
        word = code[at] | code[at + 1] << 8
        op, second = code[at - 2:at]
        name = ""
        if second & 0xC7 == 6 and 0xD8 <= op < 0xE0 and code[at - 3] in (0x9B, 0x2E, 0x26, 0x36, 0x3E) and where & 0xF == 1:
            middle = second >> 3 & 7
            name = REALS[middle] and REALS[middle] + SIZES[op] if op in SIZES else MOVES.get((op, middle), "")
        count = {"flt": 4, "dbl": 8, "ldbl": 10}.get((name or "").partition("_")[2])
        if count and name[:3] != "fst" and word not in named and word + count <= len(data):
            found[at] = word, count
        else:
            others.add(word)
    return {at: bytes(data[word:word + count]) for at, (word, count) in found.items() if word not in others}


def place_in(obj):
    """what write() says of a place in the file's own data when nobody else knows better: in _BSS, the variable with a
    name that is there or before it; elsewhere each place is one of its own, for among the initialized data are the
    strings and the floating constants, which have no name"""
    starts = sorted(publics_of(obj, 3))

    def place(segment, word, at):
        start = max((start for start in starts if start <= word), default=word) if segment == 3 else word
        return (segment, start), word - start

    return place


def write(obj, part=None, place=None, told=None):
    """the code text of a function of an object file: the one from part[0] to part[1], or the last with a name.
    place(segment, word, at), or place_in(): (what is there in this file, whatever names it, and how far the word is from it), at is where the code names it; told gets {name in the
    text: what it is}, of an external ("E", its name)"""
    code, fixups = code_of(obj, told is not None)
    start, reals = part[0] if part else max(publics_of(obj), default=0), {}
    if any(rest[0] in EMULATOR for _, _, _, *rest in fixups):
        reals = {at - start: value.hex() for at, value in constants_of(obj, code, fixups).items()}
    values = []
    if part or max(publics_of(obj), default=0) or any(rest[0] in EMULATOR for _, _, _, *rest in fixups):
        code, fixups = part_of(code, fixups, *(part or (max(publics_of(obj), default=0), len(code))), place or place_in(obj))
    lines, order = ["code version=1", "bytes " + code.hex()], []
    for at, where, how, *rest in sorted(fixups):
        name = rest[0]
        if how & 0xB == 0 and name == 1:        # of the code itself
            lines.append(" ".join(map(str, ("fixup", at, where, how, "self", *rest[1:]))))
            continue
        if how & 0xB != 2:
            raise Unread("a fixup that is not to an external")
        if not isinstance(name, str):
            if name not in order:
                order.append(name)
            key, name = name, f"s{order.index(name) + 1}"
            if at in reals and key[0] != "data" and (name, reals[at]) not in values:     # told to be one of the file's variables, it is none
                values.append((name, reals[at]))
        lines.append(" ".join(map(str, ("fixup", at, where, how, name, *rest[1:]))))
    if told is not None:
        told.update((f"s{n}", key) for n, key in enumerate(order, 1))
    return "\n".join([*lines, *(f"real {name} {value}" for name, value in values)]) + "\n"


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
            if words[4] in EMULATOR and len(words) == 6:
                raise Unread("a fixup of the emulator with a displacement")
            fixups[at] = (not where & 0x10, words[4], int(words[5]) if len(words) == 6 else 0, {2: "seg", 3: "far"}.get(where & 0xF),
                          where & 0x1F == 0x11 and int(words[3]) & 0x70 == 0x50)      # from its own segment; data, from the group of them all
        elif words and words != ["code", "version=1"] and words[0] != "real":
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

    segment, told = (), None                     # told: the near calls without a fixup, for calls_of

    def named(self, at):
        """the emulator's symbol of the fixup there, if it has one"""
        fixup = self.fixups.get(at)
        return fixup[1] if fixup and fixup[1] in EMULATOR else None

    def floating(self):
        """an instruction of the 8087, behind the FWAIT that is in front of each"""
        name, at, segment = self.named(self.at - 1), self.at, None
        op = self.byte()
        if op & 0xE7 == 0x26:
            segment = SEGMENTS[op >> 3 & 3]
            self.segment, op = (segment,), self.byte()
        if not name:
            raise Unread("an instruction of the 8087 without the emulator's fixup")
        if (name, self.named(at)) != EMULATED[segment]:
            raise Unread("a fixup of the emulator that is not this instruction's")
        if not 0xD8 <= op < 0xE0:
            raise Unread(f"an instruction not known, 9B {op:02X}")
        second = self.code[self.at] if self.at < len(self.code) else 0
        if second >= 0xC0:
            self.at += 1
            if op | second << 8 in ON_STACK:
                return ON_STACK[op | second << 8], ()
            if (op, second) == (0xDF, 0xE0):    # with -f287
                return "fstsw", (("register", 0),)
            for first, low, what in ((0xD9, 0xC0, "fld_st"), (0xDD, 0xD0, "fst_st"), (0xDD, 0xD8, "fstp_st")):
                if op == first and second & 0xF8 == low:
                    return what, (("number", second & 7),)
            raise Unread(f"an instruction not known, {op:02X} {second:02X}")
        place, middle = self.modrm(1)
        what = REALS[middle] and REALS[middle] + SIZES[op] if op in SIZES else MOVES.get((op, middle))
        if not what:
            raise Unread(f"an instruction not known, {op:02X} /{middle}")
        return what, (place,)

    def next(self):
        """(name, operands), or (jump, where it goes)"""
        op = self.byte()
        self.segment = ()
        if op == 0x90 and self.named(self.at - 1) == WAIT and self.byte() == 0x9B:
            return "fwait", ()
        if op == 0x9B:
            return self.floating()
        if op == 0x9E:
            return "sahf", ()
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
            if self.told is not None:
                self.told.append((self.at - 2, place))
            elif place:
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


def listing(text, far=False, settle=True):
    """the listing of a code text.  settle: with what the constants of floating
    point are, and each FWAIT where its store is (reals.py) and not where TCC put it; without, it is as visible.py writes it.  far: a line `; far` before each jump that was written as two, for with -O it could also be two"""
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
    lines, jumps, many, starts, n, defined = [], {}, {}, {}, 0, set()

    def near_function(n):
        """the function whose offset goes with a segment: the nearest one named, which goes to memory before it and elsewhere behind"""
        first = 1 if found[n][2][0][0] == "memory" else -1
        for m in sorted(range(max(0, n - 6), min(len(found), n + 7)), key=lambda m: (abs(m - n), first * m)):
            for part in found[m][2] if isinstance(found[m][2], tuple) else ():
                if part[0] == "offset" and part[1][1] in functions:
                    return part[1][1]
        raise Unread("CS, and no function that it is of")

    functions = {fixup[1] for fixup in fixups.values() if fixup[4]}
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
        elif name == "push" and what == (("register", CS),) and n + 1 < len(found) and found[n + 1][1] == "call" and \
                found[n + 1][2][0][0] == "code" and code[found[n + 1][0]] == 0xE8:
            n += 1                              # to one that is defined before
            name, what = "callf", found[n][2]
            defined.add(what[0][1][1])
        if isinstance(what, int):
            jumps[len(lines)] = what
            what = None
        if name in ("jumptable", "scantable"):
            many[len(lines)] = what
        elif isinstance(what, tuple) and ("register", CS) in what:      # the segment of one that is defined before
            one = near_function(n)
            defined.add(one)
            segment = "segment", ("symbol", one, 0)
            if name == "push":
                lines.append(("mov_w", (("register", 0), segment)))
                what = (("register", 0),)
            else:
                what = tuple(segment if part == ("register", CS) else part for part in what)
        lines.append((name, what))
        n += 1
    starts[end] = len(lines)
    if any(place not in starts for place in [*jumps.values(), *(place for table in many.values() for _, place in table)]):
        raise Unread("a jump into an instruction")
    shown = visible.Listing.__new__(visible.Listing)
    shown.symbols, shown.function = {}, "self"
    if defined:                                 # the segment from CS shows a name before its fixup: the numbers are those of the text
        shown.symbols = {fixup[1]: int(fixup[1][1:]) for _, fixup in sorted(fixups.items()) if fixup[1][0] == "s" and fixup[1][1:].isdigit()}
    out = visible.render(frame, lines, {line: starts[place] for line, place in jumps.items()}, shown.show,
                         {line: [(value, starts[place]) for value, place in table] for line, table in many.items()}).split("\n")
    values = [line.split()[1:] for line in text.splitlines() if line[:5] == "real "]
    if values and settle:
        out[1] += " reals=" + ",".join(f"s{shown.symbols[name]}:{value}" for name, value in values if name in shown.symbols)
    functions = sorted({shown.symbols[one] for one in functions if one in shown.symbols})
    if functions:
        out[1] += " functions=" + ",".join(f"s{number}" for number in functions)
    if defined:
        out[1] += " defined=" + ",".join(f"s{number}" for number in sorted(shown.symbols[one] for one in defined))
    return "\n".join(reals.settled(out) if settle and any(line == "  fwait" for line in out) else out)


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
