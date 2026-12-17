#!/usr/bin/env bash
# VERIFY-288: what TI's C6000 compiler, cl6x, is, where the `c6000` job
# runs it: its version, as -version prints it; and at each target the job
# compiles for, CANON_COMPILE_TARGETS (tools/c6000/cl6x-gcc and cl6x's
# flags, one a line, as tools/embedded_compile_check.sh takes them): the
# macros cl6x predefines that name the core, the byte order, the ABI, the
# C standard and the GNU extensions (--preproc_macros, at --c99); the type
# sizes, found by compiling `sizeof (T) == n` at n = 1, 2, 4, 8, 5 and 16,
# since cl6x predefines no __SIZEOF_*; whether plain char is signed;
# whether an empty unit compiles at the check's three levels and under the
# project's warning flags, through cl6x-gcc; and the instructions cl6x gives
# `x + 1` at --opt_level=2. Compile only: nothing is linked or run, since
# no emulator runs C6000 code. VERIFY-288's and VERIFY-289's runs printed
# it; with PINS, since VERIFY-290 tools/c6000/probe.pinned, its output must
# be that file's, line for line.
#
#   CANON_COMPILE_TARGETS  the targets: tools/c6000/cl6x-gcc and cl6x's flags
#   CL6X                   the compiler (default: cl6x on the PATH)
#   PINS                   the file the output must match (none: printed only)
set -u
WARN="-std=c99 -Wall -Wextra -Wpedantic -Werror"
CL6X=${CL6X:-cl6x}
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT

TARGETS=()
while IFS= read -r line; do TARGETS+=("$line"); done \
  < <(printf '%s\n' "${CANON_COMPILE_TARGETS:-}" | grep -v '^[[:space:]]*$')
[ "${#TARGETS[@]}" -gt 0 ] || { echo "FAIL: no targets (CANON_COMPILE_TARGETS)"; exit 1; }
CC=${TARGETS[0]%% *}
command -v "$CL6X" > /dev/null || { echo "FAIL: no $CL6X"; exit 1; }
ROOT=$(cd "$(dirname "$(command -v "$CL6X")")/.." && pwd)
INC="--include_path=$ROOT/include"

first() {  # file -> its first line, the compiler's place as <cgt>, cut, or "no message"
  if [ -s "$1" ]; then head -1 "$1" | sed "s#$ROOT#<cgt>#g" | cut -c1-160; else echo "no message"; fi
}

macro() {  # file name -> its value, "(empty)" if it has none, or undefined; cl6x's
           # comment after each, "/* Predefined */", left out
  awk -v n="$2" '$1 == "#define" && $2 == n { f = 1; sub(/^#define[ \t]+[^ \t]+[ \t]*/, "")
                                               sub(/[ \t]*\/\*.*\*\/[ \t]*$/, "")
                                               print ($0 == "" ? "(empty)" : $0); exit }
                 END { if (!f) print "undefined" }' "$1"
}

size() {  # flags type -> its size in bytes, as compiling finds it, or ?
  local n
  for n in 1 2 4 8 5 16; do
    printf '#include <stddef.h>\n#include <stdint.h>\ntypedef char canon_probe_[(sizeof (%s) == %s) ? 1 : -1];\n' "$2" "$n" > "$OUT/s.c"
    # shellcheck disable=SC2086
    if "$CL6X" $1 --c99 "$INC" --compile_only --output_file="$OUT/s.obj" "$OUT/s.c" > /dev/null 2>&1; then
      echo "$n"; return
    fi
  done
  echo "?"
}

