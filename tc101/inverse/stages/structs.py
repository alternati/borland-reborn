"""Structs by value.  One of 1, 2 or 4 bytes goes in registers, as a char, an int or a long does; for any other TCC
calls a routine of its library, with the number of bytes in CX.

    push ds; push ax; ... push ds; push bx; mov cx, 6; call N_SCOPY@        x = y (GENERATE_STRUCT_ASSIGN, cgexpr.c:876)
    mov ax, offset s1; mov dx, ds; mov cx, 6; call N_SPUSH@                 f(x) (PUSH_STRUCT_VALUE, cgexpr.c:856)

What is pushed is a far address, and when its segment is DS or SS it was a near one: that push is taken out, and the one
of the offset gets .data.  The second routine leaves a copy on the stack: here it is the push of an address, with the size
in .struct.  A function that returns such a struct gets one more argument, the first: where to put it (funcdef.c)."""
from pairs import DS, DX, SS, above, fixed, is_reg

CX = 6
COPY, PUSH = "SCOPY@", "SPUSH@"
TAKE = ("LDIV@", "LUDIV@", "LMOD@", "LUMOD@")      # the other helpers that take their 8 bytes away


def called(line):
    """the helper's name without N_ or F_"""
    one = line.operands[0] if line.name in ("call", "callf") and line.operands else None
    return one[1][2:].upper() if isinstance(one, tuple) and one[1][-1:] == "@" else None


def setter(block, i, register):
    """the line before i that gives this register a value"""
    while i > 0:
        i -= 1
        line = block[i]
        if line.name == "mov" and is_reg(line.operands[0], register):
            return i
        if line.name in ("call", "callf"):
            break
    return None


def pushes(block, i, most=4):
    """the pushes that are on the stack before line i, the last one first"""
    out, skip = [], 0
    while i > 0 and len(out) < most:
        i -= 1
        line = block[i]
        if line.name == "add" and is_reg(line.operands[0], 11):
            skip += line.operands[1] // 2
        elif line.name == "pop":
            skip += 1
        elif called(line) in TAKE:
            skip += 4
        elif line.name == "push":
            if skip:
                skip -= (line.struct or 2) // 2
            else:
                out.append(i)
    return out


def segment(high, low):
    """the two pushes of an address as one, and True when the first of them goes"""
    if is_reg(high.operands[0], DS, SS):
        low.data = True
        return True
    if above(high.operands[0], low.operands[0]):
        low.size = "d"
        return True
    return False


def run(blocks, make, large):
    """the copies, as a line `copy bytes`, and the structs that are passed.  Gives the places that hold a far pointer to one"""
    found = set()
    for block in blocks:
        i = 0
        while i < len(block):
            line, name = block[i], called(block[i])
            if name in (COPY, PUSH):
                size = setter(block, i, CX)
                if size is None or not isinstance(block[size].operands[1], int):
                    i += 1
                    continue
                gone, bytes_ = [size], block[size].operands[1]
                if name == COPY:
                    there = pushes(block, i)
                    for low, high in zip(there[::2], there[1::2]):
                        if segment(block[high], block[low]):
                            gone.append(high)
                        if block[low].size == "d" and fixed(block[low].operands[0]):
                            found.add(block[low].operands[0].key())
                    line.name, line.size, line.operands = "copy", "w", [bytes_]
                else:
                    from_ = setter(block, i, DX)
                    near = from_ is not None and is_reg(block[from_].operands[1], DS, SS)
                    line.name, line.size, line.operands, line.struct = "push", "w", [type(block[size].operands[0])(0, "w")], bytes_
                    if near:
                        line.data = True
                        gone.append(from_)
                    else:
                        high = make("push_w", [type(block[size].operands[0])(DX, "w")])
                        high.number = line.number
                        block.insert(i, high)
                for n in sorted(gone, reverse=True):
                    del block[n]
                    i -= 1
            i += 1
        if not large:                           # f((char far *)x), or where a struct that is returned goes
            for i, line in enumerate(block):
                if line.name == "push" and is_reg(line.operands[0], DS, SS):
                    low = next((n for n in range(i + 1, len(block)) if block[n].name == "push" and i in pushes(block, n, 1)), None)
                    if low is not None:
                        block[low].data, line.out = True, True
            block[:] = [line for line in block if not (line.name == "push" and line.out)]
    return found
