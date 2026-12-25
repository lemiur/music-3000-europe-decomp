# What GCC 2.9 at -O0 makes of C, and how to read it back

For writing and repairing functions. The draft generator (`tools/draft.c`) knows all of this; you need it where a draft doesn't match, or where `match` says that statements start in other places than in the
original.

## Found in Music 3000 (2026-12-24)

| code | source |
|---|---|
| `lhu x; lhu w; addu; sll 4; addiu 27648; sh`, where x and w are ints | `s->x = ((x + w) << 4) + 27648;` with a short `s->x`. `* 16` loads them with `lw`. For one value: `move` before the `sll` is `* 16`, none is `<< 4` |
| `lw v0,x; andi v1,v0,3; beqz v1` | `if (x % 4)`. `if (x & 3)` loads into v1 and masks into v0. Only for a value just loaded |
| both arms end at one `b` to the end of the function | `return c ? x : y;` |
| `test; bnez; nop; break 0; b end; b top` on one line | a macro with `do { ... } while (0)`: an assertion. `break 0; b end; b top` alone is `ASSERT(0)`, a lone `break 0` is `__asm__("break")` |
| `b end; b top` with nothing in front | an empty `do { } while (0)`: a message that the release doesn't have |
| words 0x0000000F, 0x0000040F, 0x42000038 | `sync.l`, `sync.p`, `ei` |
| draft: `for (; C;) { a: BODY; goto b; } goto a; b:` | `while (C) { } BODY` |
| draft: `for (;;) { if (A) { if (B) goto body; } break; ...` | `while (A && B) { BODY }` |
| `beq x,N; nop; b end; ... b end` | a `switch` with one case |
| a dead jump behind the jump to the end of the function | `return x; break;` in a switch, or an `else` behind arms that both return |
| `if (x) { ...; return; }`, then a block with its own locals | a plain `{ int n; ... }`, not an `else` |
| empty `if`s in a draft before a call with unknown arguments | MIN, MAX or `?:` in the arguments |
| `srl; andi 0xff; xori 1; andi 1` | `!(x & 2)` |
| three `xor`, then both jumps | a macro that swaps two values |
| draft: `& 0x3FFF & 0xFFFF`; `(x \| ~0x7FFF)` | `& 0x3FFF`; `(short) (x \| 0x8000)` |
| `addiu a1,a0,24; ld a2,0(a1)` | a bit-field through a pointer cast. `++` on a bit-field leaves a load that isn't used |
| a float goes through a function pointer without `fptodp` | the pointer's type has a prototype |
| `lui; ori` for a mask that fits into `li` | an unsigned constant, `~0x7FU` |
| `addiu 63` stored, then `li -64; and` stored | `(int) p += 63; (int) p &= ~0x3F;` (GNU: a cast as an lvalue) |
| a table's address + n * 96 - 96 | `t[n - 1]` |
| `mult1` | `mult` in the second unit: the compiler chooses it by itself |
| `CONSTANTS`: an address where yours has the next table | the table of pointers is `const` itself: `T *const p[] = ...`, not `const T *p[]` |
| `CONSTANTS`: zeros in front of a table | it has an alignment, such as 16 for GIF tags. Only seen once all functions of a file are there |
| `CONSTANTS`: bytes missing between two files | the alignment of the second file's constants, which is the greatest of its tables: 128 for g_SinCosTable. video_vu.c's start at 0x4A3980, those of the file before end at 0x4A3911, and 64 would give 0x4A3940. Only seen once all files are complete |

## Found in Super Puzzle Bobble (2026-12-24)

