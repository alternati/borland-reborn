"""List the DGROUP items that the code reaches from another item's name, for map/data-spans.tsv.

    ../../.venv/bin/python tools/dataspans.py > map/data-spans.tsv

In the matched objects a reference to data is a fixup to a name of symbols.tsv plus a number.
Where name + number lies outside the named item (before it, or at or past the next name), the
two items are parts of one structure in the original, or the number is a bound (a table's end),
and the code is right only while the distance stays what it is.  So data may be added between
two items of DGROUP.ASM unless a line here joins them (docs/LAYOUT.md).

Each line: the name's offset, the name, the number, the item reached (its name plus the rest),
and the places that do it.  Not seen here: an index that runs past its item, and a copy of
several items by size.  ACTIVE_HEAP, offset 0 of the heap's own data segment, is left out.
"""
import bisect
import sys
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import link     # noqa: E402
import omfedit  # noqa: E402

OFFSET_FIXUPS = (1, 3, 5)     # LOC: a 16-bit offset, a far pointer, a loader-resolved offset


def references(records):
    """(name, number added, place in the code) of each offset fixup to an extern name."""
    names = omfedit.externs(records)
    start, data = 0, b""
    for kind, body in records:
        if kind == 0xA0:
            _, j = omfedit.index(body, 0)
            start, data = body[j] | body[j + 1] << 8, body[j + 2:]
        elif kind == 0x9C:
            for _, _, locat, method, span in omfedit._fixups(body):
                if not span or method & 3 != 2 or locat >> 10 & 15 not in OFFSET_FIXUPS:
                    continue
                at = locat & 0x3FF
                number = data[at] | data[at + 1] << 8
                if not method & 4:      # a displacement in the fixup itself
                    number += body[span[1]] | body[span[1] + 1] << 8
                yield names[omfedit.index(body, span[0])[0] - 1], (number + 0x8000 & 0xFFFF) - 0x8000, start + at


def main():
    modules, _ = link.init()
    offsets = {n: int(a[3:], 16) for n, a in link.symbols().items() if a.startswith("DS:")}
    names = defaultdict(list)
    for n, o in offsets.items():
        names[o].append(n)
    starts = sorted(names)
    found, total = defaultdict(list), 0
    for m in modules:
        for name, number, at in references(omfedit.read(link.CFG.obj(m.stem))):
            if name not in offsets:
                continue
            total += 1
            item = starts[bisect.bisect_right(starts, offsets[name] + number) - 1]
            if item != offsets[name]:
                found[offsets[name], name, number].append(f"{m.stem}+{at:04X}")
    print("# offset\tname\tnumber\treaches\tplaces  (tools/dataspans.py)")
    for (offset, name, number), places in sorted(found.items()):
        item = starts[bisect.bisect_right(starts, offset + number) - 1]
        rest = offset + number - item
        print(f"{offset:04X}\t{name}\t{number:+X}h\t{names[item][0]}{f'+{rest:X}h' if rest else ''}\t"
              + ", ".join(places[:4]) + (f" and {len(places) - 4} more" if len(places) > 4 else ""))
    print(f"{total} references, {len(found)} reach another item", file=sys.stderr)


if __name__ == "__main__":
    main()
