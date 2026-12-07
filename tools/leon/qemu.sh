#!/usr/bin/env bash
# qemu.sh ELF -- runs a test on QEMU's leon3_generic (tools/leon/leon.py,
# VERIFY-207): its UART on the standard output, and the program's exit
# status, which _exit writes as "canon-leon exit N" (tools/leon/leon3.c),
# as this script's: QEMU's own is 0 whatever the program did. 99 when no
# such line comes, as when QEMU stops on an error of its own.
set -u
elf=$1
out=$(mktemp)
trap 'rm -f "$out"' EXIT
qemu-system-sparc -M leon3_generic -m 64M -nographic -monitor none \
  -no-reboot -kernel "$elf" > "$out" 2>&1
cat "$out"
status=$(grep -a -o 'canon-leon exit -\?[0-9]\+' "$out" | tail -n 1 | sed 's/.* //')
if [ -z "$status" ]; then
  echo "qemu.sh: no \"canon-leon exit\" line from $elf" >&2
  exit 99
fi
exit $((status & 255))
