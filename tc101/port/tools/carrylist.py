"""Which of bc20/port's translations carry to TCC.EXE as they are.

    python3 tools/carrylist.py [--tsv OUT]

For every function bc20/port translates (a definition in ../../bc20/port/src) that
../tcc/src defines too, compares three things:

- its machine code: ../tcc/map/carry.tsv's status for it (`same`: TCC.EXE's code is
  BCC.EXE's, byte for byte, its calls and data references explained);
- its source in ../tcc/src and in ../../bc20/bcc/src, as code tokens (comments, layout and
  line endings left out; for TASM, `;` comments): `identical`, `renamed` (the same tokens
  once identifiers other than C's keywords, and numbers, are set aside: the statements are
  the same, names or constants are not), or `differs`;
- where the translation lives in bc20/port (src/SUBSYSTEM/file.c) and the original file in
  ../tcc/src it goes with (src/SUBSYSTEM/FILE.C or .ASM, lower-cased for the port).

Prints the counts and writes the rows (name, code status, source, tcc file, bc20/port file)
to --tsv if given.  The carried sets so far: code `same` and source `identical` (stage
10b), then `same` and `renamed`, then (stage 10c) `same` and `differs`, each function read
before it is carried.
"""
import argparse
import re
from pathlib import Path

PORT = Path(__file__).resolve().parents[1]
TCC = PORT.parent / "tcc"
BC20 = PORT.parents[1] / "bc20"
HEAD = re.compile(r"^(?!extern|typedef|\s)([^;{}()#=\n]*?)\b([A-Za-z_]\w*)\s*\(([^;{}]*)\)\s*\{", re.M)
KEYWORDS = {"if", "else", "while", "for", "do", "switch", "case", "default", "break", "continue",
            "return", "goto", "sizeof", "char", "int", "short", "long", "unsigned", "signed",
            "void", "struct", "union", "enum", "typedef", "static", "extern", "register",
            "const", "volatile", "far", "near", "huge", "pascal", "cdecl", "asm", "_loadds",
            "interrupt", "_saveregs", "_fastcall", "float", "double", "auto", "_emit_",
            "__emit__"}
C_TOKEN = re.compile(r"[A-Za-z_@$?][\w@$?]*|0[xX][0-9A-Fa-f]+[uUlL]*|\d+[uUlL]*|'(?:\\.|[^'\\])*'"
                     r"|\"(?:\\.|[^\"\\])*\"|->|<<=?|>>=?|[-+*/%&|^!=<>]=|&&|\|\||\+\+|--|\S")
ASM_TOKEN = re.compile(r"'[^']*'|\"[^\"]*\"|[A-Za-z_@$?.][\w@$?.]*|[0-9][0-9A-Fa-f]*[hHbB]?|\S")


def strip_c(text):
    """comments and preprocessor-free text kept as it is; comments become a space"""
    return re.sub(r"/\*.*?\*/|//[^\n]*", " ", text, flags=re.S)


def c_functions(path):
    """name -> its definition's text (head to closing brace), comments removed"""
    text = strip_c(path.read_bytes().decode("latin1"))
    out = {}
    for m in HEAD.finditer(text):
        if m.group(2) in KEYWORDS:
            continue
        depth, i = 0, m.end() - 1
        while i < len(text):
            if text[i] == "{":
                depth += 1
            elif text[i] == "}":
                depth -= 1
                if depth == 0:
                    break
            elif text[i] in "'\"":
                q, i = text[i], i + 1
                while i < len(text) and text[i] != q:
                    i += 2 if text[i] == "\\" else 1
            i += 1
        out.setdefault(m.group(2), text[m.start():i + 1])
    return out


def asm_functions(path):
    """name -> the lines of NAME proc ... NAME endp, `;` comments removed"""
    lines = [re.sub(r";.*", "", line) for line in path.read_bytes().decode("latin1").splitlines()]
    out, name, body = {}, None, []
    for line in lines:
        words = line.split()
        if len(words) >= 2 and words[1].lower() == "proc":
            name, body = words[0], []
        if name:
            body.append(line)
        if name and len(words) >= 2 and words[0] == name and words[1].lower() == "endp":
            out.setdefault(name, "\n".join(body))
            name = None
    return out


