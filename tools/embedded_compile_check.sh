#!/usr/bin/env bash
# VERIFY-046, VERIFY-048: compile Canon-C for bare-metal Arm (newlib and
# picolibc) and RISC-V RV32 and RV64 (picolibc); with a list of its own, for
# ARC (VERIFY-106).
#
# Compile only: nothing is linked or run on the target. Every public header
# is compiled as its own translation unit, and every test file, under the
# project's warning flags (-Wall -Wextra -Wpedantic -Werror, C99), for each
# CPU and optimisation level below. Each header twice (VERIFY-069): as GCC
# sees it, and with CANON_NO_GNU_EXTENSIONS, the portable path a compiler
# that is not GCC's takes (CompCert compiles the tests that way in
# `3 · Static analysis & coverage`). Fails if any compile fails, or if a
# list is empty.
#
# Left out, each for a stated reason:
#   util/stopwatch.h,
#   test/util/stopwatch_test.c          — need an OS clock (README, Tier 2)
#   test/concurrency/*                  — need pthreads
#   *_impl.h, *_mangle.h                — template fragments, reached through
#                                         the headers that include them
#
# The AUTOSAR adapter, integrations/autosar/canon_autosar.h, is compiled
# through its test, test/integrations/autosar/autosar_test.c, with the
# stand-in AUTOSAR headers beside the test on the include path (VERIFY-075):
# it needs a ModuleId and the project's AUTOSAR headers, which the test gives
# it.
#
# data/hashmap/'s five headers need a key and value type first, and each
# what its documentation asks before it; each is compiled after just that
# (hashmap_tu below, VERIFY-069), and through the tests that use them
# (hashmap_test.c, hashmap_multi_test.c, hashmap_separate_test.c).
#
# Targets (VERIFY-046; picolibc and RISC-V added by VERIFY-048; Armv8-M by
# VERIFY-205: Cortex-M33, with FPv5's single precision, and Cortex-M55,
# Armv8.1-M with MVE and double precision, each with the FPU and MVE its
# -mcpu gives under -mfpu=auto). Each entry is a compiler and its flags;
# every one is run at -O0, -Os and -O2. A job may give a list of its own in
# CANON_COMPILE_TARGETS, one entry a line, and the title of its notice in
# CANON_COMPILE_TITLE: the `arc` job does (VERIFY-106). Without them, the
# list below and `embedded`. With CANON_COMPILE_REPORT_ONLY set, a failed
# compile is printed and not enforced, the exit status 0, and the notice
# says so, for a job's run that measures, as the `arm64_32` job's run 1
# did (VERIFY-280; enforced since VERIFY-281). That job runs this with
# macOS's own bash, 3.2, which has no mapfile. A failed compile prints the
# first 20 lines of the compiler's messages and every error after them
# (VERIFY-284): GCC 4.9's errors at `checked.h`'s builtins, for the `e200`
# job, ran past 20 lines and hid what followed (VERIFY-283).
#
# CANON_COMPILE_PINNED names a file of compiles that must fail (VERIFY-287):
# each line one compile, as its FAIL line below names it, then after each
# " :: " a text its messages must hold; '#' starts a comment. Such a compile
# that fails with each text is printed "PINNED" and not counted as failed;
# one that fails without a text is counted, and so is a line whose compile
# does not fail. The `e200` job pins NXP's compiler's own failure
# (tools/e200/compile.pinned).
set -u
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT

messages() {  # a failed compile's messages, indented: the first 20 lines,
              # then each later line that reports an error; one awk reads
              # them, so that no pipe is cut short (VERIFY-284)
  awk 'NR <= 20 || /: (fatal )?error: |internal compiler error/ { print "    " $0 }' "$OUT/err"
}

# The pinned failures, if any (VERIFY-287): each line's compile, its texts,
# and whether it was seen to fail. Indexed arrays, no mapfile, and a count
# of their own, so that an empty array is never read: the `arm64_32` job
# runs this with macOS's bash 3.2, which `set -u` stops at one.
PIN_KEYS=()
PIN_TEXTS=()
PIN_SEEN=()
NPINS=0
if [ -n "${CANON_COMPILE_PINNED:-}" ]; then
  [ -r "$CANON_COMPILE_PINNED" ] || { echo "FAIL: no $CANON_COMPILE_PINNED"; exit 1; }
  while IFS= read -r line; do
    case "$line" in ''|'#'*) continue ;; esac
    case "$line" in *" :: "*) ;; *) echo "FAIL: no text after \" :: \" in $CANON_COMPILE_PINNED: $line"; exit 1 ;; esac
    PIN_KEYS+=("${line%% :: *}")
    PIN_TEXTS+=("${line#* :: }")
    PIN_SEEN+=(0)
    NPINS=$((NPINS + 1))
  done < "$CANON_COMPILE_PINNED"