probe() {  # -> the report; sets VERSION, TYPES and CODE for the notice
  local t flags o st ch types names code
  VERSION=$("$CL6X" -version 2>&1 | head -1 | tr -s ' ')
  "$CL6X" -version 2>&1 | tr -s ' ' | sed '/^ *$/d; s/^/version: /'
  : > "$OUT/empty.c"
  printf 'int canon_probe_(int x) { return x + 1; }\n' > "$OUT/p.c"
  TYPES=""
  CODE=""
  for t in "${TARGETS[@]}"; do
    flags=${t#"$CC"}
    flags=${flags# }
    echo "=== $t ==="
    # shellcheck disable=SC2086
    if ! "$CL6X" $flags --c99 "$INC" --preproc_macros="$OUT/m" "$OUT/empty.c" > "$OUT/err" 2>&1; then
      echo "  the macros: status $?, $(first "$OUT/err")"
    fi
    if [ -s "$OUT/m" ]; then
      names=""
      for o in _TMS320C6X _TMS320C6400_PLUS _TMS320C6740 _TMS320C6600 _LITTLE_ENDIAN _BIG_ENDIAN \
               __TI_EABI__ __TI_32BIT_LONG__ __TI_40BIT_LONG__ __TI_WCHAR_T_BITS__ \
               __TI_GNU_ATTRIBUTE_SUPPORT__ __TI_STRICT_ANSI_MODE__ __TI_STRICT_FP_MODE__ \
               __STDC_VERSION__ __STDC_HOSTED__ __GNUC__ __clang__ __TI_COMPILER_VERSION__; do
        names="$names $o=$(macro "$OUT/m" "$o")"
      done
      echo "  macros:$names"
      echo "  size_t $(macro "$OUT/m" __SIZE_T_TYPE__); ptrdiff_t $(macro "$OUT/m" __PTRDIFF_T_TYPE__); wchar_t $(macro "$OUT/m" __WCHAR_T_TYPE__)"
    else
      echo "  macros: none written"
    fi
    rm -f "$OUT/m"
    printf 'typedef char canon_probe_[((char) -1 < 0) ? 1 : -1];\n' > "$OUT/c.c"
    # shellcheck disable=SC2086
    if "$CL6X" $flags --c99 "$INC" --compile_only --output_file="$OUT/c.obj" "$OUT/c.c" > /dev/null 2>&1; then
      ch=signed
    else
      ch=unsigned
    fi
    types="char $ch, short $(size "$flags" short), int $(size "$flags" int), long $(size "$flags" long)"
    types="$types, long long $(size "$flags" 'long long'), pointer $(size "$flags" 'void *')"
    types="$types, size_t $(size "$flags" size_t), ptrdiff_t $(size "$flags" ptrdiff_t), wchar_t $(size "$flags" wchar_t)"
    types="$types, intmax_t $(size "$flags" intmax_t), float $(size "$flags" float), double $(size "$flags" double)"
    types="$types, long double $(size "$flags" 'long double')"
    echo "  $types"
    for o in -O0 -Os -O2; do
      # shellcheck disable=SC2086
      "$CC" $flags "$o" -c "$OUT/p.c" -o "$OUT/p.obj" 2> "$OUT/err"
      st=$?
      echo "  $o: status $st, $(first "$OUT/err")"
    done
    # shellcheck disable=SC2086
    "$CC" $flags $WARN -c "$OUT/p.c" -o "$OUT/p.obj" 2> "$OUT/err"
    st=$?
    echo "  $WARN: status $st, $(first "$OUT/err")"
    rm -f "$OUT/p.asm"
    # shellcheck disable=SC2086
    if "$CL6X" $flags --c99 "$INC" --opt_level=2 --symdebug:none --skip_assembler --asm_directory="$OUT" "$OUT/p.c" > /dev/null 2>&1 && [ -s "$OUT/p.asm" ]; then
      # The function's instructions: from its label to the next symbol's,
      # past local labels ($...), comments and directives.
      code=$(awk '/^canon_probe_:/ { f = 1; next }
                  f && /^[A-Za-z_]/ { exit }
                  f && /^[ \t|]/ {
                    sub(/;.*/, ""); sub(/^[ \t|]+/, ""); sub(/^\[[^]]*\][ \t]*/, "")
                    if ($1 ~ /^[A-Z][A-Z0-9]*$/) { printf "%s%s", s, $1; s = " " }
                  }
                  END { if (!f) printf "no label" }' "$OUT/p.asm")
    else
      code="no assembly"
    fi
    echo "  x + 1 at --opt_level=2: ${code:-none}"
    if [ -z "$TYPES" ]; then TYPES=$types; elif [ "$TYPES" != "$types" ]; then TYPES="types not the same at each target"; fi
    CODE="$CODE; ${flags:-(no flags)}: ${code:-none}"
  done
}

probe > "$OUT/probe"
cat "$OUT/probe"
if [ -z "${PINS:-}" ]; then
  RESULT="not pinned"
elif diff -u "$PINS" "$OUT/probe"; then
  RESULT="as pinned ($PINS, $(wc -l < "$PINS" | tr -d ' ') lines)"
else
  RESULT="FAIL: not as pinned ($PINS)"
fi
echo "$RESULT"
[ -n "${GITHUB_ACTIONS:-}" ] && echo "::notice title=c6000 probe::${VERSION}; ${TYPES}; x + 1 at --opt_level=2, ${CODE#; }; ${RESULT}"   # VERIFY-050
case "$RESULT" in FAIL*) exit 1 ;; esac
exit 0
