# cc.sh -- compile one source file the way the game was compiled. Runs on the Linux side; used by build.py and match.
#
# hh_setup FOLDER checks the tools; the folder is the build's own temporary one. It reads these variables, which come
#   from config/toolchain.json: compilers cc as cflags asflags, optimised, optflags, ownflags, optcc and nosmall for the files
#   with flags of their own, for SN's compiler also cpp, and for the games that need them
#   (the self-tests use one) the workarounds floats loops ints varargs
# hh_compile UNIT.c, called in the source folder, leaves
#   UNIT.o      the object
#   UNIT.sym.o  the same code with every constant and static made a weak symbol, so that relocations name it instead
#               of saying "section + offset". The comparison uses it to know what the source refers to
#   UNIT.s      the compiler's output without its debug records
#   UNIT.log    messages from the compiler and assembler
#   UNIT.ok     only when everything worked

# WORKAROUND, "floats": "nearest". This stands in for a compiler release that we don't have; it says nothing about how
# the game was built. Our 2.96 cuts decimal constants off (0.1f becomes 0x3DCCCCCC), and the original's are rounded to
# nearest (0x3DCCCCCD). The other known difference is "loops", below. So a private copy of cc1 is used in which the
# ten places that choose between the two, all in GCC's real.c and all under "if (TARGET_MIPS5900)", round. The compiler
# folder is not touched. No other 2.96 release is available, so the workaround stays (AGENTS.md); README.md, "Compiler",
# has the evidence.
#
# Each build makes its own copy in its own folder. A shared one could disappear during a build, and the compiler driver
# would then quietly use the unchanged cc1: wrong floats, and a wrong verdict.
hh_own_cc1() {
  cc1dir=$1/cc1dir
  mkdir "$cc1dir" && cp -L "$("$cc" -print-prog-name=cc1)" "$cc1dir/cc1" && chmod 755 "$cc1dir/cc1" || return 1
  cc1sum=$(cksum < "$cc1dir/cc1")                              # which release it is, before anything is changed
  cflags="-B$cc1dir/ $cflags"
}

hh_nearest() {
  # each place is "testb $2,target_flags+3; je": make the je a jmp, and stop if anything else is there
  perl -e 'open(F, "+<:raw", $ARGV[0]) or die "$!\n";
    for (qw(843db 844f3 84607 849b8 84adc 84c15 84d7d 86087 861d4 86371)) {
      seek(F, hex, 0); read(F, $b, 8);
      die "this is not the compiler that the setting is for\n" if unpack("H*", $b) ne "f605d39926080274";
      seek(F, 7 + hex, 0); print F "\xeb";
    }
    close(F) or die "$!\n"' "$cc1dir/cc1" 2>&1 | sed 's/^/floats: nearest: /' >&2
  [ "${PIPESTATUS[0]}" = 0 ] || return 1
  echo 'float check = 0.1f;' > "$cc1dir/check.c"
  "$cc" $cflags -S -o - "$cc1dir/check.c" | grep -q 0x3dcccccd || { echo "floats: nearest: the changed compiler does not round" >&2; return 1; }
}

# WORKAROUND, "loops": "9", for the same missing release. R5900 processors go wrong in very short loops, so GCC's
# mips_r5900_lengthen_loops fills one up with nops. It counts its own operations (not machine instructions) from the
# loop's label to the branch and adds nops until there are 5, which makes 7 with the branch and the instruction after
# it. The original has 9. It only looks at loops without a call or another jump inside. The constant is in four places.
#
# The Japanese release has the same setting with 7, for its own missing release (see below): 2.9-991111-01 makes 9. There the
# constant is in two places, and a loop is only filled up if it has no test: for (;;) { }.
hh_loops() {
  perl -e 'open(F, "+<:raw", $ARGV[0]) or die "$!\n";
    $ARGV[1] =~ /^\d+$/ && $ARGV[1] >= 7 && $ARGV[1] <= 20 or die "not a length: $ARGV[1]\n";
    my @places = (
      [["184f02", "8b75fc29c683fe040f8f", 7], ["184f1f", "ff83c4084383fb047eeb", 7], ["184f97", "8b75fc29c683fe047f1b", 7], ["184fb0", "ff83c4084383fb047eeb", 7]],    # 2.96
      [["1657ef", "8b5dfc29c383fb067f18", 7], ["165808", "83c4084383fb067eeb8b", 6]]);                                                                                   # 2.9-991111-01
    PLACES: for (@places) {
      for (@$_) {
        ($at, $want) = @$_;
        seek(F, hex $at, 0); read(F, $b, 10);
        next PLACES if unpack("H*", $b) ne $want;
      }
      for (@$_) {
        ($at, $want, $byte) = @$_;
        seek(F, $byte + hex $at, 0); print F chr($ARGV[1] - 3);
      }
      close(F) or die "$!\n";
      exit 0;
    }
    die "this is not the compiler that the setting is for\n"' "$cc1dir/cc1" "$loops" 2>&1 | sed 's/^/loops: /' >&2
  [ "${PIPESTATUS[0]}" = 0 ] || return 1
  echo 'void check(void) { for (;;) { } }' > "$cc1dir/check.c"
  [ "$("$cc" $cflags -S -o - "$cc1dir/check.c" | awk '/^\$L[0-9]+:/ { n = 0 } $1 == "nop" { n++ } $1 == "b" { print n }')" = $((loops - 2)) ] || { echo "loops: the changed compiler does not make a loop of $loops instructions" >&2; return 1; }
}

