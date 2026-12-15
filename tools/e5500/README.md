# The tests on the e5500, the RAD5545's core, under qemu-user: `e5500`

`2 · Platforms`' job `ppc64` runs the tests on 64-bit PowerPC Linux with
Ubuntu's cross toolchain, whose code is POWER7's. The job `e5500` runs
them at big-endian with the code of NXP's e5500 (VERIFY-268): the core
of BAE Systems' RAD5545, whose four RAD5500 cores are based on it,
64-bit, Power ISA 2.06, without AltiVec. The same four legs (Release and
Debug, each with `CANON_LIFETIME` off and `debug`), each test under
`qemu-ppc64 -cpu e5500`, QEMU's model of the core, which CTest runs as
at `ppc64`.

Ubuntu's C library for the target does not run on an e5500: built for
POWER7, its loader stops at an AltiVec instruction, which the e5500 has
not (VERIFY-267). But Ubuntu ships the sources. `build.sh` builds a
toolchain, `powerpc64-e5500-linux-gnu`, from the release tarballs of
three of Ubuntu's source packages, with the kernel's headers that Ubuntu
ships for 64-bit PowerPC, as `tools/armeb/build.sh` builds `armeb`'s:

| package | release | what it gives |
|---------|---------|---------------|
| `binutils-source` | binutils 2.42 | the assembler and the linker |
| `gcc-13-source` | GCC 13.3.0 | the C compiler and libgcc |
| `glibc-source` | glibc 2.39 | the C library, its dynamic linker among it |
| `linux-libc-dev-ppc64-cross` | Linux 6.8 | the kernel's headers |

Each package is checked against Ubuntu's signed index, as
`.github/actions/apt-install` installs it; nothing is fetched from
anywhere else. Ubuntu's own patches to the sources are not applied: the
tarballs are the projects' releases. The vendor field of the target's
name, `e5500`, keeps its tools apart from Ubuntu's `powerpc64-linux-gnu`
ones.

`build.sh PREFIX` builds in `armeb`'s order: binutils; GCC with C only
and no C library, its first stage; the kernel's headers; glibc, compiled
by that GCC; GCC again, its second stage, against glibc, with libgcc
shared too. GCC's processor is the e5500 (`--with-cpu=e5500`), at both
stages, so that glibc, its loader among it, and libgcc are the e5500's
code too, and every program it compiles. The ABI is Ubuntu's for the
target: ELF V1, where a pointer to a function is the address of its
descriptor, and a 128-bit `long double`, IBM's double-double
(`--with-long-double-128`), which glibc requires there. 64-bit only
(`--disable-multilib`), glibc in the sysroot's `lib64`, as at Ubuntu's.
The toolchain goes into PREFIX, `powerpc64-e5500-linux-gnu-gcc` and the
rest in `PREFIX/bin`, and the C library into the sysroot,
`PREFIX/powerpc64-e5500-linux-gnu/libc`, in which `qemu-ppc64 -L` runs a
program. GCC's driver looks for glibc's files in `usr/lib/../lib64`,
which resolves only where `usr/lib` exists: `build.sh` makes `lib` and
`usr/lib` in the sysroot, empty, as Ubuntu's own sysroot for the target
has them. On two CPUs it builds in 35 minutes (binutils in 2, GCC's
first stage in 12, glibc in 7, its second stage in 13), and takes 191
MB. The job keeps it in the Actions cache, its key the four packages'
versions and `build.sh`'s hash; a leg that misses it builds it.

**glibc on an e5500.** glibc chooses some of its functions when a
program starts (`memcpy`, `strlen` and others, by `ifunc`), by the
processor's capabilities as the kernel gives them, here QEMU: for its
e5500, 64-bit and an FPU (`AT_HWCAP` 0x48000000) and `isel` (`AT_HWCAP2`
0x08000000); no AltiVec, no VSX, no Power ISA 2.05 or 2.06. So it takes
its generic code, compiled for the e5500; its versions for POWER7 and
later are in the library, with AltiVec, VSX and `cmpb` instructions, and
are not called. The loader's AltiVec instructions, in `setjmp`,
`__longjmp` and the profiling resolver, run only where the capabilities
have AltiVec. The code GCC compiles for the e5500 uses `isel`, which the
970 and POWER5+ have not: on QEMU's models of them a program of it stops
there, and it runs on its e6500, POWER7, POWER8 and POWER9.

**What differs from `ppc64`'s big-endian legs, besides the processor.**
GCC as released has not Ubuntu's own defaults: here no `_FORTIFY_SOURCE`
and no stack protector. The two compilers' predefined macros, at
`-std=c99 -O2`, differ in those, in the processor's (POWER7's
`_ARCH_PWR4` to `_ARCH_PWR7` and `_ARCH_PPCSQ`, AltiVec's and VSX's, the
reciprocal estimates, and the IEEE `__float128` that VSX brings), and in
the digits that the floating constants are printed with, their values
the same: in nothing else. Each type has the same size and alignment at
both, `long double` IBM's double-double of 16 bytes, aligned to 16, and
plain `char` is unsigned (a probe, run on QEMU's e5500 here and with
Ubuntu's toolchain on its POWER9).

**The checks.** The binaries big-endian 64-bit PowerPC with the ELF V1
ABI (`file`); the compiler's processor the e5500 (`-Q --help=target`),
and neither `__ALTIVEC__` nor `__VSX__` defined; QEMU's processor the
e5500, by its processor version register, 0x80240020, which a probe
reads (`mfpvr`), as `big-endian-32` reads the 750's; no AltiVec or VSX
instruction in the tests' code (`objdump -d`); as at `ppc64`, the 64-bit
atomic of `lifetime.h` lock-free (`ldarx`), so that no test is linked
with libatomic and `lifetime_test` holds `ldarx`. A notice per leg. A
control: a program of one AltiVec instruction, `vxor`, stops with SIGILL
on QEMU's e5500 and runs on its POWER9, with the same C library.

**Here.** On Ubuntu 24.04, with the job's packages installed (the four
above; GMP, MPFR and MPC's headers, `libgmp-dev`, `libmpfr-dev` and
`libmpc-dev`, which GCC's build needs; `flex`, `bison` and `gawk`, the
last two glibc's; and `qemu-user`):

```sh
mkdir build-toolchain && cd build-toolchain
sh ../tools/e5500/build.sh "$HOME/gcc-toolchain/powerpc64-e5500-linux-gnu"
cd ..
T=$HOME/gcc-toolchain/powerpc64-e5500-linux-gnu
cmake -B build-e5500 -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=ppc64 \
  "-DCMAKE_C_COMPILER=$T/bin/powerpc64-e5500-linux-gnu-gcc" \
  "-DCMAKE_CROSSCOMPILING_EMULATOR=qemu-ppc64;-cpu;e5500;-L;$T/powerpc64-e5500-linux-gnu/libc"
cmake --build build-e5500 -j
(cd build-e5500 && ctest --output-on-failure)
```

`build.sh` finds the tarballs where the packages install them, in
`/usr/src`, or in a folder given as its second argument.
