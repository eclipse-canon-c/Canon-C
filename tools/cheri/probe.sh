#!/usr/bin/env bash
# VERIFY-297: what CHERI Clang is, where the `cheri` job runs it, in
# Cambridge's CHERI SDK image: its version, as --version prints it, the
# SDK's directory written <sdk>; and at each target the job compiles for,
# CANON_COMPILE_TARGETS (tools/cheri/cc and its flags, one a line, as
# tools/embedded_compile_check.sh takes them): the type sizes and types and
# the byte order, from the macros CHERI Clang predefines (-dM -E, at
# -std=c99); whether plain char is signed; the size of uintptr_t, found by
# compiling, since under the pure-capability ABI uintptr_t is a
# capability, as a pointer is, and size_t is not; the macros that name the
# compiler, the C standard and CHERI; whether a unit compiles at the
# check's three levels and under the project's warning flags; whether an
# address converted back to a pointer compiles under them, as
# ptr_align_up's does (core/primitives/ptr.h); and the instructions CHERI
# Clang gives `x + 1` at -O2 (-S). Compile only: nothing is linked or run.
# VERIFY-297's run 1 prints it; with PINS, its output must be that file's,
# line for line.
#
#   CANON_COMPILE_TARGETS  the targets: tools/cheri/cc and its flags, one a line
#   CHERI_CLANG            the compiler tools/cheri/cc runs (tools/cheri/in-image.sh)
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
[ -n "${CHERI_CLANG:-}" ] || { echo "FAIL: no CHERI_CLANG (tools/cheri/in-image.sh sets it)"; exit 1; }
ROOT=$(cd "$(dirname "$CHERI_CLANG")/.." && pwd)
anon() { sed -e "s#$ROOT#<sdk>#g" -e 's/[[:space:]]*$//'; }

first() {  # file -> its first line, cut, or "no message"
  if [ -s "$1" ]; then head -1 "$1" | anon | cut -c1-200; else echo "no message"; fi
}

macro() {  # file name -> its value, "(empty)" if it has none, or undefined
  awk -v n="$2" '$1 == "#define" && $2 == n { f = 1; sub(/^#define[ \t]+[^ \t]+[ \t]*/, "")
                                               print ($0 == "" ? "(empty)" : $0); exit }
                 END { if (!f) print "undefined" }' "$1"
}

size_of() {  # flags, type, header -> the type's size, found by compiling, or ?
  local n
  for n in 1 2 4 8 16 32; do
    printf '#include <%s>\ntypedef char canon_probe_[(sizeof (%s) == %s) ? 1 : -1];\n' "$3" "$2" "$n" > "$OUT/s.c"
    # shellcheck disable=SC2086
    if "$CC" $1 -std=c99 -c "$OUT/s.c" -o "$OUT/s.o" > /dev/null 2>&1; then echo "$n"; return; fi
  done
  echo "?"
}

