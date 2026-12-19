#!/bin/sh
# tools/arc/build-qemu.sh COMMIT PREFIX -- Synopsys's QEMU for ARC,
# qemu-system-arc, built from its source at COMMIT and installed into
# PREFIX (the arc-qemu job, '81, VERIFY-305).
#
# Neither QEMU nor GDB simulates ARC. Synopsys keeps a QEMU with an ARC
# port, github.com/foss-for-synopsys-dwc-arc-processors/qemu, under QEMU's
# licence, the GPL: QEMU 7.0.0 with CPUs for the ARCv2 EM (arcem) and HS
# (archs), among others, and a machine, arc-sim, that runs a bare-metal
# program from its RAM at 0, its system calls those of Synopsys's nSIM,
# which newlib's libgloss makes (nsim.specs), carried by semihosting. The
# job gives COMMIT: the head of the fork's arc-2026.03 branch, named for
# Synopsys's 2026.03 GNU toolchain for ARC, as its documentation builds
# each release's QEMU from that release's branch; arc-2025.06 and
# arc-2025.09 have the same head, a commit of 2023-10-10. The commit is
# fetched by its hash and checked out; configure then fetches the
# submodules a system emulator needs, ui/keycodemapdb and tests/fp/'s
# two, from QEMU's GitLab, at the commits COMMIT records. Only arc-softmmu
# is built, with Ubuntu's meson (the fork's own, 0.59.3, runs Python's
# distutils, which Python 3.12 removed) and Ubuntu's libfdt; without
# slirp, capstone, KVM, the tools, the guest agent, the manuals or other
# machines' firmware; and without -Werror, which configure sets in a git
# checkout. The source is fetched and built in the current directory;
# qemu-system-arc goes into PREFIX/bin. The job keeps PREFIX in the
# Actions cache, its key COMMIT and this script's hash.
set -eu

commit=$1
prefix=$2
repo=https://github.com/foss-for-synopsys-dwc-arc-processors/qemu
jobs=$(nproc 2>/dev/null || echo 2)
work=$(pwd)

case $commit in
  *[!0-9a-f]*) echo "build-qemu.sh: COMMIT must be a commit's full hash" >&2; exit 2 ;;
esac
if [ "${#commit}" -ne 40 ]; then
  echo "build-qemu.sh: COMMIT must be a commit's full hash" >&2
  exit 2
fi

step() {  # step LOG COMMAND...: the command, its output in LOG; on failure,
          # LOG's last lines, so that a failed build says why in CI's log
  log=$1
  shift
  if ! "$@" > "$log" 2>&1; then
    echo "build-qemu.sh: failed in $(pwd): $* -- the last lines of $log:" >&2
    tail -n 80 "$log" >&2
    exit 1
  fi
}

echo "== fetching $repo at $commit"
rm -rf "$work/qemu"
git init -q "$work/qemu"
cd "$work/qemu"
git remote add origin "$repo"
step "$work/fetch.log" git fetch --depth 1 origin "$commit"
git -c advice.detachedHead=false checkout -q FETCH_HEAD
got=$(git rev-parse HEAD)
if [ "$got" != "$commit" ]; then
  echo "build-qemu.sh: fetched $got, not $commit" >&2
  exit 1
fi
echo "QEMU's version file: $(cat VERSION)"
git log -1 --format='commit %H, %cI: %s'

echo "== configure"
mkdir -p build
cd build
step "$work/configure.log" ../configure --prefix="$prefix" --target-list=arc-softmmu \
  --meson=meson --enable-fdt=system --disable-slirp --disable-capstone \
  --disable-kvm --disable-tools --disable-guest-agent --disable-docs \
  --disable-install-blobs --disable-werror
git -C "$work/qemu" submodule status | grep -v '^-' || true

echo "== build"
step "$work/make.log" make -j"$jobs"
step "$work/install.log" make install

echo "== installed:"
"$prefix/bin/qemu-system-arc" --version | head -n 1
"$prefix/bin/qemu-system-arc" -machine help | grep -E '^arc-sim '
"$prefix/bin/qemu-system-arc" -cpu help
