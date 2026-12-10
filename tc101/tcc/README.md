# tc101/tcc: Turbo C++ 1.01's TCC.EXE, as source

Work in progress.

## The original

`BIN/TCC.EXE` of Turbo C++ 1.01 (the WinWorld set "Turbo C++ 1.01 (3.5)"), 465,680 bytes,
SHA-256 `74cedc2863e9ba7776917b713cb2956b38d982731bebbd008468d203ba07d272`
(`scripts/toolchain-manifest.sha256`).

## What is known so far

From `exhume/tools/fingerprint.py` (2026-12-10):

| | TCC.EXE 1.01 | BCC.EXE 2.0, for comparison |
|---|---|---|
| MZ header | 0xC00 bytes, 697 relocations | 0x1000 bytes, 994 relocations |
| Resident load module | 0x13C00 bytes | 0x17CE0 bytes |
| VROOMM overlays (`FBOV`) | 0x5D310 bytes; segment table at file 0x7EF0, 184 entries, 126 overlay stubs (entries 53..178) | 0x61DC0 bytes; segment table at file 0xC390, 188 entries, 127 overlay stubs (entries 56..182) |
| Linker marker at 1Eh | `FB 30`: Borland C++ 2.0's TLINK 4.0, not Turbo C++ 1.01's own TLINK 3.01 | `FB 30` |
| Entry, stack | 0000:0000, SS:SP 09D9:9E70 | 0000:0000, SS:SP 16B4:1194 |
| Code shapes | 240 `push bp; mov bp,sp`, 19 `enter`, 194 far calls, 1021 `INT 3Fh` overlay thunks, 64 far returns | 251, 8, 474, 1042, 69 |
| Banners | "Turbo C++  Version 1.01 Copyright (c) 1990 Borland International"; no C0 copyright string | |

Like BCC.EXE, TCC.EXE was linked with a newer TLINK than the one its own release shipped.

**The compiler is proved** ([docs/TOOLCHAIN.md](docs/TOOLCHAIN.md)): Turbo C++ 1.01's own TCC,
`-mm -G -O -Z -p` with `-Y` in overlaid files; the run-time library and, it seems, the heap
manager by Turbo C 2.01. bc20/bcc's sources carried unchanged give functions that match under
TCC 1.01 and not under BCC 2.0.

## Carrying bc20/bcc back: the survey

[tools/carrysurvey.py](tools/carrysurvey.py) finds each function of bc20/bcc's target tables in
TCC.EXE, comparing instruction by instruction with addresses allowed for (relocated words,
calls that reach the paired function, DS offsets explained by a data map), as Exhume's
`skills/carry-forward` step 2 describes. It writes [map/carry.tsv](map/carry.tsv) (one row per
BCC function) and [map/tcc-segments.tsv](map/tcc-segments.tsv) (TCC.EXE's 184 segments). Control:
BCC.EXE against itself places 1971 of 1972 rows `same` (the miss is a 1-byte row).

```sh
cd ../..   # repository root
.venv/bin/python tc101/tcc/tools/carrysurvey.py --quiet          # about 45 s
.venv/bin/python tc101/tcc/tools/carrysurvey.py --self --quiet   # the control
```

Result (2026-12-10), of BCC.EXE's 1972 functions (413,550 bytes):

| Status | Functions | BCC bytes |
|---|---|---|
| same (equal apart from addresses) | 480 | 34,061 |
| similar (aligned, real differences) | 1204 | 344,181 |
| absent | 288 | 35,308 |

Same and similar cover 93.8% of TCC.EXE's code. 188 of the `same` rows differ in no operand
at all; the others rely on the data map, which is the weak part (62 rows on interpolated DS
addresses). Boundaries of about 875 rows were placed by alignment and are approximate.

What it shows:

- **The layout carried over.** BCC's ovrNNN is TCC's ovr(NNN-3), ovr(NNN-4) after BCC's ovr165
  (precompiled headers), which TCC lacks; modules keep their order. Resident CODE_0..45 map to
  seg000..043, except CODE_3 and CODE_8 (absent) and CODE_6, CODE_7 (overlaid in TCC).
- **The same run-time library**: all 37 rows of the modules BCC built with Turbo C 2.01 are
  `same`, and so are the TASM long-arithmetic modules.
- **Absent, as 2.0's new features**: the built-in assembler (CODE_8, 136 functions), precompiled
  headers (ovr165), Windows prologues, the EMS and C++-extension options, part of the heap
  manager.
- **Another code generator.** BCC.EXE has 179 `or byte ptr es:[..],imm`, TCC.EXE 1; in paired
  functions BCC's byte read-modify-write is `mov al,es:[x]; or al,n; mov es:[x],al` in TCC 49
  times and never the reverse. TCC.EXE was probably not built by BC 2.0's compiler. Both use the
  `-Y` overlay frame (`inc bp; push bp; mov bp,sp`); the 19 `enter` byte patterns that
  fingerprint.py counts are inside other instructions, so there is no evidence of `-1`.
- **TCC's heap manager (seg002) looks like a different build**: 2-byte frames with
  `sub sp,2` where the rest of both programs has `dec sp; dec sp`.
- **TCC code with no BCC module**: none. The survey listed seg003, ovr092, ovr101, ovr137 and
  ovr171, but they are bc20's overlay/OVRLOAD.ASM (CODE_3_R3OVR, less one `xor dl,HOST_MODE`:
  1.01 has no DOS extender), MESSAGES.C (the message table, data only), NAMEPOOL.C, OUTINIT.C
  and INITDATA.C, and are merged.
