"""Says whether some C can lead TCC's front end to a state A.

    python3 possible.py -ms < both.txt        the C, a line "=== A", and the state (undo.py writes this)

    why = check(source, state)                None, or the reason why not

It ends with 0 when the state is possible; else with 1 and one line.  That the state gives the
right bytes is no part of the question: many impossible states do.  undo.py neither uses this
nor is used here.  Each rule is what a function of tc101/port/src does, named beside it.

What it knows (registers.md): with -ms, and -O, -G, -Z and -k- or not, one function, words and bytes, near data, near
calls, also through a pointer, local arrays and the address of a local.  Nothing of a long, a switch, a
far pointer, the other models or the check of -N: what is out of that is refused as unknown.  decomp.py
does not need it, for there the C itself is compiled."""
import re
import sys

import states

ENTRY, EXIT, LABEL, CODE = 1, 2, 3, 0
USED, WRITTEN, IN_OPERAND, IN_PLACE, FIRST, SECOND = 8, 4, 1, 2, 0x10, 0x20         # codeop.h, COPF_
LOST = 0x1055                                   # AX, DX, BX, CX and ES (cgcall.c:389, cgexpr.c:316)
CHAR, UCHAR, INT, UINT, POINTER, ARRAY, FUNCTION, STRUCT = 1, 2, 5, 6, 13, 17, 18, 19        # kind.h
OWN, GLOBAL, OWN_STATIC, LOCAL, PARAM = 1, 2, 3, 5, 6

LEAVES = {"VAR_B", "VAR_W", "ADDR_OFF", "CONST_B", "CONST_W"}
BINARY = {"ADD", "SUB", "AND", "OR", "XOR", "SHL", "SHR", "SAR"}
ASSIGN = {f"{name}_{size}" for name in BINARY | {"MOV"} for size in "BW"}
UNARY = {"NEG_B", "NEG_W", "NOT_B", "NOT_W", "CBW", "MOV_W_B", "IND_B", "IND_W"}
# bytes are promoted, so on them these come only from an assignment operator (OPERATOR_RULES, cgoper.c:78)
ONLY_ASSIGNED = {"SHR_B", "SAR_B"}
# a conversion to char goes into the operands of these: their word is never read as a byte
CONVERTED = {"ADD_W", "SUB_W", "AND_W", "OR_W", "XOR_W", "SHL_W", "NEG_W", "NOT_W", "CONST_W", "ADDR_OFF",
             "CBW", "MOV_W_B", "IND_W"}         # not VAR_W: x = y-- reads y before the op that takes 1 off


KNOWN = {"-ms", "-c", "-O", "-G", "-Z", "-k-"}  # with -O the state is O, the front end's; without it A is the same
LOOPS = {3 ** n for n in range(10)}             # with -G what is in a loop weighs three times more, up to 8191 (stmtc.c:66)


class Impossible(Exception):
    pass


def must(holds, why):
    if not holds:
        raise Impossible(why)


# ---------------------------------------------------------------- the C: what it declares
TYPES = {"char": CHAR, "signed char": CHAR, "unsigned char": UCHAR, "int": INT, "signed": INT, "signed int": INT,
         "short": INT, "unsigned": UINT, "unsigned int": UINT, "void": 0}
WORDS = {"char", "int", "unsigned", "signed", "short", "void", "register", "extern", "static", "auto", "struct"}


class Declared:
    """the names of a C file with one function: outside, parameters, and locals as they come"""
    def __init__(self, text):
        text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
        self.tokens = re.findall(r"'(?:\\.|[^'])*'|\"(?:\\.|[^\"])*\"|[A-Za-z_]\w*|\d\w*|\S", text)
        self.globals, self.parameters, self.locals, self.name = {}, [], [], None
        self.prototypes = {}                    # function -> the kinds of its arguments, and whether there may be more
        self.initialised = self.static = self.old = False       # old: f(a), with no prototype
        depth, at = 0, 0
        while at < len(self.tokens):
            token = self.tokens[at]
            if token == "{":
                depth += 1
            elif token == "}":
                depth -= 1
            elif token in WORDS and (at == 0 or self.tokens[at - 1] in "{};"):
                at = self.declaration(at, depth)
                continue
            at += 1

    def base(self, at):
        words, register = [], False
        while self.tokens[at] in WORDS:
            if self.tokens[at] == "struct":     # struct name, with or without what it has
                at += 1 + (self.tokens[at + 1] != "{")
                return STRUCT, register, self.close(at) + 1 if self.tokens[at] == "{" else at
            register |= self.tokens[at] == "register"
            if self.tokens[at] not in ("register", "extern", "static", "auto"):
                words.append(self.tokens[at])
            at += 1
        must(" ".join(words) in TYPES or not words, "the C has a type this does not know")
        return TYPES[" ".join(words)] if words else INT, register, at

    def declarator(self, kind, at):
        """(name, type kind, place after it, where its parameters start)"""
        while self.tokens[at] == "*":
            kind, at = POINTER, at + 1
        if self.tokens[at] == "(":              # (*p)(int), (*t[])(int), (*p)[3]
            name, kind, _, _ = self.declarator(kind, at + 1)
            at = self.close(at) + 1
            if self.tokens[at] == "(":
                self.prototypes[name] = self.prototype(at + 1)
            while self.tokens[at] in ("(", "["):
                at = self.close(at) + 1
            return name, kind, at, None
        name, at, inside = self.tokens[at], at + 1, None
        if self.tokens[at] == "[":
            kind, at = ARRAY, self.close(at) + 1
        elif self.tokens[at] == "(":
            kind, inside, at = FUNCTION, at + 1, self.close(at) + 1
        return name, kind, at, inside

    def close(self, at):
        depth = 0
        while True:
            depth += (self.tokens[at] in "([{") - (self.tokens[at] in ")]}")
            if not depth:
                return at
            at += 1

    def declaration(self, at, depth):
        start = at
        base, register, at = self.base(at)
        if self.tokens[at] == ";":              # struct name { ... };
            return at + 1
        while True:
            name, kind, at, inside = self.declarator(base, at)
            if depth:
                self.locals.append((name, kind, register))
            elif inside and self.tokens[at] == "{":
                must(self.name is None, "the C has more than one function")
                self.name, self.returns = name, base
                self.static = "static" in self.tokens[start:at]
                self.read_parameters(inside)
                return at
            else:
                self.globals[name] = kind
                if inside:
                    self.prototypes[name] = self.prototype(inside)
            if self.tokens[at] == "=":
                self.initialised = True
                while self.tokens[at] not in (",", ";"):
                    at = self.close(at) + 1 if self.tokens[at] in "([{" else at + 1
            if self.tokens[at] != ",":
                return at + 1
            at += 1

    def prototype(self, at):
        """what the arguments are made into; None when the C does not say, f()"""
        end = self.close(at - 1)
        if at == end:
            return None
        kinds, one, depth = [], [], 0
        for token in [*self.tokens[at:end], ","]:
            if token == "," and not depth:
                more = one[:1] == ["."]
                if not more and one != ["void"]:
                    kinds.append(FUNCTION if set(one) & set("*[(") else CHAR if "char" in one else INT)
                one = []
            else:
                depth += (token in "([") - (token in ")]")
                one.append(token)
        return kinds, more

    def read_parameters(self, at):
        while self.tokens[at] != ")":
            self.old |= self.tokens[at] not in WORDS
            base, register, at = self.base(at)
            if self.tokens[at] == ")":
                return
            name, kind, at, _ = self.declarator(base, at)
            self.parameters.append((name, POINTER if kind == ARRAY else kind, register))
            at += self.tokens[at] == ","


