"""What undo.py reads: trees of expressions, and the jumps between them."""


class Node:
    """an expression.  kind: VAR CONST ADDR IND, a binary op, NEG NOT CBW ZX LNOT, CALL, SET, OPSET,
    POST, MULSET, JOIN; time: when an instruction left it in a register, None when it is folded; before: the
    statements at the left of a comma, in (x = 5, y)"""
    def __init__(self, kind, size="w", *kids, **more):
        self.kind, self.size, self.kids, self.time = kind, size, list(kids), None
        self.web = None
        self.before = []
        self.__dict__.update(more)

    def when(self):
        """(the time, the web) of the last instruction that made a part of it"""
        if self.time is not None:
            return self.time, self.web
        times = [t for t in (kid.when() for kid in self.kids) if t is not None]
        return max(times, key=lambda t: t[0]) if times else None


class Jump:
    def __init__(self, kind, target, at):
        self.kind, self.target, self.at, self.label = kind, target, at, None
        self.time_made = 0


# a conversion to char is made on the operands of these, so none is a word whose low byte is used