| code | source |
|---|---|
| `lui 0xffff; ori 0xec00; addu` to a sum | an unsigned constant: `(FB_CENTER_X << 4) - 5120u + x`. With a plain `5120` it is one `addiu` |
| the same, with nothing else in the sum | the constant is negative itself: `(FB_CENTER_Y << 4) + -256u`. `- 256u` gives `addiu` |
| `sd` to a u_long128 or to a structure of bit-fields | `*(long *) otp->otP = ...`, `((long *) &sp->gt0)[1] = ...` |
| the address of the second store is loaded before the first is done, both set the same bits | `a.tex01.TFX = b.tex01e1.TFX = 0;` |
| `lw p; lw x; beqz; addiu p,p,640` | `(SPRITEu *) p + (x ? 10 : 0)`, `x ? p + 10 : p` and `&p[x ? 10 : 0]` all give it. Integer arithmetic doesn't |
| `sw zero,r; lbu seOnTbl+N; bnez; ... jal se_on; sw v0,r` | `SE_ON(N);`. Each has an `r` of its own on the stack: only a macro in `({ })` whose value is `r` does that |
| `nop`, then all variables of a `for` set, then the loop | `for (i = 0, p = table; ...)`. `i = 0; for (p = table; ...)` has the `nop` elsewhere or none |
| `slti v0,v0,3` that overwrites the value of a `switch` | the last test for a run of cases: `case 1: case 2:` |
| `if (a) { x = 0; if (b) ...` on one line | two tests, not `a && b`: often `if (a) { SE_ON(n); }` |

### From finishing the functions

| code | source |
|---|---|
| a lone `nop` without a line, no jump goes to the place behind it | a label of the source that isn't used, such as `start:` |
| a lone `nop` before a `for` or `while` | the loop begins on the line of the statement before it: `for (...) for (...) {` |
| all variables of a function match, but the `r` of an `SE_ON` has another place | braces: `if (x) SE_ON(n);` against `if (x) { SE_ON(n); }`, or `} else if` against `} else { if` |
| `b out; nop; b top; nop`, both on the line of the closing brace | `do { ... } while (0)`. `for (;;) { ... break; }` gives the same bytes, `while (1)` doesn't |
| a `switch` on `(char) (x - 4)` | `switch (x)` whose first label is `case 4:` |
| `move` before `sll` | `x * 8`. `x << 3` has no `move` |
| `lw p; addiu` with the offset in the address | `*(x + 1)`; `x[1]` is folded into the load, and `(&bg00[17])[i]` keeps the 17 in the address |
| an operand goes to a saved register or the stack before `?:` | `base + (id ? -x : x)`. gcc moves the operation into both arms, so the product and the base are computed first |
| the constants of `a += b + 5` aren't joined with those of a | the right side has another type: `a += (long) (b + 5)` |
| an offset of a member isn't folded into the address of the variable | the type is aligned to 16, as sceVu0FVECTOR |
| the value is stored from `$v0` without a `move` after a call | the function has no prototype there: its result is an int |
| a word moves through an integer register into a float | `*(unsigned int *) &v[0] = *p++;` |
| `bnez` around a `case` label | the label stands inside an `if` of the switch |

## Found in MTV Music Generator 2

Each was compiled in small tests, and drafts match with it.

**The compiler regroups a constant in a sum, a product or an `|`.** So the source has another grouping than the code:

| code does | source |
|---|---|
| `x - (y + 5)` | `x - 5 - y` |
| `x - (y - 1)` | `x + 1 - y` |
| `(x + 1) - y` | `x - (y - 1)` |
| `(x - 2) + y` | `y - 2 + x`; `a + b + (y - 2)` when x is itself a sum |
| `x + (y - 2)` | `x - 2 + y` |
| `(x * 4) * y` | `y * 4 * x` |
| `x \| (y \| 0x100)` | `x \| 0x100 \| y` |

| code | source |
|---|---|
| `c.lt.s; bc1f +3; b far` | `if (a < b) { return; }` (or break, continue). `if (!(a < b)) { ... }` gives a single `bc1t` |
| `slti v1,v0,0; beqz v1` | `x > -1`; `x >= 0` gives `bgez` |
| a branch to the body, then `b` to the end | the last test of `if ((a && b) \|\| c)` |
| `bltzl v0,+1; subu v0,zero,v0`, or `bgez; move; subu` | `abs(x)`. `x < 0 ? -x : x` gives the same only for a plain x |
| `jal memcpy` for 64 bytes or less | the source calls memcpy. An assignment of a structure up to 64 bytes is done with `ldl`/`ldr`; from 65 on it calls memcpy itself |
| `move v1,v0; sll` | `x * 256`; `x << 8` has no `move` |
| the same, where an int was just worked out and goes to a long, or a short to an int | the `move` widens the value: `(long) (y + 30720) << 16` |
| `lui 0xffff; ori 0xf000` | `& 0xFFFFF000`; `& ~0xFFF` gives `li -4096` |
| `lw` of a long variable | `(int) x`; as an index just `t[x]` |
| `andi v1,v0,0xffff` behind `__divdi3` | only the conversion to a short |

