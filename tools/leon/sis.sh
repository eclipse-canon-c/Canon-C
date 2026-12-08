#!/usr/bin/env bash
# sis.sh ELF -- runs a test on ERC32 in GDB's simulator of it, SIS
# (sparc-elf-run; tools/leon/leon.py). From its trap table's reset entry,
# at the start of RAM, as a boot PROM would jump; its UART A on the
# standard output; and the program's exit status, which _exit writes as
# "canon-leon exit N" (tools/leon/sys.c), as this script's: SIS stops on
# the error mode the program ends in, and exits 0. 99 when no such line
# comes.
set -u
elf=$1
out=$(mktemp)
batch=$(mktemp)
trap 'rm -f "$out" "$batch"' EXIT
printf 'go 0x02000000\nquit\n' > "$batch"
sparc-elf-run -dumbio -c "$batch" "$elf" < /dev/null > "$out" 2>&1
cat "$out"
status=$(grep -a -o 'canon-leon exit -\?[0-9]\+' "$out" | tail -n 1 | sed 's/.* //')
if [ -z "$status" ]; then
  echo "sis.sh: no \"canon-leon exit\" line from $elf" >&2
  exit 99
fi
exit $((status & 255))
