"""How much a use counts with -G.  A block of a loop weighs three times what one outside it does (ENTER_LOOP_WEIGHT,
stmtc.c:64), and the uses of a variable are counted by the weight of their blocks (varuses.c:27).  Without -G every block
weighs 1.  undo.py uses it.

The code does not say which statement made a loop, and that changes what its blocks weigh:

    do      the body and the condition are inside (stmtc.c:613)
    for     the same; its code starts with a jump to the condition (stmtc.c:518)
    while   that jump too, but the condition is made after the loop is left, and weighs less (stmtc.c:672)
    ever    for (;;), a jump back that is always taken
    goto    a jump back that is no loop, or a `continue`: it counts for nothing"""

HEAVY = 8191                                    # from here a loop does not weigh more (stmtc.c:66)
WAYS = 10                                       # how many are tried


class Loop:
    def __init__(self, label, test, jump, key, kinds):
        """label, test, jump: where its top, its condition and its jump back are; kinds: what it can be, the likeliest first"""
        self.label, self.test, self.jump, self.key, self.kinds = label, test, jump, key, kinds

    def inside(self, kind):
        """the items that weigh more"""
        return range(self.label, self.label if kind == "goto" else self.test if kind == "while" else self.jump + 1)


def loops_of(flat, back, key_of, sets, reads):
    """back: the jumps back, as (place, is it always taken); sets, reads: the places that an item writes, and reads"""
    at = {item[1]: n for n, item in enumerate(flat) if isinstance(item, tuple) and item[0] == "label"}

    def is_label(n):
        return 0 <= n < len(flat) and isinstance(flat[n], tuple) and flat[n][0] == "label"

    last, out = {}, []
    for n, always in back:
        last[flat[n].target] = n, always
    for n, always in back:
        jump, key = flat[n], key_of(flat[n])
        final, for_ever = last[jump.target]
        if always:
            if n == final:
                label = at[key]
                crossed = any(label < at[key_of(flat[m])] < n < m for m, other in back if not other)
                out.append(Loop(label, n, n, key, ("goto", "ever") if crossed else ("ever", "goto")))
            continue
        label, test = at[key], at["go", *key[1:]]
        top = label
        while is_label(top - 1):
            top -= 1
        entry = flat[top - 1] if top else None
        goes = getattr(entry, "kind", 0) == 1 and entry.target > entry.at and at.get(key_of(entry), 0)
        end = test
        while is_label(end - 1):
            end -= 1
        if goes and end <= goes <= test:
            step = sets(flat[end - 1]) & reads(flat[test + 1])
            kinds = ("for", "while") if step and step & sets(flat[top - 2] if top > 1 else None) else ("while", "for")
        else:
            kinds = ("while", "do") if end <= label else ("do",)     # nothing before the condition: no jump to it either (-O)
        if final > n:                           # a `continue` of a for (;;) goes to its top (jumpopt.c:148)
            kinds = ("goto", *kinds) if for_ever else (*kinds, "goto")
        out.append(Loop(label, test, n, key, kinds))
    return out


def ways(loops):
    """what all the loops are, the likeliest first, then one of them another thing, then all"""
    plain = tuple(loop.kinds[0] for loop in loops)
    out = [plain]
    for n, loop in enumerate(loops):
        out += [plain[:n] + (kind,) + plain[n + 1:] for kind in loop.kinds[1:]]
    for one in "while", "for", "goto":
        out.append(tuple(one if one in loop.kinds else kind for loop, kind in zip(loops, plain)))
    return list(dict.fromkeys(out))[:WAYS]


def weights(count, loops, way):
    out = [1] * count
    for loop, kind in sorted(zip(loops, way), key=lambda one: one[0].label - one[0].jump):     # the outer ones first
        for n in loop.inside(kind):
            out[n] *= 3 if out[n] <= HEAVY else 1
    return out