**Control flow in a draft**

| draft | source |
|---|---|
| `} else {` where the original's jump goes further | the arm before ends in `break;`, `continue;` or `return;` |
| a tangle of `goto labelN; // ??` | `while (a && b)`, a `for` with `continue` or `break`, or an `else if` chain |
| a range test and single `b`s behind it | a `switch` whose cases only `break;` |
| `switch ((char) (x - 1))` with cases from 0 | `switch (x)` with cases from 1 |
| a run of empty `if (x) {} else {}` over floats | one float expression |
| `bnez body; b far; b far` | `a ? b & 1 : 0` as a condition |
| a second jump back in a waiting loop | `while (!sceMcSync(...)) { continue; }` |
| both stores in front of a loop on its own line | `for (count = 0, i = 0; ...)` |

**Expressions in a draft**

| draft | source |
|---|---|
| `x = y - 10 + rand() % 20` | `x += rand() % 20 - 10` |
| `b = (a->m = b) + 1` | `a->m = b++` |
| `((x >> n) & 0xFF ^ 1) & 1` | `(x & (1 << n)) == 0` |
| `x + x` of doubles | `2.0 * x` |
| `lui 0xffff; ori 0xffff`, then a compare | `== 0xFFFFFFFF` |
| `& 0xFF` around `/ 16 * 10` and `% 16` | `x / 16 * 10 + x % 16` of an unsigned char: Sony's macro `btoi` |
| `t[i - 1][k + N - 1]` | `t[i][k - 1]` |
| an address in the table before | the next table's element with `- 1`: `&SS_te.bpm_track[i + 998]` is `&SS_te.vol_track[i - 1]` |

- `(table + i)->member` keeps the member's offset in the load; `table[i].member` puts it into the table's address, unless the type is aligned to 8 bytes or more.
- `if (n % 4)` and `if (n & 3)` differ in registers. `MAX(-30720, MIN(30719, x))` and `MAX(MIN(x, 30719), -30720)` differ by one in their constants.
- Locals with the same place on the stack are in nested or neighbouring blocks. A structure passed by value is copied by the callee: write a plain parameter.

## Optimised files, found in Music 3000 (2026-12-24)

Ten files have `-O2`, dj_supermixer.c has `-O1`. The debug info lists most locals, but not one that was merged with another, that only holds a constant, or that comes from a division (`mflo`).

### -O2: values and registers

| code | source |
|---|---|
| a constant stays in a register for `mult`, `div` or `div.s` | a local with that value: `float nr_lines = 256.0f;`. `x / 256.0f` turns into a multiplication |
| `li v1,-1; slt t,v1,x; addiu y,x,15; movn y,x,t; sra 4` | plain `x / 16`, signed |
| `slt; movz` or `movn` | `a < b ? a : b`. `<=` and `>=` come from library.h's MIN and MAX |
| `move v1,T; movz v1,n` | `cond ? T : n`, with n read into a local before. Read in place it gives `movn` |
| `li a,1; slt c,i,n; movn a,zero,c` | `if (i >= n) { a = 1; } else { a = 0; }`. The other order, or `?:`, gives `slt; xori` |
| two of three locals change registers | the two may be initialised in a statement of their own: `maxr = maxi = 0.0f;` |
| the only difference is that two locals have each other's register | their scope: put one into the block where it is used (hum_spawn_finished), or the names are the wrong way round (findNote: the debug info gives the register) |
| `(y + r * t + 2) + t` in this order | `y + r * t + (t - 2) + 4`: write what the numbers mean (offset 4, height t - 2). Every form with a plain `+ 2 + t` failed |
| `a = 0.0f; b = 0.0f;` / `a = b = 0.0f;` | `sw zero` / `mtc1` |
| a chain of constants, or-ed in several steps | some came from locals: literals alone are folded into one |
| a member stays in one register through several comparisons, where yours has copies of it | a local, set just before: `minx = grid->x;`, then `x0 < minx ? minx : ...` (process_grid_selection) |
| the same instructions with other registers, and a loop's counter starts with a `move` from another register that is 0 | the value is set twice: `x = 0;` at the top, and again in front of the loop (snap_grid_to_cell) |
| `p + 4` has a register of its own next to p, and is counted up on the ways back to the heads of both loops | the loops' limits stand in locals, `int mbx = 20; int mby = 15;`, and the call behind the loops is followed by `p += 4;` like the others. It takes both (setLoadImageTagsGeneral) |
| two values that belong together are worked out in turns | a statement for each step: `iU1 = iU + w; iU0 = iU << 4; iU1 <<= 4;` (FX_MoveRG2BA). `iU1 = (iU + w) << 4;` gives the same here; it is SN's compiler, in Funkmaster Flex, that tells them apart |
| the original's debug info doesn't list a local that yours lists, with the same instructions | another type: a `short` that comes from a member leaves no record, an `int` does (envelope_process_track) |
| `lb` for a parameter on the stack that the debug info calls int | it is a `char` (NARROW in `tools/extract.py`) |
| `memcpy` that begins with `or; andi 7` and has two loops | a structure of more than 64 bytes. An assignment gives one loop |

