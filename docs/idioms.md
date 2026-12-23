# What GCC 2.96 at -O0 makes of C, and how to read it back

Written for the [American release](https://github.com/lemiur/hard-hitter-tennis-decomp), and the same file in all the repositories. The line numbers and the counts are that release's.

For writing and repairing functions. The draft generator (`tools/draft.c`) knows all of this; you need it where a draft
doesn't match, or where `match` says that statements start in other places than in the original.

## What the line and scope records give

- **A line per statement.** `.mdebug` has a `$LMn` symbol where each source line starts: its value is the address, its
  index field the line. All 1,897 functions have them. Several can sit at one address: the last is the statement there,
  the others left no code (a brace, a declaration, a statement without effect).
- **A condition has one line however long it is,** so a branch without a line of its own belongs to an expression: `&&`,
  `||`, `?:`.
- **The step of a `for` has the line of its head again.** That is how `for` and `while` are told apart.
- **`} else if (x) {`** is noted at the jump over it, not at the test.
- **Blocks.** N_LBRAC/N_RBRAC mark a nested block only when it has no variables of its own and something was declared in it
  all the same. A call without a prototype does that, because the implicit declaration belongs to the block; so does `extern`.
  The function's own block is marked when no variable is declared at its top. The game called game_SndPlaySystem,
  Magmtx_RotateY and others without a prototype. It matters for floats, which then travel as doubles in integer registers;
  see the table.
- **A nested block with variables isn't marked.** It leaves records without code instead: one for its first line, unless that
  declaration has a value, and one for its closing brace. Which variables are in it isn't recorded.
- **Code moved by the compiler.** Even at -O0 it merges a block into its only predecessor, so a loop's exit code sits at the
  exit test and a lone `return` at the end of the function. The line numbers put it back.
- `show.py NAME` prints lines and blocks now.

## Idioms: what the code shows, what to write

Each row was found by compiling small probes at `-O0 -G8`, and by which form matches real functions.

### Conditions and jumps

"Direct": the last test jumps to the far place itself. "Around": it jumps to what follows, and `b far` comes next.

| code | source |
|---|---|
| last test direct, one test or `a && b` | `if (a && b) { ... }`, also with `else break;` |
| last test around | `if (x) break;` (or continue, return), one test or `a && b` |
| direct, far is a break/continue/return | `if (a \|\| b) break;`: the last test belongs to an `\|\|` |
| around, body follows | `if (a \|\| b) { ... }` |
| `beq far` a few times, then `bnez x, on; b far` | `if (a == 1 \|\| a == 2 \|\| !x) break;`: a last term `!x` turns the last jump round. Not `if (!(... && x))` |
| around in the middle of a condition | two ifs: `if (p \|\| q) { if (r) { ... } }`, not `(p \|\| q) && r` |
| first loop test direct, and not a single test | `while (a && !x)`: the last term is `!x`; or `while (!(a \|\| b))`. Other positive forms are around |
| float tests | always around, so they don't tell |
| single test to the loop's exit, direct | `while (1) { if (x) { ... } else break; }` |
| conditional jump back, then `b` out | `while (f()) { }` |
| conditional jump back at the bottom | `do { } while (x);`, or a `while (a) { ...; if (!x) { break; } }`: same code, and the lines tell. An `if` in front often guards it |
| a draft with gotos: `do { if (!busy) goto on; } while (n++ <= N); error; return -1; on:` | `while (busy) { if (n++ > N) { error; return -1; } }` |
| a test for a case that goes to the end | `case 1: break;`: every label has its own `beq` |
| least and greatest entry of a jump table | real case labels, even where they lead to `default` |
| index copied to an unlisted slot, then tests | `switch` |

### Code that is nearly gone

| what is left | source |
|---|---|
| 4 to 28 bytes of stack and nothing else | `if (x) { }`: 4 bytes for `if (a)`, `if (!a)`, `if (a < 0)`, `if (p)`; 8 for `a == 1`, `p->a`, `a & 1`; 12 for `p->a == 3`, `a < b`; 16 to 20 for `c[a]`, `c[a] == 1` |
| 4 bytes of stack more, and nothing else | also an array without its size, `int t[] = { ... };`: 4 bytes more than `int t[3]`. And `p->x++;` as a statement on a member behind a pointer: 4 bytes, where `p->x += 1;` takes none; the same for `--` and for float members. Try both before you think of a vanished test |
| a value loaded and not used | `if (x) { } else { }`, both empty, or `switch (x) { case 0: break; }`: the lines tell |
| the same after `beq a; b end` | `if (a) { } else if (x) { } else { }` |
| `beq a, end` and then an unused load of b | `if (a \|\| b) { }` |
| a test that jumps to the next instruction | `if (a) { } else if (?) { }`: the second test left nothing |
| loads and a float compare without a branch | `if (f > 0) { }` |

**Many of these are debug prints that were compiled out.** [older-releases.md](https://github.com/lemiur/hard-hitter-tennis-decomp/blob/main/docs/older-releases.md) shows them with their texts, from releases whose compiler
kept them. 25 calls whose result nobody uses were left behind (`PANM_GetAnimName(index)`, `RwTextureGetName(utl_tex[i])`), often on the line of
the statement before: they are the arguments of a print whose name was defined as nothing. Others were empty in 2001 already. Write the
empty `if` as AGENTS.md says (R17); add no macro and no text.

The kind that leaves only stack can't be seen in the code. After a compile the generator compares stack slots and says between which lines
the missing test was. Then look at [older-releases.md](https://github.com/lemiur/hard-hitter-tennis-decomp/blob/main/docs/older-releases.md).

Before writing an empty branch, try the plain form. `rules` rejects an empty branch that isn't needed:

- `if (x) { } else { A }` is the same code as `if (!(x)) { A }` when x is `a || b`, `!(a || b)`, `a && (b || c)`, or ends in a `<`
  or `>` test of a float. It differs for one test of a number or pointer, for `a && b` and for `f == 1.0f`.
- At the end of a loop, a switch or a void function it is the same code as `if (x) { return; } A` (or `continue;`, `break;`).
  Prefer the jump.
- `if (a && b) { }` leaves only a's load; with an empty `else` it leaves both. `if (a || b) { }` and float tests leave the same with
  and without an `else`, so there the `else` is an invention.
- The last test of an else-if chain keeps its loads only when an `else` follows, or when its body holds something like
  `do { } while (0);` or `if (0) ...`. Plain empty braces lose them.
- The jump over an `else` has the line of the test when the braces were empty, and the line of `} else` when they held a
  statement that gave no code.

### What takes stack at -O0 and leaves no instruction

Measured with the project's compiler, in one frame, to the byte. `p` is a pointer, `a` a local. "Record": whether the line leaves a line record.

| form | bytes |
|---|---|
| `if (a) { }` / `if (p->x) { }` / `if (p->x == 3) { }` / `if (a == b) { }` | 4 / 8 / 12 / 8 |
| the same with a print under it that is gone, with or without braces | the same |
| `if (f(a)) { }`, `if (f(a) < 0) { }` | 4, and the call |
| test of a table entry: `p->arr[a]` / `== 1`; a global one, `ga[a] == 1` | 36 / 40; 28 |
| test of a 64-bit member: `p->l & 0x10`; `IPT_pad[p->n].btn_r & 0x4000` | 28; 60 |
| test of a bit field, `p->bf == 1` | 32 |
| `p->x++;` and `--`, also short, char, float, long and pointer members | 4; `+= 1` takes none |
| **`p->arr[a]++;`** | **32**; a global `ga[a]++` 20; `+= 1` none |
| **`p->bf++;`** on a bit field | **28**; `+= 1` none |
| `(*p->ip)++;` | 8 |
| `gi++`, `g.x++` on a global, `a++` on a local, `x = p->x++` | 0: no difference to `+= 1` |
| `int t[] = { ... }` against `int t[3] = { ... }` | 4 more |
| **a nested block of which all code is gone: its locals keep their stack and lose their debug records** | their size and alignment |
| the same in code that can't be reached: behind `return;`, in `if (0) { }` | the same |
| a structure returned in code that can't be reached, `if (0) { f(); }` | the structure (20 for 12 bytes) |
| `({ p->x; })`, a statement expression whose value isn't used | 4; `({ a; })` none |
| `register int q = p->x;`, not used; `register int q = 3;` | 8; 4; no debug record |
| `if (p->x && a) == 1` | 4 |
| an argument of a print that is gone: `f(x) * 2.0f` on a float | 4, and the call |

**No stack:** casts to void, statements without effect, unused results of calls, comma expressions, `?:`, `&&` and `||` as statements, `if (0)`, `while (0)`,
`if (x && 0)`, `if (1)`, `switch (x) { }`, `switch` on a constant, `do { } while (0)`, `sizeof`, labels, prototypes, `extern`, typedefs and
enums in a block, unused arguments of a print. Without locals, code that can't be reached leaves nothing.

**The same code and the same stack:** 119 spellings of tests and loops and 133 of values and assignments, compared in groups (`!= 0`, `!!x`, the constant
on the left, `<= 9` for `< 10`, `x = x + 1`, `a = b = 0`, `(char *) p += 4`, `*(p + i)`, casts and so on). Only `++` and `--` differ.

### Values

| code | source |
|---|---|
| all addresses first, then stores from the innermost | `a = b = 0`; also for structures: `p->v0 = p->pv = p->v` |
| `trunc.w.s; swc1; lw; sw` to one address, `sw` to another | `a = b = (int) f` |
| `add.s x,x` | `x * 2.0f`, not `x + x` |
| `move v0,zero; lw v1; subu` | `x * -1` or `x *= -1`; `-x` is `lw; negu` |
| `(x + (x < 0 ? 2^k - 1 : 0)) >> k` in any form | `x / 2^k`; with `<< k` and a subtraction `x % 2^k` |
| `x >= 2147483648.0f` and two conversions | `(unsigned int) f` |
| the same sum in both arms of a branch | `x += c ? 20 : -20`: the operator was moved into the arms; also for `*`, conversions, compares |
| `!(x >= 0.0) ? 0.0 - x : x` with dpcmp, dpsub | `fabs(x)` |
| two compares and copies for a least or greatest value | `MIN`, `MAX` in library.h, with the limit first: `MIN(1.0f, MAX(0.0f, x))`; see below |
| three stores on one line through `&p->pos` | a vector macro: RwV3dAdd/Sub/Scale, or `SET_VECTOR` (our name) |
| `addiu` or `ori; addu` for a member, then offset 0, 4, 8 | the macro's argument was `&p->member` |
| `li v1,n; move a2,v1; jal memset` | `T x = { 0 };`; a written memset loads the size directly |
| `move a0,rX; move a1,rY; li a2; jal memcpy` | an assignment of a large structure |
| `lui; ld` from .rodata | a double constant; `litodp`, `dpmul` and so on are double arithmetic |
| `slt` on two pointers | `(int) p < (int) q`: pointers compare unsigned |
| `lw` from a 64-bit or 128-bit object | `((int *) p)[i]`; `(int) x` loads all of it |
| `lwu` of a pointer | `(unsigned long) (unsigned int) p`; `(unsigned long) p` gives `lw` |
| `lui 0xFFFF; dsrl32` | the constant 0xFFFFFFFF |
| `li v0,255; and` before `sb` | a written `& 0xFF`; the store alone doesn't mask |
| `negu` in an index | `&p[i * -4]`; `p - i * 4` gives `subu` |
| address with the member offset already in `lui/addiu`: `&spr_info[n].col` | a macro got `&arr[i].member` |
| `(b + a % 16) + (i * 4 + a / 16 * 16)` | `b->table[i]`, with `a` the table's offset. This tells `t1[i + 2]` from `t2[i - 1]` |
| `sll 3; lbu 0x14(fp)` | `(t << 3) & 0xF8`; `t * 8` loads the whole word |
| double in an integer register for a float parameter | the file had no prototype. The draft hides the header's as src/lgt/lgt.c does: `#define F F_with_prototype`, include, `#undef F` |
| address of a member computed first, then its member: `(&game->score)->point[0]` | a macro or a pointer. The plain form gives other code for the 15 matching drafts that keep it (tested one by one). `&(&x)->m` and `(&p[i - 1])->m` give the same code as the plain form, so the draft writes that |
| cross product through such addresses (BALL_Move) | look at RenderWare's `RwV3dCrossProduct`; not tried |
| `sd a2 ... sd t3` at the start | `...` in the prototype; `va_start(ap, last)` |

MIN and MAX are `((a) <= (b) ? (a) : (b))` and `((a) >= (b) ? (a) : (b))`. Evidence: `MIN(ry[0], MIN(ry[1], ry[2]))`,
`MIN(d, MAX(-d, p.x))` and `MIN(limit, *dst)` match in this form, and forms with the arms the other way round only match
where one side is a constant. The compiler puts a constant second, turns the condition when the constant would be the last arm, and
moves what follows the macro (`* 100.0f`, `- 0.8f`, `+ s`) into both arms, where it folds the constant one. That is where many
odd constants come from: 1.2125001f is `1.75f * 1.15f - 0.8f`. The draft moves them out again when the numbers fit, and marks
the rest `?? folded`.

### Conditional values

- `?:`, `&&`/`||` used as a value, `x / 8`, `x % 8` and a switch index live in extra stack slots that `show.py` doesn't list.
  A slot missing from the list of locals is one of these, not a missing local.
- `c ? a : b` stores `b` first when it is simple, then tests, then overwrites it with `a`. With a constant or a plain
  variable as `a`, the compiler turns it round: it tests `!c`, does `b` first and jumps to `a`.

### What the recorded lines settle

`match` checks all of this for a function whose bytes match, and prints a `structure:` line with the form that fits. It never
changes the verdict. `match -l` lists these notes for all files. `prototype:` (a call that had no prototype) and `layout:`
(statements that only share a line) need no change in a function that matches.
`show.py NAME` prints the records. `line 43 [41]` means that line 41 left a record but no code.

- **A declaration with an initial value.** After the prologue there are normally two records: the first declaration and the
  first statement. Only one there means that the line is both: `int flag = f(ai);`. Without parameters, the sign is a first
  statement on the line after the brace.
- **`for (;;)` or `while (1)`.** The jump back has the line of the head in a `for`, and of the closing brace in a `while`.
  When the compiler removed the jump back (the loop ends in a condition), a `for` leaves the line of its head after the loop,
  without code, and a `while` leaves nothing. An empty loop on one line can't be told apart.
- **An early `return` or an `else`.** Count the free lines after a block: each closing brace needs one. If there is no room, the block
  isn't closed there. The original has braces nearly everywhere, also around one statement (1,147 of 1,149 places below an `if`).
  An `if ... else` without braces shows: the jump over the `else` has no record. GsExecStoreImage has one.
- **`} else if`.** The second `if` is on the line right after the first one's last statement. With guard clauses there is a line
  for the brace in between. So a `return` with another `if` on the very next line is an `} else if`: 65 of 247 places.
- **The same line twice in a row** means that something between left no code: a `continue`, or an `if` with nothing in it.
- **A call without a prototype** leaves a record for the closing brace of its block, and marks it (see above). No form of an empty statement does.
  When the function matches, use the header's prototype all the same (AGENTS.md).
- **Inline functions** are emitted late. Order them by their lines, not by their addresses.

### Reading a draft

- `(char)` in `(p->flags & 0x10) == (char) (...)` isn't needed, and `!(x == 0.0f)` can be `x != 0.0f`. `--x != -1` is `x--`.

- `match -a NAME` prints the original's line number beside each of your statements: the quickest check of structure.
- `-1` stored in a colour byte is 255. `%s` with `&arr[i]` is usually the structure's first member, `arr[i].name`.
- `x0 * cs + x` can be written `x + x0 * cs`: a plain variable is fetched last. `s < 100 ? s < 0 ? 0 : s : 100` for an int is
  probably `MIN(100, MAX(0, s))`; try both orders. `(int)` in a float stored to a byte is needed.
- Three or four stores on one line are probably a macro. Enums in types.h cover most RenderWare arguments.

### Switches and copies

- The values of `switch` get their stack slots in the order in which the switches end. A slot out of order means that the nesting is
  wrong (render_raster: the switch ends before the code behind it, and each case ends in `continue`).
- `&a[i + n]` and `a + i + n` give different code: one load moves. Try both.
- A structure is copied with `ld/sd` only if its type is aligned to 8 or more, else with `ldl/ldr`.
- `(&p->color)->red` where `p->color.red` gives other code: a macro that takes the address (COLOR2INT, SET_VECTOR).
- An empty branch in a draft in front of an `else`, with a compare of doubles, is usually a plain `if`.

### Tables

- A table of a file that was declared as `name[]` has the record `ar1;0;-1` for its type, whatever its length. All 135 are written that way
  in src/. If ours then comes out too short (DECLARE), the original wrote the zeros at the end out: a closing 0, for example.
- `(&game->score)->point[0]`, as in ADVANTAGE_COURT(&game->score), and `game->score.point[0]` can be different code
  (game_SetServerAndReturner, game_PointProc).

### Local variables

- **`do { } while (0)` in a macro** leaves no code, but it keeps the compiler from moving the end of an outer loop in front of an inner loop's body
  (RwIm3DVertexSetRGBA in game_DrwSpecGround).
- When all loop variables rotate through several registers, and the debug info lists them before a local with a lower place on the stack, they
  were declared `register`. A `register` variable with a constant value leaves no debug record.
- **`register`.** When the debug info lists a local before others that have lower stack offsets, a whole group was declared
  `register`: k, s, scl, grav_k and bl_rs in BALL_MoveFast. Only one of them gets a register; the others go behind the ordinary locals.
- **`for (; x;)`** exists: the jump back has the line of the head, and there is nothing to step (ExAnimStop, RhSkinAnimStopAllAnims).
- **A draft's gotos** around a product may be `x * (c ? -1.0f : 1.0f) > 0.0f`: the compiler moves the product into both arms.

### Comparisons with a constant

- An `if` with an empty first arm and an `else` gives the code of the opposite condition. The lines tell them apart: a jump over the `else` with a
  record of its own, two or three lines after the test, proves the arm (game_AnmStatMove).
- A `switch` whose cases do nothing leaves a copy of its value and two compares without a branch after the second (game_MCprintSeq).
- An odd `case 0: default: break;` at the end of a draft's `switch` means that the original listed every case; an empty one leaves no code
  (game_MainPhysical, where the lines are a constant plus n).
- A text whose Shift-JIS form has a backslash as a second byte (ソ, 表) needs a second one in the source: `ソ\ポット` in game_wt.c.
- A constant of 0x80000000 is `-0.0f`. The drafts take it for a string.
- Where a folded constant is unclear, European Tennis Pro has a second set of bits: it cuts constants off instead of rounding them. So
  0.48000002 is `0.4f * 1.2f` and not a plain decimal (game_dat.c).
- For a float, `x < 0.0f ? 0 : 1` and `!(x < 0.0f)` are different code.
- A `switch` with one case and a default compares directly; others keep a copy of the value in a stack slot.
- A `switch` that seems to take the address of a temporary is a switch on a `?:` value: `switch (END_SIGN(plyr)) { case 1: ... case -1: ... }`.

- `x < 0.0f ? -1.0f : x > 0.0f ? 1.0f : 0.0f` in any folded form is `SIGN(x)`. `a < b ? a : b` for two variables is `MIN(b, a)`.
- The same code: `i < n + 1` and `n + 1 > i`; `if (a != 1 && a != 2) { continue; } b;` and `if (a == 1 || a == 2) { b; }`;
  `while ((x = f()) != 0)` and `while (1) { x = f(); if (!x) { break; } }`. `((x + 63) >> 6) << 6` is `((u_int) x + 63) / 64 * 64`.
- `x <= -1` gives `slti; beqz`, and `x < 0` gives `bgez`. The memory card's code uses the first (22 places).

### Assignments inside expressions

- The value of an assignment to a bit field is masked: `h = (s->field = x)` gives `x & 0xFFF`. An odd `& mask` points to one.
- `x = x` in a draft is an assignment used as a value: `if ((fd = sceOpen(...)) == -1)`.
- A chain such as `a.x = a.y = a.z = size` loads a plain variable once.

### Order of evaluation

Calls first. Then operands left to right, where a memory operand's address is computed in its turn but fetched when both sides
are ready; a plain variable is fetched last. `a > b` is compiled as `b < a` with a loaded first. For a commutative operator
the draft writes the operand whose address came first on the left.

### Declarations

- A parameter that lives after the locals on the stack, is never stored, or is fetched into its own register: the function is
  `inline` (only in movie/). At -O0 it isn't inlined, but its parameters start in registers.
- `static int t[] = { ... }` of at most 8 bytes is in .data, `t[2] = { ... }` in .sdata.
- Two variables of one name in one block: the inner block left no record. The draft gives each its own block.
- `static const T x[] = { ... }` is in .rodata.
- A variable with an initial value, `= 0` included, is written where it is defined: between the same two functions as its debug
  record, and in that order in .data and .sdata. One without a value comes at the end of the file, statics in the order of
  their first declarations. `match FILE.c` compares both (`VALUE`, `ORDER`).
- `i = j = 0` stores j first. Two zero stores on one line at the start of a function, in declaration order, are probably
  initialised declarations.
- A function that returns a structure of more than 8 bytes ends with `lw v0,home(fp)`; an early `return p;` copies and jumps there.
- Variables that share stack slots are in blocks one after the other. Slots of a closed block are reused in any order.
- A table switch needs five labels, where a range counts as two. With fewer in the code, there were labels that did nothing:
  game_IsMaleFaceChara has `case 8 ... 15: break;`.
- A structure member further on than its type needs: the type was aligned (sceMcTblGetDir, 64).

### Forms that only the compiler of 2001 tells apart

These give the same instructions here. The American project's `as2001` compiles src/ with the older compiler and shows which one the original had, where the source hasn't changed since.

| here the same | in 2001 |
|---|---|
| `if (x) { return a; } else { ... }` / `if (x) { return a; } ...` | the else has a jump over it, on the line of the `} else`, also behind a `return`, `break` or `continue` |
| `else if (x)` / `else { if (x) ... }` | that jump stands on the line of the `if` / on a line of its own |
| the last arm of a switch with and without `break;`; `default: break;` | a jump for every `break;`; the switch sends all other values to an empty default |
| `if (x) { A }` / `if (!x) { break; } A` | the target: behind the arm, or out of the switch |
| `for (;;) { }` / `while (1) { }`, `do { } while (1)` | one jump / three |
| `do { ...; } while (0)` in a macro | two jumps more. Two jumps missing at one place point to such a macro |
| `x--` / `x -= 1`; `(*p)++` / `*p += 1` | the first loads the address or the pointer twice |
| `a + 2 + b` / `a + b + 2`; `a << 1` / `a * 2`; `i % 2 ?` / `(i & 1) ?`; `T x = 1;` / `x = 1;` | other registers or another order |

### Traces of code that is gone

- **`register T *p = (T *) 0x70001000;`** that is never changed gives the constant wherever p is used, no code at the declaration and no debug record. So where an
  address of the scratchpad is written out in several places and lines under the declarations are free, look at the locals of 2001 (BALL_MoveFast, game_CaptureToRaster).
- **The head of a `for` leaves its line** even if nothing reaches the loop. Behind a `return;`, a record without code is such a head; blocks, statements and
  `while` loops leave none (game_MakeIcon, game_SndPlaySpike). `match` doesn't recognise it.
- **An empty statement `;` in a loop's body** leaves a record of its own (the delay loops in cdrom.c).
- **A call that a removed print left** has the line of the statement or brace before it, so notes of `match` on such a line can be wrong (`PANM_GetAnimName` in game_anm.c).
- **Texts nothing refers to** come from code that can't be reached. `compare.py` compares each file's .rodata as a whole and names the first text that is missing or too much.
  `printf("\n")` leaves none: the compiler makes a `putchar` of it.
- **An if with an else at the end of an arm that has an else itself** comes out with its arms exchanged, because both end in a jump (game_MainPhysical, 3071).

## GCC 2.9 at -O0, the compiler of the three older releases

For Hard Hitter (Japan), Hard Hitter 2 (Japan) and Centre Court. It leaves nothing out, so most of the questions above don't arise. Found by compiling small tests,
and by what matched 4,847 functions.

| code | source |
|---|---|
| `b +2; nop` at the end of an arm | an `else`, also an empty one. The false branch lands behind that jump |
| the last arm of a switch without a jump | no `break;` there. `return x; break;` leaves both jumps |
| `b` over some code that nothing else reaches | `if (0) { ... }`; with a second jump behind it, `if (0) { ... } else { ... }`. Code behind `break;` or `return;`, or before the first `case`, stays as well |
| two jumps at the head of a loop | `while (1)`. `for (;;) { }` has none: only a few nops and the jump back |
| a value that stays in a register over several compares | `switch` |
| loads: a plain variable is loaded last | the order of the operands: `pow_base * (a + b)`, not `(a + b) * pow_base`; `8 + a - min`; `i - 1 - j` |
| `x` saved, then changed by one of two values | `x += v * (c ? -n : n)`, not `x += c ? -(v * n) : v * n` |
| the old value used after `+ 1` | `t = p->x++` |
| eight `ld`/`sd` pairs | one assignment of an RwMatrix |
| `lwl`/`lwr` | an assignment of a structure of 4 bytes |
| `fptodp` before a call; `mtc1` and `cvt.s.w` on its result | a call without a prototype |
| parameters that stay in registers | the function is `inline`. A wrong `inline` shows as another stack |

- `& ~7` and `& 0xFFFFFFF8`, `!= -1` and `!= 0xFFFFFFFF`, `x / 2` and `x >> 1` on a `u_char` give different instructions here.
- `& 0xFF` or `& 0xFFFF` around a term of `INT2BCD` or `BCD2INT` in a draft is the narrow member itself. The macro gives the same code without a cast.
- `int t[] = { ... }` and `int t[16] = { ... }` use other registers.
- It rounds decimal constants to the nearest value. An expression of constants has a value of its own often enough: `4.115f + 1.37f` is 5.4849997, `30 / 1.2f` 24.999998,
  `9.8f / 60.0f / 60.0f` 0.0027222224. A number with seven or more digits that isn't in the data of a model or an animation is such an expression.
- The rule for empty tests: `rules` accepts them where the function matches. 52 of them were taken out one by one in Hard Hitter 2 (Japan); each time the instructions changed.

## Compiler differences that no spelling fixes

- **Short loops.** Retail pads a loop without a call to 9 instructions, our cc1 to 7 (`while (1) { }`, `while (*reg & 0xF0) { }`).
  No option of cc1 and no spelling changes it, so `"loops"` in config/toolchain.json does. 23 drafts depend on it.
- **Float constants.** With the float workaround off 1,389 functions match, with it 1,748: **359 matching drafts depend on it**,
  none matches only without it.
