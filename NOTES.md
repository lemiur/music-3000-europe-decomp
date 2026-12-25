# Notes

## Status, 2026-12-24

| | Functions | Bytes |
|---|---|---|
| Finished, in `src/` | **2,105 of 2,110**, 99.8% | 1,040,312 of 1,044,548, 99.59% |
| Differ | 5 | 4,236 |

- All 95 files stand in `src/`. 91 of the 94 with functions are complete; envelope.c, griddraw.c and video.c lack the five functions listed below. Their best versions stand in `notes/open/NAME.c`, each with what differs and what was tried.
- `compare.py`, `rules` (0 [match] findings), `build.py --types` and the self-tests all exit with 0.
- All of this was repeated in a clean copy that was set up from nothing. Planted mistakes in the finished source: 1,551 that compile, 6 unnoticed, none of which changes the code: `while (2)` for `while (1)` (twice), another name of the same size
  inside `sizeof()` (twice), a local array of 3 in place of 2, which the stack's alignment hides, and `<= 0` for `< 0` in an absolute value.

## Judgements

What was accepted in `src/` on 2026-12-24, and why. AGENTS.md has the rules.

1. The nine macros of the next section, for 116 functions. One of them, sample_edit_button_click, also needs the next entry.
2. A plain `do { } while (0)` in sample_edit_button_click, twice. Both jumps stand at its end (0x180130 and 0x180138, 0x1803E4 and 0x1803EC), in the cases SAMPLE_FUNCTION_ZOOMIN and ZOOMOUT, and a `break` leaves it.
3. The texts are cp850, and dj_supermixer.c has `-O1` (see "The optimised files"). The accents of the messages only come out right with cp850.
4. The odd forms in `src/`:
   - `if (0)` in system_vb_update and BF_IconGetTableInfo: the original has the dead code behind a jump over it.
   - 16 assignments of a member to itself (dj_supermixer.c 10, griddraw.c 4, qwerty.c 1, sample.c 1): the original loads and stores the same place, and `rules` checks that.
   - Four `volatile` globals: bpm_track, volume_track, hum_phase, current_hum_address. The evidence is indirect: where the compiler put their loads and stores. It stands in `tools/extract.py` (VOLATILE_GLOBALS) and at each definition.
   - Blocks of assembly in process_channels and process_channels_dj_mixer (sound.c), where the original has 18 and 27 instructions that C can't give (`lq`, `pextlh`, ...). They cover only that stretch.

## The macros

Their names are ours, except `tolower` and `isupper`, which are newlib's and stand in qwerty.c. The others are in `include/library.h`.

| Macro | Functions | Places | What the original shows |
|---|---|---|---|
| `ASSERT(x)` | 44 | 54 | test, `break 0`, and both jumps of the loop, all on one line |
| `SYNC_PATH(file, line)` | 49 | 71 | `sceGsSyncPath(0, 0)`, then "no sync @%s, %d\n" with the file's name and a line number, then both jumps. The number is the recorded line of the call in all 71 places |
| `SYNC_ALL()` | 17 | 31 | `sync.l; sync.p` |
| `NEW_SAMPLE(size)` | 13 | 13 | the start of every sample effect: size test, `return NULL`, NMF_alloc into new_sample_ptr |
| `WAIT_COP0()` | 8 | 8 | five `nop`, `bc0f` back to them, `nop`, `nop`: waits for the DMA channels chosen in D_PCR |
| `BREAK()` | 6 | 11 | `break 0` alone |
| `SYNC()` | 6 | 8 | `sync.l` |
| `SWAP(a, b)` | 3 | 7 | three `xor`, then both jumps. process_grid_selection, which is open, has it too |
| `tolower(c)`, with `isupper(c)` | 1 | 1 | newlib's ctype.h with `_ctype_`. The game's calls elsewhere go to the functions |
| `DEBUG_ONLY()` | 1 | 14 | both jumps and nothing else: a message that the release doesn't have |

- Some functions need several, so the column adds up to more than 116.
- The 65 `break 0` of the original are the 54 of ASSERT and the 11 of BREAK, function by function.
- **WAIT_COP0 was no macro in the original.** In all 8 places its last `nop` has a line of its own, one below the rest, so it was written out as two statements. `match -l` says so. The macro is ours, for the reader.

More expressions repeat so often that the original probably had macros. They are written out, and all of it matches:

