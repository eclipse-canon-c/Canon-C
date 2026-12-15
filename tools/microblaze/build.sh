#!/bin/sh
# tools/microblaze/build.sh TARGET PREFIX [SRC] -- a toolchain for Linux on
# Xilinx's MicroBlaze, the soft core of Xilinx's FPGAs, space-grade ones
# among them (VERIFY-269). TARGET is microblaze-linux-gnu, big-endian, or
# microblazeel-linux-gnu, little-endian. Built from the release tarballs
# that Ubuntu's source packages ship, as tools/armeb/build.sh builds
# armeb's and tools/e5500/build.sh the e5500's:
#
#   binutils-source     binutils 2.42   the assembler, the linker
#   gcc-13-source       GCC 13.3.0      the C compiler, libgcc, libatomic
#   glibc-source        glibc 2.39      the C library
#   linux-source-6.8.0  Linux 6.8       the kernel's headers, made here
#
# Ubuntu ships no compiler for MicroBlaze, and no kernel headers for it:
# they are made from Ubuntu's kernel source (make ARCH=microblaze headers),
# as linux-libc-dev makes them for the architectures it has. GCC's
# defaults are GCC's own for MicroBlaze, its smallest core: no hardware
# multiplier, divider, barrel shifter or FPU (soft-float), so that glibc
# and libgcc, which GCC compiles, run on any MicroBlaze with an MMU, as
# Linux needs. Not Ubuntu's own defaults, which GCC as released has not:
# no PIE, no _FORTIFY_SOURCE, no stack protector. No multilibs.
#
# SRC (default /usr/src) is where the packages put the tarballs. Ubuntu's
# own patches to them are not applied: the tarballs are the projects'
# releases, and the kernel's Ubuntu's. Each package is signed by Ubuntu's
# archive, so nothing is downloaded from elsewhere. Built in the usual
# order: binutils; GCC with C only and no C library, its first stage; the
# kernel's headers; glibc, compiled by that GCC; GCC again, its second
# stage, against glibc, with libgcc shared too, and libatomic, which the
# 64-bit atomics of a 32-bit core call. The tarballs are unpacked and
# built in the current directory; the toolchain is installed into PREFIX,
# TARGET-gcc and the rest in PREFIX/bin, and the C library into the
# sysroot, PREFIX/TARGET/libc, in which qemu-microblaze -L (or
# qemu-microblazeel -L) runs a program.
set -eu

target=$1
prefix=$2
src=${3:-/usr/src}
case $target in
  microblaze-linux-gnu | microblazeel-linux-gnu) ;;
  *) echo "build.sh: TARGET is microblaze-linux-gnu or microblazeel-linux-gnu, not $target" >&2; exit 1 ;;
esac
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
linux_tar=$(one "$src/linux-source-*/linux-source-*.tar.bz2")

mkdir -p "$work/src"
for t in "$binutils_tar" "$gcc_tar" "$glibc_tar"; do
  echo "== unpacking $t"
  tar -xJf "$t" -C "$work/src"
done
echo "== unpacking $linux_tar"
tar -xjf "$linux_tar" -C "$work/src"
binutils_src=$(one "$work/src/binutils-[0-9]*")
gcc_src=$(one "$work/src/gcc-13.*")
glibc_src=$(one "$work/src/glibc-[0-9]*")
linux_src=$(one "$work/src/linux-source-*")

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
step configure.log "$gcc_src/configure" --target="$target" --prefix="$prefix" \
  --with-sysroot="$sysroot" --disable-multilib --enable-languages=c \
  --with-newlib --without-headers --disable-nls --disable-shared \
  --disable-threads --disable-libssp --disable-libquadmath \
  --disable-libgomp --disable-libatomic --disable-lto MAKEINFO=true
step make.log make -j"$jobs" all-gcc all-target-libgcc MAKEINFO=true
step install.log make install-strip-gcc install-target-libgcc MAKEINFO=true

# The kernel's headers for MicroBlaze, made by the kernel's own build
# (make headers, which needs no compiler for the target), and copied from
# its usr/include as linux-libc-dev installs them.
echo "== the kernel's headers, made from linux-source for MicroBlaze"
cd "$linux_src"
step headers.log make ARCH=microblaze headers
mkdir -p "$sysroot/usr/include"
n=0
for f in $(cd usr/include && find . -name '*.h' | sort); do
  mkdir -p "$sysroot/usr/include/$(dirname "$f")"
  cp "usr/include/$f" "$sysroot/usr/include/$f"
  n=$((n + 1))
done
echo "$n headers"
[ "$n" -gt 900 ] || { echo "build.sh: too few kernel headers: $n" >&2; exit 1; }
# The kernel's source, 2 GB unpacked, is no longer needed: its room goes
# to glibc's and GCC's builds.
cd "$work"
rm -rf "$linux_src"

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

echo "== GCC, its second stage: against glibc"
mkdir -p "$work/build-gcc2" && cd "$work/build-gcc2"
step configure.log "$gcc_src/configure" --target="$target" --prefix="$prefix" \
  --with-sysroot="$sysroot" --disable-multilib --enable-languages=c \
  --disable-nls --enable-shared --enable-threads=posix --disable-libssp \
  --disable-libquadmath --disable-libgomp --disable-libsanitizer \
  --disable-lto MAKEINFO=true
step make.log make -j"$jobs" MAKEINFO=true
step install.log make install-strip MAKEINFO=true
# GCC's own shared libraries, libgcc_s and libatomic, installed beside its
# tools, go where a program finds them when it runs: into the sysroot's
# lib, beside glibc's, as Ubuntu's cross packages put them (its
# /usr/powerpc-linux-gnu/lib holds libatomic.so.1 and libgcc_s.so.1). A
# test that calls a 64-bit atomic needs libatomic.so.1 (VERIFY-269's first
# run of the tests found none).
cp -P "$prefix/$target/lib/"libgcc_s.so.1 "$prefix/$target/lib/"libatomic.so.1* "$sysroot/lib/"

echo "== installed in $prefix/bin:"
ls "$prefix/bin"
echo "== the sysroot, $sysroot:"
ls "$sysroot" "$sysroot/lib"
