#!/usr/bin/env bash
# qemu.sh QEMU ELF -- run ELF on QEMU's virt machine, qemu-system-riscv32
# or qemu-system-riscv64, through semihosting (tools/riscv/riscv.py,
# VERIFY-211). No firmware (-bios none): QEMU loads the ELF where it is
# linked, in the machine's RAM, 64 MB from 0x80000000, and its reset code
# jumps to the ELF's entry, picolibc's start. toolchain.cmake sets
# picolibc's memory inside that RAM. No network card: the tests need
# none. CMake runs each test as "qemu.sh QEMU TEST", the emulator first.
set -eu
qemu=$1 elf=$2
exec "$qemu" -M virt -bios none -m 64M -nographic -monitor none -nic none \
  -semihosting-config enable=on,target=native -kernel "$elf" < /dev/null
