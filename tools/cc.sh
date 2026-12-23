# cc.sh -- compile one source file the way the game was compiled. Runs on the Linux side; used by build.py and match.
#
# hh_setup FOLDER checks the tools; the folder is the build's own temporary one. It reads these variables, which come
#   from config/toolchain.json: compilers cc as cflags asflags floats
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
hh_loops() {
  perl -e 'open(F, "+<:raw", $ARGV[0]) or die "$!\n";
    $ARGV[1] =~ /^\d+$/ && $ARGV[1] >= 7 && $ARGV[1] <= 20 or die "not a length: $ARGV[1]\n";
    for (["184f02", "8b75fc29c683fe040f8f", 7], ["184f1f", "ff83c4084383fb047eeb", 7], ["184f97", "8b75fc29c683fe047f1b", 7], ["184fb0", "ff83c4084383fb047eeb", 7]) {
      ($at, $want, $byte) = @$_;
      seek(F, hex $at, 0); read(F, $b, 10);
      die "this is not the compiler that the setting is for\n" if unpack("H*", $b) ne $want;
      seek(F, $byte + hex $at, 0); print F chr($ARGV[1] - 3);
    }
    close(F) or die "$!\n"' "$cc1dir/cc1" "$loops" 2>&1 | sed 's/^/loops: /' >&2
  [ "${PIPESTATUS[0]}" = 0 ] || return 1
  echo 'void check(void) { while (1) { } }' > "$cc1dir/check.c"
  [ "$("$cc" $cflags -S -o - "$cc1dir/check.c" | awk '/^\$L[0-9]+:/ { n = 0 } $1 == "nop" { n++ } $1 == "b" { print n }')" = $((loops - 2)) ] || { echo "loops: the changed compiler does not make a loop of $loops instructions" >&2; return 1; }
}

hh_setup() {
  [ -d "$1" ] || { echo "hh_setup needs the build's own folder" >&2; return 1; }
  cc=$compilers/$cc; as=$compilers/$as; cc1dir=
  for f in "$cc" "$as"; do [ -x "$f" ] || { echo "compiler not found: $f (set it in config/toolchain.json)" >&2; return 1; }; done
  [ "$floats" != nearest ] && [ -z "$loops" ] || hh_own_cc1 "$1" || return 1
  [ "$floats" != nearest ] || hh_nearest || return 1
  [ -z "$loops" ] || hh_loops || return 1
  export cc as cflags asflags cc1dir
}

hh_compile() {
  local u=${1%.c} s; s="$u.full.s"
  { "$cc" $cflags -I ../include -S -o "$s" "$1" &&
    grep -v '^[[:space:]]*\.stab\|^\$L\(M\|BB\|BE\|scope\|text\)' "$s" > "$u.s" &&
    awk '
      /^\t\.previous/ { data = before }
      /^\t\.section/ { before = data }
      /^\t\.(text|section)/ { data = 0 }
      /^\t\.(data|rdata|sdata)/ || /^\t\.section[ \t]+\.s?(data|rdata|rodata|bss)/ { data = 1 }
      data && /^[$A-Za-z_][^ \t]*:/ { n = $1; sub(/:$/, "", n); print "\t.weak\t" n }
      /^\t\.ent/ { print "\t.weak\t" $2 }
      { print }' "$u.s" > "$u.sym.s" &&
    "$as" $asflags -o "$u.o" "$s" && "$as" $asflags -L -o "$u.sym.o" "$u.sym.s" &&
    { [ -z "$cc1dir" ] || [ -x "$cc1dir/cc1" ] || { echo "$1: this build's compiler disappeared while it was in use" >&2; false; }; } && : > "$u.ok"; } > "$u.log" 2>&1
  [ -e "$u.ok" ] || rm -f "$u.o" "$u.sym.o"
  rm -f "$s" "$u.sym.s"
}
export -f hh_compile
