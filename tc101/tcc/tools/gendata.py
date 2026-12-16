"""Write src/data/DGROUP.ASM, TCC.EXE's data segment as assembly source, from the original.

    ../../.venv/bin/python tools/gendata.py

As bc20/bcc's tools/gendata.py does for BCC.EXE: no recovered source defines TCC's data;
every C and assembly module refers to it by name.  This writes it once, as a source the
exact link (tools/link.py) assembles: _DATA's bytes in their original order (DS:0000 up to
BSS_START), text quoted, every DGROUP name of symbols.tsv public at its original offset (with
the [names.extern_aliases] spellings beside them), far pointers written as the functions
they point at (TLINK points them through the overlay stubs for overlaid code), segment words
as DGROUP; then the _BSS layout up to BSS_CLEAR_END, the four bytes after it, the stack and
DGROUP_END, the paragraph past DGROUP that C0.ASM gives the far heap.

The near pointers of map/data-pointers.tsv (tools/findptrs.py) are written as the items they
point at: a symbols.tsv name, or a label DATA_xxxx for an item that has none.  A near pointer
into code stays a number, tagged "; @code FUNCTION": TLINK cannot be given an offset into an
overlay without making it a stub entry, so tools/link.py --mod writes the function's new one.
"""
import sys
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import link  # noqa: E402

ROOT = link.ROOT
TARGET = ROOT / "src" / "data" / "DGROUP.ASM"
POINTERS = ROOT / "map" / "data-pointers.tsv"
PAD_POINT = 0x0100   # link.py --mod --pad-data pads before the first named item from here on
BSS_START, BSS_CLEAR_END, STACK, STACK_TOP = link.BSS_START, link.BSS_CLEAR_END, link.STACK, link.STACK_TOP

HEADER = """\
; DGROUP.ASM: TCC.EXE's data segment (DGROUP), as source.
;
; Not matched by the gate (it has no target line): the exact link (tools/link.py) assembles
; it as the data segment, and the link is compared with the original byte for byte.
;
; Written by tools/gendata.py from the original image, as bc20/bcc's DGROUP.ASM.  Every
; DGROUP name of symbols.tsv is public at its original offset: the C and assembly sources
; refer to their data by these names, never by number.  Far pointers are written as the
; functions they point at (TLINK points them through the overlay stubs for overlaid code),
; segment words as DGROUP, and the near pointers of map/data-pointers.tsv as the items they
; point at.  A near pointer into code stays a number tagged "; @code FUNCTION": the modding
; build (tools/link.py --mod) writes the function's offset in the new layout there.  Other
; words are kept as bytes: their types are not known.
;
; In the modding build items may change size and new ones may be added, except before
; STR_BORLAND_C_VERSION_2_0 (DS:0022): C0.ASM and the overlay manager have the start-up
; words' offsets as numbers.  docs/LAYOUT.md lists the items that must stay side by side.
;
; DGROUP: _DATA DS:0000..589A (C0.ASM's start-up words at 0000..0021, then the banner),
; _BSS 589A..866C (C0 clears BSS_START..BSS_CLEAR_END), _BSSEND 866C..8670, the stack
; 8670..9E70 (STACK_TOP, the MZ header's SP), and DGROUP_END, the paragraph past it.
"""


def pointers():
    """{offset: (target, kind)} from map/data-pointers.tsv."""
    out = {}
    for line in POINTERS.read_text().splitlines():
        if line and not line.startswith("#"):
            offset, name, kind, *_ = line.split("\t")
            out[int(offset, 16)] = (name, kind)
    return out


