"""A ctypes binding of the tc101 port's library, libtcc101 (tc101/port, `make shlib`; its
interface is tc101/port/docs/LIBRARY.md).  One call is one TCC command line, run from memory
to memory: the files given come from memory, other files from root (standing for C:\\), and
every file TCC writes comes back in Result.outputs.  explain=True also returns the code
generator's explanation of its choices, one line per event.

    lib = Library()                 # TCC101_LIB: path of libtcc101.so
    r = lib.compile(["-c", "-mc", "T.C"], {"T.C": b"int x;"}, root=default_root())

This is the only link to the rest of borland-reborn besides TCC's source: TCC101_LIB names
the library and TCC101_ROOT the installed toolchain (for <...> headers)."""
import ctypes
import os
from pathlib import Path


class _File(ctypes.Structure):
    _fields_ = [("name", ctypes.c_char_p), ("data", ctypes.c_void_p), ("size", ctypes.c_size_t)]


_EXPLAIN = ctypes.CFUNCTYPE(None, ctypes.c_void_p, ctypes.c_char_p)


class _Job(ctypes.Structure):
    _fields_ = [("argc", ctypes.c_int), ("argv", ctypes.POINTER(ctypes.c_char_p)),
                ("files", ctypes.POINTER(_File)), ("n_files", ctypes.c_int),
                ("root", ctypes.c_char_p), ("time", ctypes.c_longlong),
                ("stack_limit", ctypes.c_int),
                ("explain", _EXPLAIN), ("explain_context", ctypes.c_void_p)]


class _Result(ctypes.Structure):
    _fields_ = [("status", ctypes.c_int), ("console", ctypes.c_void_p),
                ("console_size", ctypes.c_size_t), ("outputs", ctypes.POINTER(_File)),
                ("n_outputs", ctypes.c_int)]


class Result:
    def __init__(self, status, console, outputs, explain):
        self.status, self.console, self.outputs, self.explain = status, console, outputs, explain


DEFAULT_LIB = Path(__file__).resolve().parents[2] / "port" / "build" / "libtcc101.so"


def default_library():
    return Path(os.environ.get("TCC101_LIB", DEFAULT_LIB))


def default_root():
    """the installed Turbo C++ 1.01 (C:\\): TCC101_ROOT, else tc101/tcc/toolchain/TC101 beside
    the library's port"""
    if os.environ.get("TCC101_ROOT"):
        return os.environ["TCC101_ROOT"]
    return str(default_library().resolve().parents[2] / "tcc" / "toolchain" / "TC101")


class Library:
    def __init__(self, library=None):
        path = Path(library or default_library())
        if not path.exists():
            raise SystemExit(f"tcclib: no library at {path}; set TCC101_LIB (tc101/port: make shlib)")
        self.lib = ctypes.CDLL(str(path))
        self._compile = self.lib.tcc101_compile
        self._free = self.lib.tcc101_free
        self._compile.argtypes = [ctypes.POINTER(_Job), ctypes.POINTER(_Result)]
        self._compile.restype = ctypes.c_int
        self._free.argtypes = [ctypes.POINTER(_Result)]

    def compile(self, args, files=None, root=None, explain=False):
        files = files or {}
        keep = []
        argv = (ctypes.c_char_p * len(args))(*[a.encode("latin1") for a in args])
        table = (_File * max(1, len(files)))()
        for i, (name, data) in enumerate(files.items()):
            buf = ctypes.create_string_buffer(bytes(data), len(data))
            keep.append(buf)
            table[i] = _File(name.encode("latin1"), ctypes.cast(buf, ctypes.c_void_p), len(data))
        lines = []
        callback = _EXPLAIN(lambda context, line: lines.append(line.decode("latin1")))
        job = _Job(len(args), argv, table, len(files), root.encode() if root else None,
                   0, 1, callback if explain else _EXPLAIN(), None)
        result = _Result()
        self._compile(ctypes.byref(job), ctypes.byref(result))
        console = (ctypes.string_at(result.console, result.console_size).decode("latin1")
                   if result.console else "")
        outputs = {result.outputs[i].name.decode("latin1"):
                   ctypes.string_at(result.outputs[i].data, result.outputs[i].size)
                   for i in range(result.n_outputs)}
        status = result.status
        self._free(ctypes.byref(result))
        return Result(status, console, outputs, lines)
