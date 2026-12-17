#!/usr/bin/env bash
# VERIFY-297: run in Cambridge's CHERI SDK image, where the `cheri` job
# runs tools/cheri/probe.sh and tools/embedded_compile_check.sh: finds the
# image's CHERI Clang and CheriBSD's sysroot for pure-capability
# CHERI-RISC-V, exports them for tools/cheri/cc as CHERI_CLANG and
# CHERI_SYSROOT, prints where they are and what the image's output
# directory holds, and runs the command it is given. Where it finds no
# compiler or no sysroot, it says so, prints what it looked at, and fails.
#
#   CHERI_OUTPUT  the image's output directory (default /opt/cheri/output,
#                 as Cambridge's CHERI FAQ has it)
set -u
OUTD=${CHERI_OUTPUT:-/opt/cheri/output}
[ -d "$OUTD" ] || { echo "FAIL: no $OUTD"; ls / ; exit 1; }
echo "$OUTD holds: $(cd "$OUTD" && printf '%s ' * | sed 's/ *$//')"
CHERI_CLANG=$OUTD/sdk/bin/clang
if [ ! -x "$CHERI_CLANG" ]; then
  echo "FAIL: no clang at $OUTD/sdk/bin"
  find "$OUTD/sdk" -maxdepth 2 2>&1 | head -60
  exit 1
fi
QEMUS=$(cd "$OUTD/sdk/bin" && for q in qemu-system-*; do [ -e "$q" ] && printf '%s ' "$q"; done | sed 's/ *$//')
echo "$OUTD/sdk/bin's QEMU: ${QEMUS:-none}"
# CheriBSD's sysroot for riscv64-purecap: the SDK's, or the root file
# system's, as Cambridge's exercises use it, or another directory of that
# name here; the first that holds <stdint.h>.
CHERI_SYSROOT=""
for d in "$OUTD/sdk/sysroot-riscv64-purecap" "$OUTD/rootfs-riscv64-purecap" \
         $(find "$OUTD" -maxdepth 2 -type d -name '*riscv64-purecap*' 2>/dev/null | sort); do
  if [ -f "$d/usr/include/stdint.h" ]; then CHERI_SYSROOT=$d; break; fi
done
if [ -z "$CHERI_SYSROOT" ]; then
  echo "FAIL: no sysroot for riscv64-purecap, with usr/include/stdint.h, under $OUTD"
  find "$OUTD" -maxdepth 4 -name stdint.h -path '*/usr/include/*' 2>/dev/null | head -20
  exit 1
fi
export CHERI_CLANG CHERI_SYSROOT
echo "CHERI Clang: $CHERI_CLANG; CheriBSD's sysroot: $CHERI_SYSROOT"
exec "$@"
