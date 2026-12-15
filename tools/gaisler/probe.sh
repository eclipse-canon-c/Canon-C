#!/usr/bin/env bash
# tools/gaisler/probe.sh DIR -- what Gaisler's toolchains unpacked under
# DIR are, report only (VERIFY-270): for each compiler driver in a bin/
# of DIR, its version, its target, its multilibs, its BSPs, the type
# sizes, newlib's version and the 64-bit atomic from its predefined
# macros, and a program that prints a line and returns 3, built at its
# default BSP. A SPARC one runs on QEMU's leon3_generic, the machine the
# leon job runs the tests on, for at most QEMU_TIMEOUT seconds (30): what
# it printed, and how QEMU ended. A notice for each. It fails only when
# DIR holds no compiler; nothing else is enforced.
set -u
dir=$1
limit=${QEMU_TIMEOUT:-30}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cat > "$tmp/hello.c" <<'C'
#include <stdio.h>
int main(void)
{
    printf("canon-gaisler hello\n");
    return 3;
}
C
ccs=$(find "$dir" -maxdepth 3 \( -type f -o -type l \) -path '*/bin/*-gcc' | sort)
if [ -z "$ccs" ]; then
  echo "::error title=gaisler probe::no compiler driver (bin/*-gcc) under $dir"
  exit 1
fi
for cc in $ccs; do
  root=$(dirname "$(dirname "$cc")")
  machine=$("$cc" -dumpmachine)
  version=$("$cc" --version | head -n 1)
  echo "== $cc: $version; $machine"
  multi=$("$cc" -print-multi-lib)
  echo "$multi"
  nmulti=$(printf '%s\n' "$multi" | grep -c .)
  bsps="none"
  if [ -d "$root/$machine/bsp" ]; then
    bsps=$(ls "$root/$machine/bsp" | tr '\n' ' ' | sed 's/ $//')
  fi
  echo "BSPs: $bsps"
  # The compiler's own macros, and newlib's version where its newlib.h is.
  macros=$("$cc" -E -dM -x c - < /dev/null 2>&1)
  macros="$macros
$(printf '#include <newlib.h>\n' | "$cc" -E -dM -x c - 2>/dev/null | grep '_NEWLIB_VERSION ')"
  m() { awk -v k="$1" '$1 == "#define" && $2 == k { $1 = ""; $2 = ""; sub(/^  /, ""); print; f = 1 } END { if (!f) print "undefined" }' <<< "$macros"; }
  char=signed
  [ "$(m __CHAR_UNSIGNED__)" = 1 ] && char=unsigned
  order=$(m __BYTE_ORDER__ | sed 's/__ORDER_\(.*\)_ENDIAN__/\L\1-endian/')
  types="int $(m __SIZEOF_INT__), long $(m __SIZEOF_LONG__), pointer $(m __SIZEOF_POINTER__), long double $(m __SIZEOF_LONG_DOUBLE__), char $char, $order, newlib $(m _NEWLIB_VERSION | tr -d '"'), 64-bit atomic lock-free $(m __GCC_ATOMIC_LLONG_LOCK_FREE)"
  echo "$types"
  echo "::notice title=gaisler $machine::$version; $nmulti multilibs; BSPs: $bsps; $types"
  out="$tmp/hello-$machine"
  if ! "$cc" -O2 "$tmp/hello.c" -o "$out" > "$tmp/build.log" 2>&1; then
    cat "$tmp/build.log"
    echo "::notice title=gaisler $machine hello::not built at its default BSP: $(head -n 1 "$tmp/build.log")"
    continue
  fi
  what="built at its default BSP, $(wc -c < "$out") bytes"
  case $machine in
    sparc*)
      timeout "$limit" qemu-system-sparc -M leon3_generic -m 64M -nographic \
        -monitor none -no-reboot -kernel "$out" > "$tmp/run.log" 2>&1
      st=$?
      echo "--- QEMU's output:"
      cat "$tmp/run.log"
      printed="did not print its line"
      grep -aq 'canon-gaisler hello' "$tmp/run.log" && printed="printed its line"
      if [ "$st" -eq 124 ]; then
        ended="still running after $limit s, stopped"
      else
        ended="QEMU ended by itself, status $st"
      fi
      what="$what; on QEMU's leon3_generic, $printed, $ended"
      ;;
    *)
      what="$what; not run: no machine of QEMU's runs its BSP"
      ;;
  esac
  echo "$what"
  echo "::notice title=gaisler $machine hello::$what"
done
exit 0