### -O2: jumps and loops

| code | source |
|---|---|
| an early exit goes to the function's last `return`, and the variable is used once less than in your version | `break` in place of `return x`. `if (c != 0) { continue; } break;` and `if (c == 0) { break; }` differ in the jump |
| `return x; ... return y;` with the jump the other way round | `if (!(a < b)) { return y; } return x;`. For floats `a >= b` is another instruction |
| `slt; beqz; slt; xori` / two jumps to `li v0,1` | `return a && b;` / `if (a && b) { return 1; } return 0;` |
| the loop counts down | without calls in it the compiler turns `for (i = 0; i < n; i++)` round itself; with calls the source does it |
| a store never stands in the delay slot of the jump behind it, or a global is loaded twice without a store in between | the global is `volatile` |
| no tail call at the end / tail calls | `if (n <= 0) { return; }` at the top / `if (n > 0) { ... }` around everything |
| the last thing is a `jal`, and the function returns behind it; yours leaves by a `j` | a statement stands behind the call: the last `p += 4;` of a chain, though nothing reads it (setLoadImageTagsGeneral) |
| `*to++` in all arms, one `addiu` behind them | the same: the compiler joins them |
| `$v0` is free right behind a call | the function returns nothing |
| functions in another order | `inline` functions come out at the end of the file |
| 4 `nop` more before a jump back, in a loop that isn't short | not the source: the original's assembler made a listing, `-al` (Load_Video_Library_Riff) |

### -O1

| code | source |
|---|---|
| `move v1,zero; sll v1,v1,2`; addresses worked out again in each block; lines in order | how to tell `-O1` |
| (x_offset + 75) worked out in front of the loop | `x + 75 + x_offset`; `(n - 2) + track` is `n + (track - 2)` |
| `li 2; slt; movz` / `slti; movn` | `x < 3 ? 1 : 2` / `x > 2 ? 2 : 1` |
| which of two loads leaves the loop first | the order of the operands: `info.y + xyz.y` |
| the shift stands in front of the multiplication | `(n - 1) << 1`. `* 2` lets it move |
| the compiler stops with "Internal compiler error in function const_hash" | a structure copied from a constant element of an initialised const table. The original had a local with initial values |

## Optimised files (-O2), from MTV Music Generator 2: render.c, rendfunc.c, file.c

There are no drafts and no recorded places of locals, but the debug info has the register of each local that has one.