- `CLAMP(x, lo, hi)`, and an ABS of the form `x < 0 ? -(x) : (x)`. `library.h`'s ABS is `x > 0 ? x : -x`, which gives other code. The second form is in envelopeedit, sample, vid_fxfunc, spectrum and humatune.
- A colour, `r | (g << 8) | (b << 16) | (a << 24)`: in most files that draw.
- Screen to GS coordinates, `(x << 4) + 27648` and `(y << 4) + 28672`.
- Sony's SCE_GS_SET_... and the GIF tags; `((sceGsTex0 *) &...GsTex0)->` in texture.c; the wait for the IPU in video.c (9 places); the wait for sceMcSync in memcard.c.
- tutorial.c: the message with the line number and nextstep() (about 130 places), and the endless loop with "PROGRAM ERROR".

## Functions that differ

| Function | Difference |
|---|---|
| Load_Video_Library_Riff (video.c) | none in the 518 instructions; the assembler adds 4 `nop` before one jump back. Where it does so depends on the length of the text before it |
| envelope_process_track (envelope.c) | 12 of 129, all by their register |
| process_grid_selection (griddraw.c) | 18 of 142: two copies where the original has one register |
| snap_grid_to_cell (griddraw.c) | 26 of 137, all by their register |
| setLoadImageTagsGeneral (video.c) | 88 of 135: how a pointer is counted up in the inner loop |

All five are optimised functions. Their files say what was tried.

## The program

- SLES-51363, *Music 3000 (Europe) (En,Fr,De,Es,It)*. The records name the source folder `C:\ps2dev\Music4\ee`.
- 2,110 functions of the studio in 94 files (1,044,548 bytes), and lessons.c, which has only data. Sony's libraries, libgcc and newlib aren't counted, nor are the programs of the vector unit in `.vutext` (12,320 bytes).
- 26 lists of recorded names for numbers (`include/constants.h`).
- 8 globals have the name of a static in another file, so no shared header declares them. `python tools/extract.py` prints them.

## The compiler

The debug info has the text `GNU as v2.9-ee-991111b`. That is no release of Sony's compiler: it is the GNU assembler (`as.exe`) that SN Systems ships with its own compiler, in 2.95.2-273a, 2.95.3-114 and 2.95.3-136 alike. So the
original was compiled with Sony's compiler and assembled with SN's program. Sony's assembler of 991111a gives the same 2,105 functions as that one, tried in a copy on 2026-12-25, and the 4 extra `nop` of Load_Video_Library_Riff stay with
both. This project uses Sony's.

The same drafts (1,779 functions), compiled with each release of the compiler that is at hand:

| Release | Functions that match | Against 991111-01 |
|---|---|---|
| **2.9-991111a** | **1,485** | 27 more, none lost |
| 2.9-991111-01 | 1,458 | |
| 2.9-991111-01, `-dtls13010` | 1,458 | the same ones |
| 2.9-991111 | 1,432 | 26 lost |
| 2.9-990721 | 1,381 | 77 lost |

So 991111a is used, for compiler and assembler.

### The optimised files

Ten files have `-O2`, and dj_supermixer.c has `-O1`. No function of these eleven keeps a frame pointer: dj_supermixer, envelope, fft, file, griddraw, humatune, djsound, soundfx, spectrum, soundplay, video. In all others, every function does. Test: 12 functions of MTV Music Generator 2's file.c,
with this game's table sizes, put in place of the same functions here.

| Release | `-O2` | `-O1` | `-O3` |
|---|---|---|---|
| 2.9-991111a, 2.9-991111-01, 2.9-991111 | **9 match** | 2 (991111a) | 8 (991111a) |
| 2.9-990721 | 7 | | |

dj_supermixer.c, written by hand once and compiled with both: at the first try 38 of its 53 functions matched with `-O1` and 2 with `-O2`; now all 53 match with `-O1`. The signs of `-O1` in the original: a local with a constant value stays in
a register, an address is worked out again in every block, and the line numbers are in order, because nothing is scheduled. `-O2 -fno-gcse` isn't it. No other optimised file gains from `-O1`.
The setting is `ownflags` in `config/toolchain.json` (FILE.c=FLAG, for optimised files).

The other three functions of file.c have changed since MTV. MTV's own optimised files needed 990721; here it loses memcpy32 and FileGetCachedSector.

### The files without small data

