#!/bin/sh
# tools/tricore/build-toolchain.sh BINUTILS GCC NEWLIB PREFIX -- the
# community's GCC for TriCore (github.com/NoMore201/tricore-gcc-toolchain,
# its tag 13.4.1, under the GPL), built from the three commits its
# submodules pin there (VERIFY-308):
#
#   BINUTILS  github.com/NoMore201/tricore-binutils-gdb   binutils 2.40.50,
#             with HighTec's TriCore port: the assembler, the linker
#   GCC       github.com/NoMore201/tricore-gcc            GCC 13.4.1, with
#             the TriCore port: the C compiler, libgcc, libatomic
#   NEWLIB    github.com/EEESlab/tricore-newlib-cygwin    newlib 4.2.0, and
#             libgloss's TriCore libos, its system calls
#
# Each is fetched at its commit alone (git fetch --depth 1), checked to be
# that commit, and built in the current directory, as the toolchain's
# Makefile.in builds them: binutils; GCC's compiler; newlib, with the
# toolchain's CFLAGS_FOR_TARGET; GCC again, with libgcc and libatomic,
# against newlib's headers. Then installed into PREFIX: tricore-elf-gcc
# and the rest in PREFIX/bin, with crt0, memory.x and newlib for each
# multilib. Not as Makefile.in does:
#   - C only: no C++, which the tests do not use;
#   - Ubuntu's GMP, MPFR and MPC (libgmp-dev, libmpfr-dev, libmpc-dev),
#     signed by Ubuntu's archive, in place of the tarballs Makefile.in
#     downloads; no ISL, which only -floop options use;
#   - the target libraries without -g, which -g does not change;
#   - the multilibs of the two cores the tests run on, TriCore 1.6.1 and
#     1.6.2 (mtc161, mtc162) and the default, by MULTILIB_OPTIONS on
#     make's command line, in place of the 40-odd of t-tricore; the
#     libraries of those two are built as Makefile.in builds them;
#   - no NLS, and no QEMU: Ubuntu's runs the tests (tricore.py).
set -eu

if [ "$#" -ne 4 ]; then
  echo "usage: build-toolchain.sh BINUTILS GCC NEWLIB PREFIX (three commits, an install directory)" >&2
  exit 2
fi
binutils_commit=$1
gcc_commit=$2
newlib_commit=$3
prefix=$4
jobs=$(nproc 2>/dev/null || echo 2)
work=$(pwd)

step() {  # step LOG COMMAND...: the command, its output in LOG; on failure,
          # LOG's last lines, so that a failed build says why in CI's log
  log=$1
  shift
  if ! "$@" > "$log" 2>&1; then
    echo "build-toolchain.sh: failed in $(pwd): $* -- the last lines of $log:" >&2
    tail -n 60 "$log" >&2
    exit 1
  fi
}

fetch() {  # fetch URL COMMIT DIR: the commit alone, checked out in DIR
  url=$1 commit=$2 dir=$3
  case "$commit" in
    *[!0-9a-f]*|'') echo "build-toolchain.sh: $commit is not a commit" >&2; exit 2 ;;
  esac
  if [ "${#commit}" -ne 40 ]; then
    echo "build-toolchain.sh: $commit is not a full commit (40 hex digits)" >&2
    exit 2
  fi
  echo "== fetching $url at $commit"
  rm -rf "$dir"
  git init -q "$dir"
  git -C "$dir" fetch -q --depth 1 "$url" "$commit"
  git -C "$dir" -c advice.detachedHead=false checkout -q FETCH_HEAD
  head=$(git -C "$dir" rev-parse HEAD)
  if [ "$head" != "$commit" ]; then
    echo "build-toolchain.sh: $url gave $head, not $commit" >&2
    exit 1
  fi
}

fetch https://github.com/NoMore201/tricore-binutils-gdb.git "$binutils_commit" "$work/src-binutils"
fetch https://github.com/NoMore201/tricore-gcc.git "$gcc_commit" "$work/src-gcc"
fetch https://github.com/EEESlab/tricore-newlib-cygwin.git "$newlib_commit" "$work/src-newlib"

PATH=$prefix/bin:$PATH
export PATH

multimake() {  # make, for GCC: the two cores' multilibs and the default;
               # t-tricore's MULTILIB_MATCHES still map each -mcpu device
               # to its core's
  make MAKEINFO=true "MULTILIB_OPTIONS=mtc161/mtc162" "MULTILIB_DIRNAMES=tc161 tc162" \
    "MULTILIB_EXCEPTIONS=" "$@"
}

# MAKEINFO=true: no manual is built (a checkout has none built).
echo "== binutils"
mkdir -p "$work/build-binutils" && cd "$work/build-binutils"
step configure.log "$work/src-binutils/configure" --target=tricore-elf \
  --enable-targets=mcs-elf --program-prefix=tricore-elf- --prefix="$prefix" \
  --disable-shared --disable-nls --disable-werror --disable-gdb --disable-gdbserver \
  --disable-sim --disable-gprofng --disable-newlib --disable-libgloss \
  --enable-checking=release MAKEINFO=true
step make.log make -j"$jobs" MAKEINFO=true
step install.log make install-strip MAKEINFO=true

# Both of GCC's configurations, as Makefile.in's stages have them, but C.
gcc_configure() {
  "$work/src-gcc/configure" --target=tricore-elf --prefix="$prefix" \
    --with-pkgversion=tricore-gcc-toolchain --enable-lib32 --disable-lib64 \
    --enable-languages=c --enable-c99 --enable-long-long --enable-checking \
    --disable-nls --enable-static --enable-libatomic --disable-threads \
    --disable-shared --with-headers=yes --with-newlib=yes --with-gnu-as --with-gnu-ld \
    --disable-libssp --disable-test-suite --without-isl \
    CFLAGS_FOR_TARGET='-O2' MAKEINFO=true
}

echo "== GCC's compiler"
mkdir -p "$work/build-gcc-stage1" && cd "$work/build-gcc-stage1"
step configure.log gcc_configure
step make.log multimake -j"$jobs" all-gcc
step install.log multimake install-strip-gcc
echo "multilibs:"
tricore-elf-gcc -print-multi-lib

echo "== newlib and libgloss"
mkdir -p "$work/build-newlib" && cd "$work/build-newlib"
step configure.log "$work/src-newlib/configure" --target=tricore-elf --prefix="$prefix" \
  --disable-nls \
  CFLAGS_FOR_TARGET='-O2 -ffunction-sections -mfast-div -fno-common' MAKEINFO=true
step make.log make -j"$jobs" MAKEINFO=true
step install.log make install MAKEINFO=true

echo "== GCC, with libgcc and libatomic, against newlib"
mkdir -p "$work/build-gcc-stage2" && cd "$work/build-gcc-stage2"
step configure.log gcc_configure
step make.log multimake -j"$jobs" all
step install.log multimake install-strip

echo "== installed in $prefix/bin:"
ls "$prefix/bin"
tricore-elf-gcc --version | head -n 1
echo "multilibs:"
tricore-elf-gcc -print-multi-lib