# ---------------------------------------------------------------- the state
class State:
    def __init__(self, text):
        self.names, self.fast = states.op_names(), False        # fast: with -G
        self.blocks, self.vars, self.ops, self.all, self.function = [None], [None], [None], None, None
        last = None
        for kind, number, fields in states.parse(text):
            if kind == "state":
                self.point = next(iter(fields), None)
            elif kind == "global":
                self.all = fields
            elif kind in ("block", "var", "op"):
                table = {"block": self.blocks, "var": self.vars, "op": self.ops}[kind]
                must(number == len(table), f"{kind} {number} is out of its turn")
                table.append(fields)
            elif kind == "function":
                self.function = next(iter(fields), None)
            last = kind
        must(last == "end" and self.all, "the state is not whole")
        for op in self.ops[1:]:
            op["name"] = self.names.get(op["code"], "?")

    def check(self, declared):
        must(declared.name and self.function in (None, declared.name), "the state is of another function")
        self.declared = declared
        self.numbers()
        self.scopes()
        self.ranges()
        self.trees()
        self.labels()
        self.flags()
        self.signs()
        self.variables()

    # ---- what the front end has not filled yet
    def numbers(self):
        """what the register stage fills in is still as it was made: NEW_BLOCK and its kin (flowblk.c:49-160),
        FIND_OR_ADD_VARIABLE (regvars.c:105), NEW_CODE_NODE (codenode.c:57)"""
        want = {"ops": len(self.ops) - 1, "return_label": len(self.blocks) - 1, "outer_scope": 1, "used_regs": 0,
                "claimed_regs": 0, "params_address": 0}
        for name, value in want.items():
            must(self.all.get(name) == value, f"{name} is {self.all.get(name)}, not {value}")
        for n, block in enumerate(self.blocks[1:], 1):
            must(block["kind"] in (ENTRY, EXIT, LABEL, CODE), f"block {n}: no such kind")
            zero = {ENTRY: ("refs", "tree_regs", "count", "jump", "own_regs"), EXIT: ("refs", "count", "jump"),
                    LABEL: ("refs", "count", "jump", "target"), CODE: ("refs",)}[block["kind"]]
            for name in zero:
                must(block[name] == 0, f"block {n}: {name} is not 0 before the register stage")
            must(block["weight"] == 1 or self.fast and n > 1 and block["weight"] in LOOPS, f"block {n}: weight is not 1 (flowblk.c:162)")
            must(block["flags"] == 0 or block["kind"] == LABEL and block["flags"] == 1,
                 f"block {n}: flags {block['flags']}")
        for n, var in enumerate(self.vars[1:], 1):
            for name in ("register", "offset", "uses", "es_weight", "index_weight", "shift_uses", "stamp", "excluded"):
                must(var[name] == 0, f"var {n}: {name} is not 0 before the register stage")
            must(var["preferred"] == 255, f"var {n}: preferred is not 255")
        for n, op in enumerate(self.ops[1:], 1):
            must(op["register"] == 0 and op["class"] == 0, f"op {n}: it has a register already")

    # ---- the scopes (APPEND_SCOPE_ENTER_BLOCK, stmtblk.c:65; NEW_SCOPE_ENTER_BLOCK, flowblk.c:61)
    def scopes(self):
        blocks, last = self.blocks, len(self.blocks) - 1
        must(last >= 3 and blocks[1]["kind"] == ENTRY and blocks[1]["parent"] == 0, "block 1 is not the function's scope")
        must(blocks[last]["kind"] == LABEL and blocks[last]["first"] == 0 and blocks[last]["flags"] == 0,
             "the last block is not the return's label")
        must(blocks[last - 1]["kind"] == EXIT and blocks[last - 1]["entry"] == 1, "the function's scope does not end it")
        open_scopes, children, self.scope_of = [], {}, {}
        entries = [n for n, block in enumerate(blocks) if block and block["kind"] == ENTRY]
        for n, block in enumerate(blocks[1:], 1):
            if block["kind"] == ENTRY:
                parent = open_scopes[-1] if open_scopes else 0
                must(block["parent"] == parent, f"block {n}: its scope is not inside block {block['parent']}'s")
                must(n == 1 or parent, f"block {n}: a scope outside the function's")
                must(block["info"] == 10 + 8 * entries.index(n), f"block {n}: info is not its scope's")
                must(block["sibling"] == children.get(parent, 0), f"block {n}: sibling is not the scope before it")
                children[parent] = n
                open_scopes.append(n)
            self.scope_of[n] = open_scopes[-1] if open_scopes else 0
            if block["kind"] == EXIT:
                must(open_scopes and block["entry"] == open_scopes[-1], f"block {n}: it ends a scope that is not open")
                open_scopes.pop()
        for n in entries:
            must(blocks[n]["child"] == children.get(n, 0), f"block {n}: child is not its last inner scope")

    # ---- the blocks of code (NEW_BLOCK, flowblk.c:49; JOIN_BLOCK_CHAINS, flowblk.c:81)
    def ranges(self):
        self.block_of, self.last_of = {}, {}
        for n, block in enumerate(self.blocks[1:], 1):
            if block["kind"] != CODE:
                continue
            must(block["count"] or block["jump"] or self.blocks[n - 1].get("jump", 0) > 1,     # an if of nothing
                 f"block {n}: neither ops nor a jump")
            must(1 <= block["first"] <= len(self.ops) and block["count"] >= 0, f"block {n}: its ops do not exist")
            for op in range(block["first"], block["first"] + block["count"]):
                must(op < len(self.ops) and op not in self.block_of, f"block {n}: op {op} is no op of its own")
                self.block_of[op] = n
            self.last_of[n] = block["first"] + block["count"] - 1 if block["count"] else 0
            before = self.blocks[n - 1]
            must(before["kind"] != CODE or before["jump"], f"block {n}: it would be one with the block before it")
            must(0 <= block["jump"] <= 11, f"block {n}: no such jump")
            if block["jump"]:
                target = block["target"]
                must(0 < target < len(self.blocks) and self.blocks[target]["kind"] == LABEL,
                     f"block {n}: it jumps to no label")
            else:
                must(block["target"] == 0, f"block {n}: a target without a jump")
        must(len(self.block_of) == len(self.ops) - 1, "an op is in no block")

    # ---- the ops: each tree is made whole, operands first, before the next one
    def trees(self):
        self.want = [0] * len(self.ops)         # the flags NEW_CODE_NODE leaves (codenode.c:57)
        self.need, self.table = {}, {}          # EXPR_REGISTER_NEED (flowblk.c:518) gives the second
        self.starts = set()
        self.stack = []                         # values that wait, and ("lost", op, pushes) or ("arm", op, ...)
        n = 1
        while n < len(self.ops):
            if not self.stack or isinstance(self.stack[-1], tuple):
                self.starts.add(n)
            n = self.one(n)
            must(not self.crossing(n - 1), f"op {n - 1}: a value waits where the statement ends")
        must(not self.stack, "a value nobody uses")


    def crossing(self, n):
        """values wait only over the jumps of a ?: (cgexpr.c:307-357)"""
        block = self.block_of[n]
        if self.last_of[block] != n or not self.stack:
            return False
        return not any(isinstance(x, tuple) for x in self.stack)

    def take(self, n, flags=0):
        """an operand: used, and whatever else its user marks"""
        self.want[n] |= USED | flags

    def push(self, n):
        """the value waits for the next op, or it is a statement's and dropped"""
        op, block = self.ops[n], self.block_of[n]
        if op["flags"] & USED:
            self.stack.append(n)
        elif not op["flags"] & IN_PLACE and op["name"] not in ("CALL_NEAR", "CALL_IND_NEAR", "IND_B", "IND_W"):  # *p++; reads *p
            must(self.last_of[block] == n and self.blocks[block]["jump"] > 1, f"op {n}: a value nobody uses")

    def name(self, n):
        return self.ops[n]["name"] if 0 < n < len(self.ops) else ""


    def pair(self, n, left, right, assignment=False, fixed=False, either=False):
        """takes the two values that wait on top, in the order LABEL_REGISTER_NEED gives (flowblk.c:528)"""
        top = self.stack[-2:]
        must(self.name(left)[:5] != "CONST" or self.name(n)[:3] not in ("ADD", "IMU"),
             f"op {n}: the constant goes on the right (simplify.c:431)")
        must(left and right and left != right and top in ([left, right], [right, left]),
             f"op {n}: its operands are not the two values just made")
        del self.stack[-2:]
        first = top == [left, right]
        must(not fixed or first, f"op {n}: {fixed}")
        for kid in (left, right):               # an int made a char, and there is no op for that
            if self.name(kid) == "VAR_W" and self.name(n)[-2:] == "_B":
                self.need[kid] = self.table[kid] = (0, 1)
        a, b = self.need[left], self.need[right]        # (the least, the most) each may have needed
        if assignment and self.taken_off_after(n, right):
            b = b[0], b[1] + 1                  # x = y--: what ++ and -- need goes on top (flowblk.c:574)
        if first:
            must(a[1] > b[0] or a[1] == b[0] and not assignment, f"op {n}: the right operand is made first")
        elif not fixed:
            must(b[1] > a[0] or b[1] == a[0] and (assignment or either and self.put_back(n, left)),
                 f"op {n}: the left operand is made first")

    def taken_off_after(self, n, right):
        """the assignment n reads a variable to which the next ops add a constant"""
        if self.name(n)[:3] != "MOV" or self.name(right)[:4] != "VAR_" or self.name(n + 1)[:5] != "CONST":
            return False
        place, step = self.ops[right], self.ops[n + 3] if n + 3 < len(self.ops) else {}
        return (self.name(n + 3)[:3] in ("ADD", "SUB") and step["flags"] & IN_PLACE
                and (step["left"], step["right"]) == (n + 2, n + 1) and self.name(n + 2)[:4] == "VAR_"
                and [self.ops[n + 2][k] for k in ("var", "offset")] == [place[k] for k in ("var", "offset")])

    def put_back(self, n, left):
        """the value of op n goes to where its operand left came from"""
        user = next((m for m in range(n + 1, len(self.ops)) if n in (self.ops[m].get("left"), self.ops[m].get("right"))), 0)
        place = self.ops[user].get("left", 0)
        return (self.name(user)[:3] == "MOV" and self.ops[user]["flags"] & IN_PLACE and place != n
                and self.name(place) == self.name(left)
                and [self.ops[place].get(k) for k in ("var", "offset")] == [self.ops[left].get(k) for k in ("var", "offset")])

    def single(self, n, left):
        must(left and self.stack and self.stack[-1] == left, f"op {n}: its operand is not the value just made")
        self.stack.pop()

    def set_need(self, n, own, *kids):
        low = [self.need[kid][0] for kid in kids]
        high = [self.need[kid][1] for kid in kids]
        both = []
        for values in (low, high):              # the index of a pointer is a shift of a pointer's kind, that needs 1
            most = max([1 if values is low and self.name(n) == "SHL_W" else own, *values])
            if len(kids) == 2:
                most = max(most, min(values[1] + self.table[kids[0]][both != []],
                                     values[0] + self.table[kids[1]][both != []]))
            both.append(most)
        self.need[n] = tuple(both)
        self.table[n] = (1, own)                # 1 under a conversion that makes no op

    def is_place(self, n):
        return self.name(n)[:4] in ("VAR_", "IND_")

    def width(self, n):
        name = self.name(n)
        if name in ("CALL_NEAR", "CALL_IND_NEAR", "CBW", "MOV_W_B", "ADDR_OFF", "INC_W"):
            return "W"
        if name == "JOINED_VALUE":
            arms = [self.width(self.ops[self.ops[n][side]]["left"]) for side in ("left", "right")]
            return "W" if arms == ["W", "W"] else "B"
        return name[-1]

    def sized(self, n, user, size):
        """the operand has the size its user reads"""
        name = self.name(n)
        if size == "W":
            must(self.width(n) == "W", f"op {user}: a word from the byte of op {n}")
        else:
            must(self.width(n) == "B" or name not in CONVERTED or self.ops[n]["flags"] & IN_PLACE
                 or name == "SUB_W" and self.points(self.ops[n]["left"]) and self.points(self.ops[n]["right"]),
                 f"op {user}: the conversion to char goes into op {n} (RETYPE_EXPR_TREE, exprmake.c:268)")

    def points(self, n):
        """a pointer: the difference of two is made a char only when it is done (exprmake.c:285)"""
        op, name = self.ops[n], self.name(n)
        if "var" in op:
            return name == "ADDR_OFF" or name == "VAR_W" and self.vars[op["var"]]["type_kind"] == POINTER
        return name in ("ADD_W", "SUB_W") and (self.points(op["left"]) or self.points(op["right"]))

    def one(self, n):
        """checks the op n, or the group that starts at it; the number after it"""
        op, name = self.ops[n], self.name(n)
        left, right = op.get("left", 0), op.get("right", 0)
        own = op["flags"] & (IN_PLACE | FIRST | SECOND)
        if name == "CONST_W" and self.name(n + 1) == "TO_AX_DX" and self.ops[n + 1]["flags"] & FIRST:
            return self.division(n)
        if name in LEAVES:
            return self.leaf(n, op, name)
        if name == "LOST_REGS":
            must(op["low"] == LOST and op["high"] == 0, f"op {n}: a call and a ?: destroy {LOST} (cgcall.c:389)")
            self.stack.append(("lost", n, ""))
            return n + 1
        if name in ("PUSH_W", "PUSH_B"):
            must(right == 0, f"op {n}: two operands")
            self.single(n, left)
            self.sized(left, n, name[-1])
            must(self.stack and isinstance(self.stack[-1], tuple) and self.stack[-1][0] == "lost",
                 f"op {n}: a push outside a call (cgcall.c:343)")
            self.stack[-1] = ("lost", self.stack[-1][1], name[-1] + self.stack[-1][2])      # the last one goes first
            self.take(left)
            return n + 1
        if name == "CALL_REGS":                 # the arguments are pushed, and the pointer comes (cgcall.c:221)
            must(op["low"] == LOST and op["high"] == 0, f"op {n}: a near call destroys {LOST} (cgcall.c:389)")
            must(self.stack and isinstance(self.stack[-1], tuple) and self.stack[-1][0] == "lost",
                 f"op {n}: a call without its LOST_REGS")
            self.stack[-1] = ("pointer", *self.stack[-1][1:])
            return n + 1
        if name == "CALL_NEAR":
            return self.call(n, op)
        if name == "CALL_IND_NEAR":             # cgcall.c:229
            must(right == 0 and own == 0, f"op {n}: {name} has one operand")
            self.single(n, left)
            must(self.width(left) == "W", f"op {n}: a call through a byte")
            must(self.name(left) != "ADDR_OFF" or self.vars[self.ops[left]["var"]]["type_kind"] != FUNCTION,
                 f"op {n}: a function called through its own address (cgcall.c:214)")
            self.take(left)
            return self.called(n, "pointer", self.vars[self.ops[left]["var"]]["name"] if self.name(left) == "VAR_W" else None)
        if name == "ARM_VALUE":
            return self.arm(n, left, right)
        if name in UNARY or name == "INC_W":
            must(right == 0 and own in (0, FIRST), f"op {n}: {name} has one operand")
            self.single(n, left)
            if name == "NEG_W" and own == FIRST or name in ("CBW", "MOV_W_B") and not op["flags"] & USED:
                return self.logical_not(n, left)
            must(own == 0 and name != "INC_W", f"op {n}: {name} alone (cgoper.c:332)")
            self.sized(left, n, "B" if name in ("CBW", "MOV_W_B") or name[-1] == "B" and name[:3] != "IND" else "W")
            self.take(left)
            self.set_need(n, 1, left)
            self.push(n)
            return n + 1
        if name == "TO_AX_DX" and own == 0:     # return (stmtblk.c)
            must(right == 0, f"op {n}: a long is returned")
            self.single(n, left)
            self.take(left)
            must(self.declared.returns in (CHAR, UCHAR) or self.width(left) == "W", f"op {n}: an int from a byte")
            block = self.blocks[self.block_of[n]]
            must(not self.stack and self.last_of[self.block_of[n]] == n and block["jump"] == 1
                 and block["target"] == len(self.blocks) - 1, f"op {n}: a return that does not leave")
            return n + 1
        if name in ("CMP_B", "CMP_W", "TEST_B", "TEST_W"):
            return self.compare(n, name, left, right)
        if name == "CWD":
            return self.division(n)
        if name in ("COPY_B", "COPY_W"):
            return self.copy(n, name[-1], left, right)
        if name == "IMUL_W" and own == 0:
            self.pair(n, left, right, fixed="the operand made first is the left one (cgoper.c:172)")
            return self.finish(n, 2, left, right, "W")
        if name in ASSIGN:
            must(own in (0, IN_PLACE) and (name[:3] != "MOV" or own), f"op {n}: {name} with flags {op['flags']}")
            must(own or name not in ONLY_ASSIGNED, f"op {n}: {name} of bytes, which are promoted (cgoper.c:78)")
            if own:
                must(self.is_place(left), f"op {n}: it assigns to what is no variable")
                self.take(left, IN_OPERAND | (WRITTEN if name[:3] == "MOV" else 0))
            self.pair(n, left, right, assignment=bool(own))
            count = name[:3] in ("SHL", "SHR", "SAR")
            must(not count or own or self.name(right) not in ("VAR_W", "IND_W", "CONST_W"),
                 f"op {n}: the count of a shift is a char")
            return self.finish(n, 2 if count and name[-1] == "W" else 1, left, right, name[-1], count)
        raise Impossible(f"op {n}: {name} without what goes before it, or out of what this knows")

    def finish(self, n, table, left, right, size, count=False):
        self.sized(left, n, size)
        self.sized(right, n, "B" if count else size)
        self.take(left)
        self.take(right)
        self.want[n] |= self.ops[n]["flags"] & (IN_PLACE | FIRST | SECOND)
        self.set_need(n, table, left, right)
        self.push(n)
        return n + 1

    def leaf(self, n, op, name):
        dropped = "var" in op and self.name(n + 1)[:5] == "CONST" and self.ops[n + 1]["low"] == 0      # x * 0
        alone = not self.stack and op["flags"] == 0 and name != "CONST_B"       # 5; or x; as a statement
        must(op["flags"] & USED or dropped or alone, f"op {n}: an operand nobody uses")
        if "var" in op:
            must(0 < op["var"] < len(self.vars), f"op {n}: no such variable")
            kind = self.vars[op["var"]]["type_kind"]
            must(kind != FUNCTION or name == "ADDR_OFF" and op["offset"] == 0, f"op {n}: a function read as data")
            if name != "ADDR_OFF":
                must(name == "VAR_B" or kind not in (CHAR, UCHAR), f"op {n}: a word read from a char")
                must(op["offset"] == 0 or kind in (ARRAY, STRUCT), f"op {n}: an offset in a variable without parts")
        else:
            must(op["high"] == 0 or op["high"] == 0xFFFF and op["low"] & 0x8000, f"op {n}: the constant has no such sign")
        self.need[n] = self.table[n] = (0, int(name == "ADDR_OFF"))     # 1 for an address made an int
        if name == "ADDR_OFF" and self.vars[op["var"]]["symbol_kind"] in (LOCAL, PARAM):
            self.need[n] = (1, 1)               # a place in the frame is no constant (flowblk.c:566)
        if op["flags"] & USED:
            self.stack.append(n)
        return n + 1

    def follows(self, n, name, left, right, flags):
        """the op n is this one, in the block of the op before it"""
        op = self.ops[n] if n < len(self.ops) else {}
        must(op.get("name") in ((name,) if isinstance(name, str) else name)
             and self.block_of[n] == self.block_of[n - 1], f"op {n}: after op {n - 1} goes {name}")
        must((op.get("left"), op.get("right")) == (left, right), f"op {n}: not the operands of op {n - 1}")
        self.want[n] |= flags

    def division(self, n):
        """signed: CWD of the dividend; unsigned: 0 to DX; then the division (cgoper.c:191-203)"""
        signed = self.name(n) == "CWD"
        last = n + 1 if signed else n + 2
        left, right = self.ops[last].get("left", 0), self.ops[last].get("right", 0)
        if signed:
            self.follows(last, ("IDIV_W", "IDIV_REM_W"), self.ops[n]["left"], right, SECOND)
            must(self.ops[n]["right"] == 0, f"op {n}: CWD has one operand")
            self.want[n] |= FIRST
        else:
            must(self.ops[n]["low"] == self.ops[n]["high"] == 0, f"op {n}: the high word of an unsigned is 0")
            self.follows(n + 1, "TO_AX_DX", 0, n, FIRST)
            self.follows(last, ("DIV_W", "DIV_REM_W"), left, right, SECOND)
            self.take(n)
        self.pair(last, left, right, either=True)       # int x %= y is made in the order of an assignment (exprmake.c)
        self.finish(last, 2, left, right, "W")
        return last + 1

    def copy(self, n, size, left, right):
        """an op that keeps the old value: x++ (cgexpr.c:1022), or works on it in a register: x *= y, and
        x /= y and x %= y of bytes (cgoper.c:258-290)"""
        must(right == 0 and self.is_place(left), f"op {n}: it copies what is no variable")
        self.want[left] |= IN_OPERAND
        self.sized(left, n, size)
        after = self.ops[n + 1] if n + 1 < len(self.ops) else {}
        if after.get("flags", 0) & IN_PLACE:
            step = after["right"]
            self.follows(n + 1, ("ADD_" + size, "SUB_" + size), left, step, IN_PLACE)
            must(self.stack[-2:] == [left, step] and self.name(step)[:5] == "CONST",
                 f"op {n + 1}: the step of ++ or -- is not the constant just made")
            must(self.ops[n]["flags"] & USED, f"op {n}: x++ as a statement is x += 1")
            del self.stack[-2:]
            self.take(left)
            self.take(step)
            self.need[n] = tuple(value + 1 for value in self.need[left])
            self.table[n] = (1, 1)
            self.push(n)
            return n + 2
        kind, last = self.name(n + 1), n + 1
        if kind[:5] == "IMUL_":
            divisor = after.get("right")
            self.follows(last, "IMUL_" + size, n, divisor, 0)
            value = last
        else:
            must(size == "B" and kind in ("CBW", "MOV_W_B"), f"op {n}: a copy for nothing")
            last = n + 2
            divisor = self.ops[last].get("right")
            self.follows(n + 1, kind, n, 0, FIRST if kind == "CBW" else 0)
            if kind == "CBW":
                rest = self.name(last) == "IDIV_REM_B"
                self.follows(last, ("IDIV_B", "IDIV_REM_B"), n, divisor, FIRST | SECOND if rest else SECOND)
            else:
                rest = self.name(last + 1) == "REG_B"
                self.follows(last, "DIV_B", n + 1, divisor, 0)
                self.take(n + 1)
            value = last
            if rest:                            # AH
                value = last + 1
                must(self.name(value) == "REG_B" and self.ops[value].get("word1") == 1
                     and self.ops[value].get("word2") == 0, f"op {value}: the rest is in AH")
        self.follows(value + 1, "MOV_" + size, left, value, IN_PLACE)
        self.pair(n, left, divisor, assignment=True)
        self.sized(divisor, last, size)
        for used in (n, left, divisor, value):
            self.take(used)
        self.set_need(value + 1, 2 if size == "W" else 1, left, divisor)
        self.push(value + 1)
        return value + 2

    # ---- cgcall.c:343-412
    def call(self, n, op):
        must(op["offset"] == LOST, f"op {n}: a near call destroys {LOST} (cgcall.c:389)")
        must(0 < op["var"] < len(self.vars) and self.vars[op["var"]]["type_kind"] == FUNCTION
             and self.vars[op["var"]]["symbol_kind"] in (OWN, GLOBAL, OWN_STATIC),
             f"op {n}: a call to what is no function")
        return self.called(n, "lost", self.vars[op["var"]]["name"])

    def called(self, n, mark, name):
        """a call takes its arguments off; name: of the function or of the variable that points to it, if there is one"""
        must(self.stack and isinstance(self.stack[-1], tuple) and self.stack[-1][0] == mark,
             f"op {n}: a call without its {'LOST_REGS' if mark == 'lost' else 'CALL_REGS'}")
        pushes = self.stack.pop()[2]
        if mark == "lost" or name in self.declared.prototypes:  # what another pointer points to, the state does not say
            self.arguments(n, str(name), pushes)
        self.need[n], self.table[n] = (5, 99), (1, 5)
        if pushes:
            must(self.name(n + 1) == "ADD_SP", f"op {n}: the pushed arguments stay on the stack (cgcall.c:405)")
            after = self.ops[n + 1]
            must(after["low"] == 2 * len(pushes) and after["high"] == 0 and self.block_of[n + 1] == self.block_of[n],
                 f"op {n + 1}: it does not take off the {len(pushes)} words pushed")
        else:
            must(self.name(n + 1) != "ADD_SP", f"op {n + 1}: nothing was pushed")
        self.push(n)
        return n + 1 + bool(pushes)

    def arguments(self, n, name, pushes):
        """a char is pushed as one only when the prototype says char; without one it is an int (cgcall.c:153)"""
        known = self.declared.prototypes.get(name)
        if name == self.declared.name:
            known = None if self.declared.old else ([kind for _, kind, _ in self.declared.parameters], False)
        kinds, more = known or ([], True)
        must(len(pushes) == len(kinds) or more and len(pushes) > len(kinds),
             f"op {n}: {len(pushes)} arguments, and the C says {len(kinds)}")
        want = "".join("B" if kind in (CHAR, UCHAR) else "W" for kind in kinds)
        must(pushes == want.ljust(len(pushes), "W"), f"op {n}: an argument pushed as what the C does not say (cgcall.c:153)")

    # ---- cgexpr.c:307-357
    def arm(self, n, left, right):
        must(self.stack and self.stack[-1] == left, f"op {n}: its operand is not the value just made")
        self.stack.pop()
        self.take(left)
        must(self.stack and isinstance(self.stack[-1], tuple), f"op {n}: an arm outside a ?:")
        mark = self.stack.pop()
        block = self.block_of[n]
        must(self.last_of[block] == n, f"op {n}: ops after the value of an arm")
        if mark[0] == "lost" and not right:
            must(not mark[2], f"op {n}: a push in a ?:")
            must(self.blocks[block]["jump"] == 1, f"op {n}: the first arm does not jump over the second")
            other, join = block + 1, self.blocks[block]["target"]
            self.starts.add(mark[1])
            must(self.blocks[other]["kind"] == LABEL and self.blocks[other]["first"] == mark[1]
                 and self.blocks[join]["first"] == mark[1], f"op {n}: the labels of the ?: were not made at op {mark[1]}")
            for b, one in enumerate(self.blocks[1:], 1):        # nobody else has its labels (NEW_LABEL, cgexpr.c:312)
                if one["kind"] == CODE and one["jump"]:
                    begin, to = self.block_of[mark[1]], one["target"]
                    must((begin <= b < join) == (begin < to <= join) and (to != join or b == block),
                         f"block {b}: it jumps into the middle of an expression, or out of one")
            self.stack.append(("arm", mark[1], n, join))
            self.take(n)                        # by the second arm and by the join
            return n + 1
        must(mark[0] == "arm" and right == mark[2], f"op {n}: it does not follow the first arm")
        must(self.blocks[block]["jump"] == 0 and mark[3] == block + 1, f"op {n}: the arms do not meet after it")
        after = n + 1
        must(self.name(after) == "JOINED_VALUE" and self.ops[after]["left"] == mark[2] and self.ops[after]["right"] == n
             and self.block_of[after] > block and self.blocks[self.block_of[after]]["first"] == after,
             f"op {n}: the value of the two arms is not taken where they meet")
        self.take(n)
        self.need[after], self.table[after] = (0, 99), (0, 2)       # the condition's need is not kept
        self.push(after)
        return n + 2

    def compare(self, n, name, left, right):
        """EMIT_COMPARE (cgexpr.c:647)"""
        top = self.stack[-2:]
        if top == [right, left] and left != right:      # turned round so that the constant is on the right
            must(self.name(right)[:5] == "CONST" or self.name(right) == "ADDR_OFF",
                 f"op {n}: the left operand is made first (cgexpr.c:651)")
        else:
            must(top == [left, right] and left != right, f"op {n}: its operands are not the two values just made")
        after = left - 1                        # (x = 3, 1) > y: a comma is no constant (cgexpr.c:425)
        comma = after > 0 and self.block_of[after] == self.block_of[left] and not self.ops[after]["flags"] & USED
        must(self.name(left)[:5] != "CONST" or self.name(right) == "ADDR_OFF" or comma,
             f"op {n}: the constant goes on the right (cgexpr.c:651)")
        del self.stack[-2:]
        self.sized(left, n, name[-1])
        self.sized(right, n, name[-1])
        self.take(left)
        self.take(right)
        block = self.block_of[n]
        must(self.last_of[block] == n and self.blocks[block]["jump"] > 1, f"op {n}: a comparison and no jump")
        return n + 1

    def logical_not(self, n, left):
        """!x (cgoper.c:332): a char is made a word, whose op nobody names; NEG, SBB of itself, INC"""
        if self.name(n) != "NEG_W":
            self.follows(n + 1, "NEG_W", left, 0, FIRST)
            n += 1
        else:
            must(self.width(left) == "W", f"op {n}: ! of a char without its CBW (cgoper.c:332)")
            self.want[n] |= FIRST
        self.follows(n + 1, "SBB_W", n, n, SECOND)
        self.follows(n + 2, "INC_W", n + 1, 0, 0)
        for used in (left, n, n + 1):
            self.take(used)
        self.set_need(n + 2, 1, left)
        self.push(n + 2)
        return n + 3

    def flags(self):
        for n, op in enumerate(self.ops[1:], 1):
            must(op["flags"] == self.want[n], f"op {n}: flags {op['flags']}, and its uses make {self.want[n]}")
            if "low" in op and op["name"][:5] == "CONST":       # a long: the high word is the sign
                low, high = op["low"], op["high"]
                must(high == 0 and (low < 256 or op["name"] == "CONST_W")
                     or high == 0xFFFF and low >= (0x8000 if op["name"] == "CONST_W" else 0xFF80),
                     f"op {n}: the constant {high:04X}:{low:04X}")
            left = self.ops[op["left"]] if op.get("left") else None
            if left and "var" in left:          # what the type of a variable makes of it (cgoper.c, cgexpr.c)
                kind, shift = self.vars[left["var"]]["type_kind"], op["name"] if op["flags"] & IN_PLACE else ""
                # CBW and MOV_W_B do not say: a cast to the other char makes no op (RETYPE_EXPR_TREE, exprmake.c:268)
                must(not (shift[:3] == "SHR" and kind in (CHAR, INT))
                     and not (shift[:3] == "SAR" and kind in (UCHAR, UINT)), f"op {n}: {op['name']} of a variable of kind {kind}")
            if op["name"] == "MOV_B" and self.name(op["right"]) == "CONST_B" and "var" in self.ops[op["left"]]:
                must(self.vars[self.ops[op["left"]]["var"]]["type_kind"] != CHAR or self.ops[op["right"]]["low"] < 128
                     or self.ops[op["right"]]["high"], f"op {n}: a constant that a signed char cannot be")

    def signs(self):
        """bytes compared: without a sign when one of the two has none (cgexpr.c:724)"""
        for block in self.blocks[1:]:
            last = self.ops[block["first"] + block["count"] - 1] if block["kind"] == CODE and block["count"] else None
            if last and last["name"] == "CMP_B" and block["jump"] not in (10, 11):
                both = [self.ops[last[side]] for side in ("left", "right")]
                kinds = [self.vars[op["var"]]["type_kind"] if "var" in op and op["name"] == "VAR_B" else
                         CHAR if op["name"] == "CONST_B" else None for op in both]
                must(UCHAR not in kinds if block["jump"] in (2, 3, 6, 7) else None in kinds or set(kinds) - {CHAR},
                     f"a comparison of bytes of kinds {kinds}, and the jump {block['jump']}")

    def made_in(self, entry, end):
        """the first and the last op made between two blocks: the test of a while is made first and put last"""
        inside = [b for b in self.blocks[entry:end] if b["kind"] == CODE and b["count"]]
        return inside and (min(b["first"] for b in inside), max(b["first"] + b["count"] - 1 for b in inside))

    def asked(self, block):
        """the op where the test that makes a block jump starts"""
        end = block["first"] + block["count"]
        return max((start for start in self.starts if start < end), default=1)

    # ---- the labels and the jumps to them (stmtblk.c)
    def labels(self):
        blocks = self.blocks
        starts = self.starts | {len(self.ops)}
        for n, block in enumerate(blocks[1:-1], 1):
            if block["kind"] in (LABEL, EXIT):
                must(block["first"] in starts, f"block {n}: it was made at op {block['first']}, in the middle of a tree")
        must(blocks[-2]["first"] == len(self.ops), "the function's scope ends before its last op")
        for n, block in enumerate(blocks[1:-1], 1):     # NEW_BLOCK (flowblk.c:53): the next op, whatever comes then
            if block["kind"] == EXIT:
                made = self.made_in(block["entry"], n)
                must(not made or block["first"] == made[-1] + 1, f"block {n}: it was not made at op {block['first']}")
            elif block["kind"] == LABEL:            # made before the tests that jump to it (stmtblk.c), and put later
                jumps = [self.asked(b) for b in blocks[1:] if b["kind"] == CODE and b["jump"] > 1 and b["target"] == n]
                must(not jumps or block["first"] <= min(jumps),
                     f"block {n}: it was made at op {block['first']}, and it is used before")
        made = {}
        for n, block in enumerate(blocks[1:-1], 1):
            if block["kind"] == LABEL:
                made.setdefault(block["first"], []).append(n)
        for numbers in made.values():           # a loop's labels are made at once, and the one for break goes last
            marked = [n for n in numbers if blocks[n]["flags"]]     # (stmtc.c:494, 608 and 661)
            enough = sum(2 if any(b["jump"] == 1 and b["target"] == n for b in blocks[1:] if b["kind"] == CODE) else 3
                         for n in marked)
            must(not marked or marked[-1] != numbers[-1] and enough <= len(numbers),        # while (1) and while (0) have two
                 f"block {marked[-1:]}: marked as a loop's label, and it is not one")
        forward, back = [], []
        for n, block in enumerate(blocks[1:], 1):
            if block["kind"] == CODE:
                must(block["first"] in starts or block["count"], f"block {n}: it is empty in the middle of a tree")

            if block["kind"] != CODE or block["jump"] < 2:
                continue
            last, target = self.last_of[n], block["target"]
            must(last, f"block {n}: a conditional jump that compares nothing")
            if self.name(last)[:4] not in ("CMP_", "TEST"):
                must(self.name(last)[:-2] in ("ADD", "SUB", "AND", "OR", "XOR"),      # RESULT_SETS_FLAGS, cgexpr.c:117
                     f"block {n}: op {last} leaves no flags for its jump")
            if target > n:
                must(blocks[target]["flags"] == 0, f"block {n}: it jumps on to the top of a loop")
                forward.append((n, target))
            else:                               # a loop has three labels (stmtc.c:494, 608 and 661)
                inside = [b for b in blocks[target + 1:n] if b["kind"] == LABEL]
                back.append((target, max((b for b in range(target + 1, n) if blocks[b]["kind"] == LABEL
                                          and blocks[b]["first"] == blocks[target]["first"]), default=n), n))
                must(any(b["first"] == blocks[target]["first"] for b in inside),
                     f"block {n}: it jumps back, and the loop has no label for continue")
                must(any(b["flags"] == 1 for b in [blocks[target], *inside])        # SET_BLOCK_1C_FLAG_1 (flowblk.c:481)
                     or any(b["kind"] == CODE and b["jump"] == 1 and target < b["target"] < n for b in blocks[1:]),
                     f"block {n}: it jumps back, and no label is marked as the loop's")
                must(any(b["kind"] == LABEL and b["first"] == blocks[target]["first"] for b in blocks[n + 1:]),
                     f"block {n}: it jumps back, and the loop has no label for break")
        for a, to in [*forward, *((n, top) for top, _, n in back)]:     # a condition jumps to its own statement's labels:
            must(self.scope_of[a] == self.scope_of[to], f"block {a}: a conditional jump out of a block of the C, or into one")
            for top, test, n in back:           # what leaves any other half way is a goto, with a jump of its own (stmtc.c:835)
                must(not a < top < to <= n, f"block {a}: a conditional jump into a loop")
                must(not top < a < test or to <= n, f"block {a}: a conditional jump out of a loop")
        for a, to in forward:                   # an if ends inside the if it is in; || jumps over what it need not test
            last = to - 1
            while blocks[last]["kind"] == LABEL:
                last -= 1
            if blocks[last]["kind"] == CODE and blocks[last]["jump"] > 1:
                continue
            for b, beyond in forward:
                must(not a < b < to < beyond, f"block {b}: it leaves the if of block {a} half way")

    # ---- the variables
    def variables(self):
        declared, seen = self.declared, []
        access = [0] * len(self.vars)
        first = {}
        for n, op in enumerate(self.ops[1:], 1):
            if "var" in op:                     # MARK_VARIABLE_ACCESS (codenode.c:105)
                access[op["var"]] |= 0x34 if op["name"] in ("ADDR_OFF", "CALL_NEAR") else \
                    0x20 if op["flags"] & WRITTEN else 0x40
                first.setdefault(op["var"], n)
        count = len(declared.parameters)
        locals_seen, globals_seen, last_use = [], set(), 0
        self.exits = {block["entry"]: n for n, block in enumerate(self.blocks) if block and block["kind"] == EXIT}
        opened = set()                          # the blocks of the C with a local in the table
        for n, var in enumerate(self.vars[1:], 1):
            name, kind, where = str(var["name"]), var["type_kind"], var["symbol_kind"]
            if where == PARAM or n <= count:    # funcdef.c:366
                must(n <= count and where == PARAM, f"var {n}: the parameters go first, each one")
                want, base, scope = declared.parameters[n - 1], 0x20, 1
            elif where == LOCAL:                # extdecl.c:708
                must(len(locals_seen) < len(declared.locals), f"var {n}: the C has no such local")
                want, base, scope = declared.locals[len(locals_seen)], 0, None
                locals_seen.append(name)
            else:                               # at its first use (regvars.c:105)
                own = name == declared.name     # the function itself
                must(where == ((OWN_STATIC if declared.static else OWN) if own else GLOBAL)
                     and (own or name in declared.globals) and name not in globals_seen,
                     f"var {n}: the C has no such variable outside")
                globals_seen.add(name)
                want, base = (name, FUNCTION if own else declared.globals[name], False), 0x24
                must(first.get(n, 0) > last_use, f"var {n}: it is not in the order of first uses (regvars.c:105)")
                last_use, scope = first[n], self.scope_of[self.block_of[first[n]]]
            if where == LOCAL and self.inside(n, var["scope"]):         # it is declared where its block starts,
                made = self.made_in(var["scope"], self.exits[var["scope"]])     # or after the value of another one
                must(not made or last_use < made[0] or var["scope"] in opened and last_use < first.get(n, last_use + 1),
                     f"var {n}: what is before it in the table is used after its declaration (extdecl.c:708)")
                opened.add(var["scope"])
                last_use = max(last_use, made[0] - 1 if made else 0)
            must((name, kind) == want[:2], f"var {n}: the C says {want[0]}, of kind {want[1]}")
            must(var["scope"] == scope if scope else self.inside(n, var["scope"]),
                 f"var {n}: scope {var['scope']} is not where it belongs")
            must(var["flags"] == base | access[n] | (8 if want[2] else 0),
                 f"var {n}: flags {var['flags']}, and its uses make {base | access[n] | (8 if want[2] else 0)}")
        must(len(locals_seen) == len(declared.locals) and count < len(self.vars), "a declared variable is missing")

    def inside(self, n, scope):
        """a local is only used in its scope"""
        if not 0 < scope < len(self.blocks) or self.blocks[scope]["kind"] != ENTRY:
            return False
        for number, op in enumerate(self.ops[1:], 1):
            if op.get("var") == n:
                at = self.scope_of[self.block_of[number]]
                while at and at != scope:
                    at = self.blocks[at]["parent"]
                if not at:
                    return False
        return True


def check(source, state, options=()):
    """None, or why no C leads the front end to this state"""
    others = [option for option in options if option not in KNOWN]
    if others:
        return f"not known with {' '.join(others)} (registers.md)"
    try:
        given = State(state)
        given.fast = "-G" in options
        must(given.point == "O" or given.point == "A" and "-O" not in options, f"not a state {'O' if '-O' in options else 'A'}")
        given.check(Declared(source))
    except Impossible as error:
        return str(error)
    except (KeyError, IndexError, ValueError, TypeError) as error:
        return f"the state is not well written ({type(error).__name__} {error})"
    return None


if __name__ == "__main__":
    if any(not option.startswith("-") for option in sys.argv[1:]):
        sys.exit(__doc__)
    source, mark, state = sys.stdin.read().partition("=== A\n")
    reason = check(source, state, sys.argv[1:]) if mark else "there is no line === A"
    if reason:
        print("impossible:", reason.replace("\n", " "))
        sys.exit(1)
