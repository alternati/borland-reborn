"""Golden outputs: what TCC.EXE writes for the ../tcc sources that need no Borland header, so
that the native build and the library can be checked where TCC.EXE and the Borland
toolchain are not available (CI, a fresh clone).  Carried from bc20/port's tools/golden.py
(stage 10g).

    python3 tools/golden.py make      # with TCC.EXE and emu2: (re)writes tests/golden/
    python3 tools/golden.py check     # build/tcc and build/tcc101run against tests/golden/

The cases are ../tcc's own sources that include no <...> header (the project headers they
use, ../tcc/src/include, are in the repository), with their `opts:` line less -B, -c only.
Left out: the sources of another compiler (`compiler: TC201`), and those with inline
assembly, which TCC compiles through TASM (a DOS program).  bc20/port also has its own
test sources (bc20/port/tests); this port has none.  Each case runs in a fresh directory
staged as tools/nativetest.py does, with an empty INCLUDE, the source's time and its
headers' times pinned and the time zone UTC (object files record the files' local times),
and TCC_EMU2_FIND set, as the reference was made in emu2.
check runs each case in build/tcc, through the library twice in one process in
build/tcc101run, and as a job sent to one `tcc101run --serve` that serves every case, and
compares the files written, the exit status and the console text (the "Available memory"
line left out).  The golden files are TCC.EXE's output (see ../../NOTICE.md).
"""
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

PORT = Path(__file__).resolve().parents[1]
TCC = PORT.parent / "tcc"
GOLDEN = PORT / "tests" / "golden"
STAMP = 946684800            # 2000-01-01 00:00 UTC, the sources' time in every run
INCLUDES = r"-IC:\SRC;C:\INCLUDE;C:\PROJ"
INLINE_ASM = re.compile(rb"(?m)^[ \t]*(asm\b|_asm\b|#pragma[ \t]+inline)|[;{}][ \t]*asm[ \t]")


def opts_of(path):
    head = path.read_bytes()[:4000].decode("latin1")
    if re.search(r"compiler:\s*(TC201|BC20)\b", head):
        return None
    found = re.search(r"opts:\s*([^*\n]*)", head)
    if not found:
        return None
    return [o for o in found.group(1).split() if not o.startswith("-T") and o != "-B"], ["-c"]


def cases():
    """(name, source, switches, modes) of every golden case"""
    found = []
    for path in sorted((TCC / "src").rglob("*")):
        if path.suffix.upper() not in (".C", ".CPP") or not path.is_file():
            continue
        text = path.read_bytes()
        if re.search(rb"#include[ \t]*<", text) or INLINE_ASM.search(text):
            continue
        spec = opts_of(path)
        if not spec:
            continue
        opts, modes = spec
        name = "tcc-" + path.parent.name.lower() + "-" + path.stem + \
               ("-cpp" if path.suffix.upper() == ".CPP" else "")
        found.append((name, path, opts, modes))
    return found


def stage(d, path):
    """the run directory: the source as T.C or T.CPP, C:\\SRC its folder, an empty INCLUDE,
    C:\\PROJ ../tcc's project headers"""
    (d / "INCLUDE").mkdir()
    shutil.copytree(path.parent, d / "SRC", ignore=shutil.ignore_patterns("*.OBJ", "*.obj"))
    shutil.copytree(TCC / "src" / "include", d / "PROJ")
    src = d / ("T.CPP" if path.suffix.upper() == ".CPP" else "T.C")
    shutil.copy(path, src)
    # objects record the time of the source and of every header it reads: pin them all, as a
    # checkout gives files its own time
    for f in [src, *d.rglob("*")]:
        if f.is_file():
            os.utime(f, (STAMP, STAMP))
    return src


def console(text):
    return "\n".join(l for l in text.replace("\r\n", "\n").split("\n") if "Available memory" not in l).strip()


def outputs(d, before):
    return {p.name.upper(): p.read_bytes() for p in d.iterdir()
            if p.is_file() and p.name not in before and p.suffix.upper() in (".OBJ", ".ASM")}