def tree(src):
    """name -> (file, text, is_asm) for every function a source tree defines"""
    out = {}
    for path in sorted(src.rglob("*")):
        if path.suffix.upper() == ".C":
            for name, text in c_functions(path).items():
                out.setdefault(name, (path, text, False))
        elif path.suffix.upper() == ".ASM":
            for name, text in asm_functions(path).items():
                out.setdefault(name, (path, text, True))
    return out


def tokens(text, asm):
    if asm:
        return [t.upper() for t in ASM_TOKEN.findall(text)]
    return C_TOKEN.findall(text)


def shape(toks, asm):
    """the tokens with names and numbers set aside (a number may have become a named
    constant, a name another name): what is left is the statements' form"""
    out = []
    for t in toks:
        if re.fullmatch(r"0[xX][0-9A-Fa-f]+[uUlL]*|\d[\dA-Fa-f]*[uUlLhHbB]?", t):
            out.append("N")
        elif re.fullmatch(r"[A-Za-z_@$?.][\w@$?.]*", t):
            out.append(t if (t in KEYWORDS if not asm else is_asm_word(t)) else "N")
        else:
            out.append(t)
    return out


def is_asm_word(t):
    """an instruction, register or directive word: kept in the shape of TASM code"""
    return t.upper() in {"MOV", "PUSH", "POP", "CALL", "RET", "RETF", "JMP", "CMP", "ADD", "SUB",
                         "AND", "OR", "XOR", "INC", "DEC", "SHL", "SHR", "SAR", "LDS", "LES",
                         "LEA", "AX", "BX", "CX", "DX", "SI", "DI", "BP", "SP", "DS", "ES", "SS",
                         "CS", "AL", "AH", "BL", "BH", "CL", "CH", "DL", "DH", "PROC", "ENDP",
                         "FAR", "NEAR", "BYTE", "WORD", "DWORD", "PTR", "REP", "REPNE", "REPE",
                         "MOVSB", "MOVSW", "STOSB", "STOSW", "SCASB", "LODSB", "LODSW", "CLD",
                         "STD", "NEG", "NOT", "MUL", "IMUL", "DIV", "IDIV", "CWD", "CBW", "XCHG",
                         "TEST", "RCL", "RCR", "ADC", "SBB", "INT", "IRET", "LOOP"} or \
        re.fullmatch(r"J[A-Z]{1,3}", t.upper()) is not None


def port_functions(src):
    """name -> (file, static) for every function a port tree defines"""
    out = {}
    for path in sorted(src.rglob("*.c")):
        text = strip_c(path.read_text(encoding="latin1"))
        for m in HEAD.finditer(text):
            if m.group(2) not in KEYWORDS:
                out.setdefault(m.group(2), (path, "static" in m.group(1).split()))
    return out


def carry_status():
    out = {}
    for line in (TCC / "map" / "carry.tsv").read_text().splitlines():
        if line.startswith("#"):
            continue
        f = line.split("\t")
        if len(f) > 4:
            out.setdefault(f[2], f[4])
    return out


def rows():
    tcc, bcc = tree(TCC / "src"), tree(BC20 / "bcc" / "src")
    port = port_functions(BC20 / "port" / "src")
    status = carry_status()
    out = []
    for name, (pfile, static) in sorted(port.items()):
        if static or name not in tcc:
            continue
        tfile, ttext, tasm = tcc[name]
        if name not in bcc:
            source = "no-bcc"
        else:
            bfile, btext, basm = bcc[name]
            a, b = tokens(ttext, tasm), tokens(btext, basm)
            if tasm != basm:
                source = "differs"
            elif a == b:
                source = "identical"
            elif shape(a, tasm) == shape(b, tasm):
                source = "renamed"
            else:
                source = "differs"
        out.append((name, status.get(name, "-"), source, tfile.relative_to(TCC / "src"),
                    pfile.relative_to(BC20 / "port" / "src")))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--tsv")
    args = ap.parse_args()
    found = rows()
    counts = {}
    for _, code, source, _, _ in found:
        counts[(code, source)] = counts.get((code, source), 0) + 1
    print(f"{len(found)} of bc20/port's translated functions are defined in ../tcc/src")
    for (code, source), n in sorted(counts.items()):
        print(f"  code {code:8} source {source:9} {n}")
    if args.tsv:
        with open(args.tsv, "w") as f:
            f.write("# name\tcode\tsource\ttcc_file\tbc20_port_file\n")
            for r in found:
                f.write("\t".join(map(str, r)) + "\n")


if __name__ == "__main__":
    main()