def main():
    modules, layout = link.init()
    orig = link.ORIG
    syms = link.symbols()
    aliases = link.CFG.raw.get("names", {}).get("extern_aliases", {})
    data_names = {}
    for name, address in syms.items():
        if address.startswith("DS:"):
            data_names[name] = int(address[3:], 16)
        elif not address.startswith("OVL:") and int(address.split(":")[0], 16) * 16 == orig.dgroup:
            data_names[name] = int(address.split(":")[1], 16)
    for alias, canonical in aliases.items():
        if canonical in data_names:
            data_names[alias] = data_names[canonical]
    by_offset = defaultdict(list)
    for name, offset in data_names.items():
        by_offset[offset].append(name)
    invented = {}
    region = link.Region(orig.image[orig.dgroup:orig.dgroup + BSS_START])
    link.resident_relocations(region, orig.dgroup, layout, invented, link.segname_of, data=True)

    def label(offset, kind="DATA"):
        """The name of the item at offset, a new DATA_xxxx when it has none."""
        if not by_offset.get(offset):
            data_names[f"{kind}_{offset:04X}"] = offset
            by_offset[offset].append(f"{kind}_{offset:04X}")
        return by_offset[offset][0]

    near = pointers()
    for offset, (name, kind) in near.items():
        value = orig.word(orig.dgroup + offset)
        if offset in region.items or offset + 1 in region.items or offset - 1 in region.items:
            raise SystemExit(f"map/data-pointers.tsv: {offset:04X} is part of a far pointer")
        if kind == "code":
            region.items[offset] = (2, f"dw\t0{value:04X}h\t; @code {name}")
            continue
        if name.startswith("DATA_") and name not in data_names:
            label(value)
        if data_names.get(name) != value:
            raise SystemExit(f"map/data-pointers.tsv: {offset:04X} holds {value:04X}, not {name}'s offset")
        region.items[offset] = (2, f"dw\toffset DGROUP:{name}")
    # far pointers into DGROUP: the offset word before a DGROUP segment word, written as the
    # item it points at, so that both halves follow the layout
    for offset, (_, text) in sorted(region.items.items()):
        if text == "dw\tDGROUP" and offset - 2 not in region.items:
            target = orig.word(orig.dgroup + offset - 2)
            del region.items[offset]
            region.items[offset - 2] = (4, f"dw\toffset DGROUP:{label(target)},DGROUP")
    for offset, names in by_offset.items():
        if offset < BSS_START:
            region.labels[offset].extend((n, "byte") for n in sorted(names))
    if invented:
        bad = [n for n, (m, _) in invented.items() if m.gap]
        if bad:
            raise SystemExit(f"far pointers into code that has no source and no name: {bad}")
    lines = HEADER.splitlines()
    lines.append("DGROUP\t\tgroup\t_DATA,_BSS,_BSSEND,_STACK")
    region.items = {o: v for o, v in region.items.items()}
    decl = link.declarations([region], own=["_DGEND"])
    lines += [x for x in decl if not x.startswith(("DGROUP", "_DATA"))]
    lines += [f"\t\textrn\t{n}:far" for n in sorted(region.externs)]
    lines += [f"\t\tpublic\t{n}" for n in sorted(data_names)]
    lines.append("\t\tpublic\tDGROUP_END")
    lines.append("_DATA\t\tsegment para public 'DATA'")
    pad = min(o for o, names in by_offset.items()
              if PAD_POINT <= o < BSS_START and any(not n.startswith("DATA_") for n in names))
    lines += region.lines(0, pad)
    lines.append("; PAD-POINT (tools/link.py --mod --pad-data inserts its test padding here)")
    lines += region.lines(pad)
    lines.append("; END-OF-DATA (new initialised data goes here; --pad-at END tests it)")
    lines += ["_DATA\t\tends", "_BSS\t\tsegment word public 'BSS'"]
    cursor = BSS_START
    for offset in sorted(o for o in by_offset if BSS_START <= o < BSS_CLEAR_END) + [BSS_CLEAR_END]:
        if offset > cursor:
            lines.append(f"\t\tdb\t{offset - cursor} dup (?)")
            cursor = offset
        if offset < BSS_CLEAR_END:
            lines += [f"{n}\tlabel\tbyte" for n in sorted(by_offset[offset])]
    lines += ["_BSS\t\tends", "_BSSEND\t\tsegment byte public 'BSSEND'"]
    lines += [f"{n}\tlabel\tbyte" for n in sorted(by_offset.get(BSS_CLEAR_END, ()))]
    lines += [f"\t\tdb\t{STACK - BSS_CLEAR_END} dup (?)", "_BSSEND\t\tends",
              "_STACK\t\tsegment para stack 'STACK'"]
    cursor = STACK
    for offset in sorted({o for o in by_offset if STACK <= o < STACK_TOP} | {STACK_TOP}):
        if offset > cursor:
            lines.append(f"\t\tdb\t{offset - cursor} dup (?)")
            cursor = offset
        lines += [f"{n}\tlabel\tbyte" for n in sorted(by_offset.get(offset, ()))]
    lines += ["_STACK\t\tends",
              "_DGEND\t\tsegment para public 'DGEND'", "DGROUP_END\tlabel\tfar", "_DGEND\t\tends", "\t\tend"]
    late = [n for o, n in by_offset.items() if BSS_CLEAR_END < o < STACK or o > STACK_TOP]
    if late:
        raise SystemExit(f"data names in _BSSEND or past the stack: {late}")
    TARGET.parent.mkdir(exist_ok=True)
    TARGET.write_bytes(("\n".join(lines) + "\n").encode("latin1"))
    print(f"{TARGET.relative_to(ROOT)}: {len(data_names)} names, {len(near)} near pointers, {len(region.externs)} far pointer targets"
          + (f", {len(invented)} unnamed targets: {sorted(invented)}" if invented else ""))


if __name__ == "__main__":
    main()