fi
FAILS=0
PINNED=0

failed() {  # a compile that failed, as its FAIL line names it: pinned, or counted
  local i=0 rest text missing=""
  while [ "$i" -lt "$NPINS" ]; do
    if [ "${PIN_KEYS[$i]}" = "$1" ]; then
      PIN_SEEN[$i]=1
      rest=${PIN_TEXTS[$i]}
      while [ -n "$rest" ]; do
        text=${rest%% :: *}
        case "$rest" in *" :: "*) rest=${rest#* :: } ;; *) rest="" ;; esac
        grep -qF -- "$text" "$OUT/err" || missing="$missing; $text"
      done
      if [ -z "$missing" ]; then
        echo "PINNED $1"; PINNED=$((PINNED + 1)); return
      fi
      echo "FAIL $1 (pinned, but its messages hold no: ${missing#; })"; messages
      FAILS=$((FAILS + 1)); return
    fi
    i=$((i + 1))
  done
  echo "FAIL $1"; messages
  FAILS=$((FAILS + 1))
}

TARGETS=(
  "arm-none-eabi-gcc -mcpu=cortex-m0plus -mthumb"
  "arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16"
  "arm-none-eabi-gcc -mcpu=cortex-m33 -mthumb -mfloat-abi=hard -mfpu=auto"
  "arm-none-eabi-gcc -mcpu=cortex-m55 -mthumb -mfloat-abi=hard -mfpu=auto"
  "arm-none-eabi-gcc --specs=picolibc.specs -mcpu=cortex-m0plus -mthumb"
  "arm-none-eabi-gcc --specs=picolibc.specs -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16"
  "arm-none-eabi-gcc --specs=picolibc.specs -mcpu=cortex-m33 -mthumb -mfloat-abi=hard -mfpu=auto"
  "arm-none-eabi-gcc --specs=picolibc.specs -mcpu=cortex-m55 -mthumb -mfloat-abi=hard -mfpu=auto"
  "riscv64-unknown-elf-gcc --specs=picolibc.specs -march=rv32imac -mabi=ilp32"
  "riscv64-unknown-elf-gcc --specs=picolibc.specs -march=rv64imac -mabi=lp64 -mcmodel=medany"
)
if [ -n "${CANON_COMPILE_TARGETS:-}" ]; then
  TARGETS=()
  while IFS= read -r line; do TARGETS+=("$line"); done \
    < <(printf '%s\n' "$CANON_COMPILE_TARGETS" | grep -v '^[[:space:]]*$')
fi
TITLE=${CANON_COMPILE_TITLE:-embedded}
OPTS=(-O0 -Os -O2)
INC="-I . -I core/primitives -I core -I semantics -I data -I algo -I util -I integrations/autosar -I test/integrations/autosar/stubs"
WARN="-std=c99 -Wall -Wextra -Wpedantic -Werror"

HEADERS=()
while IFS= read -r line; do HEADERS+=("$line"); done < <(find core semantics data algo util -name '*.h' \
  | grep -vE '_(impl|mangle)\.h$' \
  | grep -vE '^util/stopwatch\.h$' \
  | grep -vE '^data/hashmap/hashmap(_decl|_defn|_range|_fmt)?\.h$' | sort)
HASHMAP=(hashmap hashmap_decl hashmap_defn hashmap_range hashmap_fmt)
CONFIGS=("" "-DCANON_NO_GNU_EXTENSIONS")

