#!/usr/bin/env bash
# qemu.sh CPU ELF -- run ELF on Synopsys's QEMU for ARC (build-qemu.sh),
# its arc-sim machine with the CPU named, arcem or archs, through
# semihosting (tools/arc/arc.py, VERIFY-305). QEMU loads the ELF at its
# addresses, in the machine's RAM, 64 MB from 0, and starts it at its
# entry; newlib's nSIM system calls (nsim.specs) reach the host through
# semihosting: the output and the host's files, and with exit.c the exit
# status, with which QEMU exits. A halt of the CPU, libgloss's _exit's or
# a fault's, ends QEMU with status 0 (VERIFY-305): arc.py tells a halt by
# exit.c's line, missing. The options are those of Synopsys's
# documentation.
# CMake runs each test as "qemu.sh CPU TEST", the emulator first.
set -eu
cpu=$1 elf=$2
exec qemu-system-arc -M arc-sim -cpu "$cpu" -m 64M -monitor none -display none \
  -nographic -no-reboot -semihosting -kernel "$elf" < /dev/null
