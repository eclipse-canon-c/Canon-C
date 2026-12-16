#!/bin/sh
# tools/e200/build.sh PREFIX -- NXP's GCC for its e200 cores, whose code
# is VLE by default, powerpc-eabivle: the sources NXP builds it from for
# S32 Design Studio for Power, with NXP's patches, built with NXP's
# options for its job ELe200 (VERIFY-283):
#
#   gcc-4.9.4.tar.bz2      GCC 4.9.4      ftp.gnu.org
#   binutils-2.28.tar.bz2  binutils 2.28  ftp.gnu.org
#   newlib-2.2.0.tar.gz    newlib 2.2.0   sourceware.org
#
# Each tarball must have the SHA-256 of the copy NXP ships in its source
# package for the toolchain, S32DS_PA_2017.R1_UP2_GCC.tar
# (tools/e200/sources.sha256). NXP's patches come from a public copy of
# them, github.com/fpoussin/gcc-powerpc-eabivle, at a pinned commit; the
# 77 for these three projects, each file's SHA-256 pinned
# (tools/e200/patches.sha256), are UP2's byte for byte but two, which
# touch GCC's testsuite only: gcc.rm_slow_tests_vle, whose lines for one
# Fortran test have lost their carriage returns, and
# gcc.rm_e500v2_loops_48, which, unlike UP2's, leaves one Fortran test in
# place. They are applied in the copy's order, with patch -p1, as NXP's
# build applies them: the 74 that NXP's 2017.R1 package lists, in its
# order, then the three that UP2 added, last in their project. A patch
# that does not apply stops the build, unless every hunk it rejects is in
# GCC's testsuite: so the copy's gcc.rm_slow_tests_vle, whose deletion of
# gfortran.dg/fmt_fw_d.f90, a file with carriage returns, cannot match.
# The test stays; no compiler reads it.
#
# NXP's options, from the build scripts of its 2017.R1 source package and
# their job ELe200: binutils with --disable-nls; GCC with
# --with-cpu=e200z0, the options NXP gives GCC for every bare-metal
# target (--disable-shared --disable-threads --disable-decimal-float
# --with-gnu-as --with-gnu-ld --disable-libstdcxx-pch --disable-libssp
# --disable-libmudflap --disable-nls), --with-newlib and
# --with-headers=yes; newlib with --enable-newlib-io-long-long
# --disable-newlib-multithread --disable-nls --enable-newlib-register-fini
# --disable-newlib-supplied-syscalls, its code compiled at NXP's -Os -g
# -ffunction-sections -fdata-sections. Not as NXP builds: C only (NXP's has
# C++ and Fortran); one set of libraries, for GCC's default core, the
# e200z0 (NXP's t-e200 lists 36 more, for the other cores and their
# options); no LTO, no sysroot, no GDB, no newlib-nano; GMP, MPFR and MPC
# Ubuntu's, and no ISL or CLooG, which only GCC's Graphite loop options
# use; the runner's GCC 13 compiling GCC's own C++ as C++98, which GCC 4.9
# is written in, and its C and binutils' with -fcommon; no manuals
# (MAKEINFO=true). In the order of the public copy's own script, NXP's
# but for its two builds of GCC in one: binutils; GCC's compiler; newlib,
# compiled by it; the rest of GCC, libgcc, against newlib's headers.
# Unpacked and built in the current directory, the toolchain installed
# into PREFIX, powerpc-eabivle-gcc and the rest in PREFIX/bin.
set -eu

target=powerpc-eabivle
prefix=$1
here=$(cd "$(dirname "$0")" && pwd)
jobs=$(nproc 2>/dev/null || echo 2)
work=$(pwd)
repo=https://github.com/fpoussin/gcc-powerpc-eabivle
commit=8f54d350595f242fd43f660e8bd2c3ce07de11f3
LC_ALL=C
export LC_ALL

fetch() {   # FILE URL...: FILE, from the first URL that gives it
  f=$1
  shift
  for u in "$@"; do
    if curl -fsSL --retry 3 --retry-delay 10 -o "$f" "$u"; then
      echo "fetched $f from $u"
      return 0
    fi
  done
  echo "build.sh: could not fetch $f" >&2
  exit 1
}

step() {  # step LOG COMMAND...: the command, its output in LOG; on failure,
          # LOG's last lines, so that a failed build says why in CI's log
  log=$1
  shift
  if ! "$@" > "$log" 2>&1; then
    echo "build.sh: failed in $(pwd): $* -- the last lines of $log:" >&2
    tail -n 60 "$log" >&2
    exit 1
  fi
}

