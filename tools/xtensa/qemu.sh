#!/usr/bin/env bash
# qemu.sh ELF -- runs a test on QEMU's sim machine with the LX106, ESP8266's
# core (tools/xtensa/xtensa.py, VERIFY-210): the program loaded where it is
# linked, started at the core's reset vector (start.S), and semihosting on,
# Xtensa's SIMCALL, through which it writes its output, reads and writes
# the host's files where it runs, and exits (tools/xtensa/sys.c): QEMU's
# exit status is the program's.
set -u
elf=$1
exec qemu-system-xtensa -M sim -cpu lx106 -m 128M -nographic -monitor none \
  -semihosting -kernel "$elf" < /dev/null