probe() {  # -> the report; sets VERSION, TYPES, CODE and ROUND for the notice
  local t flags o st ch end types code names round
  VERSION=$("$CC" --version 2>&1 | head -1 | anon)
  "$CC" --version 2>&1 | anon | sed '/^$/d; s/^/version: /'
  printf 'int canon_probe_(int x) { return x + 1; }\n' > "$OUT/p.c"
  printf '%s\n' '#include <stddef.h>' '#include <stdint.h>' \
    'void *canon_probe_rt(void *p) { return (void *)(uintptr_t)(size_t)(uintptr_t)p; }' > "$OUT/rt.c"
  TYPES=""
  CODE=""
  ROUND=""
  for t in "${TARGETS[@]}"; do
    flags=${t#"$CC"}
    flags=${flags# }
    echo "=== $t ==="
    # shellcheck disable=SC2086
    if ! "$CC" $flags -std=c99 -dM -E -x c /dev/null > "$OUT/m" 2> "$OUT/err"; then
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
      types="$types, uintptr_t $(size_of "$flags" uintptr_t stdint.h)"
      types="$types, ptrdiff_t $(macro "$OUT/m" __SIZEOF_PTRDIFF_T__), wchar_t $(macro "$OUT/m" __SIZEOF_WCHAR_T__)"
      types="$types, float $(macro "$OUT/m" __SIZEOF_FLOAT__), double $(macro "$OUT/m" __SIZEOF_DOUBLE__)"
      types="$types, long double $(macro "$OUT/m" __SIZEOF_LONG_DOUBLE__), $end"
      echo "  $types"
      echo "  size_t $(macro "$OUT/m" __SIZE_TYPE__); ptrdiff_t $(macro "$OUT/m" __PTRDIFF_TYPE__); intptr_t $(macro "$OUT/m" __INTPTR_TYPE__); uintptr_t $(macro "$OUT/m" __UINTPTR_TYPE__); intmax_t $(macro "$OUT/m" __INTMAX_TYPE__); wchar_t $(macro "$OUT/m" __WCHAR_TYPE__)"
      echo "  long double's mantissa $(macro "$OUT/m" __LDBL_MANT_DIG__) bits, double's $(macro "$OUT/m" __DBL_MANT_DIG__); __FLT_EVAL_METHOD__ $(macro "$OUT/m" __FLT_EVAL_METHOD__); __int128 $(macro "$OUT/m" __SIZEOF_INT128__)"
      echo "  __clang__ $(macro "$OUT/m" __clang__), __clang_major__ $(macro "$OUT/m" __clang_major__), __GNUC__ $(macro "$OUT/m" __GNUC__); __STDC_VERSION__ $(macro "$OUT/m" __STDC_VERSION__), __STDC_HOSTED__ $(macro "$OUT/m" __STDC_HOSTED__); __FreeBSD__ $(macro "$OUT/m" __FreeBSD__)"
      names=$(grep -E '^#define (__CHERI|__cheri|__SIZEOF_INTCAP|__SIZEOF_UINTCAP)' "$OUT/m" | sed -e 's/^#define //' -e 's/ /=/' | sort | tr '\n' ' ' | sed 's/ *$//')
      echo "  CHERI's macros: ${names:-none}"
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
    "$CC" $flags $WARN -c "$OUT/rt.c" -o "$OUT/rt.o" 2> "$OUT/err"
    st=$?
    round="status $st, $(first "$OUT/err")"
    echo "  an address back to a pointer, (void *)(uintptr_t)(size_t)(uintptr_t)p, under them: $round"
    rm -f "$OUT/p.s"
    # shellcheck disable=SC2086
    if "$CC" $flags -O2 -S "$OUT/p.c" -o "$OUT/p.s" > /dev/null 2>&1 && [ -s "$OUT/p.s" ]; then
      # The function's instructions: from its label to its end
      # (.Lfunc_end) or another symbol's label, past local labels,
      # comments and directives.
      code=$(awk '/^canon_probe_:/ { f = 1; next }
                  f && /^\.Lfunc_end/ { exit }
                  f && /^[A-Za-z_]/ { exit }
                  f && /^[ \t|]/ {
                    sub(/(;|\/\/|@|#).*$/, ""); sub(/^[ \t|]+/, "")
                    if ($1 ~ /^[A-Za-z][A-Za-z0-9._]*$/) { printf "%s%s", s, $1; s = " " }
                  }
                  END { if (!f) printf "no label" }' "$OUT/p.s")
    else
      code="no assembly"
    fi
    echo "  x + 1 at -O2: ${code:-none}"
    if [ -z "$TYPES" ]; then TYPES=$types; elif [ "$TYPES" != "$types" ]; then TYPES="types not the same at each target"; fi
    CODE="$CODE; ${flags:-(no flags)}: ${code:-none}"
    ROUND="$ROUND; ${flags:-(no flags)}: $round"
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
[ -n "${GITHUB_ACTIONS:-}" ] && echo "::notice title=cheri probe::${VERSION}; ${TYPES}; x + 1 at -O2, ${CODE#; }; an address back to a pointer, ${ROUND#; }; ${RESULT}"   # VERIFY-050
case "$RESULT" in FAIL*) exit 1 ;; esac
exit 0
