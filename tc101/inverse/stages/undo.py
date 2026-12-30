"""Undoes the register stage, first half: from the instructions of a visible B (visible.py) to a
state A that gives them, inside a minimal C.  registers.md says what is undone and why.

    python3 undo.py -ms < visible.txt         the C, a line "=== A", and the state A

    source, state = undo(text)

It is given the visible file and nothing else.  It reads each block by running it with symbols:
a register holds the tree that made it, a memory operand or a tree is an operand of the next
instruction, and a tree nobody waits for is a statement.  Moves the allocator needed carry a
tree along; a register that no single expression explains is a variable's.  Then it makes the ops
again as the front end does (cgexpr.c, cgoper.c, cgcall.c, flowblk.c).

The choice of variables is the plainest one: one for each register and one for each place in the
frame, all in one scope, none declared register, in the order they are first used.  Undoing the
choice itself is another step.  (`path.c:n` is a line of tc101/port/src.)"""
import re
import sys

WORD = {"ax": 0, "dx": 2, "bx": 4, "cx": 6, "si": 8, "di": 9}
BYTE = {"al": 0, "ah": 1, "dl": 2, "dh": 3, "bl": 4, "bh": 5, "cl": 6, "ch": 7}
AX, AH, DX, BX, CX, SI, DI = 0, 1, 2, 4, 6, 8, 9
NAME = {number: name for name, number in WORD.items()}
JUMPS = {"jmp": 1, "jl": 2, "jg": 3, "jb": 4, "ja": 5, "jle": 6, "jge": 7, "jbe": 8, "jae": 9, "je": 10, "jne": 11}
LOST = 0x1055                   # what a call destroys (cgcall.c:389)


class Unread(Exception):
    """an instruction or a use of one this program does not know"""


class IsVariable(Exception):
    """a register's value is not one expression's: the register is a variable's"""
    def __init__(self, web):
        self.web = web


# ---------------------------------------------------------------- the text
class Reg:
    def __init__(self, number, size):
        self.number, self.size, self.home = number, size, number & ~1 if number < 8 else number


class Mem:
    def __init__(self, registers, symbol, place):
        self.registers, self.symbol, self.place = registers, symbol, place

    def key(self):
        return self.registers, self.symbol, self.place


class Line:
    def __init__(self, name, operands):
        self.name, _, size = name.partition("_")
        self.size = size or "w"
        self.operands = operands
        self.repeat = 1

    @property
    def jump(self):
        return self.name in JUMPS


def read_operand(text):
    if text in WORD or text == "sp":
        return Reg(WORD.get(text, 11), "w")
    if text in BYTE:
        return Reg(BYTE[text], "b")
    if text.startswith("offset "):
        symbol, place = re.fullmatch(r"offset (s\d+)([+-]\d+)?", text).groups()
        return ("offset", symbol, int(place or 0))
    if text.startswith("["):
        registers, symbol, place = [], None, 0
        for part in re.findall(r"[+-]?[^+\-]+", text[1:-1]):
            bare = part.lstrip("+")
            if bare in WORD or bare == "bp":
                registers.append(bare)
            elif re.fullmatch(r"s\d+", bare):
                symbol = bare
            else:
                place += int(bare)
        return Mem(tuple(registers), symbol, place)
    if re.fullmatch(r"s\d+", text):
        return ("symbol", text)
    return int(text)


def read(text):
    """the frame and the blocks, each a list of Line; a jump's operand is a block's index"""
    frame, blocks = {}, []
    lines = [line.split(";")[0].rstrip() for line in text.splitlines()]
    lines = [line for line in lines if line]
    if not lines or lines[0].split() != ["visible", "B", "version=1"]:
        raise Unread("this is no visible B")
    for line in lines[1:]:
        words = line.split(None, 1)
        if words[0] == "frame":
            frame = dict(word.split("=") for word in words[1].split())
        elif words[0] == "block":
            blocks.append([])
        else:
            operands = words[1].split(", ") if len(words) > 1 else []
            if words[0] in JUMPS:
                operands = [int(operands[0]) - 1]
            else:
                operands = [read_operand(operand) for operand in operands]
            blocks[-1].append(Line(words[0], operands))
    return frame, [join_repeats(block) for block in blocks]


def join_repeats(block):
    """a shift by 2 or 3 is that many shifts by 1 (emitinsn.c), and adding 2 to a word register two INCs"""
    out = []
    for line in block:
        last = out[-1] if out else None
        limit = {"shl": 3, "shr": 3, "sar": 3, "inc": 2, "dec": 2}.get(line.name, 0)
        if limit and line.name in ("inc", "dec") and not (isinstance(line.operands[0], Reg) and line.size == "w"):
            limit = 0
        if line.name in ("shl", "shr", "sar") and line.operands[1] != 1:
            limit = 0
        if (limit and last and last.name == line.name and last.size == line.size and last.repeat < limit
                and shown(last.operands) == shown(line.operands)):
            last.repeat += 1
        else:
            out.append(line)
    return out


def shown(operands):
    return [o.number if isinstance(o, Reg) else o.key() if isinstance(o, Mem) else (o,) for o in operands]


# ---------------------------------------------------------------- which definitions reach which uses
def effects(line, returns):
    """the registers a line reads, writes and destroys"""
    name, operands = line.name, line.operands
    uses, defs, lost = set(), set(), set()
    for operand in operands:
        if isinstance(operand, Mem):
            uses |= {WORD[r] for r in operand.registers if r != "bp"}
    regs = [operand.home if isinstance(operand, Reg) and operand.number < 10 else None for operand in operands]
    same = len(operands) == 2 and isinstance(operands[0], Reg) and isinstance(operands[1], Reg) \
        and operands[0].number == operands[1].number
    if name == "mov" and isinstance(operands[0], Reg) and operands[0].size == "b" and operands[0].number & 1:
        uses.add(regs[0])                       # the high byte cleared: the low one stays
        defs.add(regs[0])
    elif name in ("mov", "lea"):
        if regs[0] is not None:
            defs.add(regs[0])
        if len(regs) > 1 and regs[1] is not None:
            uses.add(regs[1])
    elif name == "xor" and same:
        defs.add(regs[0])
    elif name in ("cmp", "test", "push"):
        uses |= {r for r in regs if r is not None}
    elif name == "pop":
        defs.add(regs[0])
    elif name == "xchg":
        uses |= set(regs)
        defs |= set(regs)
    elif name == "cbw":
        uses.add(AX), defs.add(AX)
    elif name == "cwd":
        uses.add(AX), defs.add(DX)
    elif name in ("idiv", "div", "imul"):
        uses |= {r for r in regs if r is not None} | {AX}
        defs.add(AX)
        if line.size == "w":
            if name != "imul":
                uses.add(DX), defs.add(DX)
            else:
                lost.add(DX)
    elif name == "call":
        defs.add(AX)
        lost |= {DX, BX, CX}
    elif line.jump:
        if returns:                             # a return: AX goes out
            uses.add(AX)
    else:
        uses |= {r for r in regs if r is not None}
        if regs and regs[0] is not None:
            defs.add(regs[0])
    return uses, defs, lost


