#!/bin/sh
# tools/e5500/build.sh PREFIX [SRC] -- a toolchain for 64-bit big-endian
# PowerPC Linux whose code is the e5500's, the core of BAE's RAD5545 as
# NXP designed it, powerpc64-e5500-linux-gnu, built from the release
# tarballs that Ubuntu's source packages ship, and the kernel's headers
# that Ubuntu ships for 64-bit PowerPC (VERIFY-268):
#
#   binutils-source             binutils 2.42   the assembler, the linker
#   gcc-13-source               GCC 13.3.0      the C compiler, libgcc
#   glibc-source                glibc 2.39      the C library
#   linux-libc-dev-ppc64-cross  Linux 6.8       the kernel's headers
#
# Ubuntu's own toolchain for the target, powerpc64-linux-gnu, compiles for
# POWER7, and its glibc does not run on an e5500, which has no AltiVec:
# its loader stops at an AltiVec instruction (VERIFY-267). Here GCC's
# processor is the e5500 (--with-cpu=e5500), in both stages, so that
# glibc and libgcc, which GCC compiles, are the e5500's code too, and
# every program GCC compiles, unless told otherwise. The ABI is Ubuntu's
# for the target: ELF V1, and a 128-bit long double, IBM's double-double
# (--with-long-double-128), which glibc requires there. 64-bit only: no
# 32-bit libraries (--disable-multilib), glibc's in the sysroot's lib64,
# as at Ubuntu's. Not Ubuntu's own defaults, which GCC as released has
# not: no PIE, no _FORTIFY_SOURCE, no stack protector. The kernel's
# headers are copied as linux-libc-dev-ppc64-cross installs them.
#
# SRC (default /usr/src) is where the packages put the tarballs. Ubuntu's
# own patches to them are not applied: the tarballs are the projects'
# releases, as for tools/armeb/build.sh, whose steps these are. Each
# package is signed by Ubuntu's archive, so nothing is downloaded from
# elsewhere. Built in the usual order: binutils; GCC with C only and no C
# library, its first stage; the kernel's headers; glibc, compiled by that
# GCC; GCC again, its second stage, against glibc, with libgcc shared too.
# The tarballs are unpacked and built in the current directory; the
# toolchain is installed into PREFIX, powerpc64-e5500-linux-gnu-gcc and
# the rest in PREFIX/bin, and the C library into the sysroot,
# PREFIX/powerpc64-e5500-linux-gnu/libc, in which qemu-ppc64 -L runs a
# program.
set -eu

target=powerpc64-e5500-linux-gnu
prefix=$1
src=${2:-/usr/src}
sysroot=$prefix/$target/libc
jobs=$(nproc 2>/dev/null || echo 2)
work=$(pwd)

one() {   # the one file or directory a pattern names, or an error
  # shellcheck disable=SC2086 # the pattern, expanded
  set -- $1
  if [ "$#" -ne 1 ] || [ ! -e "$1" ]; then
    echo "build.sh: expected one match, found: $*" >&2
    exit 1
  fi
  echo "$1"
}
binutils_tar=$(one "$src/binutils/binutils-*.tar.xz")
gcc_tar=$(one "$src/gcc-13/gcc-13.*.tar.xz")
glibc_tar=$(one "$src/glibc/glibc-*.tar.xz")

mkdir -p "$work/src"
for t in "$binutils_tar" "$gcc_tar" "$glibc_tar"; do
  echo "== unpacking $t"
  tar -xJf "$t" -C "$work/src"
done
binutils_src=$(one "$work/src/binutils-[0-9]*")
gcc_src=$(one "$work/src/gcc-13.*")
glibc_src=$(one "$work/src/glibc-[0-9]*")

PATH=$prefix/bin:$PATH
export PATH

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

# GCC's defaults, both stages: the e5500, a 128-bit long double, 64-bit only.
cpu="--with-cpu=e5500 --with-long-double-128 --disable-multilib"

