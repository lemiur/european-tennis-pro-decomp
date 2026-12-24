# European Tennis Pro (SLES-51813)

All 1,925 functions have the original's bytes. One of them, `UTL_ReleasePreLoadTex`, doesn't count as matched yet, because of rule R17 (see below).
The source started as a copy of [Hard Hitter 2 (Europe)](https://github.com/lemiur/hard-hitter-2-europe-decomp); "HH2" below means that release.

## The game, compared with HH2

- **Characters:** 16 of its own (`chara_no` 0 to 7 men, 8 to 15 women). The user's player in the world tour is 16, not 15.
- **Choice of characters:** two rows of eight. The first choice fixes the row (`clw->sex`): all players of a match are men, or all are
  women. A saved player can't be loaded there any more.
- **Main menu:** world tour, single match, colour mode, options. The training, the music mode, the team mode and the making of a
  player (name, type, looks, strokes, physical test) are still in the code, but no menu leads there.
- **Colour mode** (`game_mode` 3, `game/game_col.c`): replaces the shooting mode and is made from it. The balls and the goals have
  five colours.
- **World tour:** 24 tournaments, all in Europe, one a week, the same for men and women; 46 players in the ranking. The user's player
  starts with full skills (60% in HH2).
- **Courts:** all ten are open from the start. HH2 opens five of them in the world tour.
- **Screens:** `game_InitBg`, `game_DispBg` and `game_TermBg` draw the background of many menus in place of the globe, whose functions
  are still there. A picture ("phoenix") stands in the place of the first film. English only.

## The source, compared with HH2

- `MEM_SetType` and its like are now `Mem_SetType` and so on.
- `bmp/bmp.c` and `compress/decode.c` are rewritten: BMP pictures with their own loader, three kinds of packed files. The TIM2 loader
  falls back to BMP.
- `mem_DynAlloc` looks at 1,000 blocks at most and prints nothing. `main` calls `mem_DispMemInfoInError`.
- `IOPRP255.IMG` in place of `IOPRP243.IMG`; the memory card's folder is BESLES-51813.
- Like HH2 in Europe it runs at 50 frames a second (`PAL_FRAMES`, `PAL_SPEED`).

## The compiler

Sony EE GCC 2.96 as we have it, with neither of the two workarounds. It cuts decimal constants off instead of rounding them, and
does the arithmetic on constants the same way. So a constant that was written as an expression has a value of its own here. HH2 has
the rounded value, which hides it.

| Where | Expression here | HH2 |
|---|---|---|
| ai/ai_sv.c | `6.4f - 0.8f`, `6.4f - 1.2f`, `6.4f - 0.1f` | `5.6f`, `5.2f`, `6.3f` |
| ai/ai_cmn.c, ai_nt.c, ai_team.c; `game_SetImpact` | `6.4f - 3.0f` | `3.4f` |
| ai/ai_mv.c | `6.4f - 4.0f`, `- 3.5f`, `- 3.0f`, `- 2.5f` | `2.4f`, `2.9f`, `3.4f`, `3.9f` |
| ai/ai_rt.c | `6.4f - 3.5f` | `2.9f` |
| ai/ai_nt.c, ai_ntdb.c | `1.067f + 0.1f` | `1.167f` |
| `CORT_GetNetHeight` | `1.067f - 0.91f` | `0.157f` |
| cam/cam.c, three times | `4.5f * 1.3f` | `5.85f` |
| `game_DrwBall`, game/game_boy.c | `1.1f * 1.15f` | `1.265f` |
| `game_AnimCheckMakeShiftMoveIndex` | `1.1f * 1.2f` | `1.32f` |
| `game_AnmStatShot` | `5.0f * 1.2f` | `6.0f` |
| `game_AnimExec`, twice | `0.7f * 1.02f` | `0.714f` |
| `CALG_FlyNormal` | `5.0 * 1.2`, `5.0f * 1.2f` | `6.0`, `6.0f` |
| game/game_cam.c, tables | `132.636856f`, `140.450745f` | `132.63686f`, `140.45074f` |

- 6.4 m is the distance from the net to the service line, 1.067 m the height of the net at the posts, 0.91 m in the middle.
- `CALG_FlyNormal` also has `4.8f`. guess: `4.0f * 1.2f`, which gives the same value.
- The table in `game_SprCSAlgGridExpand` has plain 180 and 360. HH2's source has `PAL_SPEED(150)` and `PAL_SPEED(300)` there, which
  would give 179.99999 here.
- 1600 became 1919.9999, not 1920.0001 as in HH2: that supports `PAL_SPEED` as a multiplication by `60.0f / 50.0f`.

## Bugs in the original

Marked with `BUG:` in the source. New in this release:

- `UTL_Capture`: the sizes in the BMP header are for 448 lines, the picture has 512.
- `UTL_LoadBmpTex`: a copy of the header is never freed, and a test has `&&` for `||`.
- compress/decode.c: the size of data of the old kind is read without its lowest byte.
- plyr/plyr_dat.c: the table of skills still has HH2's 19 entries, so character 15 plays with the values for a made player.
- `game_DispBg`: green and blue are exchanged. `game_TermBg`: forgets the last picture.
- `game_ColorDrwGoal`: every goal moves the common `goal_alpha`, so they fade the faster, the more there are.

## Empty tests (R17)

38 functions have empty tests and code that can't be reached, 56 places, of which only stack, texts or nothing is left. They are accepted, as for the American release:
`config/older-tests.csv` lists them, and `older check` confirms each against 2001.

**Open: one function isn't settled.** `UTL_ReleasePreLoadTex` has `if (utl_tex[i]->refCount >= 2)` with nothing under it. Here 32 bytes of stack are left, at the original's lines 1043 to 1048. 2001 has the
same test at the same place, on its line 1237, with the print `"tex(%s) refCount = %d\n"`; the American release still has the print's argument there. `rules` reports it, and the function doesn't count until it is
settled.

## Other open questions

- `spr_GetMapInfo` has a structure note that HH2 doesn't have; the comment there says why.

## Not checked

- The game was not run. What the comments say about screens and rules comes from reading the code.
- The files on the disc (pictures, layouts, animations, sounds) were not looked at.
- The comments that quote lines of 2001 came with the copied source. They were not compared with 2001 again.
