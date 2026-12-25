# Source rules

The rules are those of the [Hard Hitter Tennis project](https://github.com/lemiur/hard-hitter-tennis-decomp/blob/main/AGENTS.md). The most important ones, and what is different here:

- **What counts:** every instruction and every address is the original's (`python tools/compare.py`), and `build/bin/rules` has no [match] finding. A function that differs doesn't stand in `src/`: its best version goes to
  `notes/open/NAME.c`, with what differs and what was tried.
- **Names** are the recorded ones, odd spellings included. 58 locals of the optimised files have no record; their names are ours and marked so. The debug info also has names for the game's numbers (`include/constants.h`):
  use them where the number has that meaning, and only in files whose debug info has them. A number without such a meaning stays a number, unless a hardware manual names it.
- **Generated files:** `include/types.h`, `constants.h`, `functions.h`, `globals.h` and the lists in `config/`. Change `tools/extract.py`, not the files.
- **The compiler:** Sony's 2.9-991111a for every file. 83 files are built with `-O0`, 10 with `-O2` and dj_supermixer.c with `-O1`; 10 have `-G0`. Compile only through `tools/build.py`, `tools/compare.py` or `match`: they
  apply the settings of `config/toolchain.json`. NOTES.md has the evidence for each.
  The assembler makes a listing (`-al=/dev/null` in "asflags"): one function only matches that way.
- **Texts:** the game's are cp850. `src/` is UTF-8, and the build converts it.
- **Drafts** (`build/bin/draft NAME`) are a start, not a finished function: read them against `show.py NAME`, and settle every `??` and every `structure:` note. There are none for the optimised files.
- **Macros of our own** are in `include/library.h`, marked as ours, and used only where compiling confirms them. `isupper` and `tolower` stand in qwerty.c, because the other files call the functions of these names.
- **`do { } while (0)` outside a macro (R17):** only in sample_edit_button_click (sampedit.c), twice, where the original has both jumps of such a loop. `is_once_loop` in `tools/rules.c` has the list.
- **Odd forms (R17)** stand only where the original's code shows them: `if (0)` around code that the original still has behind a jump (system_vb_update, BF_IconGetTableInfo), a member assigned to itself (16 places), the last
  `p += 4;` of setLoadImageTagsGeneral (video.c), which nothing reads, and
  four `volatile` globals, each with its evidence in a note. A `volatile` local is never allowed.
- **Empty tests (R17).** At `-O0` this compiler keeps an empty `if`, so the instructions prove it. `rules` accepts it where the function matches, and asks for a comment in the braces.
- **Inline assembly (R18):** only where the original has instructions that C can't give, and only for the stretch that has them.
- **Layout:** four spaces, the function's brace on its own line, other braces on the same line, always braced. The original's layout is unknown.
- **C dialect:** gnu89, declarations at the top of a block.
- **Tools:** new ones in C. `tools/` comes from the Hard Hitter and Go Go Golf projects, so parts of it speak of those games.
