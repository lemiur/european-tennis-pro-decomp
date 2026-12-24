# European Tennis Pro (Europe) decompilation

A byte-matching decompilation of **European Tennis Pro (Europe)**, PlayStation 2, SLES-51813.
A later game made from the source of Hard Hitter 2, with its own characters, tournaments and a colour mode.

**Progress:** all 1,925 functions of the game's own code compile to the original's bytes (1,185,964 bytes).
The disc shipped unoptimised and with its debug info, so types, names and source files are the originals.

NOTES.md says how the game differs from its relatives and what its code revealed.

No executable, picture, sound or other file from a disc is in this repository, and neither is a compiler. You need your own copy of the
game. This is an unofficial project, not connected with the game's developer or publishers.

## Setup

1. Put your disc's `SLES_518.13` in `orig/`. SHA-1: `84f22088e7e7e35c6a37acd663eedf3fcf4d3a04`
2. Get `ee-gcc2.96` from [decompme/compilers](https://github.com/decompme/compilers), in a folder of that name
   under `~/ps2-compilers`. For another place, change `config/toolchain.json` or set `HH_COMPILERS`.
   They are Linux programs. On Windows the scripts run them through WSL, so the folder is in WSL, too.
3. Run `python tools/extract.py`, then `python tools/compare.py`.
4. Build the C tools with the host `gcc`: `make -C tools`, on Windows `wsl.exe -e make -C tools`. They go to `build/bin/`.

You need Python 3.9 or later. `pip install capstone` adds instruction text to the listings.

## Commands

Run them from the top of the repository. On Windows, put `wsl.exe -e` in front of the C tools (those in `build/bin/`).

```
python tools/compare.py              the check: build what changed and compare every function; exit code 0 if all are the same
python tools/build.py --types        the size and layout of every type
python tools/show.py NAME            the original's lines, locals and instructions
build/bin/match NAME                 what differs, by statement. FILE.c gives one line for each function
build/bin/draft NAME                 a machine-made draft from the executable's code and debug info
build/bin/near NAME                  similar functions
build/bin/older NAME                 what Hard Hitter 2 (Japan) has on lines that left no code here; needs its SLPS_201.73 in orig/
build/bin/older check                does that game have the tests that config/older-tests.csv lists?
build/bin/rules                      check src/ against the source rules
```

## Compiler

| | |
|---|---|
| Compiler | Sony EE GCC 2.96 (`2.96-ee-001003-1`), C |
| Assembler | the one from `2.9-ee-991111` |
| Compiler flags | `-O0 -g -G8 -fno-common` |
| Assembler flags | `-g -G8` |
| Source encoding | UTF-8 here, converted to Shift-JIS for the compiler |

The compiler is used as it is. It cuts decimal constants off instead of rounding them, so it shows which of them were written as an expression.

## Layout

| Path | |
|---|---|
| `src/` | the decompiled C, in the original's folders |
| `include/types.h`, `functions.h`, `globals.h` | generated from the debug info; don't edit |
| `include/library.h` | the library functions the game calls, written by hand from their public interfaces, and the macros |
| `config/` | the compiler settings, and generated lists of every function, variable and symbol |
| `tools/` | the build, the comparison and the drafting tools. The American project has the same ones, with their self-tests |
| `docs/idioms.md` | which C gives which instructions with these compilers |
| `AGENTS.md` | the source rules |

## Open

- 38 functions contain an empty test, or code that can't be reached, that this release's own instructions don't prove. An older release shows that they were there, and `config/older-tests.csv` lists them: see AGENTS.md, R17.
- One more, `UTL_ReleasePreLoadTex`, has such a test that isn't settled (NOTES.md). `build/bin/rules` reports it, and so it ends with exit code 1.
- The game was never run for this project. What the comments say about screens and rules comes from reading the code.
- There is no link step: functions are compared one by one, and no complete executable is built.
- RenderWare, Sony's libraries and the C library are not part of the functions counted here.

## Related releases

| Release | Repository |
|---|---|
| Hard Hitter Tennis, USA (SLUS-20568) | [hard-hitter-tennis-decomp](https://github.com/lemiur/hard-hitter-tennis-decomp) |
| Hard Hitter, Japan (SLPS-20098) | [hard-hitter-japan-decomp](https://github.com/lemiur/hard-hitter-japan-decomp) |
| Hard Hitter 2, Japan (SLPS-20173) | [hard-hitter-2-japan-decomp](https://github.com/lemiur/hard-hitter-2-japan-decomp) |
| Centre Court - Hard Hitter, Europe (SLES-50636) | [centre-court-hard-hitter-decomp](https://github.com/lemiur/centre-court-hard-hitter-decomp) |
| Hard Hitter 2, Europe (SLES-51057) | [hard-hitter-2-europe-decomp](https://github.com/lemiur/hard-hitter-2-europe-decomp) |
| European Tennis Pro, Europe (SLES-51813) | this one |