With `-G8` a global of up to 8 bytes stands in `.sdata` or `.sbss`, with `-G0` in `.data` or `.bss`. All small globals of these ten are in the big sections: main, sound, dj_supermixer, fft, file, humatune, soundfx, soundplay, spectrum, video.
Their short texts are in `.rodata`, which says the same. In the drafts of main.c and sound.c, `-G0` gains 24 functions and loses none. Files without a small global or text of their own, such as griddraw.c, give the same code either way.

## The baseline, 2026-12-24

| Size | Unoptimised functions | Drafts that match |
|---|---|---|
| under 256 bytes | 987 | 959, 97% |
| 256 to 1,023 bytes | 602 | 471, 78% |
| 1,024 bytes and up | 207 | 125, 60% |
| all | 1,796 | 1,555, 87%; 66% of the bytes |

- Every draft matches in 22 files: autochord, cconfig, gravity, instrument, jml_core, language, mem, memcardtext, message, note, noteparams, palette, sampler, slider, songplay, track, trackenv, undoredo, audiodec, videodec, vobuf, readbuf.
- 1,552 of the 1,555 pass the [match] rules.
- 13 drafts don't compile: AddDynamic, BuildPackets, ClearVRAM, DrawSampleText, JML_LoadFile, LoadModel, drawtutmessage, not_apply_changes, pointer_auto_move_process, process_channels_dj_mixer, strFileOpen, vfx_reject_changes, process_channels.
- The largest open ones: trackedit_loop (16,568 bytes), options_switch_mode (10,888), vfx_loop (9,072), riffedit_normal (8,524), drawtutmessage (8,044).
- A setup from nothing in a clean copy gives the same headers, lists and matches. The tools' self-tests pass.
- Planted mistakes: 1,143 that compile, 3 unnoticed, all harmless: another name of the same size inside `sizeof()`.

## What was changed in the tools

- `tools/extract.py`: VOLATILE_GLOBALS; POINTER_ARGS, the parameters of two function pointer types that are called with floats; OLD_STYLE for PS_stop_riff_edit_play, which humatune.c passes a 0 that it doesn't take;
  NARROW for the last parameter of create_equalizer, which is read as a signed byte.
- `config/toolchain.json`: `encoding` is cp850; `ownflags` is new (also in `build.py`, `cc.sh` and `match.c`).
- `config/game.json`: `aligned` gives sceGifTag its 16 bytes, as Sony's libgifpk.h does. The constants of texture.c show it, and two alignments in other types explain themselves by it.
- `include/library.h`: scePrintf returns nothing. FileCDSector only matches that way.
- `tools/rules.c`: `break 0` counts as an instruction that C can't give (the compiler writes `break 7` itself, behind a division), and `is_once_loop` lists sample_edit_button_click.
- `tools/match_game.h` and `compare.py`: several statics of one name in a file are told apart by the order of GCC's numbers.
- `tools/rules.c`: `mult1` counts as `mult`; members that are bit-fields, global arrays and the code of optimised files are recognised in the check for assignments to itself (R17).
- `tools/show.py` stops with a ValueError for a function without code lines, such as setDMAscTag. Not repaired.

## Notes of `match` that stay

`match -l` counts 882 `structure:` notes in 310 matching functions. 90 are in optimised files, whose line records don't say much. Eight are the wait written out (see "The macros"). Nearly all of the others say that the original had one more block or closing brace, or a
declaration that left nothing: the places of messages and macros that the release doesn't have. Six are of another kind (movie.c, trackedit.c, tutorial.c, vid_fxproc.c, vid_track.c, and the assembly of sound.c), and none shows another structure of the code.

## The studio's mistakes

They are marked `BUG:` in the source. Some that matter for a port:

- findNoteFast (humatune.c) never ends if a frequency is exactly the one of a note in its table.
- sample_callback (humatune.c) reads twice as far as the data goes.
- _hum_a_tune_process writes each recording to a file "savesamp.pcm" of the development machine.

## Names that aren't recorded

58 locals in the optimised files have names of ours, because the debug info doesn't list them: the compiler kept no place for them. Each is marked `// our name` in the source. The names of all other functions, parameters, variables, types and members are recorded.

## Not checked

- Nothing was run.
- The prototypes in `include/library.h` that MTV didn't need (sceVif1Pk..., sceSif..., sceIpu...) are written from knowledge of the libraries. A matching call confirms the number and size of the parameters, not their types.