def run(cmd, d, env):
    try:
        done = subprocess.run(cmd, cwd=d, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=120, env=env)
        return console(done.stdout.decode("latin1")), done.returncode
    except subprocess.TimeoutExpired:
        return "TIMEOUT", -1


def make():
    sys.path.insert(0, str(PORT / "tools"))
    import record
    emu2 = os.environ.get("EMU2_BIN", str(record.modtest.EMU2))
    exe = record.modtest.ORIGINAL
    shutil.rmtree(GOLDEN, ignore_errors=True)
    GOLDEN.mkdir(parents=True)
    index = {}
    for name, path, opts, modes in cases():
        for mode in modes:
            with tempfile.TemporaryDirectory() as tmp:
                d = Path(tmp)
                src = stage(d, path)
                (d / "TCC.EXE").symlink_to(exe)
                before = {p.name for p in d.iterdir()}
                text, status = run(["stdbuf", "-o0", emu2, "TCC.EXE", mode, *opts, INCLUDES, src.name], d,
                                   dict(os.environ, TZ="UTC0"))
                files = outputs(d, before)
            case = f"{name}{mode}"
            for fname, data in files.items():
                (GOLDEN / f"{case}.{fname.split('.')[-1]}").write_bytes(data)
            index[case] = {"source": str(path.relative_to(PORT.parent)), "args": [mode, *opts, INCLUDES, src.name],
                           "status": status, "console": text, "files": sorted(files)}
    (GOLDEN / "index.json").write_text(json.dumps(index, indent=1, sort_keys=True) + "\n")
    print(f"tests/golden: {len(index)} cases")


class Server:
    """one tcc101run --serve for every case (its protocol: tools/tcc101run.c)"""

    def __init__(self, program, env=None):
        # the same environment as the other sides (TZ: objects record local file times)
        self.proc = subprocess.Popen([str(program), "--serve"], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                     env=env)

    @staticmethod
    def record(tag, *parts):
        parts = [p.encode("latin1") if isinstance(p, str) else p for p in parts]
        return (tag + "".join(f" {len(p)}" for p in parts) + "\n").encode() + b"".join(parts)

    def run(self, args, files, root):
        job = self.record("ROOT", str(root)) + f"TIME {STAMP}\n".encode() + \
            b"".join(self.record("ARG", a) for a in args) + \
            b"".join(self.record("FILE", n, d) for n, d in files.items()) + b"RUN\n"
        self.proc.stdin.write(job)
        self.proc.stdin.flush()
        return self.answer()

    def snapshot_case(self, args, src, root):
        """the case split at its middle line: the first half compiled once and paused, the
        second finished on a copy (RESUME), against an ordinary compile of the same split
        source; None where the host has no snapshots"""
        lines = src.read_bytes().split(b"\n")
        half = len(lines) // 2
        main = b"\n".join(lines[:half]) + b'\n#include "VARIANT.C"\n'
        rest = b"\n".join(lines[half:])
        name = src.name
        plain = self.run(args, {name: main, "VARIANT.C": rest}, root)
        job = self.record("PAUSE", "VARIANT.C") + self.record("ROOT", str(root)) + f"TIME {STAMP}\n".encode() + \
            b"".join(self.record("ARG", a) for a in args) + self.record("FILE", name, main) + b"RUN\n"
        self.proc.stdin.write(job)
        self.proc.stdin.flush()
        first = self.proc.stdout.readline().strip()
        if first == b"ERROR" or first.startswith(b"ERROR"):
            raise SystemExit("server: " + self.proc.stdout.read(int(first.split()[1])).decode())
        if first != b"PAUSED":           # the half never reaches the #include (an #error...)
            self.proc.stdout.readline()
            while not self.proc.stdout.readline().startswith(b"DONE"):
                pass
            self.proc.stdin.write(b"PAUSE 0\n")
            return "not paused"
        self.proc.stdin.write(self.record("FILE", "VARIANT.C", rest) + b"RESUME\n")
        self.proc.stdin.flush()
        resumed = self.answer()
        self.proc.stdin.write(b"RELEASE\n")
        self.proc.stdin.flush()
        self.answer()
        self.proc.stdin.write(b"PAUSE 0\n")
        return "paused" if resumed == plain else False

    def answer(self):
        status, console, outputs, out = None, "", {}, self.proc.stdout
        while True:
            words = out.readline().split()
            if not words:
                return "server died", -1, {}
            tag, nums = words[0], [int(w) for w in words[1:]]
            if tag == b"STATUS":
                status = nums[0]
            elif tag == b"CONSOLE":
                console = out.read(nums[0]).decode("latin1")
            elif tag == b"OUTPUT":
                name = out.read(nums[0]).decode("latin1")
                outputs[name.upper()] = out.read(nums[1])
            elif tag == b"DONE":
                return console, status, outputs
            else:
                return "server error: " + out.read(nums[0] if nums else 0).decode("latin1"), -1, {}

    def close(self):
        self.proc.stdin.write(b"QUIT\n")
        self.proc.stdin.close()
        self.proc.wait()


