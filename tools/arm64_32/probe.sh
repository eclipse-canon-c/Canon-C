#!/usr/bin/env bash
# VERIFY-280: what Apple's toolchain for arm64_32 is, where the `arm64_32`
# job runs it: Xcode's version, its watchOS SDK's and its clang's; at the
# job's target flags, the target, the type sizes and types, the byte
# order, and the macros that name the data model and the architecture; and
# whether an empty unit compiles at each optimization level and under the
# project's warning flags, and of which architecture its object is.
# Compile only: nothing is linked or run, since only an Apple Watch runs
# arm64_32 code. VERIFY-280's run 1 prints it; with PINS, its output must
# be that file's, line for line.
#
# macOS's own bash runs it, 3.2: no mapfile, no associative arrays.
#
#   CC            the compiler (xcrun --sdk watchos --find clang)
#   TARGET_FLAGS  its target (-arch arm64_32, the watchOS SDK as -isysroot
#                 and its version as -mwatchos-version-min)
#   PINS          the file the output must match (none: printed only)
set -u
command -v xcrun > /dev/null || { echo "FAIL: no xcrun: not a Mac with Xcode"; exit 1; }
SDK=$(xcrun --sdk watchos --show-sdk-path 2> /dev/null) || { echo "FAIL: no watchOS SDK"; exit 1; }
VER=$(xcrun --sdk watchos --show-sdk-version 2> /dev/null)
CC=${CC:-$(xcrun --sdk watchos --find clang)}
TARGET_FLAGS=${TARGET_FLAGS:--arch arm64_32 -isysroot $SDK -mwatchos-version-min=$VER}
WARN="-std=c99 -Wall -Wextra -Wpedantic -Werror"
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT
# Xcode's directory is written <developer>, and the SDK's <sdk>, so that
# the output does not depend on where Xcode is installed.
DEV=${DEVELOPER_DIR:-$(xcode-select -p)}
esc() { printf '%s' "$1" | sed 's/[][\\.*^$#]/\\&/g'; }
ESDK=$(esc "$SDK")
EDEV=$(esc "$DEV")
anon() { sed -e "s#$ESDK#<sdk>#g" -e "s#$EDEV#<developer>#g" -e 's/[[:space:]]*$//'; }

first() {  # file -> its first line, cut, or "no message"
  if [ -s "$1" ]; then head -1 "$1" | cut -c1-160; else echo "no message"; fi
}

macro() {  # file name -> its value, or undefined
  local v
  v=$(sed -n "s/^#define $2 //p" "$1" | head -1)
  echo "${v:-undefined}"
}

probe() {  # -> the report; sets SUMMARY, LEVELS, WST and ARCH for the notice
  local xcode o st ch end types names
  # Their standard error aside: xcodebuild may log there what it did not
  # find of Xcode's plug-ins, which is not its version.
  xcode=$(xcodebuild -version 2> /dev/null | tr '\n' ' ' | sed -e 's/ Build version /, build /' -e 's/[[:space:]]*$//')
  echo "xcode: ${xcode:-?}"
  echo "watchOS SDK: $VER, build $(xcrun --sdk watchos --show-sdk-build-version 2> /dev/null), $SDK"
  echo "clang: $CC: $("$CC" --version 2>&1 | head -1)"
  echo "target flags: $TARGET_FLAGS"
  # shellcheck disable=SC2086
  echo "target: $("$CC" $TARGET_FLAGS -print-target-triple 2>&1 | head -1), effective $("$CC" $TARGET_FLAGS -print-effective-triple 2>&1 | head -1)"

  echo "=== The types at the target, in bytes ==="
  # shellcheck disable=SC2086
  if ! "$CC" $TARGET_FLAGS -dM -E -x c /dev/null > "$OUT/m" 2> "$OUT/err"; then
    echo "  the preprocessor failed: $(first "$OUT/err")"
    SUMMARY="no types"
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
    echo "  size_t $(macro "$OUT/m" __SIZE_TYPE__); ptrdiff_t $(macro "$OUT/m" __PTRDIFF_TYPE__); intptr_t $(macro "$OUT/m" __INTPTR_TYPE__); int64_t $(macro "$OUT/m" __INT64_TYPE__); intmax_t $(macro "$OUT/m" __INTMAX_TYPE__); wchar_t $(macro "$OUT/m" __WCHAR_TYPE__)"
    echo "  long double's mantissa $(macro "$OUT/m" __LDBL_MANT_DIG__) bits, double's $(macro "$OUT/m" __DBL_MANT_DIG__); __int128 $(macro "$OUT/m" __SIZEOF_INT128__)"
    echo "  __ILP32__ $(macro "$OUT/m" __ILP32__), __LP64__ $(macro "$OUT/m" __LP64__); __aarch64__ $(macro "$OUT/m" __aarch64__), __arm64__ $(macro "$OUT/m" __arm64__), __ARM64_ARCH_8_32__ $(macro "$OUT/m" __ARM64_ARCH_8_32__); __APPLE__ $(macro "$OUT/m" __APPLE__), __MACH__ $(macro "$OUT/m" __MACH__)"
    echo "  __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__ $(macro "$OUT/m" __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__)"
    names=$(grep -oE '^#define __(ARM_ARCH|ARM_64BIT_STATE|ARM_FEATURE_[A-Z0-9_]+|ARM_NEON|ARM_FP)\b' "$OUT/m" | sed 's/^#define //' | sort -u | tr '\n' ' ' | sed 's/ *$//')
    echo "  Arm's macros: ${names:-none}"
    SUMMARY="$types"
  fi

  printf 'int canon_probe_(int x) { return x + 1; }\n' > "$OUT/p.c"
  echo "=== An empty unit, compiled at the target ==="
  LEVELS=""
  for o in -O0 -O1 -O2 -O3 -Os -Oz; do
    # shellcheck disable=SC2086
    "$CC" $TARGET_FLAGS "$o" -c "$OUT/p.c" -o "$OUT/p.o" 2> "$OUT/err"
    st=$?
    echo "  $o: status $st, $(first "$OUT/err")"
    LEVELS="$LEVELS, $o $st"
  done
  # shellcheck disable=SC2086
  "$CC" $TARGET_FLAGS $WARN -c "$OUT/p.c" -o "$OUT/p.o" 2> "$OUT/err"
  WST=$?
  echo "  $WARN: status $WST, $(first "$OUT/err")"
  ARCH=$(xcrun lipo -archs "$OUT/p.o" 2>&1 | head -1 | sed 's/[[:space:]]*$//')
  echo "  the object's architecture: $ARCH"
}

probe > "$OUT/raw"
anon < "$OUT/raw" > "$OUT/probe"
cat "$OUT/probe"
if [ -z "${PINS:-}" ]; then
  RESULT="not pinned"
elif diff -u "$PINS" "$OUT/probe"; then
  RESULT="as pinned ($PINS, $(wc -l < "$PINS" | tr -d ' ') lines)"
else
  RESULT="FAIL: not as pinned ($PINS)"
fi
echo "$RESULT"
VERSION=$("$CC" --version 2>&1 | head -1 | sed 's/[[:space:]]*$//')
[ -n "${GITHUB_ACTIONS:-}" ] && echo "::notice title=arm64_32 probe::$(head -1 "$OUT/probe" | sed 's/^xcode: //'), watchOS SDK ${VER}, ${VERSION}; ${SUMMARY}; levels${LEVELS#,}; warning flags status ${WST}; object ${ARCH}; ${RESULT}"   # VERIFY-050
case "$RESULT" in FAIL*) exit 1 ;; esac
exit 0
