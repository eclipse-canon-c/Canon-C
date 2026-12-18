#!/usr/bin/env bash
# VERIFY-300: build the tests for CheriABI and run them in CheriBSD under
# QEMU-CHERI, in the `cheri-run` job, reported only. The job has started
# Cambridge's image as a container named cheri, the repository mounted at
# its own path, and put CHERI_CLANG and CHERI_SYSROOT, which
# tools/cheri/in-image.sh found, in the environment.
#
# CMake, on the runner, configures and builds the tests with
# tools/cheri/cc-docker, CHERI Clang in the container, and LLD, for
# riscv64 FreeBSD (CheriBSD); under umask 000, so that the container's
# user can write in what CMake makes. The tests CTest lists, built, go into
# an archive with ./list and tools/cheri/run-in-vm.sh, which Python's HTTP
# server, in the container, serves; tools/cheri/vm.py boots the image's
# CheriBSD with cheribuild.py run-riscv64-purecap, which the FAQ gives,
# and runs them there. Whatever happens it exits 0.
set -u
B=build-cheri
notice() { [ -n "${GITHUB_ACTIONS:-}" ] && echo "::notice title=cheri-run build::$1"; }
umask 000
cmake -S . -B "$B" -DCMAKE_SYSTEM_NAME=FreeBSD -DCMAKE_SYSTEM_PROCESSOR=riscv64 \
  -DCMAKE_C_COMPILER="$PWD/tools/cheri/cc-docker" -DCMAKE_EXE_LINKER_FLAGS=-fuse-ld=lld \
  -DCMAKE_BUILD_TYPE=Release > "$B.configure.log" 2>&1
st=$?
if [ "$st" -ne 0 ]; then
  echo "CMake's configure failed, status $st:"
  tail -n 40 "$B.configure.log"
  notice "CMake's configure failed, status $st; nothing run; report only"
  exit 0
fi
cmake --build "$B" -j 4 -- -k > "$B.build.log" 2>&1
bst=$?
names=$(ctest --test-dir "$B" -N | sed -n 's/^ *Test *#[0-9]*: //p')
mkdir -p "$B/serve/tests"
: > "$B/serve/tests/list"
total=0
built=0
missing=""
for n in $names; do
  total=$((total + 1))
  f=$(find "$B" -maxdepth 2 -type f -name "$n" -perm -u+x | head -1)
  if [ -n "$f" ]; then
    cp "$f" "$B/serve/tests/"
    echo "$n" >> "$B/serve/tests/list"
    built=$((built + 1))
  else
    missing="$missing $n"
  fi
done
if [ "$bst" -ne 0 ]; then
  echo "The build's status: $bst; its first errors:"
  grep -m 20 -E 'error:|Error [0-9]' "$B.build.log"
fi
kind=$(f=$(head -1 "$B/serve/tests/list"); [ -n "$f" ] && file -b "$B/serve/tests/$f" | cut -d, -f1-3)
echo "built: $built of $total tests${missing:+; not built:$missing}; ${kind:-no test built}"
notice "built $built of $total tests${missing:+, not:$missing}; ${kind:-no test built}; report only"
[ "$built" -gt 0 ] || exit 0
cp tools/cheri/run-in-vm.sh "$B/serve/tests/run.sh"
tar -C "$B/serve" -cf "$B/serve/tests.tar" tests
docker exec -d cheri python3 -m http.server 8000 --directory "$PWD/$B/serve"
sleep 3
CHERI_CONSOLE_LOG="$PWD/$B.console.log" python3 tools/cheri/vm.py -- \
  docker exec -it cheri /opt/cheri/cheribuild/cheribuild.py run-riscv64-purecap -f
exit 0
