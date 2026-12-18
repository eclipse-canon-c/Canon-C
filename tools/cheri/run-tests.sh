#!/usr/bin/env bash
# VERIFY-300: build the tests for CheriABI and run them in CheriBSD under
# QEMU-CHERI, in the `cheri-run` job; enforced since VERIFY-302. The job
# has started Cambridge's image as a container named cheri, the repository
# mounted at its own path, and put CHERI_CLANG and CHERI_SYSROOT, which
# tools/cheri/in-image.sh found, in the environment.
#
# CMake, on the runner, configures and builds the tests with
# tools/cheri/cc-docker, CHERI Clang in the container, as root since
# VERIFY-301, and LLD, for riscv64 FreeBSD (CheriBSD). The tests CTest
# lists, built, go into an archive with ./list and tools/cheri/run-in-vm.sh,
# which Python's HTTP server, in the container, serves; tools/cheri/vm.py
# boots the image's CheriBSD and runs them there: since VERIFY-301 with
# the QEMU command cheribuild.py run-riscv64-purecap --pretend printed at
# VERIFY-300's run 1, not with cheribuild (below). It exits 0 only if
# every test CTest lists was built, ran in CheriBSD and passed, and 1
# otherwise (VERIFY-302; until then it exited 0 whatever happened).
set -u
B=build-cheri
notice() { [ -n "${GITHUB_ACTIONS:-}" ] && echo "::notice title=cheri-run build::$1"; }
cmake -S . -B "$B" -DCMAKE_SYSTEM_NAME=FreeBSD -DCMAKE_SYSTEM_PROCESSOR=riscv64 \
  -DCMAKE_C_COMPILER="$PWD/tools/cheri/cc-docker" -DCMAKE_EXE_LINKER_FLAGS=-fuse-ld=lld \
  -DCMAKE_BUILD_TYPE=Release > "$B.configure.log" 2>&1
st=$?
if [ "$st" -ne 0 ]; then
  echo "CMake's configure failed, status $st:"
  tail -n 40 "$B.configure.log"
  notice "CMake's configure failed, status $st; nothing run"
  echo "FAIL: CMake's configure failed"
  exit 1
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
notice "built $built of $total tests${missing:+, not:$missing}; ${kind:-no test built}"
if [ "$built" -eq 0 ]; then
  echo "FAIL: no test built"
  exit 1
fi
cp tools/cheri/run-in-vm.sh "$B/serve/tests/run.sh"
tar -C "$B/serve" -cf "$B/serve/tests.tar" tests
docker exec -d cheri python3 -m http.server 8000 --directory "$PWD/$B/serve"
sleep 3
# VERIFY-301: the QEMU command that cheribuild.py run-riscv64-purecap
# --pretend printed at VERIFY-300's run 1, without cheribuild: its check of
# what it depends on stops at a program the image lacks, pkg-config, which
# --pretend reported as a "Potential fatal error". Its paths are where
# tools/cheri/in-image.sh found CHERI Clang and CheriBSD's sysroot; left
# out, the SMB and 9p shares and the SSH forward, which nothing here uses;
# added, snapshot=on, so that QEMU reads the disk image only and writes
# what CheriBSD writes to a temporary file.
sdk=$(dirname "$(dirname "$CHERI_CLANG")")
out=$(dirname "$CHERI_SYSROOT")
boot=(docker exec -it cheri "$sdk/bin/qemu-system-riscv64xcheri" -M virt -m 2048 -nographic
  -bios "$sdk/share/qemu/bbl-riscv64cheri-virt-fw_jump.bin"
  -kernel "$CHERI_SYSROOT/boot/kernel/kernel"
  -drive "if=none,file=$out/cheribsd-riscv64-purecap.qcow2,id=drv,format=qcow2,snapshot=on"
  -device "virtio-blk-device,drive=drv" -device "virtio-net-device,netdev=net0"
  -netdev "user,id=net0" -device virtio-rng-pci)
echo "boot: ${boot[*]}"
CHERI_CONSOLE_LOG="$PWD/$B.console.log" CHERI_TESTS_EXPECTED="$built" \
  python3 tools/cheri/vm.py -- "${boot[@]}"
vst=$?
if [ "$built" -ne "$total" ] || [ "$vst" -ne 0 ]; then
  echo "FAIL: $built of $total tests built; the run in CheriBSD's status $vst"
  exit 1
fi
echo "OK: the $total tests built, and each passed in CheriBSD"
exit 0
