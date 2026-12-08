#!/usr/bin/env bash
# qemu.sh QEMU CPU ELF -- runs a test on QEMU's malta (tools/mips/mips.py,
# VERIFY-209): the program as its kernel, which QEMU's own boot code
# jumps to; the core's CPU; 64 MB of RAM, as mips.ld expects; and
# semihosting, MIPS's UHI, through which the program writes its output,
# reads and writes the host's files where it runs, and exits
# (tools/mips/sys.c): QEMU's exit status is the program's. No network
# card and no VGA: malta's defaults, a PCnet and a Cirrus VGA, want their
# ROMs, efi-pcnet.rom and vgabios-cirrus.bin, from ipxe-qemu and seabios,
# packages apt only recommends and the job does not install; without
# them QEMU stops before the program starts.
set -u
qemu=$1
cpu=$2
elf=$3
exec "$qemu" -M malta -cpu "$cpu" -m 64M -nographic -monitor none -no-reboot \
  -nic none -vga none -semihosting-config enable=on,target=native \
  -kernel "$elf" < /dev/null
