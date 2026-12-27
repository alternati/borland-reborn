# tests: the probes

Each `*.toml` file holds the probes for one part of `docs/RULES.md`. A probe compiles one or
more variants of a C snippet with libtcc101 (`-c` for the object, `-S` for the assembly) and
checks properties of the results. `tools/rulecheck.py` runs them all (`make check`).

```toml
[[probe]]
id = "P-015"                       # referred to from docs/RULES.md
rules = ["R-025", "N-001"]         # the rules it proves
title = "one line"
src = '''C text'''                 # compiled as T.C
opts = ["-mc", "-G", "-O"]         # switches for every variant (default none)
checks = [ ... ]                   # before the variant tables (TOML)
[probe.variants.A]                 # optional; without variants there is one, "A"
opts = [...]                       # a variant may replace opts and src
src = '''...'''
```

Checks (`v` names the variant, default `A`; `fn` a public function, without the underscore):

| check | holds when |
|---|---|
| `{fn, asm = 're'}` | the function's assembly matches the regular expression |
| `{fn, noasm = 're'}` | it does not |
| `{fn, code = 're'}`, `{fn, nocode = 're'}` | the function's object code as lowercase hex, fixup bytes as `00`, matches / does not |
| `{fn, size = n}` | the function is n bytes in the object (to the next public, so a jump table after it counts) |
| `{fn, sizediff = [A, B], eq = n}` | size in A minus size in B is n |
| `{fn, same = [A, B]}`, `{fn, differ = [A, B]}` | the code bytes, fixup bytes masked, are equal / not |
| `{explain = 're'}` | the explain lines, joined by newlines, match |
| `{seg = '_DATA', hex = '...'}` | the segment's bytes |
| `{public_at = [name, segment, offset]}`, `{public_order = [...]}` | PUBDEF placement and order |
| `{asmfile = 're'}` | the whole assembly file matches |
| `{console = 're'}`, `{noconsole = 're'}` | the compiler's messages |
| `{no_comdef = true}` | the object has no COMDEF |
| `{extdefs = [...]}` | the object's EXTDEF names, in order |
| `{segments = [...]}` | the object's segment names, in order |

`tests/decompile/*.c` are functions for the decompiler (`make deccheck`), not probes: the first
line gives the options, `/* incomplete: f g */` the functions it must refuse, `/* near: f */`
those it does not get.
init.c also feeds the judge alone.

The assembly is TCC's own `-S` output with each line's whitespace collapsed to one space,
comments and `?debug` lines left out: `mov ax,word ptr [bp+4]`, labels `@1@74:`. Numbers are
decimal, as TCC writes them (`add ax,65532` is `add ax,0FFFCh`).

The assembly is not always the object's code: `-S` puts line marks in every block, as `-y`
and `-v` do, and they stop some cross-jumping and jump optimisation (RULES.md, N-015). Where
merging decides the result, a probe checks the object (`code`, `size`, `same`) and uses the
assembly only for what does not depend on it.
