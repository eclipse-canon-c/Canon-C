#!/usr/bin/env bash
# VERIFY-283: what NXP's GCC for the e200, as tools/e200/build.sh builds
# it, is: GCC's version and target, binutils' and newlib's, the options
# GCC was configured with and its multilibs; and at each target the
# `e200` job compiles for, CANON_COMPILE_TARGETS (a compiler and its
# flags, one a line, as tools/embedded_compile_check.sh takes them): the
# type sizes and types, the byte order, the macros that name the core,
# VLE and the floating point, whether an empty unit compiles at -O0, -Os
# and -O2 and under the project's warning flags, and the instructions GCC
# gives `x + 1` at -O2, VLE's (se_addi, se_blr) or Book E's (addi, blr).
# Compile only: nothing is linked or run, since no emulator runs VLE
# code. VERIFY-283's run 1 printed it; with PINS, its output must be that
# file's, line for line (tools/e200/probe.pinned, the runs' own, since
# VERIFY-287). The paths of the build are written <src> and <prefix>.
#
#   CANON_COMPILE_TARGETS  the targets, the first word of each the compiler
#   PINS                   the file the output must match (none: printed only)
set -u
WARN="-std=c99 -Wall -Wextra -Wpedantic -Werror"
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT

TARGETS=()
while IFS= read -r line; do TARGETS+=("$line"); done \
  < <(printf '%s\n' "${CANON_COMPILE_TARGETS:-}" | grep -v '^[[:space:]]*$')
[ "${#TARGETS[@]}" -gt 0 ] || { echo "FAIL: no targets (CANON_COMPILE_TARGETS)"; exit 1; }
CC=${TARGETS[0]%% *}
command -v "$CC" > /dev/null || { echo "FAIL: no $CC"; exit 1; }
PREFIX=$(cd "$(dirname "$(command -v "$CC")")/.." && pwd)
TRIPLE=$("$CC" -dumpmachine)

first() {  # file -> its first line, cut, or "no message"
  if [ -s "$1" ]; then head -1 "$1" | cut -c1-160; else echo "no message"; fi
}

macro() {  # file name -> its value, or undefined
  local v
  v=$(sed -n "s/^#define $2 //p" "$1" | head -1)
  echo "${v:-undefined}"
}