def check():
    index = json.loads((GOLDEN / "index.json").read_text())
    tcc, run_lib = PORT / "build" / ("tcc.exe" if os.name == "nt" else "tcc"), PORT / "build" / ("tcc101run.exe" if os.name == "nt" else "tcc101run")
    env = dict(os.environ, TCC_EMU2_FIND="1", TZ="UTC0")
    failures = 0
    server = Server(run_lib, env)
    for case, want in sorted(index.items()):
        path = PORT.parent / want["source"]
        for side in ("native", "library", "server"):
            with tempfile.TemporaryDirectory() as tmp:
                d = Path(tmp)
                src = stage(d, path)
                before = {p.name for p in d.iterdir()}
                if side == "server":
                    text, status, files = server.run(want["args"], {src.name: src.read_bytes()}, d)
                    text = console(text)
                    files = {n: v for n, v in files.items() if n.split(".")[-1] in ("OBJ", "ASM")}
                else:
                    if side == "native":
                        cmd = [str(tcc), *want["args"]]
                    else:
                        cmd = [str(run_lib), "--file", f"{src.name}={src.name}", "--root", ".", "--time", str(STAMP),
                               "--repeat", "2", "--", *want["args"]]
                    text, status = run(cmd, d, env)
                    files = outputs(d, before)
            problems = []
            if status != want["status"]:
                problems.append(f"exit status {status}, TCC.EXE {want['status']}")
            if text != want["console"]:
                problems.append(f"console differs:\n--- TCC.EXE\n{want['console']}\n--- {side}\n{text}")
            if sorted(files) != want["files"]:
                problems.append(f"wrote {sorted(files)}, TCC.EXE {want['files']}")
            for fname in want["files"]:
                golden = (GOLDEN / f"{case}.{fname.split('.')[-1]}").read_bytes()
                if fname in files and files[fname] != golden:
                    problems.append(f"{fname} differs from TCC.EXE's")
            if problems:
                failures += 1
                print(f"{case} ({side}): " + "\n  ".join(problems))
    snapshots = 0
    if os.name != "nt":                 # snapshots fork: POSIX hosts
        for case, want in sorted(index.items()):
            with tempfile.TemporaryDirectory() as tmp:
                d = Path(tmp)
                src = stage(d, PORT.parent / want["source"])
                outcome = server.snapshot_case(want["args"], src, d)
                if not outcome:
                    failures += 1
                    print(f"{case} (snapshot): differs from an ordinary compile of the same split source")
                snapshots += outcome == "paused"
    server.close()
    if snapshots:
        print(f"{snapshots} cases split, paused and finished on a snapshot the same as an ordinary "
              "compile of the split source (the others never reach the split)")
    total = 3 * len(index)
    print(f"{total - failures} of {total} runs the same as TCC.EXE ({len(index)} cases: native, library, server)")
    return 1 if failures else 0


if __name__ == "__main__":
    if sys.argv[1:2] == ["make"]:
        make()
    elif sys.argv[1:2] == ["check"]:
        sys.exit(check())
    else:
        print(__doc__)
        sys.exit(2)
