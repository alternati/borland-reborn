"""State B as the machine code shows it: the one file a program that undoes the register stage
is given.  README.md says, field by field, what of the state is visible and what is not.

    python3 visible.py B.txt F.txt        the visible file of a function's states B and F

    text = visible(run.states["B"], run.states["F"])

The file is the listing of the instructions the state stands for, each written the one way its
bytes can be read:

    visible B version=1
    frame bp=1 locals=2 saved=si,di
    block 1
      mov_w si, [bp+4]
      cmp_w si, 0 ...
      jge 3                     a jump to the start of block 3

It holds no number of TCC's.  A variable is where it lives, a register or [bp+n]; the symbols
s1, s2... and the blocks are numbered as they appear.  Moves of RHIST_ records and moves of ops
are the same mov.  The rules are EMIT_BLOCK_INSTRUCTIONS' and those of what it calls (emitblk.c,
emitinsn.c, emitbin.c, emithist.c), so an op that emits nothing leaves no line.

What reads the state is a list of fields (READ), and what is not in it cannot reach the
listing.  An op or a move these rules do not know is an error (Uncovered), never a guess."""
import sys
from pathlib import Path

import states

# every field this program looks at; statecheck.py changes all the others and expects no change
READ = {"block": {"kind", "first", "count", "jump", "target", "moves"},
        "var": {"register", "symbol_kind", "flags", "type_kind", "name"},
        "op": {"code", "flags", "register", "left", "right", "var", "offset", "low", "high", "word1", "word2"},
        "move": {"action", "word", "register", "before", "value", "partner"},
        "slot": {"bp"}, "frame": {"made", "locals", "saved"}}
# of these fields only a part: var name says whether two variables are one symbol, and is never
# written; the masks are the bits that decide an instruction
IN_OPERAND, IN_PLACE, USED, DEAD, DONE = 1, 2, 8, 0x40, 0x80        # COPF_ (backend.h)
IN_REGISTER = 2                                                     # VARF_
MASKS = {("op", "flags"): IN_OPERAND | IN_PLACE | USED | DEAD | DONE, ("var", "flags"): IN_REGISTER,
         ("block", "jump"): 0xF8FF}

NONE = 0xFF
AUTO, PARAM = 5, 6                      # VAR_SYMBOL_KIND
CX, SP, BP = 6, 11, 10
WORDS = {0: "ax", 2: "dx", 4: "bx", 6: "cx", 8: "si", 9: "di", 10: "bp", 11: "sp", 12: "es", 13: "ds", 14: "cs", 15: "ss"}
BYTES = {0: "al", 1: "ah", 2: "dl", 3: "dh", 4: "bl", 5: "bh", 6: "cl", 7: "ch"}
JUMPS = {1: "jmp", 2: "jl", 3: "jg", 4: "jb", 5: "ja", 6: "jle", 7: "jge", 8: "jbe", 9: "jae", 10: "je", 11: "jne"}

NO_CODE = {"LINE", "ARM_VALUE", "CALL_REGS", "LOST_REGS", "CALLEE_POPPED"}       # and TO_, FROM_
LEAVES = {"VAR_B", "VAR_W", "CONST_B", "CONST_W"}
SHIFTS = {"SHL_B", "SHL_W", "SHR_B", "SHR_W", "SAR_B", "SAR_W"}
STORES = {"MOV_B", "MOV_W"}                                                      # OPDF_WRITES_LEFT
COPIES = {"COPY_B", "COPY_W", "COPY_ANY_W"}
BINARY = ("ADD", "SUB", "ADC", "SBB", "AND", "OR", "XOR", "CMP", "TEST", "IMUL", "IDIV", "DIV", "IDIV_REM", "DIV_REM")
UNARY = ("NEG", "NOT", "INC", "DEC", "PUSH")
PLAIN = {op + size for op in BINARY + UNARY for size in ("_B", "_W")} | STORES
# ops that are one instruction: the code does not say which of them it was
SAME = {"push_b": "push", "push_w": "push", "idiv_rem_b": "idiv_b", "idiv_rem_w": "idiv_w", "div_rem_b": "div_b",
        "div_rem_w": "div_w"}
SINGLE = {"push"} | {op.lower() + size for op in UNARY for size in ("_b", "_w")}   # they have no second operand
IMPLICIT = {"imul_b", "imul_w", "idiv_b", "idiv_w", "div_b", "div_w"}            # their first operand is not written


class Uncovered(Exception):
    pass


