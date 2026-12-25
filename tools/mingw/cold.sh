#!/usr/bin/env bash
# cold.sh [COMPILER]: builds cold.c at -O2 twice, as the compiler splits it and
# without cold parts, runs both, and says in a notice whether this compiler
# still needs the flag that CMakeLists.txt gives the tests that longjmp under
# MinGW (VERIFY-361). It fails only where one of the two does not build.
set -u
cc=${1:-gcc}
here=$(cd "$(dirname "$0")" && pwd)
out=$(mktemp -d)
flag=-fno-reorder-blocks-and-partition

try() {   # try OPTIONS...: sets said, from what the program printed
    local parts status
    "$cc" -std=c11 -O2 -Wall -Wextra "$@" "$here/cold.c" -o "$out/cold.exe" || exit 1
    "$cc" -std=c11 -O2 "$@" -S "$here/cold.c" -o "$out/cold.s" || exit 1
    parts=$(grep -c 'seh_proc.*\.cold' "$out/cold.s")
    timeout 60 "$out/cold.exe" > "$out/cold.txt" 2>&1
    status=$?
    if grep -q '^back' "$out/cold.txt"; then said="runs"; else said="stops, exit status $status"; fi
    said="$said ($parts cold part(s))"
}

try; plain=$said
try "$flag"; without=$said
echo "$("$cc" --version | head -1), cold.c at -O2: $plain; with $flag: $without"
note="a longjmp out of a call in a function's cold part to a setjmp in the same function: $plain; with $flag: $without"
case $plain in runs*"(1 "*) note="$note. The flag in CMakeLists.txt can go." ;; esac
echo "::notice title=mingw longjmp::$("$cc" --version | head -1), -O2: $note"
