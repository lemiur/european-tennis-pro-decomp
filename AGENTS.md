# Source rules

The rules are those of the [American project](https://github.com/lemiur/hard-hitter-tennis-decomp/blob/main/AGENTS.md). The most important ones, and what is different here:

- **What counts:** every instruction, every address and every constant is the original's (`python tools/compare.py`, exit code 0), and `build/bin/rules` has no [match] finding.
  Don't leave a function in `src/` that differs.
- **Names** are the recorded ones, odd spellings included. Constants have no recorded names, so they stay numbers, unless an enum in `include/types.h` covers them.
- **Generated files:** `include/types.h`, `functions.h`, `globals.h` and the lists in `config/`. Change `tools/extract.py`, not the files.
- **Macros of our own** are in `include/library.h`, marked as ours, and used only where compiling confirms them.
- **Empty tests (R17).** The compiler removed most tests with nothing under them. One is genuine where the original's instructions still show it. The others are known from
  Hard Hitter 2 (Japan), December 2001, whose compiler kept them; comments give its lines as "2001, line N". They count only if `config/older-tests.csv` lists the
  place, as for the American release: `rules` accepts the listed places only, and `older check` compares the list with that game. The bytes prove the size of such a test, not its wording.
  The one in `UTL_ReleasePreLoadTex` is new here and isn't settled: `rules` reports it.
- **A call without a prototype (R25):** where the original had none in scope, the header's prototype gets another name around the include, with a `RULE-EXCEPTION: R25` and the evidence.
- **Layout:** four spaces, the function's brace on its own line, other braces on the same line, always braced. The original's layout is unknown.
- **C dialect:** gnu89, declarations at the top of a block. Japanese strings are written in UTF-8.
- **Tools:** new ones in C. `tools/` comes from the American project, so parts of it speak of that release or of `HH_GAME`, which isn't needed here. The self-tests
  (`plant`, `rules --test`) are only there.