# WORKAROUNDS of the Japanese release, "ints": "call" and "varargs": "floats" (2026-12-24). They stand in for a 2.9 release
# from between July and November 1999 that we don't have. The one of July (2.9-990721) and those of November have a flag test
# each that differs, "is this an R5900?":
#   - ints: July has no instruction pattern for float to int on an R5900 and calls fptosi, as the original does; November
#     writes cvt.w.s. The pattern is left out here: the jump around it in init_all_optabs is always taken.
#   - varargs: in July a function with "..." stores $f12, $f14, $f16 and $f18 at its start, as in the original; in November
#     not on an R5900. That bit is taken out of the test in assign_parms, which makes it the one of July.
# 2.9-990721 itself matches far less than 2.9-991111-01 does, and it adds no nops to a short loop at all.
hh_patch() {                                                   # NAME OFFSET EXPECTED-BYTES INDEX NEW-BYTE
  perl -e 'open(F, "+<:raw", $ARGV[0]) or die "$!\n";
    my ($at, $want, $byte, $new) = @ARGV[1 .. 4];
    seek(F, hex $at, 0); read(F, $b, length($want) / 2);
    die "this is not the compiler that the setting is for\n" if unpack("H*", $b) ne $want;
    seek(F, $byte + hex $at, 0); print F chr(hex $new);
    close(F) or die "$!\n"' "$cc1dir/cc1" "$2" "$3" "$4" "$5" 2>&1 | sed "s/^/$1: /" >&2
  [ "${PIPESTATUS[0]}" = 0 ]
}

hh_ints() {
  case $cc1sum in
    "663287963 4793773") hh_patch ints 11afa4 89d381e300010000750ac70568152308d9000000 8 eb || return 1;;            # 2.9-991111
    *) hh_patch ints 11afcc 89d381e300010000750ac705e8162308d9000000 8 eb || return 1;;                  # 2.9-991111-01
  esac
  echo 'int check(float f) { return (int) f; }' > "$cc1dir/check.c"
  "$cc" $cflags -S -o - "$cc1dir/check.c" | grep -q 'jal[[:space:]]*fptosi' || { echo "ints: the changed compiler does not call fptosi" >&2; return 1; }
}

hh_varargs() {
  hh_patch varargs 20e66 f7c1000120000f8548010000 4 00 || return 1
  echo 'void check(char *format, ...) { }' > "$cc1dir/check.c"
  [ "$("$cc" $cflags -S -o - "$cc1dir/check.c" | grep -c 's\.s[[:space:]]*\$f1[2468],\|swc1[[:space:]]*\$f1[2468],')" = 4 ] || { echo "varargs: the changed compiler does not store four float registers" >&2; return 1; }
}

# "optimised" lists the files that were compiled with other flags than the rest, and "optflags" has the flags they get in place of -O0.
# "ownflags" is for those of them that had other flags again: FILE.c=FLAG, with a space between two files.
# "nosmall" lists the files that were compiled and assembled without small data: -G0 in place of -G8.
# "optcc" is the compiler for the files of "optimised", when it is another one than "cc": a path from the home folder (~/), from / or from
# "compilers". It is used as it is. The workarounds above are for "cc" only, so the folder with the changed copy (-B) is taken out of the flags.
hh_flags() {                                                   # UNIT.c
  local f=$cflags o=" $ownflags "
  case $o in *" $1="*) o=${o#*" $1="}; o=${o%% *};; *) o=$optflags;; esac
  case " $optimised " in *" $1 "*) f=${f/-O0/$o}; [ -z "$optcc" ] || f=${f#"-B$cc1dir/ "};; esac
  case " $nosmall " in *" $1 "*) f=${f/-G8/-G0};; esac
  echo "$f"
}
hh_cc() {                                                      # UNIT.c
  case "${optcc:+ $optimised }" in *" $1 "*) echo "$optcc";; *) echo "$cc";; esac
}
# "asflags" may have -al=/dev/null: the assembler makes a listing, and nobody keeps it. That isn't without effect. The assembler fills up the
# R5900's short loops with nops, and without a listing it did so in one loop that isn't short (NOTES.md, "The listing").
# SN's assembler is a Windows program. It finds /dev/null because the build's folder is on the Linux side; from a Windows drive it doesn't,
# and prints the listing, but makes the same object.
hh_asflags() {                                                 # UNIT.c
  case " $nosmall " in *" $1 "*) echo "${asflags/-G8/-G0}";; *) echo "$asflags";; esac
}

