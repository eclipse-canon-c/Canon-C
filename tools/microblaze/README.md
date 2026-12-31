# The tests on MicroBlaze, under qemu-user: `microblaze`

MicroBlaze is Xilinx's soft processor, which a design puts in the
fabric of an FPGA, space-grade Xilinx FPGAs among them: a 32-bit RISC
core, configured per design with or without a barrel shifter, a
multiplier, a divider and an FPU, big-endian on its first bus (PLB) and
little-endian on AXI, today's. `2 · Platforms`' job `microblaze` runs
the tests on it at both byte orders (VERIFY-269): Release and Debug,
each with `CANON_LIFETIME` off and `debug`, each test under
`qemu-microblaze` or `qemu-microblazeel`, which CTest runs.

Ubuntu has no compiler for MicroBlaze, and no kernel headers for it. But
it ships the sources. `build.sh TARGET PREFIX` builds a toolchain,
`microblaze-linux-gnu` (big-endian) or `microblazeel-linux-gnu`
(little-endian), from the release tarballs of Ubuntu's source packages,
as `tools/armeb/build.sh` builds `armeb`'s, and the kernel's headers made
from Ubuntu's kernel source:

| package | release | what it gives |
|---------|---------|---------------|
| `binutils-source` | binutils 2.42 | the assembler and the linker |
| `gcc-13-source` | GCC 13.3.0 | the C compiler, libgcc and libatomic |
| `glibc-source` | glibc 2.39 | the C library, its dynamic linker among it |
| `linux-source-6.8.0` | Linux 6.8 | the kernel's headers, which `make ARCH=microblaze headers` makes |

Each package is checked against Ubuntu's signed index, as
`.github/actions/apt-install` installs it; nothing is fetched from
anywhere else. Ubuntu's own patches to the tarballs are not applied:
they are the projects' releases, and the kernel Ubuntu's. The kernel's
source, 358 MB, is installed only when the toolchain is built.

`build.sh` builds in `armeb`'s order: binutils; GCC with C only and no C
library, its first stage; the kernel's headers; glibc, compiled by that
GCC; GCC again, its second stage, against glibc, with libgcc shared too,
and libatomic. GCC's defaults are GCC's own: its smallest MicroBlaze
(`-mcpu=v4.00.a`, `-mxl-soft-mul`, `-mxl-soft-div`, `-msoft-float`, no
barrel shifter or pattern compare), so that glibc, libgcc and libatomic,
which it compiles, are that core's code too, and every program it
compiles. Not Ubuntu's own defaults, which GCC as released has not: no
PIE, no `_FORTIFY_SOURCE`, no stack protector, no `--as-needed`, so that
each test is linked with the libatomic CMake names, and no
`_TIME_BITS=64`, so that `time_t` has 32 bits. The toolchain goes into
PREFIX, `TARGET-gcc` and the rest in `PREFIX/bin`, the C library into
the sysroot, `PREFIX/TARGET/libc`, and GCC's shared libraries,
`libgcc_s` and `libatomic`, into the sysroot's `lib` too, beside
glibc's, where a program finds them, as Ubuntu's cross packages put
them. On two CPUs each builds in about 30 minutes (binutils in 2, GCC's
first stage in 10 to 13, the kernel's headers in a minute, most of it
unpacking, glibc in 5, its second stage in 10 or 11), and takes 162 MB.
The job keeps each toolchain in the Actions cache, its key the four
packages' versions and `build.sh`'s hash; a leg that misses it builds
it.

**QEMU's MicroBlaze as the smallest core.** QEMU's MicroBlaze has every
option by default. The job configures it as GCC's smallest core
(`-cpu microblaze,use-barrel=off,use-div=off,use-hw-mul=0,use-fpu=0,use-pcmp-instr=off,use-msr-instr=off,ill-opcode-exception=on`),
and with the exception a real MicroBlaze raises for an instruction it
has not, which ends the program under QEMU's user mode: without it, as
on a core built without that exception, QEMU runs a missing barrel shift
as giving 0, a missing multiply as giving 1 and a missing divide as
giving its dividend. A program reads the processor version registers
(`mfs`): PVR0 0x87802400, its bits for the barrel shifter, divider,
multiplier and FPU clear, and PVR2's for that exception set
(0xf0000011); QEMU's default answers 0xff802400. A control: a program
compiled with `-mxl-barrel-shift` stops there, and runs on QEMU's
default.