# A translation unit for one of data/hashmap/'s headers: the key and value
# types, the hash and equality functions (declared: nothing is linked), and
# for hashmap_range.h and hashmap_fmt.h, hashmap.h with what each needs
# besides: Vec<K> and Vec<V> (test/support/hashmap_vecs.h, as the tests
# instantiate them), and StringBuf with the two formatting functions.
hashmap_tu() {
  printf '%s\n' '#include "core/primitives/types.h"' '#include <stdbool.h>' \
    'u64 canon_tu_hash(const u64* key, void* ctx);' \
    'bool canon_tu_eq(const u64* a, const u64* b, void* ctx);' \
    '#define HASHMAP_KEY_TYPE u64' '#define HASHMAP_VAL_TYPE int' \
    '#define HASHMAP_HASH_FN canon_tu_hash' '#define HASHMAP_EQ_FN canon_tu_eq'
  case "$1" in
    hashmap_range)
      printf '%s\n' '#include "data/hashmap/hashmap.h"' \
        '#include "test/support/hashmap_vecs.h"' ;;
    hashmap_fmt)
      printf '%s\n' '#include "data/hashmap/hashmap.h"' '#include "data/stringbuf.h"' \
        'bool canon_tu_fmt_key(StringBuf* sb, const u64* k);' \
        'bool canon_tu_fmt_val(StringBuf* sb, const int* v);' \
        '#define HASHMAP_FMT_KEY_FN canon_tu_fmt_key' \
        '#define HASHMAP_FMT_VAL_FN canon_tu_fmt_val' ;;
  esac
  printf '#include "data/hashmap/%s.h"\ntypedef int canon_tu_not_empty_;\n' "$1"
}
TESTS=()
while IFS= read -r line; do TESTS+=("$line"); done < <(find test -name '*_test.c' \
  | grep -vE '^test/concurrency/|^test/util/stopwatch_test\.c$' | sort)

if [ "${#HEADERS[@]}" -eq 0 ] || [ "${#TESTS[@]}" -eq 0 ] || [ "${#TARGETS[@]}" -eq 0 ]; then
  echo "FAIL: empty header, test or target list"; exit 1
fi
# Each compiler's version once, in the order the targets name them.
COMPILERS=()
while IFS= read -r line; do COMPILERS+=("$line"); done \
  < <(for t in "${TARGETS[@]}"; do echo "${t%% *}"; done | awk '!seen[$0]++')
for cc in "${COMPILERS[@]}"; do "$cc" --version | head -1; done
echo "headers: ${#HEADERS[@]} + ${#HASHMAP[@]} hashmap, each twice  tests: ${#TESTS[@]}"
UNITS=$(( ${#CONFIGS[@]} * (${#HEADERS[@]} + ${#HASHMAP[@]}) + ${#TESTS[@]} ))

for cpu in "${TARGETS[@]}"; do
  for opt in "${OPTS[@]}"; do
    n=0
    for cfg in "${CONFIGS[@]}"; do
      for h in "${HEADERS[@]}" "${HASHMAP[@]}"; do
        case "$h" in
          hashmap*) hashmap_tu "$h" > "$OUT/h.c"; h="data/hashmap/$h.h" ;;
          *) printf '#include "%s"\ntypedef int canon_tu_not_empty_;\n' "$h" > "$OUT/h.c" ;;
        esac
        # shellcheck disable=SC2086
        if ! $cpu $opt $WARN $cfg $INC -c "$OUT/h.c" -o "$OUT/h.o" 2> "$OUT/err"; then
          failed "[$cpu $opt${cfg:+ $cfg}] header $h"
        else n=$((n + 1)); fi
      done
    done
    for t in "${TESTS[@]}"; do
      # shellcheck disable=SC2086
      if ! $cpu $opt $WARN $INC -c "$t" -o "$OUT/t.o" 2> "$OUT/err"; then
        failed "[$cpu $opt] test $t"
      else n=$((n + 1)); fi
    done
    echo "[$cpu $opt] $n / $UNITS compiled"
  done
done
i=0
while [ "$i" -lt "$NPINS" ]; do
  if [ "${PIN_SEEN[$i]}" -eq 0 ]; then
    echo "FAIL ${PIN_KEYS[$i]}: pinned to fail, and no such compile failed"
    FAILS=$((FAILS + 1))
  fi
  i=$((i + 1))
done
PINNOTE=""
[ -n "${CANON_COMPILE_PINNED:-}" ] && PINNOTE=", and ${PINNED} as pinned to fail (${CANON_COMPILE_PINNED})"
SUMMARY="${#TARGETS[@]} targets x ${#OPTS[@]} levels, ${UNITS} units each ($(( ${#HEADERS[@]} + ${#HASHMAP[@]} )) headers, with and without CANON_NO_GNU_EXTENSIONS, and ${#TESTS[@]} tests), ${FAILS} failed${PINNOTE}${CANON_COMPILE_REPORT_ONLY:+; report only}"
[ -n "${GITHUB_ACTIONS:-}" ] && echo "::notice title=${TITLE}::${SUMMARY}"   # VERIFY-050
if [ "$FAILS" -ne 0 ]; then
  if [ -n "${CANON_COMPILE_REPORT_ONLY:-}" ]; then echo "REPORT ONLY: $FAILS compile(s) failed, not enforced"; exit 0; fi
  echo "FAIL: $FAILS compile(s) failed"; exit 1
fi
echo "OK${PINNOTE:+: $PINNED compile(s) failed as pinned}"
