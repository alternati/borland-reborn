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

Like BCC.EXE, TCC.EXE was linked with a newer TLINK than the one its own release shipped. The
compiler and switches that built it are not yet proved.