class Listing:
    def __init__(self, state, frame):
        self.names = {number: name for number, name in states.op_names().items()}
        self.blocks, self.vars, self.ops, self.moves, self.slots, self.frame = {}, {}, {}, {}, {}, None
        self.function = None
        kinds = {"block": self.blocks, "var": self.vars, "op": self.ops, "move": self.moves, "slot": self.slots}
        for kind, number, fields in states.parse(state) + states.parse(frame):
            if kind in ("not_covered", "extra"):
                raise Uncovered(kind + " " + " ".join(fields))
            kept = {name: value & MASKS.get((kind, name), -1) if isinstance(value, int) else value
                    for name, value in fields.items() if name in READ.get(kind, ())}
            if kind == "frame":
                self.frame = kept
            elif kind in kinds:
                kinds[kind][number] = kept
            elif kind == "function":
                self.function = next(iter(fields), None)
        self.lines, self.symbols = [], {}
        self.registers = {number: op["register"] for number, op in self.ops.items()}

    # ---- operands (OPERAND_FROM_NODE, ADD_NODE_TO_OPERAND) ----
    def code(self, op):
        number = self.ops[op]["code"]
        return self.names.get(number, f"op {number}")

    def local(self, var):
        return self.vars[var]["symbol_kind"] in (AUTO, PARAM)

    def slot(self, var):
        if var not in self.slots:
            raise Uncovered("a local variable without a place in the frame")
        return self.slots[var]["bp"]

    def symbol(self, var, offset):
        return ("symbol", self.vars[var]["name"], signed(offset))

    def of_address(self, op, parts):
        """adds the address op to parts, [registers, symbol, displacement]"""
        fields, code = self.ops[op], self.code(op)
        register = self.registers[op]
        if register == NONE and code == "VAR_W" and self.vars[fields["var"]]["flags"]:
            register = self.vars[fields["var"]]["register"]
        if register == NONE and code == "REG_W":
            register = fields["word1"]
        if register != NONE:
            if register not in (4, 8, 9, 10):
                raise Uncovered("an address in a register that holds none")
            parts[0].add(WORDS[register])
        elif code in ("CONST_B", "CONST_W"):
            parts[2] += fields["low"]
        elif code == "ADDR_OFF" and self.local(fields["var"]):
            parts[0].add("bp")
            parts[2] += fields["offset"] + self.slot(fields["var"])
        elif code == "ADDR_OFF":
            parts[1] = fields["var"]
            parts[2] += fields["offset"]
        elif code == "ADD_W":
            self.of_address(fields["left"], parts)
            self.of_address(fields["right"], parts)
        else:
            raise Uncovered(f"{code} in an address")

    def operand(self, op, memory=False):
        """what stands for op in an instruction; memory: as if it had no register"""
        fields, code = self.ops[op], self.code(op)
        if self.registers[op] != NONE and not memory:
            return ("register", self.registers[op])
        if code in ("REG_B", "REG_W"):
            return ("register", fields["word1"])
        if code in ("CONST_B", "CONST_W"):
            return ("number", fields["low"])
        if code == "ADDR_OFF" and not self.local(fields["var"]):
            return ("offset", self.symbol(fields["var"], fields["offset"]))
        if code in ("VAR_B", "VAR_W", "CALL_NEAR"):
            var = fields["var"]
            if not self.local(var):
                return ("memory", (), self.symbol(var, fields["offset"] if code != "CALL_NEAR" else 0), 0)
            if self.vars[var]["flags"]:
                return ("register", self.vars[var]["register"])
            return ("memory", ("bp",), None, signed(fields["offset"] + self.slot(var)))
        if code in ("IND_B", "IND_W"):
            if fields["right"]:
                raise Uncovered("a segment register")
            parts = [set(), None, 0]
            self.of_address(fields["left"], parts)
            registers = tuple(r for r in ("bp", "bx", "si", "di") if r in parts[0])
            if parts[1] is not None:
                return ("memory", registers, self.symbol(parts[1], parts[2]), 0)
            return ("memory", registers, None, signed(parts[2]))
        raise Uncovered(f"{code} as an operand")

    def register_of(self, op):              # GET_ASSIGNED_REGISTER
        return NONE if not op or self.ops[op]["flags"] & IN_OPERAND else self.registers[op]

    # ---- instructions (EMIT_INSN_OPTIMIZED) ----
    def put(self, name, *operands):
        name = SAME.get(name, name)
        first, second = (*operands, None, None)[:2]
        if name in ("mov_b", "mov_w") and first[0] == second[0] == "register":
            if first[1] == second[1]:
                return
            if second[1] > 7:
                name = "mov_w"
        if second and second[0] == "number":
            value, bits = second[1], 0xFF if name.endswith("_b") else 0xFFFF
            if first[0] == "register" and value == 0 and name in ("cmp_b", "cmp_w", "mov_w"):
                name, second = "xor_w" if name == "mov_w" else name.replace("cmp", "or"), first
            elif name in ("add_b", "add_w", "sub_b", "sub_w") and value in (1, 2, 0xFFFF):
                up = "inc" if (value == 0xFFFF) != name.startswith("add") else "dec"
                if value != 2 or (first[0] == "register" and name.endswith("_w")):
                    for _ in range(2 if value == 2 else 1):
                        self.line(up + name[-2:], first)
                    return
                second = ("number", value & bits)
            else:
                second = ("number", value & bits)
        if name in IMPLICIT:
            first, second = second, None
        if name in SINGLE:
            second = None
        if name in ("test_b", "test_w") and first[0] == "memory" and second[0] == "register":
            first, second = second, first           # one instruction for both orders
        if name == "xchg":
            first, second = sorted((first, second))
        self.line(name, *(x for x in (first, second) if x))

    def line(self, name, *operands):
        self.lines.append((name, operands))

    def move(self, size, register, operand):
        self.put("mov" + size, ("register", register), operand)

    # ---- ops (EMIT_BLOCK_INSTRUCTIONS) ----
    def replay(self, moves, before):        # EMIT_REGISTER_HISTORY
        while moves and moves[0]["before"] == before:
            move = moves.pop(0)
            value, register, action = move["value"], move["register"], move["action"]
            held = ("register", self.registers[value]) if value in self.registers else None
            if action == 1:
                self.put("push_w", held)
            elif action == 2:
                self.put("pop", ("register", register))
            elif action == 3:
                self.move("_w" if move["word"] & 1 else "_b", register, held)
            elif action == 6:
                self.put("xchg", ("register", register), held)
                self.registers[move["partner"]] = self.registers[value]
            else:
                raise Uncovered("an 8087 move")
            if action != 1:
                self.registers[value] = register

    def op(self, number, last, conditional):
        fields, code, own = self.ops[number], self.code(number), self.registers[number]
        flags = fields["flags"]
        if flags & (IN_OPERAND | DEAD) or code in NO_CODE or code.startswith(("TO_", "FROM_")):
            return
        size = "_b" if code.endswith("_B") and code != "MOV_W_B" else "_w"
        used = flags & USED
        left, right = fields.get("left", 0), fields.get("right", 0)
        if code in ("REG_B", "REG_W"):
            if used:
                self.move(size, own, ("register", fields["word1"]))
        elif code == "ADD_SP":
            if fields["low"] > 4 or fields["high"]:
                self.put("add_w", ("register", SP), ("number", fields["low"]))
            elif fields["low"]:
                for _ in range(2 if fields["low"] > 2 else 1):
                    self.put("pop", ("register", CX))
        elif code in COPIES:
            if used:
                self.move(size, own, self.operand(left))
        elif code in ("IND_B", "IND_W"):
            if used:
                self.move(size, own, self.operand(number, memory=True))
        elif code == "ADDR_OFF":
            if used and self.local(fields["var"]):
                place = signed(fields["offset"] + self.slot(fields["var"]))
                self.line("lea", ("register", own), ("memory", ("bp",), None, place))
            elif used:
                self.move("_w", own, self.operand(number, memory=True))
        elif code in LEAVES:
            if used:
                self.move(size, own, self.operand(number, memory=True))
            elif last and conditional:
                self.put("cmp" + size, self.operand(number), ("number", 0))
        elif code in ("CBW", "CWD"):
            self.line(code.lower())
        elif code == "JOINED_VALUE":
            if used and own != self.register_of(left):
                self.move("_w", own, ("register", self.register_of(left)))
        elif code == "MOV_W_B":
            # an unused one has no register, and FFh + 1 is AL: TCC does clear AL then
            self.line("mov_b", ("register", own + 1 & 0xFF), ("number", 0))
        elif code == "CALL_NEAR":
            self.line("call", ("code", self.operand(number, memory=True)[2]))
        elif code == "CALL_IND_NEAR":           # through a pointer (cgcall.c:221)
            self.line("call", self.operand(left))
        elif code in SHIFTS and self.code(right) == "CONST_B" and self.ops[right]["flags"] & IN_OPERAND:
            for _ in range(self.ops[right]["low"]):
                self.line(code.lower(), self.operand(left), ("number", 1))
            if flags & USED and flags & IN_PLACE and self.register_of(left) != own:
                self.move(size, own, self.operand(left))
        elif code in SHIFTS | PLAIN:
            self.plain(code, flags, left, right, own, size)
        else:
            raise Uncovered(code)

    def plain(self, code, flags, left, right, own, size):     # emit_default, EMIT_REG_ASSIGNED_BINARY
        name = code.lower()
        both = [self.operand(x) for x in (left, right) if x]
        if not flags & USED:
            if not (flags & IN_PLACE and flags & DONE):
                self.put(name, *both)
        elif not flags & IN_PLACE:
            self.put(name, ("register", own), *([both[1]] if right else []))
        elif not right:
            self.put(name, *both)
        elif code in STORES:
            if not flags & DONE:
                self.put(name, *both)
            if own != self.register_of(right):
                held = self.register_of(right)
                self.move(size, own, ("register", held) if held != NONE else both[0])
        else:
            held = self.register_of(left)
            self.put(name, both[0] if held == NONE else ("register", held), both[1])
            if own != held:
                self.move(size, own, both[0] if held == NONE else ("register", held))

    def body(self):
        # the prologue's loads of register parameters (EMIT_REGISTER_PARAM_MOVES): in the code
        # they are instructions like the body's
        for number, var in self.vars.items():
            if var["symbol_kind"] == PARAM and var["flags"]:
                self.move("_b" if var["type_kind"] <= 2 else "_w", var["register"],
                          ("memory", ("bp",), None, self.slot(number)))
        starts, jumps = {}, {}
        for number, block in self.blocks.items():
            starts[number] = len(self.lines)
            if block["kind"]:
                if block["kind"] > 3:
                    raise Uncovered("a switch or inline assembler block")
                continue
            moves = [self.moves[n] for n in range(block["moves"], len(self.moves) + 1)]
            jump = block["jump"]
            if jump > 1 and jump not in JUMPS:
                raise Uncovered("a jump of kind %d" % jump)
            end = block["first"] + block["count"]
            for op in range(block["first"], end):
                self.replay(moves, op)
                self.op(op, op == end - 1, jump > 1)
            self.replay(moves, -end)
            if jump:
                jumps[len(self.lines)] = block["target"]
                self.lines.append((JUMPS[jump], None))
        return {at: starts[target] for at, target in jumps.items()}

    # ---- the text ----
    def show(self, operand, name, second):
        kind = operand[0]
        if kind == "register":
            byte = name.endswith("_b") or (second and name[:3] in ("shl", "shr", "sar"))
            names = BYTES if byte else WORDS
            if operand[1] not in names:
                raise Uncovered("a register the instruction cannot have")
            return names[operand[1]]
        if kind == "number":
            return str(operand[1])
        if kind == "offset":
            return "offset " + self.show_symbol(operand[1])
        if kind == "segment":
            return "seg " + self.show_symbol(operand[1])
        if kind == "code":
            return self.show_symbol(operand[1])
        _, registers, symbol, place, *segment = operand
        text = "+".join([*registers, *([self.show_symbol(symbol)] if symbol else [])])
        return "[" + "".join(name + ":" for name in segment) + (
            text + (f"{place:+d}" if place else "") if text else str(place & 0xFFFF)) + "]"

    def show_symbol(self, symbol):
        if symbol[1] == self.function:          # a call to itself has no fixup: its bytes say how far back it goes
            return "self" + (f"{symbol[2]:+d}" if symbol[2] else "")
        if symbol[1].endswith("@"):             # a routine of the compiler's library, which its code tells
            return symbol[1]
        number = self.symbols.setdefault(symbol[1], len(self.symbols) + 1)
        return f"s{number}" + (f"{symbol[2]:+d}" if symbol[2] else "")

    def text(self):
        return render(self.frame, self.lines, self.body(), self.show)