class Webs:
    """definitions of a register that share a use, joined: what could be one variable"""
    def __init__(self, blocks):
        self.blocks = blocks
        self.parent = {}
        points = [(b, i) for b, block in enumerate(blocks) for i in range(len(block))]
        self.effects = {(b, i): effects(blocks[b][i], self.returns(b, i)) for b, i in points}
        following = {}
        for b, block in enumerate(blocks):
            last = block[-1] if block else None
            following[b] = [last.operands[0]] if last and last.jump else []
            if not (last and last.name == "jmp") and b + 1 < len(blocks):
                following[b].append(b + 1)
        self.following = following
        into = {b: {} for b in range(len(blocks))}
        work = list(range(len(blocks)))
        self.use, self.out = {}, {}         # (block, line, register) -> definitions; block -> the same at its end
        while work:
            b = work.pop(0)
            now = {r: set(d) for r, d in into[b].items()}
            for i in range(len(blocks[b])):
                uses, defs, lost = self.effects[b, i]
                for r in uses:
                    self.use[b, i, r] = set(now.get(r, ()))
                for r in lost:
                    now[r] = set()
                for r in defs:
                    now[r] = {(b, i, r)}
            self.out[b] = now
            for c in following[b]:
                for r, d in now.items():
                    if not d <= into[c].setdefault(r, set()):
                        into[c][r] |= d
                        if c not in work:
                            work.append(c)
        for (b, i, r), reaching in self.use.items():
            for d in reaching:
                self.join((b, i, r, "use"), d)
        for (b, i), (uses, defs, lost) in self.effects.items():
            line = blocks[b][i]
            if line.name in ("mov", "cbw", "cwd", "xchg", "call", "pop", "idiv", "div", "imul", "lea"):
                continue                        # a new value, not the old one changed
            for r in uses & defs:
                first = line.operands[0]
                if isinstance(first, Reg) and first.home == r:
                    self.join((b, i, r, "use"), (b, i, r))
        uses_of = {}
        for (b, i, r), reaching in self.use.items():
            for d in reaching:
                uses_of.setdefault(d, []).append((b, i))
        self.uses_of = uses_of

    def returns(self, b, i):
        line = self.blocks[b][i]
        return line.name == "jmp" and line.operands[0] == len(self.blocks) - 1

    def use_count(self, web):
        return sum(self.find((b, i, r, "use")) == web for b, i, r in self.use)

    def find(self, x):
        while self.parent.get(x, x) != x:
            self.parent[x] = self.parent.get(self.parent[x], self.parent[x])
            x = self.parent[x]
        return x

    def join(self, a, b):
        a, b = self.find(a), self.find(b)
        if a != b:
            self.parent[a] = b

    def of_use(self, b, i, r):
        return self.find((b, i, r, "use"))

    def of_def(self, b, i, r):
        return self.find((b, i, r))


# ---------------------------------------------------------------- trees
class Node:
    """an expression.  kind: VAR CONST ADDR IND, a binary op, NEG NOT CBW ZX LNOT, CALL, SET, OPSET,
    POST, MULSET, JOIN; time: when an instruction left it in a register, None when it is folded"""
    def __init__(self, kind, size="w", *kids, **more):
        self.kind, self.size, self.kids, self.time = kind, size, list(kids), None
        self.web = None
        self.__dict__.update(more)

    def when(self):
        """(the time, the web) of the last instruction that made a part of it"""
        if self.time is not None:
            return self.time, self.web
        times = [t for t in (kid.when() for kid in self.kids) if t is not None]
        return max(times, key=lambda t: t[0]) if times else None


class Held:
    """what a register holds"""
    def __init__(self, node, web, time, key=None):
        self.node, self.web, self.time, self.key = node, web, time, key
        self.taken = 0
        self.again = False          # the value of an assignment may be read once more
        self.source = None          # the web a move brought it from
        self.moved_from = None      # and its register, until that is needed
        self.source_home = None
        self.changed = False        # an instruction has worked on it since that move

    def blame(self, home):
        """a move nobody needed: into a variable, or out of one whose copy an instruction changes"""
        if self.source is not None and (home == AX or self.changed and self.source_home != AX):
            return self.source
        return self.web


class Jump:
    def __init__(self, kind, target, at):
        self.kind, self.target, self.at, self.label = kind, target, at, None


# a conversion to char is made on the operands of these, so none is a word whose low byte is used
PUSHED = {"ADD", "SUB", "AND", "OR", "XOR", "SHL", "NEG", "NOT", "CBW", "ZX"}


