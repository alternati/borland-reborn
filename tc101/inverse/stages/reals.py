"""The 8087, undone: what undo.py does with its instructions.

The 8087 has a stack, and TCC keeps every floating value there (PUSH_EVAL_STACK, regalloc.c).  So each instruction says which value
it takes: what came last, or the one below.  The Reader follows that stack (`Reals`), and the Writer makes the ops again (`Ops`).

Before that `prepare` joins the instructions that one op gives:

    fcomp, fstsw, fwait, mov ax, sahf      fcomp; the jump after fcompp is the other way round (REMAP_JUMP_KIND), and it is turned
    add sp,-8; fstp [bp-n]; fwait          rpush: a floating argument (PUSH_FLOAT_ARGUMENT, saveregs.c)
    mov [T],ax; fild [T]                   rint: a whole number made floating, through the function's one temporary (FLOAT_TEMP_NODE)
    fstp_ldbl [bp-n] ... fld_ldbl [bp-n]   rsave, rback: the value waits in the frame, for a call loses the 8087's stack

and finds which calls give a floating value: nothing in a call says so, but what comes next needs one more on the stack."""
from items import Node

AX, DX, BX, CX = 0, 2, 4, 6
BYTES = {"flt": 4, "dbl": 8, "ldbl": 10}
KIND = {"flt": 9, "dbl": 10, "ldbl": 11}                # TK_FLOAT, TK_DOUBLE, TK_LDOUBLE
NAMES = {9: "float", 10: "double", 11: "long double"}
TWO = ("fadd", "fsub", "fsubr", "fmul", "fdiv", "fdivr")
TURNED = {"FSUB": "FSUBR", "FSUBR": "FSUB", "FDIV": "FDIVR", "FDIVR": "FDIV", "FADD": "FADD", "FMUL": "FMUL"}
OPS = set(TURNED)
MIRRORED = {"jb": "ja", "ja": "jb", "jbe": "jae", "jae": "jbe"}
READS = {"fld", "fadd", "fsub", "fsubr", "fmul", "fdiv", "fdivr", "fcomp"}      # what they have in memory is only read
WRITES = {"fst", "fstp"}
ALONE = {"rint", "rpush", "rsave", "rback"}             # the lines of this file
KINDS = {"RCONST", "RINT", "RCMP", "FTOL", "RPOST", "RDUP", "RARG", "RNEG"} | OPS
# what each takes from the stack, and what it leaves there
STACK = {"fld": (0, 1), "fldz": (0, 1), "fld1": (0, 1), "rint": (0, 1), "rback": (0, 1), "fldst": (1, 2), "fchs": (1, 1), "fst": (1, 1),
         "fstp": (1, 0), "fcomp": (1, 0), "fcompp": (2, 0), "rpush": (1, 0), "rsave": (1, 0), "fild": (0, 1),
         **{name: (1, 1) for name in TWO}, **{name + "p": (2, 1) for name in TWO}}


class Unread(Exception):
    """an instruction or a use of one this program does not know"""


def is_real(line):
    return line.name in STACK


def bytes_of(size):
    return BYTES.get(size) or {"b": 1, "w": 2}.get(size, 4)


def converts(line):
    """N_FTOL@ makes the value on the stack a long"""
    return line.name in ("call", "callf") and isinstance(line.operands[0], tuple) and line.operands[0][1][1:].upper() == "_FTOL@"


def in_memory(line, place=None):
    """its operand, if it is one in memory: at this place, when it is given"""
    one = line.operands[0] if line.operands else None
    return one if hasattr(one, "registers") and (place is None or one.key() == place) else None


def stack_moved(line):
    """by how many bytes `add sp, n` moves SP, or None"""
    if line.name != "add" or getattr(line.operands[0], "number", None) != 11 or not isinstance(line.operands[1], int):
        return None
    return (line.operands[1] ^ 0x8000) - 0x8000