# MAKEINFO=true, for binutils and GCC: their releases carry their manuals
# built, and none is rebuilt.
# The tools are installed stripped, and GCC without LTO, which the tests do
# not use: the toolchain is kept in the Actions cache.
echo "== binutils"
mkdir -p "$work/build-binutils" && cd "$work/build-binutils"
step configure.log "$binutils_src/configure" --target="$target" --prefix="$prefix" \
  --with-sysroot="$sysroot" --disable-nls --disable-werror --disable-gdb \
  --disable-sim --disable-gprofng MAKEINFO=true
step make.log make -j"$jobs" MAKEINFO=true
step install.log make install-strip MAKEINFO=true

echo "== GCC, its first stage: C only, no C library"
mkdir -p "$work/build-gcc1" && cd "$work/build-gcc1"
# shellcheck disable=SC2086 # $cpu is three options
step configure.log "$gcc_src/configure" --target="$target" --prefix="$prefix" \
  --with-sysroot="$sysroot" $cpu --enable-languages=c --with-newlib \
  --without-headers --disable-nls --disable-shared --disable-threads \
  --disable-libssp --disable-libquadmath --disable-libgomp \
  --disable-libatomic --disable-lto MAKEINFO=true
step make.log make -j"$jobs" all-gcc all-target-libgcc MAKEINFO=true
step install.log make install-strip-gcc install-target-libgcc MAKEINFO=true

echo "== the kernel's headers, from linux-libc-dev-ppc64-cross"
headers=/usr/powerpc64-linux-gnu/include
mkdir -p "$sysroot/usr/include"
n=0
for f in $(dpkg-query -L linux-libc-dev-ppc64-cross | grep "^$headers/.*\.h\$"); do
  rel=${f#"$headers"/}
  mkdir -p "$sysroot/usr/include/$(dirname "$rel")"
  cp "$f" "$sysroot/usr/include/$rel"
  n=$((n + 1))
done
echo "$n headers"
[ "$n" -gt 900 ] || { echo "build.sh: too few kernel headers: $n" >&2; exit 1; }

# CXX and MAKEINFO, as tools/armeb/build.sh gives them, for its reasons:
# CXX the target's C++ compiler, which there is none of, so that glibc
# builds no C++ with the build machine's; MAKEINFO=: so that its manual is
# neither built nor installed, its make given no MAKEINFO.
echo "== glibc"
mkdir -p "$work/build-glibc" && cd "$work/build-glibc"
step configure.log "$glibc_src/configure" --host="$target" \
  --build="$("$glibc_src/scripts/config.guess")" --prefix=/usr \
  --with-headers="$sysroot/usr/include" --disable-werror --disable-nscd \
  --disable-timezone-tools --disable-profile CXX="$target-g++" MAKEINFO=:
step make.log make -j"$jobs"
step install.log make install install_root="$sysroot"
# glibc's files are in lib64 and usr/lib64, and GCC's driver looks for
# them in lib/../lib64 and usr/lib/../lib64, which the kernel resolves
# only where lib and usr/lib exist: here they do, empty, as in Ubuntu's
# own sysroot for the target (VERIFY-268's first build stopped at its
# second stage, "cannot find crti.o").
mkdir -p "$sysroot/lib" "$sysroot/usr/lib"

echo "== GCC, its second stage: against glibc"
mkdir -p "$work/build-gcc2" && cd "$work/build-gcc2"
# shellcheck disable=SC2086 # $cpu is three options
step configure.log "$gcc_src/configure" --target="$target" --prefix="$prefix" \
  --with-sysroot="$sysroot" $cpu --enable-languages=c --disable-nls \
  --enable-shared --enable-threads=posix --disable-libssp \
  --disable-libquadmath --disable-libgomp --disable-libsanitizer \
  --disable-lto MAKEINFO=true
step make.log make -j"$jobs" MAKEINFO=true
step install.log make install-strip MAKEINFO=true

echo "== installed in $prefix/bin:"
ls "$prefix/bin"
echo "== the sysroot, $sysroot:"
ls "$sysroot" "$sysroot/lib64"