# ---------------------------------------------------------------- reading
class Reader:
    def __init__(self, frame, blocks):
        self.frame, self.blocks = frame, blocks
        self.webs = Webs(blocks)
        self.variables = set()
        self.names = {}             # (register, size) of a variable -> its name
        self.parameters = {}        # name -> bp
        self.find_parameters()

    # ---- which registers are variables, before reading
    def find_parameters(self):
        """the prologue loads register parameters (EMIT_REGISTER_PARAM_MOVES): the first instructions,
        from places of the frame nobody else uses"""
        used = {}
        for block in self.blocks:
            for line in block:
                for operand in line.operands:
                    if isinstance(operand, Mem) and operand.registers == ("bp",):
                        used[operand.place] = used.get(operand.place, 0) + 1
        self.loads = {}
        taken = set()
        for i, line in enumerate(self.blocks[0]):
            if not (line.name == "mov" and isinstance(line.operands[0], Reg) and isinstance(line.operands[1], Mem)):
                break
            register, place = line.operands
            if place.registers != ("bp",) or place.place < 4 or used[place.place] != 1 or register.home in taken:
                break
            taken.add(register.home)
            self.loads[i] = (register, place.place)

    def is_variable(self, web):
        return web in self.variables

    def run(self, write):
        """write(statements), as soon as every register that has to be a variable's is known"""
        for b, block in enumerate(self.blocks):
            for i in range(len(block)):
                uses, defs, _ = self.webs.effects[b, i]
                for r in (SI, DI):
                    if r in defs and not self.may_be_index(b, i, r):
                        self.variables.add(self.webs.of_def(b, i, r))
                if block[i].name == "mov":              # a value nobody reads is an assignment's
                    for r in defs - {AX}:
                        if not self.webs.uses_of.get((b, i, r)):
                            self.variables.add(self.webs.of_def(b, i, r))
        for i, (register, _) in list(self.loads.items()):
            if register.home not in (SI, DI) and not self.kept(i, register.home):
                for later in [n for n in self.loads if n >= i]:
                    del self.loads[later]
                break
            self.variables.add(self.webs.of_def(0, i, register.home))
        for _ in range(4 * sum(map(len, self.blocks)) + 8):
            try:
                return write(self.read())
            except IsVariable as found:
                if found.web is None or found.web in self.variables:
                    raise Unread("a register is used in a way not known")
                self.variables.add(found.web)
        raise Unread("no reading")

    def kept(self, i, r):
        """a parameter loaded by the prologue, and not an expression's first operand: that one would be in the
        lowest register its use allows (PICK_FREE_REGISTER, regalloc.c:664), and be used once"""
        uses = self.webs.uses_of.get((0, i, r), [])
        if len(uses) != 1 or uses[0][0] != 0 or r == DX or r == CX and not any(
                line.name in ("shl", "shr", "sar") for line in self.blocks[0]):
            return True
        return self.webs.use_count(self.webs.of_def(0, i, r)) > 1 and r != AX

    def may_be_index(self, b, i, r):
        """SI or DI hold an expression only as an index while BX is taken: PICK_FREE_REGISTER takes the
        lowest free register of the class (regalloc.c:664)"""
        uses = self.webs.uses_of.get((b, i, r), [])
        if len(uses) != 1 or uses[0][0] != b or uses[0][1] <= i:
            return False
        line = self.blocks[b][uses[0][1]]
        inside = any(isinstance(o, Mem) and NAME[r] in o.registers for o in line.operands)
        if line.name in ("shl", "add", "inc", "dec", "sub") and isinstance(line.operands[0], Reg) \
                and line.operands[0].home == r and not self.is_param_load(b, i):
            return self.may_be_index(b, uses[0][1], r)
        if not inside:
            return False
        for (b2, j, r2), reaching in self.webs.use.items():        # is a value of BX alive here
            if r2 == BX and b2 == b and j > i and any(d[0] == b and d[1] < i for d in reaching):
                return True
        return False

    def is_param_load(self, b, i):
        return b == 0 and i in self.loads

    # ---- the walk
    def read(self):
        self.items, self.held, self.stack, self.arms = [], {}, [], {}
        self.time = 0
        self.pending = []           # (web, from, to, tree) of every value read
        for b, block in enumerate(self.blocks):
            self.b = b
            self.enter(b)
            self.start = len(self.items)
            self.skip = 0
            for i, line in enumerate(block):
                self.i = i
                self.time += 1
                if self.skip:
                    self.skip -= 1
                    continue
                if line.jump:
                    self.leave(b, line)
                elif not self.is_param_load(b, i):
                    self.line(line, block, i)
            if not (block and block[-1].jump):
                self.leave(b, None)
            self.check_order()
        if self.stack:
            raise Unread("a push nobody takes")
        return self.items

    def check_order(self):
        """a value that waits while a statement is made is no part of an expression"""
        times = [item.time_made for item in self.items[self.start:] if isinstance(item, Node)]
        for web, start, end, node in self.pending:
            if any(start < t < end for t in times) and web is not None:
                raise IsVariable(web)
        self.pending = []

    def enter(self, b):
        incoming = self.arms.pop(b, None)
        kept = self.held if incoming else {}
        self.held = {}
        if not incoming:
            self.items.append(("block", b))
            return
        register = incoming[-1][0]
        second = kept.get(register)
        if second is None or second.taken and not second.again:
            raise IsVariable(incoming[-1][1].web)
        value = second
        while incoming:
            register, first, place = incoming.pop()
            node = self.joined(first, value, place, b)
            value = Held(node, first.web, self.time)
            node.time = self.time + 0.5
        self.held[register] = value

    def joined(self, first, second, place, b):
        """a value made in two arms (cgexpr.c:299-357).  place: the item number after the first arm's
        jump; before it the arm, and before that the condition, whose jumps go to the second arm"""
        for held in (first, second):
            held.taken += 1
        items = self.items
        other = place               # the second arm's ("block", n)
        if not (other < len(items) and isinstance(items[other], tuple)):
            raise IsVariable(first.web)
        target = items[other][1]
        arm = other - 2             # the first arm's jump is at other - 1
        while arm >= 0 and not (isinstance(items[arm], tuple)):
            arm -= 1
        # the condition: jumps to the second arm, or inside itself
        start = None
        inner = {target, items[arm][1]}
        at = arm
        depth_arm = at
        while at > 0:
            jump = items[at - 1]
            if not (isinstance(jump, Jump) and jump.kind > 1 and jump.target in inner and not jump.label):
                break
            root = at - 2
            if root < 0 or not isinstance(items[root], Node):
                break
            start = root
            before = root - 1
            if before >= 0 and isinstance(items[before], tuple):
                inner.add(items[before][1])
                at = before
            else:
                break
        if start is None:                       # no condition before it: an if and else that set a register
            raise IsVariable(first.web)
        condition = items[start:depth_arm + 1]
        one = items[depth_arm + 1:other - 1]
        two = items[other + 1:]
        self.assigned(first, one)
        self.assigned(second, two)
        if any(isinstance(x, Node) and not x.inside for x in self.loose(one) + self.loose(two)):
            raise IsVariable(first.web)
        del items[start:]
        node = Node("JOIN", first.node.size, first.node, second.node)
        node.condition, node.one, node.two, node.target, node.join = condition, one, two, target, b
        node.time_made = self.time
        return node

    @staticmethod
    def loose(items):
        """the statements of an arm; an arm has none, it is an expression"""
        out = []
        for n, item in enumerate(items):
            if isinstance(item, Node):
                item.inside = n + 1 < len(items) and isinstance(items[n + 1], Jump)
                out.append(item)
        return out

    def leave(self, b, jump):
        last = len(self.blocks) - 1
        block = self.blocks[b]
        target = jump.operands[0] if jump else b + 1
        kind = JUMPS[jump.name] if jump else 0
        if b == last:
            return
        ends = target == last and kind <= 1
        ax = self.held.get(AX)
        if ends and kind == 1 and ax and ax.again and ax.node.kind == "SET" and ax.node.kids[1].kind == "CONST":
            ax.again, ax.taken = False, 0       # return x = 5: else 5 would go straight to x
            self.made_part(ax.node)
        waiting = {r: h for r, h in self.held.items() if not h.taken and not h.again}
        ax = self.held.get(AX)                  # an assignment as the value of an arm
        if ax and ax.again and not ends and kind < 2 and self.crosses(AX, b) is not None:
            waiting[AX] = ax
            ax.again = False
            self.made_part(ax.node)
        if ends:
            value = self.held.get(AX)
            node = None
            if value and not value.taken and (not value.again or value.node.kind == "CALL"):
                if kind == 1:
                    node = value.node
                    value.taken += 1
                    self.made_part(node)
                    waiting.pop(AX, None)
            for r, h in waiting.items():
                raise IsVariable(h.web)
            if kind == 1:
                self.items.append(("return", node))
            return
        if kind > 1 and waiting:
            # flags of a value nobody keeps (RESULT_SETS_FLAGS, cgexpr.c:117)
            r, h = max(waiting.items(), key=lambda x: x[1].time)
            if h.node.kind in ("ADD", "SUB", "OR", "XOR", "AND") and self.crosses(r, b) is None:
                self.root(h.node)
                h.taken += 1
                waiting.pop(r)
        for r, h in waiting.items():
            crosses = self.crosses(r, b)
            if crosses is None or kind > 1:
                raise IsVariable(h.web)
            if r not in (AX, BX, CX) and not (r == DX and h.node.kind in ("IDIV", "DIV")):
                raise IsVariable(h.web)
            if kind == 1:
                if target <= b:
                    raise IsVariable(h.web)
                self.items.append(Jump(1, target, b))
                self.arms.setdefault(target, []).append((r, h, len(self.items)))
                if len(waiting) > 1:
                    raise IsVariable(h.web)
                return
        if not waiting and kind != 1 and target in self.arms and kind == 0:
            raise IsVariable(self.arms[target][-1][1].web)
        if kind:
            self.items.append(Jump(kind, target, b))

    def crosses(self, register, b):
        """another block that uses what the register has at the end of b"""
        out = self.webs.out[b].get(register, set())
        for (b2, i, r), reaching in self.webs.use.items():
            if r == register and b2 != b and reaching & out:
                return b2
        return None

    # ---- values
    def variable(self, register, web):
        """the variable that lives in a register"""
        size = register.size
        return Node("VAR", size, place=("register", register.home))

    def value_of(self, register, required=False, keep=False):
        """what a register gives to an instruction; required: the instruction can take no other"""
        home = register.home
        web = self.webs.of_use(self.b, self.i, home)
        if self.is_variable(web):
            return self.variable(register, web)
        held = self.held.get(home)
        if held is None:
            raise IsVariable(web)
        if held.taken and not held.again:
            raise IsVariable(web)
        if held.moved_from is not None and not required:
            raise IsVariable(held.blame(home))
        if not required and held.key and held.key[0] == "r":
            self.assigned(held, self.items)     # the variable's register could have been used
        if not keep:
            if held.again:
                held.again = False
            held.taken += 1
            self.made_part(held.node)
            self.pending.append((held.web, held.time, self.time, held.node))
        node = held.node
        if register.size == "b" and node.size == "w" and node.kind in PUSHED:
            raise IsVariable(held.blame(home))
        if register.size == "b" and node.kind == "VAR" and node.size == "w" and node.place[0] == "register":
            node.size = "b"             # SI has no low byte: the whole register is moved
        return node

    def made_part(self, node):
        """a call or an assignment whose value is used is no statement"""
        for n in range(len(self.items) - 1, -1, -1):
            if self.items[n] is node:
                del self.items[n]
                return

    def root(self, node):
        node.time_made = self.time
        self.items.append(node)

    def freed(self, home):
        """register home gets a new value: whoever was moved out of it had to be"""
        for held in self.held.values():
            if held.moved_from == home:
                held.moved_from = None

    def put(self, register, node, key=None, taken=False):
        home = register.home
        old = self.held.get(home)
        if old and not old.taken and not old.again:
            self.unread(old)
        self.freed(home)
        node.time = self.time
        web = node.web = self.webs.of_def(self.b, self.i, home)
        held = self.held[home] = Held(node, web, self.time, key)
        return held

    def unread(self, held):
        raise IsVariable(held.web)

    def address(self, mem):
        """the tree of an address; the parts of one operand do not say how they were added
        (regalloc.c, MARK_ADDRESS_REGISTERS)"""
        parts = []
        for name in mem.registers:
            if name != "bp":
                parts.append(self.value_of(Reg(WORD[name], "w"), required=True))
        if not parts:
            return Node("CONST", "w", value=mem.place & 0xFFFF)
        if len(parts) == 2:
            first, second = parts
            moved = self.held.get(BX)
            if second.kind == "VAR" and (first.kind in ("SHL", "CBW", "ZX") or first.kind == "VAR"
                                         and moved and moved.key not in (("r", DX), ("r", CX), ("r", BX))):
                first, second = second, first           # the pointer, then the index: the one moved to BX
            tree = Node("ADD", "w", first, second)
        else:
            tree = parts[0]
        if mem.symbol:
            tree = Node("ADD", "w", tree, Node("ADDR", "w", symbol=mem.symbol, offset=mem.place))
        elif mem.place:
            tree = Node("ADD", "w", tree, Node("CONST", "w", value=mem.place & 0xFFFF))
        return tree

    def operand(self, operand, size, required=False):
        if isinstance(operand, Reg):
            return self.value_of(Reg(operand.number, size if operand.number < 8 else "w") if size == "b"
                                 else operand, required)
        if isinstance(operand, int):
            return Node("CONST", size, value=operand)
        if isinstance(operand, tuple):
            return Node("ADDR", "w", symbol=operand[1], offset=operand[2])
        if operand.registers == ("bp",):
            return Node("VAR", size, place=("frame", operand.place))
        if not operand.registers and operand.symbol:
            return Node("VAR", size, place=("global", operand.symbol), offset=operand.place)
        if "bp" in operand.registers:
            raise Unread("an element of a local array")
        return Node("IND", size, self.address(operand), key=operand.key())

    def is_var_register(self, operand, define=False):
        if not isinstance(operand, Reg):
            return False
        web = (self.webs.of_def if define else self.webs.of_use)(self.b, self.i, operand.home)
        return self.is_variable(web)

    # ---- one instruction
    def line(self, line, block, i):
        name, size, operands = line.name, line.size, line.operands
        method = getattr(self, "do_" + name, None)
        if method:
            return method(line, size, *operands)
        if name in ("add", "sub", "and", "or", "xor", "shl", "shr", "sar", "inc", "dec", "sbb"):
            return self.binary(line, name, size, operands, block, i)
        raise Unread(name)

    def do_mov(self, line, size, target, source):
        if isinstance(target, Reg) and target.size == "b" and target.number & 1:
            return self.clear_high(target, source)
        if isinstance(source, Reg) and source.number in (1, 3) and source.size == "b":
            return self.high_byte(target)
        if self.is_var_register(target, define=True) or not isinstance(target, Reg):
            return self.store(size, target, source)
        if isinstance(source, Reg) and not self.is_var_register(source):
            return self.carry(target, source)
        node = self.operand(source, size)
        if isinstance(source, (int, tuple)):
            self.wants_register(target, source)
        self.put(target, node, key=source.key() if isinstance(source, Mem) else ("r", source.home)
                 if isinstance(source, Reg) else None)

    def assigned(self, held, items):
        """x += e as a value: x is read again after it, where it could have been used in its place"""
        last = items[-1] if items else None
        if (isinstance(last, Node) and last.kind == "OPSET" and last.key == held.key and held.key is not None
                and last.time_made == held.time - 1 and held.node.kind in ("VAR", "IND")):
            items.pop()
            last.time, last.web = held.node.time, held.node.web
            held.node = last

    def wants_register(self, target, source):
        """a constant in a register that is not the lowest free one (regalloc.c:664) is a variable's"""
        if target.home == AX:
            return
        if self.busy(AX):
            return
        following = self.blocks[self.b][self.i + 1:]
        if target.home == CX and following and following[0].name in ("shl", "shr", "sar"):
            return
        if target.home == CX and any(l.name in ("shl", "shr", "sar") and isinstance(l.operands[1], Reg)
                                     for l in following):
            return
        if target.home == DX and any(l.name == "div" for l in following):
            return
        if any(self.blocks[b][j].name in ("idiv", "imul", "div")        # AX and DX are the instruction's
               for b, j in self.webs.uses_of.get((self.b, self.i, target.home), ())):
            return
        raise IsVariable(self.webs.of_def(self.b, self.i, target.home))

    def busy(self, home):
        """the register's value is still to be read in this block"""
        for j in range(self.i + 1, len(self.blocks[self.b])):
            for d in self.webs.use.get((self.b, j, home), ()):
                if d[0] == self.b and d[1] <= self.i:
                    return True
        return False

    def carry(self, target, source):
        """a move of the allocator's: the value goes on in another register"""
        old = self.held.get(source.home)
        if old and old.moved_from is not None:
            raise IsVariable(old.web)           # moved once already: the first move was an assignment
        node = self.value_of(source, required=True)
        made = node.time
        held = self.put(target, node)
        node.time = made
        held.source = old.web
        held.key = old.key
        held.moved_from = held.source_home = source.home

    def clear_high(self, target, source):
        if source != 0:
            raise Unread("a high byte")
        low = Reg(target.home, "b")
        if self.is_var_register(low):
            raise Unread("a variable's high byte")
        node = self.value_of(low, required=True)
        self.held[target.home].taken = 1
        self.put(low, Node("ZX", "w", node))

    def high_byte(self, target):
        held = self.held.get(AX)
        if held is None or held.node.kind not in ("IDIV", "DIV") or held.node.size != "b":
            raise Unread("a high byte")
        held.node.rest = True
        self.store("b", target, Reg(AX, "b"))

    def store(self, size, target, source):
        if isinstance(source, Reg) and size == "b" and source.number < 8:
            source = Reg(source.home, "b")
        # x *= e with x in memory: the address serves twice (cgoper.c:258-290)
        if isinstance(target, Mem) and isinstance(source, Reg) and not self.is_var_register(source):
            held = self.held.get(source.home)
            tree = held.node if held and not held.taken else None
            if tree is not None and (tree.kind == "IMUL" or tree.kind in ("IDIV", "DIV") and tree.size == "b") \
                    and any(r != "bp" for r in target.registers):
                left = tree.kids[0]
                while left.kind in ("CBW", "ZX") and tree.size == "b":
                    left = left.kids[0]
                bases = [self.held.get(WORD[r]) for r in target.registers
                         if r != "bp" and not self.is_var_register(Reg(WORD[r], "w"))]
                if left.kind == "IND" and all(h and h.taken for h in bases) and left.key == target.key():
                    value = self.value_of(source)
                    return self.finish(Node("MULSET", size, left, tree.kids[1], op=value.kind,
                                            rest=getattr(value, "rest", False)), source)
        value = self.operand(source, size)
        if value.kind in ("IMUL", "IDIV", "DIV") and value.size == "b":
            left = value.kids[0]
            while left.kind in ("CBW", "ZX"):
                left = left.kids[0]
            return self.finish(Node("MULSET", size, left, value.kids[1], op=value.kind,
                                    rest=getattr(value, "rest", False)), source)
        if isinstance(target, Reg):
            place = self.variable(Reg(target.home, size if target.number < 8 else "w"), None)
            self.freed(target.home)
        else:
            place = self.operand(target, size)
        self.finish(Node("SET", size, place, value), source)

    def finish(self, node, source):
        self.root(node)
        if isinstance(source, Reg) and not self.is_var_register(source):
            held = self.held[source.home]           # the value of the assignment is still there
            node.time = self.time
            again = self.held[source.home] = Held(node, held.web, self.time)
            again.again, again.taken = True, 1

    def do_lea(self, line, size, target, source):
        raise Unread("the address of a local")

    def do_push(self, line, size, operand):
        node = self.operand(operand, "w")
        web = None
        if isinstance(operand, Reg) and not self.is_var_register(operand):
            web = self.held[operand.home]
        self.stack.append((node, web, self.time))

    def do_pop(self, line, size, target):
        if not self.stack:
            raise Unread("a pop of nothing")
        node, held, time = self.stack.pop()
        if held is None:
            raise Unread("a pop of something not saved")
        keep = node.time
        new = self.put(target, node)
        node.time, new.time = keep, held.time

    def do_call(self, line, size, target):
        if not isinstance(target, tuple):
            raise Unread("a call through a pointer")
        block, count = self.blocks[self.b], 0
        for n in range(self.i + 1, len(block)):
            after = block[n]
            if after.name == "pop" and after.operands[0].home == CX and n < self.i + 3 and self.stack[count:]:
                if self.webs.uses_of.get((self.b, n, CX)) or self.is_variable(self.webs.of_def(self.b, n, CX)):
                    break
                count += 1
                self.skip += 1
                continue
            if after.name == "add" and isinstance(after.operands[0], Reg) and after.operands[0].number == 11 \
                    and not count:
                count = after.operands[1] // 2
                self.skip = 1
            break
        if count > len(self.stack):
            raise Unread("a call that takes more than was pushed")
        taken = self.stack[len(self.stack) - count:]
        del self.stack[len(self.stack) - count:]
        node = Node("CALL", "w", *[value for value, _, _ in reversed(taken)], symbol=target[1])
        for r in (DX, BX, CX):
            old = self.held.pop(r, None)
            if old and not old.taken and not old.again:
                self.unread(old)
            self.freed(r)
        web = self.webs.of_def(self.b, self.i, AX)
        self.root(node)
        if self.is_variable(web):
            raise Unread("a call into a variable")
        self.put(Reg(AX, "w"), node)
        self.held[AX].again = True

    def do_cbw(self, line, size):
        node = self.value_of(Reg(AX, "b"), required=True)
        self.held[AX].taken = 1
        self.put(Reg(AX, "w"), Node("CBW", "w", node))

    def do_cwd(self, line, size):
        node = self.value_of(Reg(AX, "w"), required=True, keep=True)
        self.held[DX] = Held(Node("HIGH", "w"), None, self.time)
        self.held[DX].taken = 1
        self.divide = True

    def do_imul(self, line, size, operand):
        left = self.value_of(Reg(AX, size), required=True)
        right = self.operand(operand, size)
        self.held[AX].taken = 1
        self.put(Reg(AX, size), Node("IMUL", size, left, right))
        self.freed(DX)

    def do_idiv(self, line, size, operand):
        self.division("IDIV", size, operand)

    def do_div(self, line, size, operand):
        self.division("DIV", size, operand)

    def division(self, kind, size, operand):
        left = self.value_of(Reg(AX, "w"), required=True)       # AX whole, also when it divides by a byte
        right = self.operand(operand, size)
        if kind == "DIV" and size == "w":
            high = self.held.get(DX)
            if not high or high.node.kind != "CONST" or high.node.value:
                raise Unread("a division of 32 bits")
            high.taken = 1
        self.held[AX].taken = 1
        if size == "b":
            self.put(Reg(AX, "b"), Node(kind, "b", left, right))
            return
        rest = any(d[2] == DX for d in [(self.b, self.i, DX)] if self.webs.uses_of.get(d))
        node = Node(kind, "w", left, right, rest=rest)
        self.held.pop(DX, None)
        if rest:
            self.freed(AX)
            self.held.pop(AX, None)
            self.put(Reg(DX, "w"), node)
        else:
            self.freed(DX)
            self.put(Reg(AX, "w"), node)

    def do_xchg(self, line, size, first, second):
        a, b = self.held.get(first.home), self.held.get(second.home)
        if not a or not b or self.is_var_register(first) or self.is_var_register(second):
            raise Unread("an exchange with a variable")
        self.held[first.home], self.held[second.home] = b, a
        a.web, b.web = self.webs.of_def(self.b, self.i, second.home), self.webs.of_def(self.b, self.i, first.home)
        a.moved_from = b.moved_from = None

    def last_before_jump(self, block, i):
        return i + 2 == len(block) and block[i + 1].jump and block[i + 1].name != "jmp"

    def compare(self, kind, size, first, second):
        left = self.operand(first, size)
        self.root(Node(kind, size, left, self.operand(second, size)))

    def do_cmp(self, line, size, first, second):
        if isinstance(first, Reg) and not isinstance(second, Mem) and not self.is_var_register(first) \
                and self.held.get(first.home):
            self.assigned(self.held[first.home], self.items)
        self.compare("CMP", size, first, second)

    def do_test(self, line, size, first, second):
        self.compare("TEST", size, first, second)

    def do_neg(self, line, size, operand):
        self.unary("NEG", size, operand)

    def do_not(self, line, size, operand):
        self.unary("NOT", size, operand)

    def unary(self, kind, size, operand):
        if not isinstance(operand, Reg) or self.is_var_register(operand):
            raise Unread(kind + " in place")
        old = self.held.get(operand.home)
        self.again(operand, Node(kind, size, self.value_of(Reg(operand.home, size), required=True)), old)

    def again(self, operand, node, old):
        """the instruction left its result where its first operand was: if that came from another register, it
        may be for what is done with the result"""
        old.taken = 1
        held = self.put(Reg(operand.home, node.size), node)
        held.moved_from, held.source, held.source_home, held.changed = \
            old.moved_from, old.source, old.source_home, True

    def binary(self, line, name, size, operands, block, i):
        first = operands[0]
        second = operands[1] if len(operands) > 1 else None
        same = isinstance(first, Reg) and isinstance(second, Reg) and first.number == second.number
        if same and name == "or" and self.last_before_jump(block, i):
            node = self.operand(first, size)
            return self.root(Node("CMP", size, node, Node("CONST", size, value=0)))
        if same and name == "xor":
            if self.is_var_register(first, define=True):
                return self.store(size, first, 0)
            self.wants_register(first, 0)
            return self.put(first, Node("CONST", size, value=0))
        if name == "sbb":
            held = self.held.get(first.home)
            following = block[i + 1:i + 2]
            if not same or not held or held.taken or held.node.kind != "NEG" or not following \
                    or following[0].name != "inc":
                raise Unread("sbb")
            node = held.node.kids[0]
            held.taken = 1
            self.skip = 1
            return self.put(first, Node("LNOT", "w", node))
        bits = 0xFF if size == "b" else 0xFFFF
        in_place = not isinstance(first, Reg) or self.is_var_register(first)
        kind = {"inc": "ADD", "dec": "SUB"}.get(name, name.upper())
        if name in ("inc", "dec"):
            value = line.repeat if in_place or name == "inc" else -line.repeat & bits
            if not in_place:
                kind = "ADD"                    # x - c is x + -c (simplify.c:512)
            source = Node("CONST", size, value=value)
        elif name in ("shl", "shr", "sar"):
            source = Node("CONST", "b", value=line.repeat) if isinstance(second, int) else None
        else:
            source = None
        if in_place:
            if source is not None and kind in ("ADD", "SUB") and self.after_reading(first, kind, size, source):
                return None
            if source is None:
                source = self.operand(second, "b" if name in ("shl", "shr", "sar") else size,
                                      required=name in ("shl", "shr", "sar"))
            elif isinstance(second, int) and name not in ("inc", "dec", "shl", "shr", "sar"):
                source = Node("CONST", size, value=second)
            target = self.operand(first, size) if not isinstance(first, Reg) else \
                self.variable(Reg(first.home, size if first.number < 8 else "w"), None)
            return self.root(Node("OPSET", size, target, source, op=kind,
                                  key=first.key() if isinstance(first, Mem) else ("r", first.home)))
        if source is None:
            if name in ("shl", "shr", "sar"):
                source = self.operand(second, "b", required=True)
            else:
                source = self.operand(second, size)
        old = self.held.get(first.home)
        return self.again(first, Node(kind, size, self.value_of(Reg(first.home, size), required=True), source), old)

    def after_reading(self, target, kind, size, step):
        """x++ whose old value is wanted: it was read, and still waits (cgexpr.c:1023-1048)"""
        key = target.key() if isinstance(target, Mem) else ("r", target.home)
        for held in self.held.values():
            node = held.node
            if held.taken or held.key != key or node.kind not in ("VAR", "IND") or held.time != self.time - 1:
                continue
            if isinstance(target, Mem) and target.registers and target.registers != ("bp",):
                if not all(self.held.get(WORD[r]) and self.held[WORD[r]].taken for r in target.registers):
                    continue
            node_time = node.time
            place = Node(node.kind, size, *node.kids)
            place.__dict__.update({k: v for k, v in node.__dict__.items() if k not in ("kids", "time", "size")})
            node.__dict__.clear()
            node.__dict__.update(Node("POST", size, place, step, op=kind).__dict__)
            node.time = node_time
            return True
        return False