echo "== the sources"
mkdir -p "$work/src"
cd "$work/src"
fetch gcc-4.9.4.tar.bz2 https://ftp.gnu.org/gnu/gcc/gcc-4.9.4/gcc-4.9.4.tar.bz2 \
  https://ftpmirror.gnu.org/gcc/gcc-4.9.4/gcc-4.9.4.tar.bz2
fetch binutils-2.28.tar.bz2 https://ftp.gnu.org/gnu/binutils/binutils-2.28.tar.bz2 \
  https://ftpmirror.gnu.org/binutils/binutils-2.28.tar.bz2
fetch newlib-2.2.0.tar.gz https://sourceware.org/pub/newlib/newlib-2.2.0.tar.gz
sha256sum gcc-4.9.4.tar.bz2 binutils-2.28.tar.bz2 newlib-2.2.0.tar.gz
sha256sum -c "$here/sources.sha256"

echo "== NXP's patches, from $repo at $commit"
git -c init.defaultBranch=main init -q patches
git -C patches fetch -q --depth=1 "$repo" "$commit"
git -c advice.detachedHead=false -C patches checkout -q FETCH_HEAD
(cd patches/patch && sha256sum -c --quiet "$here/patches.sha256")
echo "$(wc -l < "$here/patches.sha256") patches, each as pinned"

for t in gcc-4.9.4.tar.bz2 binutils-2.28.tar.bz2 newlib-2.2.0.tar.gz; do
  tar -xf "$t"
done

apply() {   # PROJECT DIR: the pinned patches for PROJECT, in order, to DIR
  n=0
  held=""
  for p in $(awk '{ print $2 }' "$here/patches.sha256" | grep "^$1\\." | sort); do
    n=$((n + 1))
    if ! (cd "$2" && patch -p1 -s --batch --forward < "$work/src/patches/patch/$p") > "$work/patch.log" 2>&1; then
      cat "$work/patch.log"
      rejects=$(cd "$2" && find . -name '*.rej' | sort)
      outside=$(printf '%s\n' "$rejects" | grep -v '^\./gcc/testsuite/' | grep -v '^$' || true)
      if [ -z "$rejects" ] || [ -n "$outside" ]; then
        echo "build.sh: $p does not apply to $2" >&2
        exit 1
      fi
      echo "$p: hunks rejected, in GCC's testsuite only:" $rejects
      (cd "$2" && find . -name '*.rej' -delete)
      held="$held $p"
    fi
  done
  echo "$2: $n patches applied in order${held:+; hunks in GCC's testsuite rejected:$held}"
}
apply bin binutils-2.28
apply gcc gcc-4.9.4
apply newlib newlib-2.2.0

PATH=$prefix/bin:$PATH
export PATH

echo "== binutils"
mkdir -p "$work/build-binutils" && cd "$work/build-binutils"
step configure.log env CFLAGS="-O2 -fcommon" "$work/src/binutils-2.28/configure" \
  --target="$target" --prefix="$prefix" --disable-nls --disable-werror MAKEINFO=true
step make.log make -j"$jobs" MAKEINFO=true
step install.log make install-strip MAKEINFO=true

echo "== GCC, its compiler"
mkdir -p "$work/build-gcc" && cd "$work/build-gcc"
step configure.log env CFLAGS="-O2 -fcommon" CXXFLAGS="-O2 -std=gnu++98" \
  "$work/src/gcc-4.9.4/configure" --target="$target" --prefix="$prefix" \
  --with-cpu=e200z0 --enable-languages=c --with-newlib --with-headers=yes \
  --disable-shared --disable-threads --disable-decimal-float --with-gnu-as \
  --with-gnu-ld --disable-libstdcxx-pch --disable-libssp --disable-libmudflap \
  --disable-nls --disable-multilib --disable-lto --without-isl --without-cloog \
  MAKEINFO=true
step make-gcc.log make -j"$jobs" all-gcc MAKEINFO=true
step install-gcc.log make install-strip-gcc MAKEINFO=true

echo "== newlib"
mkdir -p "$work/build-newlib" && cd "$work/build-newlib"
step configure.log "$work/src/newlib-2.2.0/configure" --target="$target" \
  --prefix="$prefix" --enable-newlib-io-long-long --disable-newlib-multithread \
  --disable-nls --enable-newlib-register-fini --disable-newlib-supplied-syscalls \
  CFLAGS_FOR_TARGET="-Os -g -ffunction-sections -fdata-sections" MAKEINFO=true
step make.log make -j"$jobs" MAKEINFO=true
step install.log make install MAKEINFO=true

echo "== GCC, the rest: libgcc"
cd "$work/build-gcc"
step make.log make -j"$jobs" all MAKEINFO=true
step install.log make install-strip MAKEINFO=true

echo "== installed in $prefix/bin:"
ls "$prefix/bin"
"$prefix/bin/$target-gcc" --version | head -1
du -sh "$prefix"