| code | source |
|---|---|
| `sltiu` or `sltu` at the end of a loop over a table | the bound is unsigned: `i < sizeof(t) / sizeof(t[0])` |
| `(x + 4) + pos` against `x + (pos + 4)` | the grouping is kept: `(x + 4 + pos)` and `(x + pos + 4)` are different code |
| `c.lt.s` in a minimum or maximum | `a < b ? a : b`, `a > b ? a : b`; the MIN and MAX of library.h give `c.le.s` |
| `mov.s` in the slot of `bc1f`, one result | `if (r < 0.0f) { r = 0.0f; } return r;` |
| two loads of the result | `if (r < 0.0f) { return 0.0f; } return r;` |
| `slt; movz` or `movn` | `MIN(len, x)` of ints; `if (x == n) { w = ...; }` on a local |
| no `j` to the last function called, where another function has it | something stands behind the call, or the function begins with `if (!p) { return; }` |
| `lbu` from the caller's stack when the function starts | the parameter is `unsigned char`, though the debug info says `int` |
| `move` of the first register behind `sra; sll; subu` | `a / 2048` followed by `a % 2048` |
| the body of another function inside, and that function as well | it is `inline`, not `static` |
| a constant that isn't folded, `li v1,128; dsll v0,v1,8` | a variable; it leaves no record |
| two line numbers for one call | the last argument had a statement of its own: `frame = a - o * b; f(x, frame);` |
| an address that starts at `t + 16` and has a line of its own for its step | a second counter, `t[nr]` with `nr++` in the body |
| many lines between a `switch` and its first statement | each case has its own body; the compiler merged the equal ones |
| `mult a,s0,a` against `mult a,a,s0` | the order of the factors: `o * lag` against `lag * o` |
| `if` against `?:` for a limit | `if (x < a) { x = b; }` leaves constants alone that `x = x < a ? b : x` folds |
| `x + 16 > 640` in one branch and `x + 160 > 640` in the other | each branch has its own test; only the end is shared |
| `move s3,a2; move s5,s3` at the start | `local = param`: the compiler turns the two around, so s3 is the local and s5 the parameter |

The register of a recorded local says who is who: in render_save_to_mem the second loop counts in s3, and s3 is `offset`, not `i`.

## GCC 2.9 at -O0, from the earlier projects

Found in the older releases of Hard Hitter and in Japanese Go Go Golf, which have 2.9-991111-01 or a relative. That compiler leaves nothing out, so most questions of the next chapter don't arise.
The function names are of those projects.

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
| eight `ld`/`sd` pairs | one assignment of a MagMtx (in Hard Hitter, of any RwMatrix) |
| `lwl`/`lwr` | an assignment of a structure of 4 bytes |
| `fptodp` before a call; `mtc1` and `cvt.s.w` on its result | a call without a prototype |
| parameters that stay in registers | the function is `inline`. A wrong `inline` shows as another stack |

Found while matching Go Go Golf Japan (2026-12-24), each confirmed by a function that matches with it:

| code | source |
|---|---|
| `lw v0,x; andi v1,v0,1; bnez v1` | `if (x % 2 == 0)`; `x & 1` uses the registers the other way round |
| `slti v1,v0,0; beqz` | `x <= -1`; `x < 0` gives `bgez` |
| `lw v1,p; addiu v0,v1,-16; lw 0(v0)` | `*(T *) (p - 16)` with a byte pointer, or `*((T *) p - 4)`; `((T *) p)[-4]` gives `lui 0xffff; ori` |
| `lui 0xffff; ori 0xffc0` | `& 0xFFFFFFC0`; `& ~0x3F` gives `li -64` |
| one load of a pointer more than needed in front of `p->x += 1` | `p->x++;`, on floats, too |
| `b +2; nop; b back; nop` behind some stores | a macro with `do { } while (0)`: RwIm2DVertexSetIntRGBA, RwMatrixSetIdentity, RwV3dAddMacro, RwV3dSubMacro, RwV3dScaleMacro. RwV3dAdd, Sub, Scale and the RwIm3D macros have none |
| `sll 24; sra 24` or `& 0xFF` on a call's result | the callee's type is narrower than the header's says, or the caller casts |
| `addu v0,v1,v0` where ours has `addu v0,v0,v1` | another spelling of the index: `t[i]` or `*(t + i)`, or the table is declared `t[] = { ... }` and not `t[5]` |
| the operands are loaded in another order | another order in the source: `n - 1 - x` is not `n - (x + 1)`; a plain variable is loaded last |
| the last arm of a switch with a jump to the next instruction | it ends in `break;` |
| a structure copied with `ldl/ldr`, not `ld` | the address goes through a pointer to a type with less alignment: `v = *RwMatrixGetPos(m);` |
| a range test for two values, and a `b` in front of its target that nothing jumps to | two cases, each with only a `break;` (_MCprintSeq) |
| tests for cases that lead to the end, behind an arm that has no jump at its end | labels at the end of the switch without a statement: `case 2: case 3: }` (MemCardSystemSeq) |
| a member of a table entry with its offset in the load, `lw v1,1104(v0)` | the element's type is aligned to more than the member; report such a type |
| the address of a table on the stack is computed once more on the line of its declaration | `T x[] = { ... }`, not `T x[5]`; zeros at the end are written out |
| `addiu v0,x,-16; lw v1,a; addu v0,v1,v0` | `a - 16 + x`; `a + x - 16` and `a + (x - 16)` differ |
| a call of `fptosi` on a zero | `i = x = y = 0.0f` with an int i |
| `while (1)` with labels and gotos in a draft | `while (a && b)` |
| a constant in the middle or at the end of a sum | `a + C + b` compiles as `a + (b + C)`, and `a + (b + C)` as `(a + C) + b`: try both |
| the last case of a big switch without a jump | it falls into `default: break;` |
| a difference with a constant in it | `x - (y + n)` compiles as `(x - n) - y`, and `x - n - y` as `x - (y + n)` |
| a pointer plus a sum | `p += x + 1` and `p = p + x + 1` differ |
| `b +2; nop` on a line of its own, without a test | `if (0) { }`, or an empty `switch` |
| a `structure:` note that a part of an empty loop has a line of its own | the body was `{ ; }`: `while (!f()) { ; }` |
| `*(p + i + 1) = x` or `p[i + 1] = x` | the first loads p first, the second i |
| other stack slots | the scopes of the locals: a slot is used again once its block is closed |