# ---------------------------------------------------------------- the front end again

class Op:
    __slots__ = ("code", "flags", "fields")

    def __init__(self, code, flags, **fields):
        self.code, self.flags, self.fields = code, flags, fields


class Block:
    def __init__(self, kind, first):
        self.kind, self.first, self.count, self.jump, self.target, self.flags = kind, first, 0, 0, None, 0


# OPERATOR_CLASS_TABLE and REGISTER_NEED_TABLE (flowblk.c:514): 0 for a leaf, 1 or 2 for an operator, 5 for a call
def table_need(node, leaf=None):
    own = own_need(node)
    return own if leaf is None else max(own, 1) if leaf else min(own, 1)


def own_need(node):
    kind, word = node.kind, node.size == "w"
    if kind in ("VAR", "CONST", "ADDR"):
        return 0
    if kind == "CALL":
        return 5
    if kind == "OPSET" and node.op in ("SHL", "SHR", "SAR") or kind == "MULSET" \
            or kind in ("IMUL", "IDIV", "DIV", "SHL", "SHR", "SAR"):
        return 2 if word else 1
    if kind == "JOIN":
        return 1 if truth(node) else 0
    return 1


def truth(node):
    """a comparison used as a value is ?1:0 (cgexpr.c:500)"""
    return [kid.kind == "CONST" and kid.value for kid in node.kids] == [1, 0]


