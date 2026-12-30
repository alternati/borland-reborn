"""The code generator's states as text, and a compile that starts from one (tc101/port's
include/stages.h).

    python3 states.py show -- -ms -O -- T.C       every state of T.C's functions, op names added
    python3 states.py start A.txt -- -ms -- T.C   T.OBJ made from the state O or A in A.txt

    stages = Stages()
    run = stages.compile(source, ["-ms"])         run.obj, run.states["A"] ...
    run = stages.compile(source, ["-ms"], start=text)
"""
import ctypes
import functools
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "tools"))
import tcclib                                                                    # noqa: E402

CODEOP = HERE.parents[1] / "port" / "include" / "codeop.h"
CLOCK = 662688000       # any fixed time: the object holds the source file's
_STATE = ctypes.CFUNCTYPE(None, ctypes.c_void_p, ctypes.c_char_p)


@functools.lru_cache(None)
def op_names():
    """code op number -> its name in CODEOP.H"""
    return {int(number, 16): name
            for name, number in re.findall(r"^#define OPC_(\w+) (0x\w+)", CODEOP.read_text(), re.M)}


class Run:
    def __init__(self, status, obj, console, states, error):
        self.status, self.obj, self.console, self.all, self.error = status, obj, console, states, error
        # of a file with one function: point -> text
        self.states = {text.split(None, 2)[1]: text for text in states}


class Stages(tcclib.Library):
    def __init__(self, library=None):
        super().__init__(library)
        self.lib.tcc101_stages.argtypes = [_STATE, ctypes.c_void_p]
        self.lib.tcc101_start_from.argtypes = [ctypes.c_char_p]
        self.lib.tcc101_start_error.restype = ctypes.c_char_p

    def compile(self, source, options, start=None, dump=True):
        """compiles source (bytes) as T.C"""
        args = ["-c", *options, "T.C"]
        states = []
        callback = _STATE(lambda context, text: states.append(text.decode("latin1")))
        self.lib.tcc101_stages(callback if dump else _STATE(), None)
        self.lib.tcc101_start_from(start.encode("latin1") if start is not None else None)
        buffer = ctypes.create_string_buffer(bytes(source), len(source))
        table = (tcclib._File * 1)(tcclib._File(b"T.C", ctypes.cast(buffer, ctypes.c_void_p), len(source)))
        argv = (ctypes.c_char_p * len(args))(*[a.encode("latin1") for a in args])
        job = tcclib._Job(len(args), argv, table, 1, None, CLOCK, 1, tcclib._EXPLAIN(), None)
        result = tcclib._Result()
        self._compile(ctypes.byref(job), ctypes.byref(result))
        console = ctypes.string_at(result.console, result.console_size).decode("latin1") if result.console else ""
        obj = None
        for i in range(result.n_outputs):
            if result.outputs[i].name.upper().endswith(b".OBJ"):
                obj = ctypes.string_at(result.outputs[i].data, result.outputs[i].size)
        status = result.status
        self._free(ctypes.byref(result))
        error = self.lib.tcc101_start_error() if start is not None else None
        self.lib.tcc101_stages(_STATE(), None)
        self.lib.tcc101_start_from(None)
        return Run(status, obj if status == 0 else None, console, states, error and error.decode("latin1"))


def parse(text):
    """the records of a state: a list of (kind, number, fields), numbers as int"""
    records = []
    for line in text.splitlines():
        words = line.split(";")[0].split()
        if not words:
            continue
        kind, rest = words[0], words[1:]
        number = int(rest.pop(0)) if rest and rest[0].isdigit() else 0
        fields = {}
        for word in rest:
            name, sign, value = word.partition("=")
            fields[name] = (int(value) if re.fullmatch(r"-?\d+", value) else value) if sign else None
        records.append((kind, number, fields))
    return records


def write(records):
    """the text parse() read"""
    lines = []
    for kind, number, fields in records:
        words = [kind] + ([str(number)] if number else [])
        words += [name if value is None else f"{name}={value}" for name, value in fields.items()]
        lines.append(" ".join(words))
    return "\n".join(lines) + "\n"


def named(text):
    names = op_names()
    return "\n".join(line + "    ; " + names.get(int(code[1]), "?") if (code := re.match(r"op \d+ code=(\d+)", line))
                     else line for line in text.splitlines()) + "\n"


def main():
    if len(sys.argv) < 2 or sys.argv[1] not in ("show", "start") or sys.argv.count("--") != 2:
        sys.exit(__doc__)
    first = sys.argv.index("--")
    second = sys.argv.index("--", first + 1)
    options, source = sys.argv[first + 1:second], Path(sys.argv[second + 1])
    if sys.argv[1] == "show":
        run = Stages().compile(source.read_bytes(), options)
        for text in run.all:
            print(named(text))
    else:
        run = Stages().compile(source.read_bytes(), options, start=Path(sys.argv[2]).read_text(), dump=False)
        if run.error or run.obj is None:
            sys.exit(f"states: {run.error or run.console}")
        source.with_suffix(".OBJ").write_bytes(run.obj)
    return run.status


if __name__ == "__main__":
    sys.exit(main())