- `& ~7` and `& 0xFFFFFFF8`, `!= -1` and `!= 0xFFFFFFFF`, `x / 2` and `x >> 1` on a `u_char` give different instructions here.
- `& 0xFF` or `& 0xFFFF` around a term of `INT2BCD` or `BCD2INT` in a draft is the narrow member itself. The macro gives the same code without a cast.
- `int t[] = { ... }` and `int t[16] = { ... }` use other registers.
- It rounds decimal constants to the nearest value. An expression of constants has a value of its own often enough: `4.115f + 1.37f` is 5.4849997, `30 / 1.2f` 24.999998,
  `9.8f / 60.0f / 60.0f` 0.0027222224. A number with seven or more digits that isn't in the data of a model or an animation is such an expression.
- The rule for empty tests: `rules` accepts them where the function matches. In Hard Hitter 2, 52 of them were taken out one by one; each time the instructions changed.
- An array of an aligned type isn't rounded up: `MagVec x[9]` takes 108 bytes, and 112 with 2.96.

# From GCC 2.96: [Hard Hitter Tennis](https://github.com/lemiur/hard-hitter-tennis-decomp)

The line and scope records are the same here. The idioms mostly hold, but 2.96 removes empty tests and jumps that 2.9 keeps. The counts and the function names are that project's.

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
| a lone nop in front of a place that is jumped back to | a label in the source, and a `goto`. No loop has it: `do while`, `while (1)` and `for (;;)` were compiled for opgDataScreen (Go Go Golf) |
| a table entry that leads past the statements behind the switch, to the step of the loop | `case 0: continue;` (PlayerMoneyAdd, Go Go Golf) |
| a step that falls into the place where a goto comes back to, with a nop between | `case 7: skip7:`: the label stands at a case that only the switch's table shows (opgGameMode) |
| the last statement of an `if` is on the line of the next jump, and there is no line for an else-if's braces | the `if` ends in its own `break;` (the menus of opening/) |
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

**Many of these are debug prints that were compiled out.** docs/older-releases.md shows them with their texts, from releases whose compiler
kept them. 25 calls whose result nobody uses were left behind (`PANM_GetAnimName(index)`, `RwTextureGetName(utl_tex[i])`), often on the line of
the statement before: they are the arguments of a print whose name was defined as nothing. Others were empty in 2001 already. Write the
empty `if` as AGENTS.md says (R17); add no macro and no text.

The kind that leaves only stack can't be seen in the code. After a compile the generator compares stack slots and says between which lines
the missing test was. Then look at docs/older-releases.md.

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
| `if (++p->x > n)`: the same inside a condition (11 functions of opening/, Go Go Golf) | 4; `(p->x += 1.0f) > n` takes none |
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
- **Swapped stack slots of two switches** mean that the switches stand one behind the other, not one in the other: the first one ends first and keeps the first slot (game_PlayBound).
- **`case N: break;`** can leave nothing but a wider range test, because the compiler merges it with its neighbours (GSND_PlayHolePre). The Japanese release still has the jumps,
  and its jump tables show such cases, too (GSND_JikkyoBound).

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
