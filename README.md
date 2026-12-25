# Music 3000 decompilation (Europe)

A byte-matching decompilation of **Music 3000**, PlayStation 2, SLES-51363: the successor of MTV Music Generator 2, by the same studio. The executable has full debug info, so types, names, source files and lines are the originals.
83 of the 94 files with functions were built unoptimised, 10 with `-O2` and one with `-O1`.

**Progress: 2,109 of 2,110 functions** of the game's own code compile to the original's bytes, 99.95% of 1,044,548 bytes, and 93 of the 94 files with functions are complete. The last function, `envelope_process_track` in `envelope.c`,
differs in 12 of its 129 instructions, by two registers: `notes/open/` has the best version, with what was tried.

NOTES.md says what the code revealed, how the compiler was found, and what is still open.

No executable, picture, sound or other file of the game is in this repository, and neither is a compiler. You need your own copy of the game. The texts that stand in its code are here, because the source doesn't match without
them: mostly the messages of `memcardtext.c` and `progress.c`, in several languages. They belong to their owners. This is an unofficial project, not connected with the game's developer or publishers.

[MTV Music Generator 2](https://github.com/lemiur/mtv-music-generator-2-decomp), the studio's earlier game, has a decompilation of its own. The two share 176 function names, but only about 2% of the code.

## Setup

1. Put the disc's `SLES_513.63` in `orig/`. SHA-1: `9b8c8b7d8f922a4952453ebfe5da3fa41e043930`. For `near`, also `SLUS_202.22` of MTV Music Generator 2 (USA), if you have it. Without it, `near` only looks in this game.
2. Get `ee-gcc2.9-991111a` from [decompme/compilers](https://github.com/decompme/compilers), in a folder of its name under `~/ps2-compilers`. For another place, change "compilers" in
   `config/toolchain.json` or set `HH_COMPILERS` (for the C tools it has to be set in WSL). It is a Linux program. The scripts are written for Windows and run it in WSL; plain Linux isn't tested.
3. `python tools/extract.py`, then `python tools/build.py --types`: all 2,843 layout checks must pass.
4. Build the C tools with the host `gcc` in WSL: `wsl.exe -e make -C tools`. They go to `build/bin/`.
5. `bash tools/draft_measure.sh` from Git Bash (about 40 seconds). It writes the drafts to `build/draft/src`, compares them and prints the score.

You need Python 3.9 or later. `pip install capstone` adds instruction text to the listings.

## Working on a function

```
python tools/show.py create_palette                       # prototype, locals, original source lines and instructions with names
python tools/show.py palette.c                              # a file's variables and functions, in order
python tools/compare.py --todo 20                       # the smallest functions still to do
python tools/compare.py                                 # the gate: build what changed and compare everything
```

The C tools run in WSL. From PowerShell, put `wsl.exe -e` in front:

```
build/bin/draft create_palette                            # a first draft in C; also FILE.c, or all -o DIR
build/bin/match create_palette                            # compile, compare, and show what differs by statement (-a: every instruction)
build/bin/match palette.c                                   # one line for each function in the file
build/bin/near create_palette                             # near-twins in this game
build/bin/rules                                         # check src/ against the source rules (exit code 1: a [match] rule is broken)
```

- Below a MATCH, `structure:` means that the bytes are right but the original was written in another form. Settle those that show another structure, such as an `else` or a value in a declaration, before a function is finished. Missing braces and line breaks are layout. NOTES.md says which are left, and why they stay.
- `DECLARE` lines are about variables: size, contents, static or not. They are the only check of lessons.c, which has no function.
- `CONSTANTS` lines, only from `compare.py`, are about the constants of a file as a whole.
- In a draft, `??` marks something it doesn't express.
- To use another source folder: `match -s DIR`; `HH_SRC` for `near` and `rules`; `HH_SRC` and `HH_BUILD` for `compare.py`.

A function counts as matched when its length and every instruction are identical, every address points at the same function, variable or constant as in the original, and it declares
the same static variables. It must also pass the [match] rules (`rules`); until then it is MATCH-PENDING.

## Compiler

| | |
|---|---|
| Compiler, assembler | Sony `ee-gcc 2.9-991111a`, C, without any workaround |
| Flags | `-O0 -g -G8 -fno-common`; assembler `-g -G8 -al=/dev/null` |
| `-O1` in place of `-O0` | dj_supermixer |
| `-O2` in place of `-O0` | envelope, fft, file, griddraw, humatune, djsound, soundfx, spectrum, soundplay, video |
| `-G0` in place of `-G8` | main, sound, dj_supermixer, fft, file, humatune, soundfx, soundplay, spectrum, video |

NOTES.md has the evidence.

## Layout

| Path | |
|---|---|
| `src/` | the decompiled C, in one folder like the original's `ee` |
| `include/types.h`, `constants.h`, `functions.h`, `globals.h` | generated from the debug info; don't edit |
| `include/library.h` | the library functions that the game calls, and our macros. Written by hand |
| `config/` | the compiler settings, and generated lists of functions, variables and symbols |
| `tools/` | extraction, build, comparison, drafts and the rule checker. `tools/game.h` and the top of `tools/stabs.py` have what is particular to this game |
| `docs/idioms.md` | which C gives which instructions |
| `notes/open/` | the function that doesn't match, with what is known about it |
| `NOTES.md`, `AGENTS.md` | what is known and open; the source rules |

## Is the comparison to be trusted?

`build/bin/mutate` plants a mistake in the matching functions and compares again. A round on the finished source (2026-12-24) planted 1,551 mistakes that compile, and 6 of them still matched. All were read, and none is a hole,
because they compile to the same code: `while (2)` for `while (1)` twice, another variable of the same size inside `sizeof()` twice, a local array of 3 in place of 2, and `<= 0` for `< 0` in an absolute value.

The self-tests of the tools are in [Hard Hitter Tennis](https://github.com/lemiur/hard-hitter-tennis-decomp), where the tools come from.

## Not done yet

- The game was never run for this project. What the comments say about it comes from reading the code.
- There is no link step: functions are compared one by one, and no complete executable is built.
- The programs of the vector unit (12,320 bytes) are not covered.
- 58 locals of the optimised files have names of ours, because the debug info doesn't list them. They are marked `// our name`.