def need(node, leaf=0):
    """LABEL_REGISTER_NEED (flowblk.c:528), without the sign: the least, or with leaf=1 the most.  Under a
    conversion that makes no op a node counts as 1 in its parent, whatever it is"""
    kids, own = node.kids, own_need(node)
    if node.kind in ("VAR", "CONST", "ADDR"):
        return leaf
    if node.kind == "SHL" and not leaf:
        own = 1                                 # the index of a pointer has a pointer's kind
    if node.kind == "JOIN":
        return max([own, 1] + [need(kid, leaf) for kid in kids]
                   + [need(x, leaf) for x in node.condition if isinstance(x, Node)])
    if node.kind == "CALL":
        return max([own] + [need(kid, leaf) for kid in kids])
    if len(kids) == 1:
        return max(own, need(kids[0], leaf))
    left, right = need(kids[0], leaf), need(kids[1], leaf)
    if node.kind == "POST":
        left += own
    return max(right, left, own, min(right + table_need(kids[0], leaf), left + table_need(kids[1], leaf)))


def plain_need(node):
    """the same with no conversion"""
    kids, own = node.kids, own_need(node)
    if len(kids) != 2 or node.kind in ("JOIN", "CALL"):
        return max([own] + [plain_need(kid) for kid in kids])
    left, right = plain_need(kids[0]), plain_need(kids[1])
    return max(right, left, own, min(right + own_need(kids[0]), left + own_need(kids[1])))