**The types.** `int`, `long` and pointers have 32 bits; `char` is
signed; `long double` is `double`, 64 bits; a `uint64_t`, a `double` or
a `long double` in a struct is aligned to 4; `time_t` and `off_t` have
32 bits, glibc's default without `_TIME_BITS=64`; and GCC's 64-bit
atomics are not lock-free (`__GCC_ATOMIC_LLONG_LOCK_FREE` 1): they call
libatomic, as at 32-bit PowerPC (a probe, run on QEMU's smallest
MicroBlaze at both byte orders).

**The checks.** The binaries MicroBlaze's, at the leg's byte order
(`file`); the compiler's defaults the smallest core's
(`-Q --help=target`); QEMU's processor as above; the tests that call
libatomic's 64-bit atomics, a 32-bit MicroBlaze having none of its own,
`lifetime_test` among them. A notice per leg.

**GCC's 64-bit remainder is wrong on MicroBlaze** (VERIFY-404). `a % b`
of two `long long` calls libgcc's `__moddi3`, which GCC writes in
assembly for this processor (`libgcc/config/microblaze/moddi3.S`, the
same in GCC 13.3 and 14.2):

- it takes the first word of each argument for the high half, as only
  big-endian has it;
- the remainder gets no sign, so that `-7 % 2` is not -1;
- of a negative divisor it turns the low half only;
- for a dividend of 0 it sets no result, and the caller reads what the
  registers held before;
- where the dividend's first word is 0x80000000 and the other 0, which is
  `INT64_MIN` at big-endian and 2^31 at little-endian, it looks for a bit
  that it has just shifted out, and never returns.

The remainder of two `unsigned long long` is right: that function is
GCC's common one, in C. So `checked_mod_i64` divides without the signs
here, and gives the remainder its sign after. (`a - (a / b) * b` would
not help: GCC knows it for `a % b`, and calls `__moddi3` again.) A step
of the job prints two of the compiler's own answers, and fails on the day
that both are right, when those lines can go. A patch that names the same
faults went to GCC in October 2026, and its development version has it since
November; the compilers released before, 16.2 the last, do not.

**Here.** On Ubuntu 24.04, with the job's packages installed (the four
above; GMP, MPFR and MPC's headers, `libgmp-dev`, `libmpfr-dev` and
`libmpc-dev`, which GCC's build needs; `flex`, `bison` and `gawk`, the
last two glibc's; and `qemu-user`):

```sh
mkdir build-toolchain && cd build-toolchain
sh ../tools/microblaze/build.sh microblazeel-linux-gnu "$HOME/gcc-toolchain/microblazeel-linux-gnu"
cd ..
T=$HOME/gcc-toolchain/microblazeel-linux-gnu
cmake -B build-microblazeel -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=microblaze \
  "-DCMAKE_C_COMPILER=$T/bin/microblazeel-linux-gnu-gcc" \
  "-DCMAKE_CROSSCOMPILING_EMULATOR=qemu-microblazeel;-cpu;microblaze,use-barrel=off,use-div=off,use-hw-mul=0,use-fpu=0,use-pcmp-instr=off,use-msr-instr=off,ill-opcode-exception=on;-L;$T/microblazeel-linux-gnu/libc"
cmake --build build-microblazeel -j
(cd build-microblazeel && ctest --output-on-failure)
```

For big-endian, `microblaze-linux-gnu` and `qemu-microblaze`. `build.sh`
finds the tarballs where the packages install them, in `/usr/src`, or in
a folder given as its third argument.
