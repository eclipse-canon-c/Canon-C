#!/usr/bin/env bash
# VERIFY-291: what TI's C29x compiler, c29clang, is, where the `c29` job runs
# it: its version, as --version prints it, its installation's directory
# written <cgt>; and at each target the job compiles for,
# CANON_COMPILE_TARGETS (c29clang and its flags, one a line, as
# tools/embedded_compile_check.sh takes them): the type sizes and types and
# the byte order, from the macros c29clang predefines (-dM -E, at
# -std=c99); whether plain char is signed; the size of an enumeration,
# found by compiling, since TI's guide gives enumerations a packed size;
# the macros that name the compiler, the C standard and the C29, its FPU
# setting among them; whether a unit compiles at the check's three levels
# and under the project's warning flags; and the instructions c29clang
# gives `x + 1` at -O2 (-S). Compile only: nothing is linked or run, since
# no emulator runs C29 code. VERIFY-291's run 1 prints it; with PINS, its
# output must be that file's, line for line.
#
#   CANON_COMPILE_TARGETS  the targets: c29clang and its flags, one a line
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
ROOT=$(cd "$(dirname "$(command -v "$CC")")/.." && pwd)
anon() { sed -e "s#$ROOT#<cgt>#g" -e 's/[[:space:]]*$//'; }

first() {  # file -> its first line, cut, or "no message"
  if [ -s "$1" ]; then head -1 "$1" | anon | cut -c1-160; else echo "no message"; fi
}

macro() {  # file name -> its value, "(empty)" if it has none, or undefined
  awk -v n="$2" '$1 == "#define" && $2 == n { f = 1; sub(/^#define[ \t]+[^ \t]+[ \t]*/, "")
                                               print ($0 == "" ? "(empty)" : $0); exit }
                 END { if (!f) print "undefined" }' "$1"
}

enum_size() {  # flags -> the size of an enumeration of one small constant, or ?
  local n
  for n in 1 2 4 8; do
    printf 'enum canon_probe_e { CANON_PROBE_E0 = 1 };\ntypedef char canon_probe_[(sizeof (enum canon_probe_e) == %s) ? 1 : -1];\n' "$n" > "$OUT/e.c"
    # shellcheck disable=SC2086
    if "$CC" $1 -std=c99 -c "$OUT/e.c" -o "$OUT/e.o" > /dev/null 2>&1; then echo "$n"; return; fi
  done
  echo "?"
}

probe() {  # -> the report; sets VERSION, TYPES and CODE for the notice
  local t flags o st ch end types code names
  VERSION=$("$CC" --version 2>&1 | head -1 | anon)
  "$CC" --version 2>&1 | anon | sed '/^$/d; s/^/version: /'
  printf 'int canon_probe_(int x) { return x + 1; }\n' > "$OUT/p.c"
  TYPES=""
  CODE=""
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
      types="$types, ptrdiff_t $(macro "$OUT/m" __SIZEOF_PTRDIFF_T__), wchar_t $(macro "$OUT/m" __SIZEOF_WCHAR_T__)"
      types="$types, float $(macro "$OUT/m" __SIZEOF_FLOAT__), double $(macro "$OUT/m" __SIZEOF_DOUBLE__)"
      types="$types, long double $(macro "$OUT/m" __SIZEOF_LONG_DOUBLE__), enum $(enum_size "$flags"), $end"
      echo "  $types"
      echo "  size_t $(macro "$OUT/m" __SIZE_TYPE__); ptrdiff_t $(macro "$OUT/m" __PTRDIFF_TYPE__); intptr_t $(macro "$OUT/m" __INTPTR_TYPE__); int64_t $(macro "$OUT/m" __INT64_TYPE__); intmax_t $(macro "$OUT/m" __INTMAX_TYPE__); wchar_t $(macro "$OUT/m" __WCHAR_TYPE__)"
      echo "  long double's mantissa $(macro "$OUT/m" __LDBL_MANT_DIG__) bits, double's $(macro "$OUT/m" __DBL_MANT_DIG__); __FLT_EVAL_METHOD__ $(macro "$OUT/m" __FLT_EVAL_METHOD__); __int128 $(macro "$OUT/m" __SIZEOF_INT128__)"
      echo "  __clang__ $(macro "$OUT/m" __clang__), __clang_major__ $(macro "$OUT/m" __clang_major__), __GNUC__ $(macro "$OUT/m" __GNUC__); __STDC_VERSION__ $(macro "$OUT/m" __STDC_VERSION__), __STDC_HOSTED__ $(macro "$OUT/m" __STDC_HOSTED__)"
      names=$(grep -E '^#define (__C29|__c29|__TI_|__ti_)' "$OUT/m" | sed -e 's/^#define //' -e 's/ /=/' | sort | tr '\n' ' ' | sed 's/ *$//')
      echo "  C29's and TI's macros: ${names:-none}"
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
                    sub(/(;|\/\/|@).*$/, ""); sub(/^[ \t|]+/, "")
                    if ($1 ~ /^[A-Za-z][A-Za-z0-9._]*$/) { printf "%s%s", s, $1; s = " " }
                  }
                  END { if (!f) printf "no label" }' "$OUT/p.s")
    else
      code="no assembly"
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
[ -n "${GITHUB_ACTIONS:-}" ] && echo "::notice title=c29 probe::${VERSION}; ${TYPES}; x + 1 at -O2, ${CODE#; }; ${RESULT}"   # VERIFY-050
case "$RESULT" in FAIL*) exit 1 ;; esac
exit 0