# SN'S COMPILER. "cc" is a folder with its cc1.exe, a Windows program that WSL runs as it is, and "cpp" the driver of another
# release of GCC, whose preprocessor does the same work faster.
hh_cc1() {                                                     # IN.i OUT.s
  "$cc1" "$1" -quiet $cflags -o "$2" < /dev/null && sed -i 's/\r$//' "$2"
}

hh_assembly() {                                                # UNIT.c OUT.s
  if [ -z "$cpp" ]; then "$(hh_cc "$1")" $(hh_flags "$1") -I ../include -S -o "$2" "$1"; return; fi
  "$cpp" -E -x c -I ../include -o "$2.i" "$1" && cflags="$(hh_flags "$1")" hh_cc1 "$2.i" "$2"
  local code=$?
  rm -f "$2.i"
  return $code
}

hh_setup() {
  [ -d "$1" ] || { echo "hh_setup needs the build's own folder" >&2; return 1; }
  case "$nosmall/ $cflags / $asflags " in /*|*/*" -G8 "*/*" -G8 "*) ;; *) echo "nosmall: there is no -G8 in both cflags and asflags to replace" >&2; return 1;; esac
  cc1dir=
  if [ -n "$cpp" ]; then
    [ -z "$optcc" ] || { echo "optcc: not made for SN's compiler" >&2; return 1; }
    cc1=$(ls "$compilers/$cc"/lib/gcc-lib/ee/*/cc1.exe 2>/dev/null); cpp=$compilers/$cpp; as=$compilers/$as
    for f in "${cc1:-$compilers/$cc}" "$as" "$cpp"; do [ -x "$f" ] && [ ! -d "$f" ] || { echo "compiler not found: $f (set it in config/toolchain.json)" >&2; return 1; }; done
    export cc1 cpp as cflags asflags cc1dir optimised optflags ownflags nosmall
    return
  fi
  cc=$compilers/$cc; as=$compilers/$as
  case $optcc in ""|/*) ;; "~/"*) optcc=$HOME/${optcc#"~/"};; *) optcc=$compilers/$optcc;; esac
  # without its own cc1 the driver would quietly look for another one
  [ -z "$optcc" ] || { f=$("$optcc" -print-prog-name=cc1 2>/dev/null) && [ -x "$f" ]; } || { echo "optcc: compiler not found: $optcc (set it in config/toolchain.json)" >&2; return 1; }
  for f in "$cc" "$as"; do [ -x "$f" ] || { echo "compiler not found: $f (set it in config/toolchain.json)" >&2; return 1; }; done
  [ "$floats" != nearest ] && [ -z "$loops$ints$varargs" ] || hh_own_cc1 "$1" || return 1
  [ "$floats" != nearest ] || hh_nearest || return 1
  [ -z "$loops" ] || hh_loops || return 1
  [ "$ints" != call ] || hh_ints || return 1
  [ "$varargs" != floats ] || hh_varargs || return 1
  export cc as cflags asflags cc1dir optimised optflags ownflags optcc nosmall
}

hh_compile() {
  local u=${1%.c} s g; s="$u.full.s"; g=$(hh_asflags "$1")
  { hh_assembly "$1" "$s" &&
    grep -v '^[[:space:]]*\.stab\|^\$L\(M\|BB\|BE\|scope\|text\)' "$s" > "$u.s" &&
    awk '
      /^\t\.previous/ { data = before }
      /^\t\.section/ { before = data }
      /^\t\.(text|section)/ { data = 0 }
      /^\t\.(data|rdata|sdata)/ || /^\t\.section[ \t]+\.s?(data|rdata|rodata|bss)/ { data = 1 }
      data && /^[$A-Za-z_][^ \t]*:/ { n = $1; sub(/:$/, "", n); print "\t.weak\t" n }
      /^\t\.ent/ { print "\t.weak\t" $2 }
      { print }' "$([ -z "$cpp" ] && echo "$u.s" || echo "$s")" > "$u.sym.s" &&
    "$as" $g -o "$u.o" "$s" && "$as" $g -L -o "$u.sym.o" "$u.sym.s" &&
    { [ -z "$cc1dir" ] || [ -x "$cc1dir/cc1" ] || { echo "$1: this build's compiler disappeared while it was in use" >&2; false; }; } && : > "$u.ok"; } > "$u.log" 2>&1
  [ -e "$u.ok" ] || rm -f "$u.o" "$u.sym.o"
  rm -f "$s" "$u.sym.s"
}
export -f hh_compile hh_cc hh_flags hh_asflags hh_assembly hh_cc1