# ---------------------------------------------------------------- the lines
def prepare(blocks, Line, frame):
    """the lines of the 8087 as the Reader wants them.  In frame: reals, the constants; scratch, the temporary; spills, where values wait"""
    frame["reals"] = {tuple(one.split(":"))[0] + "/" + str(len(one.split(":")[1]) // 2): one.split(":")[1]
                      for one in frame.get("reals", "").split(",") if one}
    if not any(is_real(line) or converts(line) for block in blocks for line in block):
        return
    frame["floating"], scratch = True, {}
    for b, block in enumerate(blocks):
        out, turn = [], False
        n = 0
        while n < len(block):
            line = block[n]
            n += 1
            after = block[n:n + 5]
            if line.name == "fst" and line.size == "st" or line.name == "fld" and line.size == "st" or line.name == "fstp" and line.size == "st":
                line.name, line.size = line.name + "st", "w"
            if line.name in ("fcomp", "fcompp"):
                names = [one.name for one in after]
                if names[:1] != ["fstsw"]:
                    raise Unread(f"{line.name} in block {b + 1}: expected FSTSW after it")
                place = after[0].operands[0]
                n += 1
                if names[1:2] == ["fwait"]:
                    n, after = n + 1, after[:1] + after[2:]
                if hasattr(place, "registers"):
                    if [one.name for one in after[1:3]] != ["mov", "sahf"] or not in_second(after[1], place):
                        raise Unread(f"{line.name} in block {b + 1}: expected the flags in AX and SAHF after FSTSW")
                    scratch[place.key()] = max(2, scratch.get(place.key(), 0))
                    n += 2
                else:
                    frame["f287"] = True
                    if [one.name for one in after[1:2]] != ["sahf"]:
                        raise Unread(f"{line.name} in block {b + 1}: expected SAHF after FSTSW")
                    n += 1
                line.extra = line.extra | {AX}
                turn = line.name == "fcompp" and not (out and out[-1].name == "fld" and out[-1].size == "ldbl" and is_spill(blocks, out[-1]))
            elif line.name == "fild":
                place = line.operands[0].key()
                count = {"w": 2, "dw": 4, "qw": 8}[line.size]
                how, zeros = {"w": "w", "dw": "d", "qw": "q"}[line.size], []
                while count > 2 and out and len(zeros) < (1 if count == 4 else 2) and of_scratch(out[-1], place) and out[-1].operands[1] == 0 \
                        and isinstance(out[-1].operands[1], int) and out[-1].operands[0].place > place[2]:
                    zeros.append(out.pop())
                if count == 4 and zeros:
                    how = "u"
                elif count == 8 and len(zeros) != 2:
                    raise Unread(f"fild_qw in block {b + 1}: expected two words of 0 above the long")
                if how in "wu":
                    if not out or not of_scratch(out[-1], place):
                        raise Unread(f"fild in block {b + 1}: expected a word stored in its place before it")
                    line.operands = [out.pop().operands[1]]
                line.name, line.size, line.whole = "rint", "w" if how in "wu" else "d", how
                scratch[place] = max(count, scratch.get(place, 0))
            elif line.name == "add" and (stack_moved(line) or 0) < 0 and [one.name for one in after[:1]] == ["fstp"] \
                    and BYTES.get(after[0].size) == -stack_moved(line):
                n += 1 + (len(after) > 1 and after[1].name == "fwait")
                line.name, line.size, line.operands = "rpush", after[0].size, []
            if line.name in ("fst", "fstp") or line.name == "fld" and line.size == "ldbl":
                line.wait = waits(block[n:])
                if line.wait is True:
                    line.ended = block[n].ended
                    n += 1
            elif is_real(line) and n < len(block) and block[n].name == "fwait":
                line.ended = block[n].ended
                n += 1
            if line.jump and turn:
                line.name = MIRRORED.get(line.name, line.name)
            out.append(line)
        block[:] = out
    if len(scratch) > 1:
        raise Unread("two temporaries of the 8087, and TCC makes one")
    for key, size in scratch.items():
        if key[0] != ("bp",):
            raise Unread("the 8087's temporary is not in the frame")
        frame["scratch"] = key[2], size
    spilled(blocks, frame)
    mark_calls(blocks, frame)


ENDED = "  fwait ; end"


def settled(lines):
    """The lines of a listing, with each FWAIT where it was made: it waits until an instruction has to do with memory or with SP
    (emitinsn.c:307), or the block ends (emitblk.c:390).  If it came before one that has not, a block ended there: ENDED.
    (MOV of an offset is an LEA sometimes, and that has)"""
    out, start = [], 0
    for n, line in enumerate(lines):
        if line.startswith("block"):
            start = len(out) + 1
        elif line == "  fwait":
            after = next((after.split() if after[:2] == "  " else ["jmp"] for after in lines[n + 1:] if after.strip()[:1] != ";"), ["jmp"])
            rest = " ".join(after[1:])
            wanted = "[" in rest or "offset" in rest or "sp" in rest.replace(",", "").split() or after[0][0] in "fj" or after[0] == "sahf" or after[0].startswith(("call", "scan")) \
                or after[0] in ("leave", "pop", "push", "iret", "ret", "retf", "loop")
            made = next((m for m in range(len(out) - 1, start - 1, -1) if out[m][:3] == "  f"), len(out) - 1)
            out.insert(made + 1, line if wanted else ENDED)
            continue
        out.append(line)
    return out


def cut(blocks):
    """the blocks, and a new one after each line that ended one"""
    out, moved = [], {}
    for n, block in enumerate(blocks):
        moved[n] = len(out)
        out.append([])
        for line in block:
            out[-1].append(line)
            if line.ended and line is not block[-1]:
                out.append([])
    for line in (line for block in out for line in block):
        if line.name in ("jumptable", "scantable"):
            line.operands = [(value, moved[goes]) for value, goes in line.operands]
        elif line.jump or line.name == "loop":
            line.operands = [moved[line.operands[0]]]
    return out


def floats(line):
    return line.name in STACK or line.name in ("fstsw", "fwait")


def waits(lines):
    """is there an FWAIT after a store: yes, no, or None, when another instruction of the 8087 made it unnecessary"""
    for line in lines:
        if line.name == "fwait":
            return True
        if floats(line):
            return None
        if line.name in ("call", "callf", "pop") or line.jump or line.name != "lea" and any(hasattr(one, "registers") or getattr(one, "number", 0) == 11
                                                                                           for one in line.operands):
            return False
    return False


def in_second(line, place):
    return len(line.operands) == 2 and hasattr(line.operands[1], "registers") and line.operands[1].key() == place.key()


def of_scratch(line, place):
    """it stores a word of what starts at that place"""
    one = in_memory(line)
    return line.name == "mov" and line.size == "w" and one and one.key()[:2] == place[:2] and 0 <= one.place - place[2] < 8


def is_spill(blocks, line):
    """only the 8087 reads and writes that place of the frame, with its 80 bits, each time once"""
    place = in_memory(line)
    if not place or place.registers != ("bp",) or place.place > 0:
        return False
    uses = [one for block in blocks for one in block if any(hasattr(operand, "registers") and operand.key() == place.key() for operand in one.operands)]
    return all(one.name in ("fld", "fstp") and one.size == "ldbl" for one in uses) \
        and [one.name for one in uses] == ["fstp", "fld"] * (len(uses) // 2)


def spilled(blocks, frame):
    """the values that wait in the frame while a call is made (regalloc.c): stored, and loaded once after it"""
    found, spills = {}, set()
    for b, block in enumerate(blocks):
        for i, line in enumerate(block):
            if line.name in ("fstp", "fld") and line.size == "ldbl" and is_spill(blocks, line):
                found.setdefault(line.operands[0].key(), []).append((b, i, line))
    for key, uses in found.items():
        pairs = list(zip(uses[::2], uses[1::2]))
        if all(one[2].wait is not True and any(line.name in ("call", "callf") for b in range(one[0], two[0] + 1)
                                               for line in blocks[b][one[1] if b == one[0] else 0:two[1] if b == two[0] else None]) for one, two in pairs):
            spills.add(key[2])
            for one, two in pairs:
                one[2].name, two[2].name = "rsave", "rback"
                for line in (one[2], two[2]):
                    line.operands, line.size, line.whole = [], "w", key[2]
    frame["spills"] = sorted(spills, reverse=True)


def mark_calls(blocks, frame):
    """which calls give a floating value: the one before an instruction that takes more than the stack has.  And the function gives one
    if something is on the stack at its end (EMIT_RETURN: FPU_ARG)"""
    last = len(blocks) - 1

    def plain(line):
        return line.name in ("call", "callf") and not line.real and not (isinstance(line.operands[0], tuple) and line.operands[0][1][-1:] == "@")

    def taken(line):
        return STACK.get(line.name) or ((1, 0) if converts(line) else (0, 1) if line.real else (0, 0))

    def following(b):
        block = blocks[b]
        if b == last:
            return []
        if block and block[-1].name == "jmp":
            return block[-1].targets()
        return [*(block[-1].targets() if block else []), b + 1]

    def last_call(b, i, seen=()):
        """the latest calls, on each way, that could give what is missing"""
        for n in range(i - 1, -1, -1):
            if plain(blocks[b][n]):
                return [blocks[b][n]]
        before = [c for c in range(last) if b in following(c) and c not in seen]
        return [line for c in before for line in last_call(c, len(blocks[c]), (*seen, b))]

    def mark(calls):
        if not calls:
            return False
        for call in calls:
            names = {call.operands[0]} if isinstance(call.operands[0], tuple) else ()
            for block in blocks:
                for line in block:
                    if line is call or line.name in ("call", "callf") and isinstance(line.operands[0], tuple) and line.operands[0] in names:
                        line.real = "value"
        return True

    while True:
        depth, work, again = {0: 0}, [0], False
        while not again:
            if not work:                        # code that nobody comes to
                work = [b for b in range(last) if b not in depth][:1]
                if not work:
                    break
                depth[work[0]] = 0
            b = work.pop(0)
            now = depth[b]
            for i, line in enumerate(blocks[b]):
                needs, leaves = taken(line)
                if now < needs:
                    if not mark(last_call(b, i)):
                        raise Unread(f"{line.name} in block {b + 1}: expected {needs} on the stack of the 8087, and it has {now}")
                    again = True
                    break
                now += leaves - needs
            if again:
                break
            for c in following(b):
                if c == last and now > 1:
                    raise Unread("the function ends with two values on the stack of the 8087")
                if c not in depth:
                    depth[c] = now
                    work.append(c)
                elif depth[c] != now:
                    less = [n for n in range(last) if c in following(n) and n in depth]
                    if now < depth[c]:
                        found = last_call(b, len(blocks[b]))
                    else:
                        found = [line for n in less if n != b for line in last_call(n, len(blocks[n]))]
                    if not mark(found[:1]):
                        raise Unread(f"block {c + 1}: two ways come to it with another stack of the 8087")
                    again = True
                    break
        if not again:
            break
    frame["real"] = bool(depth.get(last))
    for b, block in enumerate(blocks):          # a value that nobody uses goes at once: the FSTP is the call's (emitblk.c)
        for i in range(len(block) - 2, -1, -1):
            if block[i].real == "value" and block[i + 1].name == "fstpst":
                block[i].real = "unused"
                del block[i + 1]
        if frame["real"] and block and block[-1].name == "jmp" and block[-1].operands[0] == last:
            block[-1].real = "return"


STACK["fstpst"] = 1, 0


def join_ints(blocks, frame):
    """a long made floating: its two words were joined (longs.py) in the store that is before FILD"""
    if "scratch" not in frame:
        return
    place = frame["scratch"][0]
    frame["known"].pop(place, None)
    for b, block in enumerate(blocks):
        for i in range(len(block) - 1, -1, -1):
            line = block[i]
            if line.name != "rint" or line.whole not in ("d", "q") or not in_memory(line):
                continue
            made = next((n for n in range(i - 1, -1, -1) if block[n].name == "mov" and in_memory(block[n], line.operands[0].key())), None)
            if made is None or block[made].size != "d":
                raise Unread(f"fild in block {b + 1}: expected a long in the 8087's temporary, and has two words apart")
            line.operands, line.how = [block[made].operands[1]], {n - 1: how for n, how in block[made].how.items() if n}
            line.extra = line.extra | block[made].extra
            del block[made]


# ---------------------------------------------------------------- reading
class Reals:
    """the part of undo.Reader that follows the stack of the 8087: self.reals has its values, the top one last"""
    def real(self, node, time=None):
        node.time = self.time if time is None else time
        self.reals.append(node)
        return node

    def taken_real(self):
        if not self.reals:
            raise Unread(f"{self.now.name} in block {self.b + 1}: expected a value on the stack of the 8087")
        return self.reals.pop()

    def read_real(self, operand, size):
        """an operand in memory: a constant, or a variable"""
        if not operand.registers and isinstance(operand.symbol, str) and not operand.place:
            value = self.frame["reals"].get(f"{operand.symbol}/{BYTES[size]}")
            if value:
                return Node("RCONST", size, value=value)
        node = self.operand(operand, size)
        node.time = node.when() and node.when()[0]
        return node

    def do_fld(self, line, size, operand):
        self.real(self.read_real(operand, size))

    def do_fldz(self, line, size):
        self.real(Node("RCONST", "flt", value="0"))

    def do_fld1(self, line, size):
        self.real(Node("RCONST", "flt", value="1"))

    def do_rint(self, line, size, operand):
        value = self.operand(operand, size, required=True) if size == "d" else self.through(self.operand(operand, size), operand, "r")
        self.real(Node("RINT", "r", value, whole=line.whole))

    def do_fchs(self, line, size):
        self.real(Node("RNEG", "r", self.taken_real()))

    def two_reals(self, line, size, *operands):
        name = line.name.upper()
        if operands:
            last = self.read_real(operands[0], size)
            first = self.taken_real()
        else:                                   # fsubp: the one below less the top one
            name = name[:-1]
            last, first = self.taken_real(), self.taken_real()
            if last.time < first.time:          # the top one is older: it waited in the frame
                last, first, name = first, last, TURNED[name]
        self.real(Node(name, "r", first, last))

    do_fadd = do_fsub = do_fsubr = do_fmul = do_fdiv = do_fdivr = two_reals
    do_faddp = do_fsubp = do_fsubrp = do_fmulp = do_fdivp = do_fdivrp = two_reals

    def do_rsave(self, line, size):
        self.saved[line.whole] = self.taken_real()

    def do_rback(self, line, size):
        node = self.saved.pop(line.whole, None)
        if node is None:
            raise Unread(f"fld_ldbl in block {self.b + 1}: expected a value that waits there")
        self.reals.append(node)

    def do_fldst(self, line, size, number):
        if number != 0 or not self.reals:
            raise Unread(f"fld st({number}) in block {self.b + 1}")
        self.real(Node("RDUP", "r", value=id(self.reals[-1])))

    def set_real(self, line, size, operand, value):
        """a store.  Without FWAIT after it, it is `x += y` done in place (EMIT_FPU_OP_ON_OPERAND, saveregs.c) or the one of x++"""
        place = self.operand(operand, size, define=True)
        if value.kind in ("FADD", "FSUB") and value.kids[0].kind == "RDUP" and value.kids[1].kind == "RCONST" and value.kids[1].value == "1" \
                and self.reals and id(self.reals[-1]) == value.kids[0].value and line.name == "fstp":
            old = self.reals.pop()
            self.joined_variable(old, place)
            return self.real(Node("RPOST", size, old, place, op=value.kind), old.time)
        if value.kind == "RDUP" and self.reals and id(self.reals[-1]) == value.value and line.name == "fstp":
            value = self.reals.pop()            # there is no FST of 10 bytes: the value is made twice
            node = Node("SET", size, place, value)
            node.time, node.waits = self.time, line.wait is not False
            self.reals.append(node)
            return None
        if line.wait is not True and value.kind in OPS and place.kind == "VAR":
            first, last = value.kids
            if last.kind == "VAR" and last.place == place.place and getattr(last, "offset", 0) == getattr(place, "offset", 0) and last.size == size:
                self.joined_variable(last, place)
                node = Node("OPSET", size, place, first, op=TURNED[value.kind], key=operand.key())
                node.time = self.time
                return node
        node = Node("SET", size, place, value)
        node.time, node.waits = self.time, line.wait is not False
        return node

    def joined_variable(self, one, other):
        """what is read and what is written is one variable"""
        if one.kind == other.kind == "VAR" and one.place[0] == "frame":
            self.same.append((one.unit, other.unit))

    def do_fstp(self, line, size, operand):
        node = self.set_real(line, size, operand, self.taken_real())
        if node and node.kind != "RPOST":
            self.root(node)

    def do_fst(self, line, size, operand):
        self.reals.append(self.set_real(line, size, operand, self.taken_real()))

    def do_fstpst(self, line, size, number):
        if number != 0:
            raise Unread(f"fstp st({number}) in block {self.b + 1}")
        self.root(self.taken_real())

    def do_fcomp(self, line, size, *operands):
        if operands:
            last = self.read_real(operands[0], size)
            first = self.taken_real()
        else:
            last, first = self.taken_real(), self.taken_real()
            if last.time < first.time:
                last, first = first, last
        self.lose(AX)
        self.root(Node("RCMP", "r", first, last))

    do_fcompp = do_fcomp

    def do_rpush(self, line, size):
        value = self.taken_real()
        node = Node("RARG", size, value)
        self.pushed_at[id(node)] = self.time
        self.stack.append((node, None, self.time))

    def lose(self, *homes):
        """what these registers had is gone"""
        for r in homes:
            old = self.held.pop(r, None)
            if old and not old.taken and not old.again:
                self.unread(old)
            self.freed(r)

    def to_long(self, line, size):
        """N_FTOL@"""
        value = self.taken_real()
        self.lose(DX, BX, CX, AX)
        self.put(self.ax(), Node("FTOL", "d" if size == "d" else "w", value))


# ---------------------------------------------------------------- writing
class Ops:
    """the part of undo.Writer that makes the ops of the 8087 (saveregs.c)"""
    def scratch(self, name, offset):
        place = ("scratch",)
        op = self.leaf(name, place, offset)
        self.vars[place]["scope"] = self.outer
        return op

    def delta(self, op):
        """OPERAND_KIND_OPCODE_DELTA: the size in the name of the op that made the operand"""
        name = self.names[self.ops[op].code]
        size = name.rpartition("_")[2]
        return "_" + size if size in ("FLT", "DBL", "LDBL") else "_LDBL" if name == "FPU_RESULT" else "_FLT"

    def store(self, name, place, value, wait=True):
        op = self.new(name, 2, place, value)
        self.ops[place].flags |= 4
        if wait:
            self.new("FWAIT")
        return op

    def in_order(self, place, value):
        """(the op of the place, that of the value), in the order the instructions show"""
        one, other = place.when(), value.when()
        if one and other and one[0] < other[0]:
            left = self.gen(place)
            return left, self.gen(value)
        right = self.gen(value)
        return self.gen(place), right

    def gen_real(self, node, used=True):
        kind, size, kids = node.kind, "_" + node.size.upper(), node.kids
        if kind == "VAR":
            return self.leaf("VAR" + size, self.owner(node), getattr(node, "offset", 0))
        if kind == "IND":
            place = self.gen(kids[0])
            return self.new("IND" + size, 0, place, self.high[place] if getattr(node, "far", False) else 0)
        if kind == "RCONST":                    # EMIT_FLOAT_CONSTANT
            if node.value in ("0", "1"):
                return self.new("FLDZ" if node.value == "0" else "FLD1")
            return self.leaf("VAR" + size, ("strings",), self.literal(node.value))
        if kind == "RNEG":
            return self.new("FCHS", 0, self.gen(kids[0]))
        if kind in OPS:                         # GEN_FPU_BINARY_OP (saveregs.c:201)
            left = self.gen(kids[0])
            right = self.gen(kids[1])
            return self.new(kind + self.delta(right), 0, left, right)
        if kind == "RINT":                      # the rules at cgoper.c:391
            value = self.gen(kids[0])
            parts = [("VAR_W", 0, value)]
            if node.whole in "dq":
                parts.append(("VAR_W", 2, self.high[value]))
            parts += [("VAR_W", n, None) for n in {"u": (2,), "q": (4, 6)}.get(node.whole, ())]
            for name, offset, value in parts:
                if value is None:
                    value = self.constant("CONST_W", 0)
                place = self.scratch(name, offset)
                self.new("MOV_W", 2, place, value)
            if node.whole == "w":
                return self.new("FILD_W", 0, 0, self.scratch("VAR_W", 0))
            if node.whole == "q":
                return self.new("FILD_QW", 0, 0, self.scratch("VAR_DBL", 0))
            return self.new("FILD_DW", 0, 0, self.scratch("VAR_HIGH_W", 0))
        if kind == "SET":
            left, right = self.in_order(*kids)
            return self.store("FSTP" + size, left, right, node.waits)       # x op= y whose value is used has no FWAIT
        if kind == "OPSET":
            right = self.gen(kids[1])
            left = self.gen(kids[0])
            op = self.new(node.op + size, 2, left, right)
            return op
        if kind == "RPOST":                     # GEN_FLOAT_POSTINC_DEC (saveregs.c:110)
            value = self.new("FLD" + size, 0, self.gen(kids[0]))
            up = self.new(node.op + "_LDBL", 0, self.constant("FLD_ST", 0), self.new("FLD1"))
            self.store("FSTP" + size, self.gen(kids[1]), up, False)
            return value
        if kind == "RCMP":                      # GEN_FPU_COMPARE (saveregs.c:217)
            left = self.gen(kids[0])
            right = self.gen(kids[1])
            self.new("FCOMP" + self.delta(right), 0, left, right)
            if self.reader.frame.get("f287"):
                flags = self.register_word(AX)
                self.new("FSTSW", 2, flags)
                self.new("FWAIT")
                return self.new("SAHF")
            self.new("FSTSW", 2, self.scratch("VAR_W", 0))
            self.new("FWAIT")
            self.new("TO_AX", 0, self.scratch("VAR_W", 0))
            return self.new("SAHF")
        if kind == "FTOL":
            self.new("FPU_ARG", 0, self.gen(kids[0]))
            self.library("ftol", 0x1055)
            low = self.new("FROM_AX")
            return self.both(low, self.new("FROM_DX")) if node.size == "d" else low
        raise Unread(f"{kind} of a floating value")

    def literal(self, value):
        """where in the strings the bytes of a constant go: the same ones once"""
        at = 0
        for known in self.literals:
            if known == value:
                return at
            at += len(known) // 2
        self.literals.append(value)
        return at

    def push_real(self, node):
        """PUSH_FLOAT_ARGUMENT (saveregs.c)"""
        value = self.gen(node.kids[0])
        self.constant("ADD_SP", -BYTES[node.size] & 0xFFFF)
        self.floating_arguments = True
        slot = self.constant("ARG_SLOT", 0)
        return self.store("FSTP_" + node.size.upper(), slot, value)
