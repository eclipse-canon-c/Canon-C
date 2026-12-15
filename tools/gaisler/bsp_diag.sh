#!/usr/bin/env bash
# tools/gaisler/bsp_diag.sh BIN OUT -- what ends a program in BCC2's own
# board support package on QEMU's LEON3, where leon.py --bsp's probe
# printed nothing (VERIFY-272); report only (VERIFY-273). BIN holds BCC2's
# sparc-gaisler-elf-* tools; OUT takes the programs, their output and
# QEMU's logs of their traps. Each program is built with BCC2 and run on
# QEMU's leon3_generic as tools/leon/qemu.sh runs a test, for at most
# QEMU_TIMEOUT seconds (30), QEMU logging each trap it takes (-d int):
# then a notice of what it printed, whether tools/leon/bsp_exit.c's line
# of the exit status came, how QEMU ended, and its traps
# (tools/gaisler/traps.py). Run from the repository's root. It fails only
# when BIN holds no sparc-gaisler-elf-gcc.
#
#   A  hello, built as VERIFY-270's probe built it: BCC2's defaults
#   B  hello, built and linked as leon.py --bsp builds its probe
#   C  the PSR, %asr17, the WIM and the TBR as main finds them, so built
#   D  leon.py's probe, so built: VERIFY-272's
#   E  D, with tools/gaisler/fpu_on.c's __bcc_init70 setting the PSR's EF
#   F  D, with fpu_on.c's constructor setting it instead
set -u
bin=$1
out=$2
cc="$bin/sparc-gaisler-elf-gcc"
limit=${QEMU_TIMEOUT:-30}
if [ ! -x "$cc" ]; then
  echo "::error title=gaisler bsp diag::no sparc-gaisler-elf-gcc in $bin"
  exit 1
fi
mkdir -p "$out/src"

cat > "$out/src/hello.c" <<'EOF'
#include <stdio.h>

int main(void)
{
    printf("canon-gaisler hello\n");
    return 3;
}
EOF

cat > "$out/src/regs.c" <<'EOF'
#include <stdio.h>

/* The PSR, the LEON3's configuration register %asr17, the WIM and the
   TBR, as main finds them, the FPU untouched. */
int main(void)
{
    unsigned int psr, asr17, wim, tbr;

    __asm__ volatile ("rd %%psr, %0" : "=r"(psr));
    __asm__ volatile ("rd %%asr17, %0" : "=r"(asr17));
    __asm__ volatile ("rd %%wim, %0" : "=r"(wim));
    __asm__ volatile ("rd %%tbr, %0" : "=r"(tbr));
    printf("canon-gaisler regs: PSR 0x%08x (EF %u, S %u, ET %u, PIL %u, CWP %u), "
           "ASR17 0x%08x (FPU %u, V8 %u, NWIN %u), WIM 0x%02x, TBR 0x%08x\n",
           psr, (psr >> 12) & 1u, (psr >> 7) & 1u, (psr >> 5) & 1u, (psr >> 8) & 15u,
           psr & 31u, asr17, (asr17 >> 10) & 3u, (asr17 >> 8) & 1u, (asr17 & 31u) + 1u,
           wim, tbr);
    return 3;
}
EOF

python3 -B -c 'import sys; sys.path.insert(0, "tools/leon"); import leon; sys.stdout.write(leon.PROBE)' \
  > "$out/src/probe.c"

# The support files as leon.py --bsp compiles them, and fpu_on.c both ways.
flags="-mcpu=leon3 -std=c99 -O2 -Wall -Wextra -Werror"
support_ok=1
for f in tools/leon/bsp_exit.c tools/msp430/tmpfile.c tools/gaisler/fpu_on.c; do
  o="$out/$(basename "${f%.c}").o"
  if ! "$cc" $flags -c "$f" -o "$o" > "$out/support.log" 2>&1; then
    echo "::notice title=gaisler bsp diag::$f does not compile: $(head -n 1 "$out/support.log")"
    support_ok=0
  fi
done
if ! "$cc" $flags -DCANON_FPU_ON_CONSTRUCTOR -c tools/gaisler/fpu_on.c -o "$out/fpu_on_ctor.o" \
    > "$out/support.log" 2>&1; then
  echo "::notice title=gaisler bsp diag::fpu_on.c with -DCANON_FPU_ON_CONSTRUCTOR does not compile: $(head -n 1 "$out/support.log")"
  support_ok=0
fi
bsp=(-qbsp=leon3 "$out/bsp_exit.o" "$out/tmpfile.o" -Wl,--wrap=tmpfile -Wl,--wrap=_exit)
as_leon=(-mcpu=leon3 -std=c99 -O1)

run() {
  # run NAME WHAT: OUT/NAME, built, on QEMU; a notice of what came of it.
  local name=$1 what=$2
  local elf="$out/$name" log="$out/$name.int.log" txt="$out/$name.out"
  local st printed status said line ended traps
  timeout "$limit" qemu-system-sparc -M leon3_generic -m 64M -nographic -monitor none \
    -no-reboot -d int -D "$log" -kernel "$elf" > "$txt" 2>&1
  st=$?
  echo "--- $name, $what: QEMU's output"
  cat "$txt"
  echo "--- $name: the end of QEMU's log of its traps"
  tail -n 30 "$log" 2>/dev/null
  printed=$(grep -av 'canon-leon exit' "$txt" | tr -d '\r' | grep -v '^[[:space:]]*$' | head -n 2 \
            | cut -c1-200 | paste -sd'|' - | sed 's/|/ \/ /g')
  status=$(grep -a -o 'canon-leon exit -\?[0-9]\+' "$txt" | tail -n 1 | sed 's/.* //')
  if [ -n "$printed" ]; then said="printed \"$printed\""; else said="printed nothing"; fi
  if [ -n "$status" ]; then line="status line $status"; else line="no status line"; fi
  if [ "$st" = 124 ]; then ended="stopped at the time limit, $limit s"; else ended="ended by itself, status $st"; fi
  traps=$(python3 -B tools/gaisler/traps.py "$log")
  echo "::notice title=gaisler bsp diag $name::$what: $said; $line; QEMU $ended; $traps"
}

build() {
  # build NAME WHAT -- COMMAND...: the program, or a notice of why not.
  local name=$1 what=$2
  shift 3
  if "$@" -o "$out/$name" > "$out/$name.build.log" 2>&1; then
    run "$name" "$what"
  else
    echo "::notice title=gaisler bsp diag $name::$what: not built: $(grep -m1 -E 'error|undefined' "$out/$name.build.log" | cut -c1-200)"
  fi
}

build A "hello, BCC2's defaults" -- "$cc" -O2 "$out/src/hello.c"
if [ "$support_ok" = 1 ]; then
  build B "hello, as leon.py --bsp" -- "$cc" "${as_leon[@]}" "$out/src/hello.c" "${bsp[@]}" -lc
  build C "the registers, as leon.py --bsp" -- "$cc" "${as_leon[@]}" "$out/src/regs.c" "${bsp[@]}" -lc
  build D "leon.py's probe, as leon.py --bsp" -- "$cc" "${as_leon[@]}" "$out/src/probe.c" "${bsp[@]}" -lc
  build E "the probe, __bcc_init70 turning the FPU on" -- "$cc" "${as_leon[@]}" "$out/src/probe.c" \
    "$out/fpu_on.o" "${bsp[@]}" -lc
  build F "the probe, a constructor turning the FPU on" -- "$cc" "${as_leon[@]}" "$out/src/probe.c" \
    "$out/fpu_on_ctor.o" "${bsp[@]}" -lc
fi
exit 0