probe() {  # -> the report; sets VERSION, TYPES and CODE for the notice
  local t flags o st ch end types names code
  VERSION=$("$CC" --version | head -1)
  echo "gcc: $VERSION"
  echo "target: $TRIPLE"
  echo "as: $("$TRIPLE-as" --version 2>&1 | head -1)"
  NEWLIB=$(printf '#include <newlib.h>\n' | "$CC" -dM -E -x c - 2> /dev/null | sed -n 's/^#define _NEWLIB_VERSION "\(.*\)"$/\1/p')
  echo "newlib: ${NEWLIB:-?}"
  "$CC" -v 2>&1 | sed -n 's/^Configured with: //p' \
    | sed -e 's#[^ ]*/gcc-4\.9\.4/configure#<src>/gcc-4.9.4/configure#' -e "s#$PREFIX#<prefix>#g" \
    | sed 's/^/configured with: /'
  echo "multilibs: $("$CC" -print-multi-lib | tr '\n' ' ' | sed 's/ *$//')"

  printf 'int canon_probe_(int x) { return x + 1; }\n' > "$OUT/p.c"
  TYPES=""
  CODE=""
  for t in "${TARGETS[@]}"; do
    flags=${t#"$CC"}
    flags=${flags# }
    echo "=== $t ==="
    # shellcheck disable=SC2086
    if ! "$CC" $flags -dM -E -x c /dev/null > "$OUT/m" 2> "$OUT/err"; then
      echo "  the preprocessor failed: $(first "$OUT/err")"
      types="no types"
    else
      if grep -q '^#define __CHAR_UNSIGNED__ ' "$OUT/m"; then ch=unsigned; else ch=signed; fi
      case "$(macro "$OUT/m" __BYTE_ORDER__)" in
        __ORDER_LITTLE_ENDIAN__) end=little-endian ;;
        __ORDER_BIG_ENDIAN__) end=big-endian ;;
        *) end="byte order ?" ;;
      esac
      types="char $ch, short $(macro "$OUT/m" __SIZEOF_SHORT__), int $(macro "$OUT/m" __SIZEOF_INT__)"
      types="$types, long $(macro "$OUT/m" __SIZEOF_LONG__), long long $(macro "$OUT/m" __SIZEOF_LONG_LONG__)"
      types="$types, pointer $(macro "$OUT/m" __SIZEOF_POINTER__), size_t $(macro "$OUT/m" __SIZEOF_SIZE_T__)"
      types="$types, ptrdiff_t $(macro "$OUT/m" __SIZEOF_PTRDIFF_T__), wchar_t $(macro "$OUT/m" __SIZEOF_WCHAR_T__)"
      types="$types, float $(macro "$OUT/m" __SIZEOF_FLOAT__), double $(macro "$OUT/m" __SIZEOF_DOUBLE__)"
      types="$types, long double $(macro "$OUT/m" __SIZEOF_LONG_DOUBLE__), $end"
      echo "  $types"
      echo "  size_t $(macro "$OUT/m" __SIZE_TYPE__); ptrdiff_t $(macro "$OUT/m" __PTRDIFF_TYPE__); intptr_t $(macro "$OUT/m" __INTPTR_TYPE__); int32_t $(macro "$OUT/m" __INT32_TYPE__); int64_t $(macro "$OUT/m" __INT64_TYPE__); intmax_t $(macro "$OUT/m" __INTMAX_TYPE__); wchar_t $(macro "$OUT/m" __WCHAR_TYPE__)"
      echo "  long double's mantissa $(macro "$OUT/m" __LDBL_MANT_DIG__) bits, double's $(macro "$OUT/m" __DBL_MANT_DIG__); FLT_EVAL_METHOD $(macro "$OUT/m" __FLT_EVAL_METHOD__)"
      names=$(grep -oE '^#define (_ARCH_[A-Z0-9_]+|_CALL_[A-Z0-9_]+|_SOFT_[A-Z]+|__NO_FPRS__|__SPE2?__|__PPC[A-Z0-9_]*__|__VLE__|__LSP__)( |$)' "$OUT/m" | sed -e 's/^#define //' -e 's/ $//' | sort -u | tr '\n' ' ' | sed 's/ *$//')
      echo "  PowerPC's macros: ${names:-none}"
    fi
    for o in -O0 -Os -O2; do
      # shellcheck disable=SC2086
      "$CC" $flags "$o" -c "$OUT/p.c" -o "$OUT/p.o" 2> "$OUT/err"
      st=$?
      echo "  $o: status $st, $(first "$OUT/err")"
    done
    # shellcheck disable=SC2086
    "$CC" $flags $WARN -c "$OUT/p.c" -o "$OUT/p.o" 2> "$OUT/err"
    st=$?
    echo "  $WARN: status $st, $(first "$OUT/err")"
    # shellcheck disable=SC2086
    if "$CC" $flags -O2 -c "$OUT/p.c" -o "$OUT/p.o" 2> /dev/null; then
      code=$("$TRIPLE-objdump" -d "$OUT/p.o" | awk -F'\t' '/^ *[0-9a-f]+:\t/ { split($3, w, " "); printf "%s%s", s, w[1]; s = " " }')
    else
      code="no object"
    fi
    echo "  x + 1 at -O2: ${code:-none}"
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
[ -n "${GITHUB_ACTIONS:-}" ] && echo "::notice title=e200 probe::${VERSION}, $(sed -n 's/^as: //p' "$OUT/probe"), newlib $(sed -n 's/^newlib: //p' "$OUT/probe"); ${TYPES}; x + 1 at -O2, ${CODE#; }; ${RESULT}"   # VERIFY-050
case "$RESULT" in FAIL*) exit 1 ;; esac
exit 0