class Writer:
    def __init__(self, reader, codes):
        self.reader, self.code = reader, codes
        self.ops, self.blocks = [None], []
        self.vars, self.order = {}, []
        self.char = False           # the function returns a char

    # ---- ops (codenode.c)
    def new(self, name, flags=0, left=0, right=0):
        """NEW_CODE_NODE: what an op does to its operands' flags"""
        if left and name in ("MOV_W", "MOV_B"):
            self.ops[left].flags |= 4
        if left and flags & 2:
            self.ops[left].flags |= 1
        for operand in (left, right):
            if operand:
                self.ops[operand].flags |= 8
        self.ops.append(Op(self.code[name], flags, left=left, right=right))
        return len(self.ops) - 1

    def leaf(self, name, var, offset):
        self.ops.append(Op(self.code[name], 0, var=self.entry(var), offset=offset & 0xFFFF))
        return len(self.ops) - 1

    def constant(self, name, low, high=0):
        self.ops.append(Op(self.code[name], 0, low=low, high=high))
        return len(self.ops) - 1

    def entry(self, place):
        """FIND_OR_ADD_VARIABLE (regvars.c:105): the entry is made at the first use"""
        if place not in self.vars:
            self.vars[place] = {"access": 0, "sizes": set(), "offset": False, "zx": False}
            self.order.append(place)
        return place

    # ---- expressions (cgexpr.c, cgoper.c, cgcall.c)
    def pair(self, left, right, assignment=False, copied=False):
        """both operands, in the order of LABEL_REGISTER_NEED (cgoper.c:67-75)"""
        a, b = left.when(), right.when()
        if copied and left.kind == "IND":       # its address is made here, and it is read later
            a = left.kids[0].when()
        if a is not None and b is not None and a[0] != b[0]:
            first = a[0] < b[0]                 # the instructions show it
            if self.reader.strict and first and need(left, 1) + (not assignment) <= need(right):
                raise IsVariable(a[1])          # and the front end would not: they are two statements
            if self.reader.strict and not first and need(right, 1) + assignment <= need(left):
                raise IsVariable(b[1])
        else:
            a, b = plain_need(left), plain_need(right)
            first = a > b or a == b and not assignment
        if first:
            x = self.gen(left)
            return x, self.gen(right)
        y = self.gen(right)
        return self.gen(left), y

    def gen(self, node):
        kind, size = node.kind, "_" + node.size.upper()
        if kind == "VAR":
            return self.leaf("VAR" + size, node.place, getattr(node, "offset", 0))
        if kind == "CONST":
            value = node.value & (0xFF if node.size == "b" else 0xFFFF)
            return self.constant("CONST" + size, value)
        if kind == "ADDR":
            return self.leaf("ADDR_OFF", ("global", node.symbol), node.offset)
        if kind == "IND":
            return self.new("IND" + size, 0, self.gen(node.kids[0]))
        if kind in ("NEG", "NOT"):
            return self.new(kind + size, 0, self.gen(node.kids[0]))
        if kind == "CBW":
            return self.new("CBW", 0, self.gen(node.kids[0]))
        if kind == "ZX":
            return self.new("MOV_W_B", 0, self.gen(node.kids[0]))
        if kind == "LNOT":                      # cgoper.c:332
            value = self.gen(node.kids[0])
            if node.kids[0].size == "b":
                self.new("CBW", 0, value)
            value = self.new("NEG_W", 0x10, value)
            value = self.new("SBB_W", 0x20, value, value)
            return self.new("INC_W", 0, value)
        if kind == "CALL":
            return self.call(node)
        if kind == "JOIN":
            return self.join(node)
        if kind == "SET":
            left, right = self.pair(*node.kids, assignment=True)
            return self.new("MOV" + size, 2, left, right)
        if kind == "OPSET":
            left, right = self.pair(*node.kids, assignment=True)
            return self.new(node.op + size, 2, left, right)
        if kind == "MULSET":
            return self.multiply_assign(node)
        if kind == "POST":                      # cgexpr.c:1023
            left = self.gen(node.kids[0])
            right = self.gen(node.kids[1])
            value = self.new("COPY" + size, 0, left)
            self.new(node.op + size, 2, left, right)
            return value
        if kind in ("CMP", "TEST"):             # the left one first (cgexpr.c:651-664)
            left = self.gen(node.kids[0])
            return self.new(kind + size, 0, left, self.gen(node.kids[1]))
        if kind == "IMUL":                      # the first made is the left one (cgoper.c:172)
            left = self.gen(node.kids[0])
            return self.new("IMUL_W", 0, left, self.gen(node.kids[1]))
        if kind == "IDIV":                      # cgoper.c:191
            left, right = self.pair(*node.kids)
            self.new("CWD", 0x10, left)
            return self.new("IDIV_REM_W" if node.rest else "IDIV_W", 0x20, left, right)
        if kind == "DIV":                       # cgoper.c:195
            left, right = self.pair(*node.kids)
            self.new("TO_AX_DX", 0x10, 0, self.constant("CONST_W", 0))
            return self.new("DIV_REM_W" if node.rest else "DIV_W", 0x20, left, right)
        left, right = self.pair(*node.kids)
        return self.new(kind + size, 0, left, right)

    def multiply_assign(self, node):
        """*=, and /= and %= of bytes, done in a register (cgoper.c:258-290)"""
        size = "_" + node.size.upper()
        left, right = self.pair(*node.kids, assignment=True, copied=True)
        copy = self.new("COPY" + size, 0, left)
        if node.op == "IMUL":
            value = self.new("IMUL" + size, 0, copy, right)
        elif node.op == "IDIV":
            self.new("CBW", 0x10, copy)
            value = self.new("IDIV_REM_B" if node.rest else "IDIV_B", 0x30 if node.rest else 0x20, copy, right)
        else:
            value = self.new("DIV_B", 0, self.new("MOV_W_B", 0, copy), right)
        if node.op != "IMUL" and node.rest:
            self.ops.append(Op(self.code["REG_B"], 0, word1=AH, word2=0))
            value = len(self.ops) - 1
        result = self.new("MOV" + size, 2, left, value)
        self.ops[left].flags &= ~4
        return result

    def call(self, node):
        """cgcall.c:343-412: the last argument first"""
        self.constant("LOST_REGS", LOST)
        for argument in reversed(node.kids):
            value = self.gen(argument)
            self.new("PUSH_B" if argument.size == "b" else "PUSH_W", 0, value)
        result = self.leaf("CALL_NEAR", ("global", node.symbol), LOST)
        self.vars[("global", node.symbol)]["call"] = True
        if node.kids:
            self.constant("ADD_SP", 2 * len(node.kids))
        return result

    def join(self, node):
        """?: (cgexpr.c:307-357)"""
        join, other = Block(3, len(self.ops)), Block(3, len(self.ops))
        self.constant("LOST_REGS", LOST)
        for item in node.condition:
            if isinstance(item, Jump) and item.target == node.target:
                item.label = other
        self.items(node.condition)
        self.items(node.one)
        first = self.new("ARM_VALUE", 0, self.gen(node.kids[0]))
        self.jump(1, join)
        self.append(other)
        self.items(node.two)
        value = self.gen(node.kids[1])
        second = self.new("ARM_VALUE", 0, value, first)
        self.append(join)
        return self.new("JOINED_VALUE", 0, first, second)

    # ---- blocks (flowblk.c, stmtblk.c)
    def append(self, block):
        self.close()
        self.blocks.append(block)

    def close(self):
        """the ops made since the last block, as a code block (NEW_BLOCK, JOIN_BLOCK_CHAINS)"""
        made = sum(block.count for block in self.blocks)
        if made < len(self.ops) - 1:
            block = Block(0, made + 1)
            block.count = len(self.ops) - 1 - made
            self.blocks.append(block)

    def jump(self, kind, label):
        self.close()
        last = self.blocks[-1]
        if last.kind != 0 or last.jump:
            last = Block(0, len(self.ops))
            self.blocks.append(last)
        last.jump, last.target = kind, label

    def items(self, items):
        for item in items:
            if isinstance(item, Node):
                self.started = len(self.ops)
                self.gen(item)
            elif isinstance(item, Jump):
                self.jump(item.kind, item.label or self.label_of(item))
            elif item[0] == "return":
                if item[1] is not None:
                    self.char = item[1].size == "b"
                    self.new("TO_AX_DX", 0, self.gen(item[1]))
                self.jump(1, self.end)
            else:
                self.enter(item[1])

    def label_of(self, jump):
        """conditional jumps have a label each: the end of an if, the top of a do; the others share a goto's"""
        if jump.kind == 1:
            key = ("goto", jump.target)
        elif jump.target > jump.at:
            key = ("if", jump.target, jump.at)
        else:
            key = ("do", jump.target, jump.at)
        if key not in self.labels:
            self.labels[key] = Block(3, len(self.ops) if jump.kind == 1 else self.started)
        return self.labels[key]

    def enter(self, b):
        if b == len(self.reader.blocks) - 1:
            gone = [key for key in self.jumps if key[1] == b and key[0] != "goto"]
            if not gone:
                return
        kinds = [key for key in self.jumps if key[1] == b]
        for key in sorted((k for k in kinds if k[0] == "if"), key=lambda k: -k[2]):
            self.append(self.labels[key])
        for key in (k for k in kinds if k[0] == "goto" and b != len(self.reader.blocks) - 1):
            self.labels.setdefault(key, Block(3, len(self.ops)))
            self.append(self.labels[key])
        for key in sorted((k for k in kinds if k[0] == "do"), key=lambda k: -k[2]):
            label = self.labels[key] = Block(3, len(self.ops))
            label.flags = 1
            self.append(label)

    def all_jumps(self, items, managed=()):
        for item in items:
            if isinstance(item, Jump):
                if item.target not in managed:
                    kind = "goto" if item.kind == 1 else "if" if item.target > item.at else "do"
                    yield (kind, item.target) if kind == "goto" else (kind, item.target, item.at)
            elif isinstance(item, tuple):
                if item[0] == "return" and item[1] is not None:
                    yield from self.in_tree(item[1])
            else:
                yield from self.in_tree(item)

    def in_tree(self, node):
        if node.kind == "JOIN":
            yield from self.all_jumps(node.condition, (node.target,))
            yield from self.all_jumps(node.one)
            yield from self.all_jumps(node.two)
        for kid in node.kids:
            yield from self.in_tree(kid)

    def function(self, items):
        self.labels, self.started = {}, 1
        self.jumps = sorted(set(self.all_jumps(items)))
        self.end = Block(3, 0)
        self.blocks = [Block(1, 1)]
        self.items(items)
        self.append(Block(2, len(self.ops)))
        self.append(self.end)
        return self.variables(), self.text()

    # ---- variables and the C around them
    def variables(self):
        """the table: the parameters (funcdef.c:366), the locals (extdecl.c:708), then the globals as they are
        first used"""
        reverse = {number: name for name, number in self.code.items()}
        for op in self.ops[1:]:
            if "var" not in op.fields:
                continue
            entry, name = self.vars[op.fields["var"]], reverse[op.code]
            if name == "ADDR_OFF":
                entry["access"] |= 0x34
                entry["offset"] = True
            elif name == "CALL_NEAR":
                entry["access"] |= 0x34
            else:
                entry["access"] |= 0x20 if op.flags & 4 else 0x40       # MARK_VARIABLE_ACCESS (codenode.c:105)
                entry["sizes"].add(name[-1])
                entry["offset"] |= bool(op.fields["offset"])
        for op in self.ops[1:]:
            if op.code == self.code["MOV_W_B"] and "var" in self.ops[op.fields["left"]].fields:
                self.vars[self.ops[op.fields["left"]].fields["var"]]["zx"] = True
        loads = {register.home: (place, register.size) for register, place in self.reader.loads.values()}
        places = {}                             # bp -> entry
        for place in self.order:
            if place[0] == "frame" and place[1] >= 4:
                places[place[1]] = place
        for home, (bp, size) in loads.items():
            place = ("register", home)
            self.vars.setdefault(place, {"access": 0, "sizes": {size.upper()}, "offset": False, "zx": False})
            self.vars[place]["load"] = size
            places[bp] = place
        table = []
        for bp in range(4, max(places, default=2) + 1, 2):
            place = places.get(bp, ("unused", bp))
            self.vars.setdefault(place, {"access": 0, "sizes": {"W"}, "offset": False, "zx": False})
            table.append((place, "param"))
        done = {place for place, _ in table}
        table += [(p, "local") for p in self.order if p not in done and p[0] != "global"]
        table += [(p, "global") for p in self.order if p[0] == "global"]
        self.table = []
        for place, what in table:
            entry = self.vars[place]
            byte = entry["sizes"] == {"B"} if "load" not in entry else entry["load"] == "b"
            kind = (2 if entry["zx"] else 1) if byte else 5
            if place[0] == "global":
                name = "g" + place[1][1:]
                if entry.get("call"):
                    kind = 18
                elif entry["offset"]:
                    kind = 17
            elif place[0] == "register":
                name = "r" + NAME[place[1]]
            else:
                name = ("p%d" if place[1] > 0 else "m%d") % abs(place[1])
            flags = entry["access"] | {"param": 0x20, "local": 0, "global": 0x24}[what]
            self.table.append((place, name, what, kind, flags, byte))
        self.number = {place: n for n, (place, *_) in enumerate(self.table, 1)}
        return self.source()

    def source(self):
        types = {1: "char", 2: "unsigned char", 5: "int"}
        lines, locals_, body, parameters = [], [], [], []
        for place, name, what, kind, flags, byte in self.table:
            if what == "param":
                parameters.append(f"{types[kind]} {name}")
            elif what == "local":
                locals_.append(f"    {types[kind]} {name};")
            elif kind == 18:
                lines.append(f"extern int {name}();")
                body.append(f"    {name}();")
            elif kind == 17:
                lines.append(f"extern {'char' if byte else 'int'} {name}[];")
                body.append(f"    {name}[0] = 0;")
            else:
                lines.append(f"extern {types[kind]} {name};")
                body.append(f"    {name} = 0;")
        head = f"{'char' if self.char else 'int'} f({', '.join(parameters) or 'void'})"
        return "\n".join([*lines, head, "{", *locals_, *body, "}"]) + "\n"

    def text(self):
        number = {id(block): n for n, block in enumerate(self.blocks, 1)}
        out = ["state A version=1", "function f",
               f"global ops={len(self.ops) - 1} return_label={len(self.blocks)} outer_scope=1 used_regs=0 "
               "claimed_regs=0 params_address=0"]
        for n, block in enumerate(self.blocks, 1):
            if block.kind == 1:
                line = "kind=1 refs=0 tree_regs=0 count=0 jump=0 parent=0 info=10 own_regs=0 child=0 sibling=0"
            elif block.kind == 2:
                line = f"kind=2 refs=0 first={block.first} count=0 jump=0 entry=1"
            else:
                target = number[id(block.target)] if block.target else 0
                line = f"kind={block.kind} refs=0 first={block.first} count={block.count} jump={block.jump} target={target}"
            out.append(f"block {n} {line} flags={block.flags} weight=1")
        for n, (place, name, what, kind, flags, byte) in enumerate(self.table, 1):
            out.append(f"var {n} name={name} scope=1 type_kind={kind} register=0 preferred=255 "
                       f"symbol_kind={ {'param': 6, 'local': 5, 'global': 2}[what]} flags={flags} offset=0 uses=0 "
                       "es_weight=0 index_weight=0 shift_uses=0 stamp=0 excluded=0")
        for n, op in enumerate(self.ops[1:], 1):
            fields = dict(op.fields)
            if "var" in fields:
                fields["var"] = self.number[fields["var"]]
            out.append(f"op {n} code={op.code} flags={op.flags} register=0 class=0 "
                       + " ".join(f"{name}={value}" for name, value in fields.items()))
        return "\n".join([*out, "end"]) + "\n"


def undo(text, codes):
    frame, blocks = read(text)
    for strict in (True, False):
        reader = Reader(frame, blocks)
        reader.strict = strict          # the order of two operands says that they are two statements
        try:
            return reader.run(lambda items: Writer(reader, codes).function(items))
        except Unread:
            if not strict:
                raise


def op_codes():
    import states
    return {name: number for number, name in states.op_names().items()}


if __name__ == "__main__":
    if any(not option.startswith("-") for option in sys.argv[1:]):
        sys.exit(__doc__)
    others = [option for option in sys.argv[1:] if option not in ("-ms", "-c")]
    if others:                                  # with -O the blocks are worked on before A
        sys.exit(f"undo.py: not known with {' '.join(others)} (registers.md)")
    try:
        source, state = undo(sys.stdin.read(), op_codes())
    except Unread as error:
        sys.exit(f"undo.py: {error}")
    sys.stdout.write(source + "=== A\n" + state)