def signed(value):
    return (value + 0x8000 & 0xFFFF) - 0x8000


def render(frame, lines, jumps, show, tables={}):
    """a block starts where the code shows one: at the start, at a jump's target, after a jump.  tables: of the jump of a
    switch, what is in its table, each value with its target"""
    starts = sorted({0, *jumps.values(), *(at + 1 for at in (*jumps, *tables)), *(to for table in tables.values() for _, to in table)})
    number = {at: n for n, at in enumerate(starts, 1)}
    saved = [name for bit, name in ((0x100, "si"), (0x200, "di")) if frame["saved"] & bit]
    out = ["visible B version=1",
           f"frame bp={frame['made']} locals={frame['locals']} saved={','.join(saved) or '-'}" + " far=1" * bool(frame.get("far"))]
    for at in range(len(lines) + 1):
        if at in number:
            out.append(f"block {number[at]}")
        if at < len(lines):
            name, operands = lines[at]
            shown = [str(number[jumps[at]])] if at in jumps else \
                [f"{value}:{number[to]}" for value, to in tables[at]] if at in tables else [show(x, name, i) for i, x in enumerate(operands)]
            out.append(("  " + name + " " + ", ".join(shown)).rstrip())
    return "\n".join(out) + "\n"


def visible(state, frame):
    """the visible file of a function: the texts of its states B and F"""
    return Listing(state, frame).text()


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    sys.stdout.write(visible(Path(sys.argv[1]).read_text(), Path(sys.argv[2]).read_text()))
