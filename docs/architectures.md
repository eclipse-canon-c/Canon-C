# Architectures

Which processor architectures Canon-C is checked on, and how strongly. There
are three kinds of evidence, from running code to proof:

- **Tested on**: the test suite is built for the architecture and run there,
  natively or under an emulator.
- **Compiled for**: the headers, and where stated the tests, are compiled
  for the architecture with the project's warning flags; nothing runs.
- **Proved at**: Frama-C/WP proves the units at a machine model of the
  architecture (its type sizes, alignments and byte order), and Eva runs the
  programs of `tools/eva/` there.

Each entry names the CI job that shows it. An entry marked *planned* is on
the project's list and shows nothing yet; it moves into its table when its
job runs. An architecture that waits only for a compiler CI can use is
planned too, and listed under "Waiting for a compiler" with what holds it
back. This file is the one place these facts are kept; the README points
here for them.

## Tested on

| architecture | system, C library | compilers | job |
|--------------|-------------------|-----------|-----|
| x86-64 | Linux, glibc | GCC, Clang | `build` (`ci.yml`), with sanitizers, Valgrind and fuzzing in their own jobs |
| x86-64 | Linux, musl (Alpine) | GCC | `musl` (`platforms.yml`) |
| x86-64 | Linux, glibc | TinyCC 0.9.27 (Ubuntu's tcc) | `tcc` (`platforms.yml`), since VERIFY-263: a C99 compiler without `__GNUC__`, so every header's portable branch, `checked.h`'s and `bits.h`'s fallbacks and, at `CANON_LIFETIME=debug`, `lifetime.h`'s level 4; no optimiser; Release and Debug, each also at `CANON_LIFETIME=debug` |
| x86-64 | Windows | MSVC; Clang with MSVC's command line and C library (since VERIFY-349); MinGW-w64 GCC | `build`, `clang-cl`, `mingw` (`ci.yml`) |
| x86-64 | Windows under Cygwin: its C library, newlib's, in `cygwin1.dll` | Cygwin's GCC | `cygwin` (`ci.yml`), since VERIFY-126: LP64, where Windows' other compilers are LLP64, with Windows' 16-bit `wchar_t` and x64 calling convention; no `_WIN32`, so that the tests take their POSIX branches; the baseline of CompCert's `x86_64-cygwin` |
| x86-64 | FreeBSD 15.1, its own C library | FreeBSD's Clang | `freebsd` (`ci.yml`), since VERIFY-133: FreeBSD's own VM image under QEMU and KVM on the Ubuntu runner, GitHub having no BSD runner; LP64, as Linux; the baseline of CompCert's `x86_64-bsd` |
| x86-64 | Linux, glibc | CompCert 3.18 | `compcert` (`analysis.yml`), informational: its result blocks nothing; since VERIFY-144 under four configurations: the three flags the other CompCert jobs set, none of them, `CANON_NO_GNU_EXTENSIONS` alone, and the two `FORCE_FALLBACK` flags alone |
| 32-bit Arm, AArch64, PowerPC 32, x86 and RISC-V 64 | Linux, glibc | CompCert 3.18, built for each with Ubuntu's cross toolchain; at AArch64 also natively, on GitHub's arm64 runner | `compcert-targets` (`analysis.yml`), the tests under qemu-user, natively at x86: 63 of 63 at each, at 32-bit Arm with `-U__REDIRECT -U__REDIRECT_NTH` (below), each target held to that (VERIFY-115, VERIFY-311). At AArch64 also natively since VERIFY-150, on an Arm processor: 62 of 63 run, held to that since VERIFY-151, `diag_test` stopping with a bus error, CompCert 3.18's prelude storing through a stack pointer 8 mod 16 in its `main` (CompCert's issue #614, fixed on its master by #617 after the release); QEMU's user mode leaves that check out, for speed, and runs it (VERIFY-149, VERIFY-150); informational, as `compcert` |
| 32-bit Arm, bare metal: ARMv7-A (Cortex-A9; the hard-float ABI, and the base ABI), ARMv7-R (Cortex-R5F; and on the Cortex-R52, Armv8-R's 32-bit state, CompCert's Armv7-R code, since VERIFY-203), ARMv7-M (Cortex-M7, double-precision FPU), ARMv6 (ARM1176) | bare metal: picolibc 1.8.6 | CompCert 3.18 (`arm-eabihf`, `arm-eabi`, `armv7r-eabihf`, `armv7m-eabihf`, `armv6-eabihf`), Ubuntu's `arm-none-eabi` GCC preprocessing, assembling and linking for it | `compcert-bare` (`analysis.yml`), on QEMU's models of the cores through semihosting: 57 of the 63 tests at each, held to that (VERIFY-117, VERIFY-311, VERIFY-317); at the Cortex-R52, `armv7r-eabihf` built again with the R52's flags for GCC, the tests at EL2, where the core starts, 57 of 63 too (55 of 61 measured by VERIFY-203's run, held since VERIFY-204); not `lifetime_token_test`, `stopwatch_test`, `impl_defined_test` and `file_test`, for what picolibc on bare metal does not give, nor `compare_test` and `parse_test`, whose `<math.h>` CompCert does not take (below); informational, as `compcert` |
| PowerPC 32, big-endian, bare metal: the embedded ABI, with the FPU | bare metal: newlib 4.4 | CompCert 3.18 (`ppc-eabi`), the `powerpc` job's toolchain preprocessing, assembling and linking for it | `compcert-ppc` (`analysis.yml`), under psim, GDB 15.1's PowerPC simulator, each test linked as `powerpc` links its tests at `ppc` (below): 58 of 63 run, held to that (VERIFY-120, VERIFY-311, VERIFY-317): not built, `lifetime_token_test` and `stopwatch_test`, which use what newlib gives only with `_POSIX_BARRIERS` and `_POSIX_TIMERS`, and `impl_defined_test` and `file_test`, psim's system calls having no `link`, which `rename()` needs; `stringbuf_test` failing, its `%ls` on big-endian data, as at `powerpc`; newlib's `__func__` undone for ccomp (below); informational, as `compcert` |
| 32-bit Arm, big-endian (Armv7-A, hard float) | Linux, glibc 2.39 | CompCert 3.18 (`armeb-linux`), the `armeb` job's toolchain preprocessing, assembling and linking for it | `compcert-armeb` (`analysis.yml`), under qemu-user in that toolchain's sysroot, each binary checked BE8: 63 of 63 run, held to that (VERIFY-122, VERIFY-311); configure's `__REDIRECT` left as it is, this GCC not defining `_TIME_BITS=64` (below); informational, as `compcert` |
| AArch64 (Apple silicon) and x86-64 | macOS | CompCert 3.18 (`aarch64-macos`, `x86_64-macos`), built on each runner, Apple's cc preprocessing, assembling and linking for it | `compcert-macos` (`analysis.yml`), on `macos-latest` and `macos-15-intel`, the tests run natively, Apple Clang's on the same runners their baseline: 62 of 63 run at each, held to that (VERIFY-125, VERIFY-311, VERIFY-317): `lifetime_token_test` needs POSIX barriers, which macOS does not have, so that no compiler builds it there; at `aarch64-macos` under 3.18, 41, held since VERIFY-149: 21 stop with a bus error, CompCert 3.18's AArch64 prelude storing through a stack pointer 8 mod 16, as Apple's ABI makes the outgoing-argument area for a variadic call with one argument on the stack (CompCert's issue #614, fixed on its master by #617 after the release, VERIFY-148); each file given first a header of the job's own, for two things Apple's headers give a compiler without GNU C (below); informational, as `compcert` |
| x86-64 | Windows under Cygwin: newlib's C library, in `cygwin1.dll` | CompCert 3.18 (`x86_64-cygwin`; 3.17 until VERIFY-153), built under Cygwin on the runner, Cygwin's GCC preprocessing, assembling and linking for it | `compcert-cygwin` (`analysis.yml`), on `windows-latest`, the tests run natively, Cygwin's GCC's on the same runner their baseline (`cygwin`, `ci.yml`): 63 of 63 run, held to that (VERIFY-132, VERIFY-311); each file given first a header of the job's own, with the feature macro first, newlib's `<stdint.h>` read whole and its `__func__` undone (below); informational, as `compcert` |
| x86-64 | FreeBSD 15.1, its own C library | CompCert 3.18 (`x86_64-bsd`; 3.17 until VERIFY-155), built in FreeBSD on the runner, FreeBSD's cc preprocessing, assembling and linking for it | `compcert-bsd` (`analysis.yml`), since VERIFY-134, in FreeBSD's own image under QEMU and KVM on the Ubuntu runner, as `freebsd` (`ci.yml`) boots it, whose run of FreeBSD's Clang is the baseline; the tests run in FreeBSD: 63 of 63 run, held to that (VERIFY-137, VERIFY-311, VERIFY-317); each file given first a header of the job's own, FreeBSD's nullability qualifiers and lock annotations undone and `INFINITY` and `NAN` given glibc's forms (below), and a test that includes `<pthread.h>` linked with `-lpthread`; informational, as `compcert`; since VERIFY-145 also under the configurations GitHub issue #9 names, none of the three flags, `CANON_NO_GNU_EXTENSIONS` alone and the two `FORCE_FALLBACK` flags alone: 63 of 63 with the two `FORCE_FALLBACK` flags, 23 of 63 without them, CompCert refusing the builtins `checked.h` and `bits.h` call under Clang, held to that since VERIFY-146 |
| x86, 32-bit | FreeBSD 15.1, its own C library: 64-bit FreeBSD's 32-bit libraries | CompCert 3.18 (`x86_32-bsd`; 3.17 until VERIFY-155), built in FreeBSD on the runner, FreeBSD's cc preprocessing, assembling and linking for it at `-m32` | `compcert-bsd` (`analysis.yml`), since VERIFY-138, in the image of its `x86_64-bsd` leg, whose run of FreeBSD's Clang at `-m32`, `freebsd`'s `-m32` legs, is the baseline; the tests run in FreeBSD: 63 of 63 run, held to that (VERIFY-139, VERIFY-311); each file given first the job's header, which at i386 gives `size_t` as FreeBSD's headers do (below), and a test that includes `<pthread.h>` linked with `-lpthread`; informational, as `compcert` |
| x86, 32-bit | Linux, glibc | GCC (`-m32`) | `build-32bit` (`ci.yml`): `size_t` exactly 32 bits; Debug with ASan and UBSan since VERIFY-348 |
| x86, 32-bit | Windows | MSVC (`-A Win32`) | `win32` (`ci.yml`), since VERIFY-179: Windows' own 32-bit ABI, where a `uint64_t` or a `double` in a struct is aligned to 8, not to 4 as at i386 Linux and FreeBSD, with Windows' calling conventions; MSVC has no 64-bit bit-scan, popcount or interlocked-increment intrinsics there, so `bits.h` takes its portable code, the code the proofs cover, and `lifetime.h`'s ids a compare-and-swap loop; and its stack keeps 4 bytes, so a local array of hashmap slots, aligned at 8 by their 64-bit hash, may sit at 4, and `hashmap_init` counts 8 as 4 there (VERIFY-180) |
| x86, 32-bit | FreeBSD 15.1, its own C library: 64-bit FreeBSD's 32-bit libraries | FreeBSD's Clang (`-m32`) | `freebsd` (`ci.yml`), its `-m32` legs, since VERIFY-137, in the image of its x86-64 legs: FreeBSD 15 has no i386 release, and its amd64 image holds the 32-bit libraries, their development files and the 32-bit runtime linker; each test checked a 32-bit program for the i386; the baseline of CompCert's `x86_32-bsd` |
| AArch64 | Linux, glibc | GCC, Clang | `build-arm64` (`platforms.yml`), on GitHub's Arm runner, with sanitizers; `char` is unsigned there |
| AArch64 | macOS | Apple Clang | `build` and `lifetime-debug` (`ci.yml`), `macos-latest` is Apple silicon |
| AArch64 | Windows | MSVC (`-A ARM64`) | `win-arm64` (`ci.yml`), since VERIFY-265, on GitHub's Windows Arm runner: LLP64, as at x64, and `char` signed, unlike AArch64 Linux's; `bits.h`'s portable code, MSVC's intrinsics being taken at x64 only, and `lifetime.h`'s ids by `_InterlockedIncrement64` |
| x86-64 | macOS | Apple Clang | `build` and `lifetime-debug` (`ci.yml`), on `macos-15-intel`, GitHub's last Intel image, until it retires with macOS 15 in fall 2027 (VERIFY-123) |
| s390x, big-endian | Linux, glibc | GCC | `big-endian` (`platforms.yml`), under qemu-user |
| PowerPC 32, big-endian: the PowerPC 750, the RAD750's core | Linux, glibc 2.39 | GCC 13.3 (Ubuntu's `powerpc-linux-gnu`, `-mcpu=750`) | `big-endian-32` (`platforms.yml`), under qemu-user, on its model of the 750 (`-cpu 750`, QEMU's default, which ran the tests before), whose processor version register the job reads, 0x00080301, since VERIFY-267; compiled for the 750, which at Debug changes no byte of the tests' code and at Release schedules it for the 750; also with `CANON_LIFETIME=debug`; `char` is unsigned there, and the 64-bit atomic of `lifetime.h` is libatomic's |
| PowerPC 32, big-endian: the PowerPC 440 with its FPU (Book E, without AltiVec) | Linux, glibc 2.39 | GCC 13.3 (Ubuntu's `powerpc-linux-gnu`, `-mcpu=440fp`) | `older-linux` (`platforms.yml`), since VERIFY-447, under qemu-user on QEMU's 440EP (`-cpu 440ep`), also with `CANON_LIFETIME=debug`; a control checks that it refuses an AltiVec instruction, which QEMU's 7457 runs; the 64-bit atomic of `lifetime.h` through libatomic |
| PowerPC 64: big-endian with the ELF V1 ABI, where a pointer to a function is the address of its descriptor, and little-endian with ELF V2 | Linux, glibc 2.39 | GCC 13.3 (Ubuntu's `powerpc64-linux-gnu` and `powerpc64le-linux-gnu`, at their defaults, POWER7 and POWER9) | `ppc64` (`platforms.yml`), since VERIFY-264, under qemu-user, also with `CANON_LIFETIME=debug`; `char` is unsigned there, and the 64-bit atomic of `lifetime.h` inline (`ldarx`), with no libatomic |
| PowerPC 64, big-endian, ELF V1: the e5500, the RAD5545's core (Power ISA 2.06, without AltiVec) | Linux, glibc 2.39, built for the e5500 | GCC 13.3.0 (`--with-cpu=e5500`), with binutils 2.42 and glibc 2.39, built from Ubuntu's source packages (`tools/e5500/build.sh`) | `e5500` (`platforms.yml`, `tools/e5500/`), since VERIFY-268, under qemu-user's model of the e5500 (`-cpu e5500`), whose processor version register the job reads, 0x80240020, in the toolchain's sysroot, its C library and loader the e5500's code too; no AltiVec or VSX instruction in the tests' code, and QEMU's e5500 refusing one, which its POWER9 runs; also with `CANON_LIFETIME=debug`; `char` is unsigned there, and the 64-bit atomic of `lifetime.h` inline (`ldarx`) |
| MicroBlaze, 32-bit, big- and little-endian: Xilinx's soft core, at GCC's smallest configuration (no barrel shifter, multiplier, divider or FPU) | Linux, glibc 2.39 | GCC 13.3.0, with binutils 2.42 and glibc 2.39, built from Ubuntu's source packages, the kernel's headers made from Ubuntu's kernel source (`tools/microblaze/build.sh`) | `microblaze` (`platforms.yml`, `tools/microblaze/`), since VERIFY-269, under qemu-user's MicroBlaze configured as that smallest core, an illegal instruction trapping, which the job checks by its processor version registers and with a barrel shift that stops it; in each toolchain's sysroot; also with `CANON_LIFETIME=debug`; `char` is signed there, `long double` is `double`, a `uint64_t` in a struct is aligned to 4, `time_t` and `off_t` have 32 bits, glibc's default, and the 64-bit atomic of `lifetime.h` is libatomic's; GCC's own remainder of two `long long` is wrong there, and `checked_mod_i64` does without it (VERIFY-404) |
| LoongArch64, little-endian, the LP64D ABI | Linux, glibc 2.39 | GCC 13.3 (Ubuntu's `loongarch64-linux-gnu`, at its defaults, `-march=loongarch64 -mtune=la464`) | `loongarch64` (`platforms.yml`, '31), since VERIFY-282, under qemu-user on QEMU's `la464` (`-cpu la464`), its model after Loongson's 3A5000, whose core is the LA464, without its micro-architecture, also with `CANON_LIFETIME=debug`; each binary checked to be LP64D (the `lp64d` loader, the DOUBLE-FLOAT flag); `char` is signed there, `long double` has 128 bits, and the 64-bit atomic of `lifetime.h` inline (`amadd.d`), with no libatomic |
| SuperH SH-4, 32-bit, little-endian | Linux, glibc 2.39 | GCC 13.3 (Ubuntu's `sh4-linux-gnu`) | `older-linux`, since VERIFY-447, under qemu-user on QEMU's SH7751R (`-cpu sh7751r`), also with `CANON_LIFETIME=debug`; an 8-byte object is aligned to 4, `long double` is `double`, `char` is signed, and the 64-bit atomic of `lifetime.h` is libatomic's; a control checks that QEMU's SH-4 refuses an SH-4A instruction, SYNCO |
| Motorola's 68000 family from the 68020 on, 32-bit, big-endian, with the 68881's FPU | Linux, glibc 2.39 | GCC 13.3 (Ubuntu's `m68k-linux-gnu`, which compiles for the 68020) | `older-linux`, since VERIFY-447, under qemu-user on QEMU's 68020 (`-cpu m68020`), also with `CANON_LIFETIME=debug`; an `int`, a pointer and a `double` are aligned to 2, no more, and so is `max_align_t`; the FPU computes in 80 bits (`FLT_EVAL_METHOD` 2), and `long double` has them; the 64-bit atomic of `lifetime.h` is libatomic's; a control checks that QEMU's 68020 refuses the 68040's MOVE16. ColdFire has this ABI and other instructions |
| Qualcomm Hexagon, the VLIW DSP, 32-bit, little-endian | Linux, musl | Clang 23.1.6 of Qualcomm's cross toolchain, `toolchain_for_hexagon` 23.1.6, built from LLVM 23.1.6 and public sources, its Ubuntu 22.04 x86_64 archive fetched from CodeLinaro, its SHA-256 its release's; its clang, built on Ubuntu 22.04 with LLVM's libc++, run with Ubuntu 24.04's libc++ 18 runtime, and its `qemu-hexagon` with Ubuntu 24.04's `liburing2` | `hexagon` (`platforms.yml`, '56), since VERIFY-293, the tests static PIEs, run under the archive's own `qemu-hexagon`, in QEMU's Linux user mode, also with `CANON_LIFETIME=debug`; Debug and Release. At VERIFY-293's run 1 the toolchain's clang did not start, the runner having no libc++, and at VERIFY-294's its `qemu-hexagon`, the runner having no `liburing`; VERIFY-295's run passed the 61 at each leg, reported only; enforced since VERIFY-296 |
| 32-bit Arm (Armv7-A, Thumb-2, hard float) | Linux, glibc | GCC 13.3 (Ubuntu's `arm-linux-gnueabihf`) | `armhf` (`platforms.yml`), under qemu-user, and since VERIFY-189 `armhf-native`, the same tests on GitHub's Arm runner, run by its processor, a Neoverse N2, in its 32-bit state; each also with `CANON_LIFETIME=debug`; `char` is unsigned there and a `uint64_t` in a struct aligned to 8, and the 64-bit atomic of `lifetime.h` is lock-free (LDREXD and STREXD), no test linked with libatomic (VERIFY-112) |
| 32-bit Arm, Armv8-A's 32-bit state (AArch32, Thumb-2, FP and NEON for Armv8, hard float) | Linux, glibc | GCC 13.3 (Ubuntu's `arm-linux-gnueabihf`, `-march=armv8-a -mfpu=neon-fp-armv8`) | `armhf-v8` (`platforms.yml`, '28, VERIFY-202), armhf's tests under qemu-user's `max` CPU, QEMU 8.2's `qemu-arm` having no Cortex-A53; each also with `CANON_LIFETIME=debug`; the binaries divide in hardware (UDIV, SDIV) where armhf's call the EABI's helpers, and GCC 13 emits for this code no instruction that Armv8 alone has; a control checks that Cortex-A9, an Armv7 core without the divider, refuses a test that divides |
| 32-bit Arm, ARM9 and ARM11: the ARM926EJ-S (Armv5TEJ, soft float) and the ARM1136JF-S (Armv6, VFPv2 under the soft-float calling convention), ARM state | Linux, glibc 2.39 (armel) | GCC 13.3 (Ubuntu's `arm-linux-gnueabi`, Armv5T at its defaults; `-mcpu=arm926ej-s`, and `-mcpu=arm1136jf-s -mfpu=vfp -mfloat-abi=softfp`) | `armel` (`platforms.yml`, '80), since VERIFY-304, under qemu-user on QEMU's `arm926` and `arm1136`, also with `CANON_LIFETIME=debug`; each binary's architecture and FPU checked; the 64-bit atomic of `lifetime.h` through libatomic, neither core having LDREXD; a control checks that each CPU refuses the next architecture's instructions (Armv6's REV at the ARM926EJ-S, Armv7's MOVW at the ARM1136JF-S) |
| 32-bit Arm, big-endian (Armv7-A, Thumb-2, hard float; BE8) | Linux, glibc 2.39 | GCC 13.3.0, with binutils 2.42 and glibc 2.39, built from Ubuntu's source packages (`tools/armeb/build.sh`) | `armeb` (`platforms.yml`, `tools/armeb/`), under qemu-user (`qemu-armeb`) in the toolchain's sysroot, also with `CANON_LIFETIME=debug`; its data big-endian and its instructions little-endian (BE8), each binary checked; as at `armhf`, `char` unsigned, a `uint64_t` in a struct aligned to 8, and the 64-bit atomic of `lifetime.h` lock-free, no test linked with libatomic; `time_t` and `off_t` of 32 bits, glibc's default, where Ubuntu's GCC for armhf makes them 64 (VERIFY-121) |
| Cortex-M0+ (Armv6-M, soft float) | bare metal: newlib; picolibc | GCC 13.2 (Ubuntu's `arm-none-eabi`), with newlib and picolibc; GCC 15.3 (the Arm GNU Toolchain 15.3.Rel2), with its newlib | `cortex-m` (`platforms.yml`, `tools/cortexm/`), under QEMU's micro:bit, whose Cortex-M0 runs Armv6-M code, its memory enlarged; at `-O0`, `-O2`, `-O3` and `-Os`; the tests that do not pass pinned with the reason |
| Cortex-M4 (Armv7E-M, hard float) | bare metal: newlib; picolibc | the same | `cortex-m`, under QEMU's mps2-an386 |
| Cortex-M7 (Armv7E-M, hard float, FPv5's double precision) | bare metal: newlib; picolibc | the same | `cortex-m`, under QEMU's mps2-an500, since VERIFY-206 |
| Cortex-M33 (Armv8-M Mainline, hard float, FPv5's single precision) | bare metal: newlib; picolibc | the same | `cortex-m`, under QEMU's mps2-an505, since VERIFY-303, in its Secure state, at its Secure addresses |
| Cortex-M55 (Armv8.1-M Mainline, MVE, hard float, FPv5's double precision) | bare metal: newlib; picolibc | the same | `cortex-m`, under QEMU's mps3-an547, since VERIFY-303, in its Secure state, at its Secure addresses |
| MSP430X, 16-bit `int` | bare metal: newlib 2.4 (TI's) | GCC 9.3.1 (TI's MSP430-GCC-OPENSOURCE 9.3.1.2, Mitto Systems' build) | `msp430` (`platforms.yml`, `tools/msp430/`), under the GDB simulator the toolchain ships; the small memory model (16-bit `size_t`) and the large (20-bit); at `-O0`, `-O2`, `-O3` and `-Os`; the tests below Tier 1 only, which refuses both `size_t`s; the tests that do not pass pinned with the reason (VERIFY-097), `checked.h`'s at the large model among them, whose assembler rejects `CMPA #-524288` (VERIFY-142); `saturating.h`'s passes at every build type since VERIFY-314, whose header multiplies two pointer-width values in `u64` and `i64` there: until then the assembler rejected it past `-O0`, and at `-O0` TI's GCC 9.3.1 had folded the comparison with a quotient into an overflow check that never fires (VERIFY-313) |
| AVR, ATmega1284P (8-bit, avr51: 16-bit `int`, pointers and `size_t`; a 64-bit `double` at `-mdouble=64`, in GCC's software, libf7) | bare metal: avr-libc 2.2.1 | GCC 14.3.0 (Ubuntu 26.04's `gcc-avr`, on GitHub's `ubuntu-26.04` runner, the author's choice of 2026-12-09; no avr-gcc of Ubuntu 24.04's has a 64-bit `double`) | `avr` (`platforms.yml`, `tools/avr/`), since VERIFY-213, under simavr 1.6, the ATmega1284P being the AVR with the most RAM, 16 KB, of those it models, which holds a program's constants too; each test linked with `tools/avr/support.c`: stdout and stderr on USART0, which simavr prints, and the exit status as a line of it; at `-O0`, `-O2`, `-O3` and `-Os`; the tests below Tier 1 only, which refuses a 16-bit `size_t`; the tests that do not pass pinned with the reason: avr-libc has no files and no `strtoll`, `checked.h`'s test does not fit the RAM at `-O0`, and GCC 14.3's libf7 answers a NaN's `!=` false (the README's bare-metal section) |
| WebAssembly, `wasm32` (32-bit pointers, `long` and `size_t`; a 16-byte `long double` in software; `char` signed) | WASI (preview1): wasi-libc (Ubuntu's, of 2023-01-13) | clang 18 (Ubuntu's, `--target=wasm32-wasi`, wasi-libc's headers alone) | `wasm` (`platforms.yml`, `tools/wasm/`), since VERIFY-266, run by Ubuntu's Node.js 18 through its WASI, the directory each test runs in its root; at the four build types; the tests that do not pass named in `tools/wasm/pins.txt`: three not built, one for `setjmp` and two for `tmpfile`, which WASI does not have; a call that a test makes to break a contract is not run there (`test/support/fires.h`, VERIFY-386) |
| Cortex-R5F (Armv7-R) and Cortex-R52 (Armv8-R AArch32), hard float | bare metal: picolibc 1.8.6 | GCC 13.2 (Ubuntu's `arm-none-eabi`, with picolibc's specs) | `cortex-r` (`platforms.yml`, `tools/cortexr/`), on QEMU 8.2's models of both cores, on its empty machine, the MPU off; the R5F's tests in Supervisor mode, the R52's at EL2, where it starts; at `-O0`, `-O2`, `-O3` and `-Os`; the tests that do not pass pinned with the reason, GCC 13.2's wrong code among them (VERIFY-113) |
| ARM7TDMI (Armv4T), in ARM state and in Thumb state, soft float | bare metal: picolibc 1.8.6 | GCC 13.2 (Ubuntu's `arm-none-eabi`, `-mcpu=arm7tdmi`, with picolibc's specs) | `armv4t` (`platforms.yml`, `tools/cortexr/`), since VERIFY-447, on QEMU's `ti925t`, TI's ARM925T, QEMU's one Armv4T core, which refuses what Armv5 added: QEMU models no ARM7TDMI; on its empty machine, through semihosting; at `-O0`, `-O2`, `-O3` and `-Os`; each binary's architecture checked; the tests that do not pass pinned with the reason, as on the Cortex-R cores |
| RISC-V 32 (RV32IMAC) and RISC-V 64 (RV64IMAC), soft float | bare metal: picolibc 1.8.6; with NCC, newlib 3.3.0 | GCC 13.2 (Ubuntu's `riscv64-unknown-elf`, with picolibc's specs), the `embedded` job's flags; and since VERIFY-277 GCC 10.2.0 with its newlib 3.3.0, Gaisler's NCC 1.0.11 for NOEL-V, fetched from Gaisler, its SHA-256 pinned | `riscv` (`platforms.yml`, `tools/riscv/`), since VERIFY-211, on QEMU 8.2's `virt` machine, no firmware, the tests in machine mode, through semihosting: the output, the host's files, the exit status; plain `char` unsigned, a `long double` of 16 bytes; at `-O0`, `-O2`, `-O3` and `-Os`; the tests that do not pass pinned with the reason, GCC 13.2's wrong code among them, as on Cortex-M and Cortex-R; with NCC, `gaisler` (`tools/gaisler/`), on the same machine, with a start file, newlib's system calls through semihosting and linker scripts of its own in place of NCC's board support package, at RV64 in supervisor mode under Sv39, as pinned: every test passes but `stopwatch_test`, newlib declaring no `clock_gettime` (VERIFY-276, VERIFY-277) |
| AArch64, bare metal: Cortex-A78AE (Armv8.2-A) and Cortex-R82 (Armv8-R) | bare metal: picolibc 1.8.6 | GCC 13.3 (Ubuntu's `aarch64-linux-gnu`, with picolibc's specs) | `aarch64` (`platforms.yml`, `tools/aarch64/`), under QEMU 8.2's virt board; QEMU models neither core, so each is compiled for with its `-mcpu` and run on QEMU's `max` CPU, which has the instructions of both, at EL1 with the MMU off; at `-O0`, `-O2`, `-O3` and `-Os`; the tests that do not pass pinned with the reason (VERIFY-099) |
| Renesas RH850 (V850E3V5), with its FPU and without | bare metal: newlib 4.4 | GCC 13.3.0, built from Ubuntu's source packages (`tools/renesas/build.sh`) | `renesas` (`platforms.yml`, `tools/renesas/`), under GDB 15.1's V850 simulator, built from the same packages; Renesas' RH850 ABI, where an 8-byte object is aligned to 4; at `-O0`, `-O2`, `-O3` and `-Os`; each test linked with the `_open` newlib's V850 port gets wrong (`open.c`); the tests that do not pass pinned with the reason (VERIFY-101) |
| Renesas RX (RX600), with its FPU, without it, and without it with big-endian data | bare metal: newlib 4.4 | GCC 13.3.0, built from Ubuntu's source packages (`tools/renesas/build.sh`), with `-m64bit-doubles` (GCC's `double` for RX has 32 bits otherwise, which `types.h` refuses) | `renesas`, under GDB 15.1's RX simulator, built from the same packages; plain `char` unsigned, an 8-byte object aligned to 4; at `-O0` (without `-g`, at which GCC 13.3's RX port stops with an internal error), `-O2`, `-O3` and `-Os`; each test linked with the MSP430 job's `tmpfile()` (`tools/msp430/tmpfile.c`), since the simulator has no `lseek`, and the big-endian ones with crt files whose arrays are data; with the FPU, GCC compiles with finite math, and the checks of NaN and infinity fail; without it, linked with the libraries built without it, which GCC's driver does not pick, each binary checked to hold none of its instructions (VERIFY-111); the tests that do not pass pinned with the reason (VERIFY-102), `saturating_test` at `-O2` and `-O3` among them, its 64-bit unsigned checks failing on GCC 13.3's code of the test's 128-bit reference, one `b != 0` used where `b == 0` is meant; the library's functions are right (VERIFY-313, VERIFY-314) |
| SuperH SH-2, without an FPU, and SH-2A, with its FPU of double precision; big-endian | bare metal: newlib 3.3.0 | GCC 13.2 (Ubuntu's `gcc-sh-elf`), with Ubuntu's newlib for it (`libnewlib-sh-elf-dev`) | `superh` (`platforms.yml`, `tools/renesas/`), since VERIFY-447, under GDB's simulator of SuperH, which that package holds; `-m2` and `-m2a`; plain `char` signed, an 8-byte object aligned to 4; at `-O0`, `-O2`, `-O3` and `-Os`; linked with `-z muldefs`, that newlib defining `errno` twice; the tests that do not pass pinned with the reason, GCC 13.2's wrong code among them |
| PowerPC 32, big-endian, bare metal, with its FPU and without | bare metal: newlib 4.4 | GCC 13.3.0, built from Ubuntu's source packages (`tools/renesas/build.sh`) | `powerpc` (`platforms.yml`, `tools/renesas/`), under psim, GDB 15.1's PowerPC simulator, built from the same packages, which models a 604; plain `char` unsigned, an 8-byte object aligned to 8; at `-O0`, `-O2`, `-O3` and `-Os`; each test linked with the MSP430 job's `tmpfile()`, psim's `lseek` failing, with a start file of its own (`psim_start.S`), libgloss's defining an `__atexit` that newlib 4.4 defines too, and with the linker's script ending each section of data on a word, as psim maps a program section by section (below); the tests that do not pass pinned with the reason (VERIFY-119) |
| PowerPC 405, big-endian, bare metal, without an FPU | bare metal: newlib 4.4, `ppc-soft`'s libraries | GCC 13.3.0, built from Ubuntu's source packages (`tools/renesas/build.sh`), with `-mcpu=405` | `qemu-newlib` (`platforms.yml`, `tools/renesas/`), since VERIFY-450, each test as a Linux program under qemu-user on QEMU's 440EP (`-cpu 440ep`), which has each of the 405's instructions, where QEMU's own 405 lacks `dlmzb`, by which GCC finds a string's end; newlib's system calls through QEMU's Linux (`linux_sys.c`); at `-O0`, `-O2`, `-O3` and `-Os`; two tests pinned with the reason: `stopwatch_test`, newlib having no `clock_gettime` there, and `stringbuf_test`'s `%ls` on big-endian data |
| ColdFire V2 and V4e, big-endian, bare metal, without an FPU and with its own | bare metal: newlib 4.4, built without its code for boards and with C99's `printf` formats | GCC 13.3.0, built from Ubuntu's source packages (`tools/renesas/build.sh`) as `m68k-elf`, with `-mcpu=5208` and `-mcpu=5475` | `qemu-newlib` (`platforms.yml`, `tools/renesas/`), since VERIFY-454, each test as a Linux program under qemu-user on QEMU's `m5208` and `cfv4e`; newlib's system calls through QEMU's Linux (`linux_sys.c`); objects of 8 bytes are aligned to 2; at `-O0`, `-O2`, `-O3` and `-Os`; exceptions pinned with the reason (`tools/renesas/pins.txt`): `stopwatch_test`, `stringbuf_test`'s `%ls`, and where GCC 13's software float is wrong about infinities and NaN (V2), or QEMU keeps a larger range than a `float`'s (V4e) |
| SPARC LEON3 (SPARC V8, big-endian, register windows, a trap on any unaligned access; hard float) | bare metal: newlib 4.4 | GCC 13.3.0 (`sparc-elf`, `-mcpu=leon3`), built from Ubuntu's source packages (`tools/renesas/build.sh`), the author's choice of 2026-12-08; and since VERIFY-271 GCC 13.2.1 with its newlib 4.4.0, Gaisler's BCC2 2.3.1, fetched from Gaisler, its SHA-256 pinned | `leon` (`platforms.yml`, `tools/leon/`), under QEMU 8.2's `leon3_generic`, with a start file of its own (the trap table, the register windows' traps, `ta 3`'s flush), newlib's system calls on the UART, no file system, and the exit status as a line of the output; plain `char` signed, a `long double` of 8 bytes; at `-O0`, `-O2`, `-O3` and `-Os`; the tests that do not pass pinned with the reason: no file system, newlib's printf there without `long long` and without wide strings, and the SDIV of Ubuntu's QEMU 8.2.2, which divides by a negative divisor as unsigned (QEMU's issue 2319) (VERIFY-207): `checked_test`'s at `-O0`; `saturating_test`'s too, at every build type, from VERIFY-312 until VERIFY-314's header, which multiplies two 32-bit `isize` values in `i64` and divides nothing; with BCC2, `gaisler` (`tools/gaisler/`), the same files and QEMU, the same pins but two: `hashmap_test` passes, BCC2's newlib printing `long long`, and `option_test` fails at `-O2` and `-Os`, GCC 13.2's wrong code (VERIFY-271); and in BCC2's own board support package, its start files, traps, system calls and console, as pinned, the FPU turned on in its start-up hook, QEMU's boot code starting a program with it off and BCC2's start-up keeping it so (VERIFY-273 to VERIFY-275) |
| SPARC ERC32 (SPARC V7: no multiply or divide instructions; big-endian, register windows, a trap on any unaligned access; hard float) | bare metal: newlib 4.4 | the same GCC 13.3.0, `-mcpu=v7` | `leon`, since VERIFY-208, under SIS, GDB 15.1's simulator of ERC32 (`sparc-elf-run`), which the toolchain's build gives, with LEON3's start file and system calls built for it (the MEC's watchdog off and its 4 MB of RAM, its UART) and a linker script of its own; at `-O0`, `-O2`, `-O3` and `-Os`; the tests that do not pass pinned with the reason: LEON3's but the SDIV, which V7 does not have, and `random_test`, which SIS ends: it takes the FPU's IEEE exception trap on an ordered compare (FCMPE) with a NaN, whatever the FSR's trap enable mask |
| MIPS M4K, PIC32MX's core (MIPS32 release 2, little-endian, no FPU: soft float) | bare metal: newlib 4.4 | GCC 13.3.0 (`mips-elf`, `-march=m4k -EL -msoft-float`), built from Ubuntu's source packages (`tools/renesas/build.sh`), the author's choice of 2026-12-08, in place of Microchip's XC32 | `mips` (`platforms.yml`, `tools/mips/`), since VERIFY-209, under QEMU 8.2's `malta` with a 4KEm, the M4K's kin, the program as its kernel, with a start file of its own (Status, the exception vector, `$gp`, the stack) and newlib's system calls through QEMU's semihosting, UHI: the output, the host's files, the exit status; any exception ends a run, with exit status 70; plain `char` signed, a `long double` of 8 bytes; at `-O0`, `-O2`, `-O3` and `-Os`; the tests that do not pass pinned with the reason: `rename`, which newlib for `mips-elf` makes of `link`, which QEMU 8.2's UHI does not have |
| MIPS R3000, Mongoose-V's instruction set (MIPS I, big-endian, the R3010's FPU: hard float) | bare metal: newlib 4.4 | the same GCC 13.3.0, `-march=r3000 -EB` | `mips`, since VERIFY-209, on QEMU's `malta` with a 24Kf, which runs MIPS I's code, QEMU having no R3000, with the same files; the same pins, and newlib's `%ls` without multibyte support, big-endian, as at SPARC |
| Xtensa LX106, ESP8266's core (little-endian, the CALL0 ABI, no register windows, no FPU, no divide instruction, a trap on any unaligned access; soft float) | bare metal: picolibc 1.8.6 (Ubuntu's `picolibc-xtensa-lx106-elf`) | GCC 13.2.0 (Ubuntu's `gcc-xtensa-lx106`, the core built in), the author's choice of 2026-12-08; with the 24 routines its libgcc lacks (division, 64-bit multiply and division, the soft-float addition, multiply and conversions), twenty built from GCC 13.3's own `lib1funcs.S`, in Ubuntu's `gcc-13-source`, and four from `tools/xtensa/libgcc.c` | `xtensa` (`platforms.yml`, `tools/xtensa/`), since VERIFY-210, under QEMU 8.2's `sim` machine with its `lx106` CPU, with a start file of its own (the reset vector, the stack, the exception vectors) and picolibc's streams and system calls through QEMU's semihosting, SIMCALL: the output, the host's files, the exit status; any exception ends a run, with exit status 70; plain `char` unsigned, a `long double` of 8 bytes; at `-O0`, `-O2`, `-O3` and `-Os`; the tests that do not pass pinned with the reason: `rename`, which picolibc does not have, as at Cortex-M with picolibc |
| TriCore 1.6.1 and 1.6.2, the cores of Infineon's AURIX TC2x and TC3x (little-endian) | bare metal: newlib 4.2.0, with libgloss's libos | the community's GCC 13.4.1 (`tricore-elf`, NoMore201/tricore-gcc-toolchain's tag 13.4.1, HighTec's port), with binutils 2.40.50, built from the three commits that tag pins (`tools/tricore/build-toolchain.sh`), the author's choice of 2026-11-23 | `tricore` (`platforms.yml`, `tools/tricore/`), on Ubuntu's QEMU 8.2's `tricore_testboard`, `-mcpu=tc27xx` on its tc27x and `-mcpu=tc39xx` on its tc37x, with the toolchain's start file and the board's memory (`testboard.x`); each test's output, exit status and files carried through QEMU's GDB stub, as the board has no UART and QEMU no semihosting for TriCore, and a trap ending a test as one (VERIFY-308, VERIFY-309); plain `char` signed, a `long double` of 8 bytes; at `-O0`, `-O2`, `-O3` and `-Os`; 62 of 63 pass at each, `stopwatch_test` not built, as newlib declares no `clock_gettime` there: held since VERIFY-310 |

On Cortex-M, on Cortex-R5F and Cortex-R52, on the ARM7TDMI and on SuperH's
SH-2 and SH-2A, GCC 13.2 compiles one
check of `option_test` wrong at `-O2` and `-Os`, and at `-O3` since
VERIFY-385's tests, and GCC 15.3 compiles it right on Cortex-M (the README's bare-metal section); Ubuntu's newlib has no C99 printf formats, which the Arm GNU
Toolchain's has, and which the library's own format strings do not use
since VERIFY-091.
On RX, GCC compiles with `-ffinite-math-only` wherever it uses the FPU,
its default for the RX600, so that NaN and infinity are assumed away, and
`-fno-finite-math-only` does not undo it; with `-nofpu` those checks pass
(the README's bare-metal section, and `tools/renesas/README.md`). Since
VERIFY-110 `compare.h` and `random.h` refuse finite math unless
`CANON_ALLOW_FINITE_MATH` is defined, which the `rx` variant defines.
GCC 13.3 links the libraries built for the FPU, with finite math and the
FPU's instructions, whatever the flags; since VERIFY-111 the variants
without the FPU link those built without it.
On AVR at `-mdouble=64`, GCC 14.3's libf7 answers `!=` false when an
operand is a NaN (the README's bare-metal section, VERIFY-213).
On 32-bit PowerPC under psim, three things are the simulator's
(`tools/renesas/README.md`): libgloss's start file for it defines an
`__atexit` that newlib 4.4 defines too, so that no program links; psim
maps a program section by section, each its exact size, and stops a load
that passes a section's end, which newlib's `strlen` makes when a string
ends a section within a word; and its system calls have no `link`, which
newlib's `rename()` needs, and their `lseek` fails.
With CompCert at 32-bit Arm Linux, where the compiler defines
`_TIME_BITS=64` (Ubuntu 24.04's for `arm-linux-gnueabihf` does), add
`-U__REDIRECT -U__REDIRECT_NTH` to ccomp's options. CompCert's configure
defines both macros at ARM without the alias by which glibc gives a
64-bit `time_t` its functions, so that `clock_gettime` and the other
functions of time are the 32-bit ones, and `util/stopwatch.h` reads a clock
that goes back (VERIFY-114); `compcert-targets` adds them (VERIFY-115).
Undefined, they leave glibc 2.39 naming the 64-bit functions by macro,
`#define clock_gettime __clock_gettime64`, with no prototype for them:
ccomp compiles each call as an implicit declaration, as it does at
PowerPC 32, where configure defines neither. That is right for
`clock_gettime` and `nanosleep`, the only functions of time the library
and its tests call, which return `int`; for `time`, `mktime` and
`difftime`, whose `time_t` and `double` an implicit declaration takes for
`int`, it would not be (VERIFY-119, read in glibc's `<time.h>`). At
big-endian 32-bit Arm, `armeb-linux`, the `armeb` job's GCC, as released,
does not define `_TIME_BITS=64`: `time_t` has 32 bits, glibc declares the
functions of time by their own names, and nothing is added (VERIFY-121).
The CompCert jobs put `core/primitives` on the quote path only
(`-iquote`): with `-I`, its `limits.h` stood for the system's, which
picolibc's `<stdint.h>` includes where `__GNUC__` is undefined, and two
tests did not compile at RISC-V 32 (VERIFY-114). The README's way, the
repository's root on the path, did not meet it. VERIFY-140 split that
header into `types.h`, `sizes.h` and `ptr.h` and removed it, so no file
of `core/primitives` has a C library header's name now; the quote path
stays.
CompCert's ARM back end does every floating-point operation on the VFP,
double precision included, and has no software floating point: it
targets Arm cores with a double-precision FPU, ARMv6 with VFPv2 and ARMv7
with VFPv3-D16 (Cortex-A, Cortex-R4F and R5F, Cortex-M7 with FPv5-D16),
and not Cortex-M0+, M3 or M4, which `cortex-m` tests with GCC. It has
no Armv8 configuration: on the Cortex-R52, Armv8-R's 32-bit state, it
runs its Armv7-R code, `armv7r-eabihf`'s, which ccomp emits in ARM state
(it takes Thumb at `armv7m` alone, unless given `-mthumb`), and which the
R52 runs; given the R52's flags, GCC links the same picolibc as at the
R5F, its `thumb/v7+fp/hard` (VERIFY-203). With
picolibc, whose `errno` is thread-local, CompCert, which has no
`__thread`, reaches `errno` through a function: define
`__PICOLIBC_ERRNO_FUNCTION` to one that returns `&errno`, compiled by
GCC as picolibc is, through the library's thread pointer (`-mtp=soft`).
At ARMv6, picolibc's start file enables the FPU without opening its
coprocessors (CPACR), which the core requires: open them before it.
`compcert-bare` does both (VERIFY-116). And picolibc's `<math.h>` for ARM
does not compile under CompCert: it gives CompCert `INFINITY` and `NAN` as
GCC's `__builtin_inff` and `__builtin_nanf`, which CompCert refuses (3.18 as 3.17),
and its `machine/math.h` defines `sqrt` and `fabs` as GNU inline
functions of `asm`, whose VFP operands CompCert's extended `asm` does not
take; given the R52's flags, also `ceil`, `floor`, `nearbyint`, `rint`,
`round`, `trunc` and `fma`, and their `float` versions, with VRINT and
VFMA. No header of the library includes `<math.h>`; two of its tests do.
With newlib, whose `<sys/cdefs.h>` defines `__func__` as `NULL` where
`__GNUC__` is not defined (its lines 410 and 411), as CompCert's
preprocessing leaves it, `contract.h` and `diag.h` are given a null
function name under CompCert, and `contract.h`'s default handler prints
it with `%s` (VERIFY-119). Give ccomp, with `-include`, a header that
includes `<sys/cdefs.h>` and then undefines `__func__`: its later
inclusions change nothing, and ccomp's own `__func__`, C99's, names the
function. `compcert-ppc` does so (VERIFY-120); picolibc excepts CompCert
from that definition. Under Cygwin, whose C library is newlib's too, the
same header would come before a file's own feature macro, which newlib,
fixing what it declares at its first header, would then not see:
`stopwatch_test` and `lifetime_token_test` define `_POSIX_C_SOURCE`, for
`clock_gettime` and the barriers. So the header defines it first, at
200809, the widest any test asks for. `compcert-cygwin` does so
(VERIFY-128). Under Cygwin, newlib's `<stdint.h>` reads
`<machine/_default_types.h>` and `<sys/_intsup.h>` before it declares
anything, and each, where `__GNUC__` is not defined, includes
`<limits.h>`. GCC's `<limits.h>` reaches the system's through its
`syslimits.h`, found beside it by `#include "syslimits.h"`; GCC resumes
an `#include_next` in a file so found at the start of the quote path
(its `libcpp/files.cc`), where the CompCert jobs' `-iquote
core/primitives` held the library's own `limits.h`, until VERIFY-140
split it into `types.h`, `sizes.h` and `ptr.h` and removed it. That
header came back, by `types.h`, to `<stdint.h>`, then half read,
and every test stopped at its `intmax_t`, not yet declared
(VERIFY-130). So the header reads `<sys/features.h>`
and then `<stdint.h>`, whole, with newlib's `__GNUC_PREREQ` defined as
true for it alone: newlib then takes GCC's own `__LONG_MAX__` and the
rest, which GCC defines with or without `__GNUC__`, reads no
`<limits.h>`, and declares the same types; `__GNUC_PREREQ` is then 0
again, as newlib defines it there. `compcert-cygwin` does so
(VERIFY-131), and every test then compiles and passes.
On macOS, Apple's headers give a compiler that does not define
`__GNUC__`, as CompCert's preprocessing leaves it, two things CompCert
cannot use (VERIFY-124). `NAN` is a call, `__nan()`, which libSystem
exports at x86-64 and not at Apple silicon, where a program that uses it
does not link. And `<stdio.h>` declares `va_list` as `void *`, before
CompCert's `<stdarg.h>`, which finds `_VA_LIST_T` defined and keeps it:
harmless at Apple silicon, whose `va_list` is a pointer, but at x86-64
CompCert's is three words, which its builtins reach by the address the
array decays to: given the pointer, they take its value, never set, for
that address, and a function that passes its arguments on to
`vsnprintf` stops by a signal.
Give ccomp, with `-include`, a header that includes `<stdarg.h>`, which
is CompCert's, its directory first on ccomp's path, and `<math.h>`, and
then undefines `NAN` and defines it as glibc's `<math.h>` does without
GNU C, `(0.0f / 0.0f)`. `compcert-macos` does so (VERIFY-125). It is not
a recipe for glibc, which fixes what it declares at the first system
header it reads: a feature macro that a file defines after it, as
`util/stopwatch.h` defines `_POSIX_C_SOURCE`, comes too late (here, under
GCC, `stopwatch_test` and `lifetime_token_test` do not compile so). Apple's
headers set their level at the first one too, but in full where no such
macro is defined, and the full level declares `clock_gettime`
(VERIFY-125, read in Apple's sources).
On FreeBSD, CompCert's configure has FreeBSD's cc, Clang, preprocess,
with `-U__GNUC__` and nothing else of the kind, so that `__clang__`
stays defined, and FreeBSD's `<sys/cdefs.h>` keeps for Clang two things
CompCert does not take (VERIFY-134, read in FreeBSD 15.1's sources and
emulated here). Its nullability qualifiers, `_Nonnull`, `_Nullable` and
`_Null_unspecified`, which `<stdio.h>` and `<stdlib.h>` carry, `FILE`
among them: every test reads `<stdio.h>`, and at its line 135,
`int (* _Nullable _close)(void *);`, CompCert sees a declarator named
`_Nullable` and then `_close`. And its lock annotations, `__attribute__`s
in `<pthread.h>` whose arguments name a function's parameters, which
CompCert, elaborating them, finds undeclared. FreeBSD's `<math.h>`, for
every compiler, gives `INFINITY` and `NAN` as `__builtin_inff()` and
`__builtin_nanf("")`, which CompCert refuses (3.17 as 3.18) as builtins it does
not know. Give ccomp, with `-include`, a header that includes
`<sys/cdefs.h>`, then defines the three qualifiers and the two pragmas
that go with them empty, as `<sys/cdefs.h>` defines them for a compiler
without nullability, and `__lock_annotate` empty, as it defines it for
one without thread-safety attributes; then includes `<math.h>` and
defines `INFINITY` and `NAN` as glibc's `<math.h>` defines them without
GNU C, `1e10000f` and `(0.0f / 0.0f)`. `<sys/cdefs.h>`, read first,
sets FreeBSD's level, in full where no feature macro is defined: a
file's own, defined after it, asks for less than it gets. And FreeBSD
keeps `pthread_create` and the barriers in libthr, not in libc: a test
that includes `<pthread.h>` is linked with `-lpthread`. `compcert-bsd`
does both (VERIFY-134), and every test then compiles and passes
(VERIFY-136). At `x86_32-bsd`, on 64-bit FreeBSD's 32-bit libraries,
one thing more: CompCert's own `<stddef.h>` makes `size_t` `unsigned
long`, where FreeBSD's headers make it `__size_t`, at i386 an `unsigned
int`, of the same size but another type, and CompCert refuses a
typedef given again with another type. So at i386 the header also gives
`size_t` as FreeBSD's headers give it, once, and defines `_SIZE_T`, by
which CompCert's `<stddef.h>` leaves it be; every test then compiles
and passes there too (VERIFY-138).

**As C++** (`21 · C++`, `cpp.yml`, since VERIFY-335): the tests compiled as
C++17, C++20 and C++23 run on x86-64 Linux with GCC and Clang, and as C++17
and C++23 on bare-metal Cortex-M0+, M4, M7, M33 and M55 under QEMU, where
each does what it does as C (`tools/cortexm/pins.txt`). On macOS with Apple
Clang they run at the three standards, and on Windows with MinGW at C++17
and C++23 (since VERIFY-336), and with MSVC, at x64 and ARM64, at C++20 and
its latest standard, and at C++17 for the tests written in C++ (since
VERIFY-338).

**A handler that longjmps, with MinGW's GCC at x86-64** (VERIFY-361):
Windows stops the program with STATUS_BAD_STACK (0xC0000028) where a longjmp
leaves a call in a function's cold part for a setjmp in the same function,
since GCC describes the frame there at another address. A contract that fails
can be such a call: the headers put it in the function that calls them, and
GCC 16.2 at `-O2` may hold it for cold, where GCC 13 does not. A program whose
contract handler longjmps builds the files that call setjmp with
`-fno-reorder-blocks-and-partition`, as the tests here are built, or defines
mingw-w64's `__USE_MINGW_SETJMP_NON_SEH` in them. Clang needs neither.

**In an operating system** (`20 · ThreadX`, `threadx.yml`, since VERIFY-321):
Canon-C's adapter for Eclipse ThreadX and its examples run on ThreadX's own
ports: Linux at x86-64 and i386; under QEMU the Cortex-M0, M4, M7, M33 and M55,
the Cortex-R5 and R52, and 32-bit and 64-bit RISC-V; Linux's and the
Cortex-A9's for several cores; and Windows at x64 and x86 with Visual C++
(`docs/threadx/README.md`).

*Planned:*

- On Xtensa, beside ESP8266's LX106 (above, VERIFY-210): ESP32's LX6,
  with register windows and an FPU, which neither Ubuntu's compilers nor
  QEMU 8.2 have, only Espressif's own tools. On SPARC, beside LEON3 and
  ERC32 (above, VERIFY-207, VERIFY-208): LEON4 runs LEON3's code, and QEMU
  has no model of it.
- TriCore (AURIX TC2xx and TC3xx): tested since VERIFY-308 with the
  community port of GCC (above), the author's decision of 2026-11-23, in
  place of VERIFY-105's. A vendor's compiler joins it when one comes with
  a licence that does not expire (below).
- ARC: compiled, and run on Synopsys's QEMU for ARC, built from its
  source, at the EM and the HS since VERIFY-305, held to its pins since
  VERIFY-307 (above); the ARC700, compiled, is not run. RISC-V 32
  and 64 on bare metal run under QEMU since VERIFY-211, and AVR under
  simavr since VERIFY-213 (above).
- CompCert 3.18 at `ppc-eabi-diab`, which waits for a compiler (below).
- Gaisler's own toolchains, fetched from Gaisler and probed by the
  `gaisler` job since VERIFY-270, run the tests (above): BCC2 the LEON3
  tests since VERIFY-271, with `tools/leon/`'s support files, and in its
  own board support package, as pinned since VERIFY-275; and NCC for
  NOEL-V, Gaisler's RISC-V core, the RISC-V tests on QEMU's `virt`
  machine, its own board support package wanting NOEL-V's peripherals,
  as pinned since VERIFY-277.

## Compiled for

| architecture | C library | compiler | what compiles | job |
|--------------|-----------|----------|---------------|-----|
| Cortex-M0+ (Armv6-M) | newlib; picolibc | GCC (`arm-none-eabi`) | every header, as is and with `CANON_NO_GNU_EXTENSIONS`, and every test, at `-O0`, `-Os` and `-O2` | `embedded` (`platforms.yml`, `tools/embedded_compile_check.sh`) |
| Cortex-M4 (Armv7E-M, hard float) | newlib; picolibc | GCC (`arm-none-eabi`) | the same | `embedded` |
| Cortex-M33 (Armv8-M Mainline, hard float, FPv5 single precision) | newlib; picolibc | GCC (`arm-none-eabi`) | the same, since VERIFY-205 | `embedded` |
| Cortex-M55 (Armv8.1-M Mainline, MVE, hard float with double precision) | newlib; picolibc | GCC (`arm-none-eabi`) | the same, since VERIFY-205 | `embedded` |
| RISC-V 32 (RV32IMAC), bare metal | picolibc | GCC (`riscv64-unknown-elf`) | the same | `embedded` |
| RISC-V 64 (RV64IMAC), bare metal | picolibc | GCC (`riscv64-unknown-elf`) | the same | `embedded` |
| RISC-V 32 (RV32GC), no Linux C library in Ubuntu | picolibc's headers | CompCert 3.18 (`rv32-linux`), `riscv64-unknown-elf-gcc -march=rv32gc` preprocessing and assembling | every test, to an object, nothing linked or run: 56 of 63, held to that (VERIFY-115, VERIFY-174, VERIFY-311); not `lifetime_token_test` and `stopwatch_test`, for what picolibc does not have (`pthread.h`; `CLOCK_MONOTONIC`, without `_POSIX_TIMERS`), nor five whose picolibc headers CompCert's C does not take (a thread-local `errno`, `file_test`'s through `util/file.h` since VERIFY-173; statement expressions in RISC-V's `machine/math.h`); informational | `compcert-targets` (`analysis.yml`) |
| x86-64 and x86, 32-bit, freestanding | none: C99's freestanding headers, and `memcpy`, `memmove`, `memset`, `memcmp` and `strlen` from the environment; no heap | GCC 13.3 and Clang 18.1 (the runner's), `-ffreestanding`, their own headers alone, `CANON_FREESTANDING` | 77 of the 88 public headers (38 at VERIFY-177, 74 of 86 before `saturating.h` and `crc.h`, 76 before `stringbuf.h`), and the other 11 refused, each at the C library header pinned for it, or at an `#error` of its own (VERIFY-177, VERIFY-178, VERIFY-395) | `freestanding` (`platforms.yml`, `tools/freestanding/`) |
| AVR (ATmega328P), 16-bit `size_t` | avr-libc | avr-gcc 7 | Tier 0 only (the README's platform tiers): the refusal of a 32-bit `double`, and with that check removed, Tier 0 compiled and Tier 1 refused; at `-mdouble=64`, with Ubuntu 26.04's avr-gcc 14, the tests run on an ATmega1284P since VERIFY-213 (above) | `embedded` (`tools/avr_tier_check.sh`) |
| dsPIC33 and PIC24's core (XC-DSC's virtual devices `generic-16dsp` and `generic-16bit`), 16-bit `size_t` | Microchip's | Microchip's XC-DSC 4.00, fetched from Microchip, its SHA-256 pinned | Tier 0 only, as on AVR: the refusal of XC-DSC's own 32-bit `double`, and with `-fno-short-double`, Tier 0 compiled and Tier 1 refused; of the 80 headers, 30 compile, 49 are refused by Tier 1, and `util/time.h` (`util/stopwatch.h` since VERIFY-143) did not compile (VERIFY-110: the check's `-I util` hid the C library's `<time.h>`); since VERIFY-141, which took `checked.h` to Tier 0, 33 compile and 47 are refused. Measured at VERIFY-107's run 1, enforced since VERIFY-108, the compiler's figures as pinned (`tools/dspic/probe.pinned`) | `dspic` (`platforms.yml`, `tools/tier_check.sh`, `tools/dspic/`) |
| ARC: ARCv2 EM (`-mcpu=em4`), ARCv2 HS (`-mcpu=hs38`), ARCompact ARC700 (`-mcpu=arc700`) | newlib 4.4 | GCC 13.3.0 (`arc-elf32`), built from Ubuntu's source packages (`tools/renesas/build.sh`) | the same as Cortex-M's (VERIFY-106); neither GDB nor QEMU simulates ARC, and since VERIFY-305 the tests run, at the EM and the HS, on Synopsys's QEMU for ARC (QEMU 7.0.0 with an ARC port, built from its source at its `arc-2026.03` branch), its `arc-sim` machine through semihosting, with newlib's nSIM system calls; held to `tools/arc/pins.txt` since VERIFY-307: 60 of 63 pass at each | `arc` (`platforms.yml`, `tools/embedded_compile_check.sh`); `arc-qemu` (`platforms.yml`, `tools/arc/`) |
| arm64_32: AArch64 with 32-bit pointers, `long` and `size_t`, the Apple Watch's ABI since Series 4 (watchOS 26 runs arm64 too on Series 9, Ultra 2 and later, and a watch app carries both) | Apple's, the watchOS 26.5 SDK's headers | Apple Clang, Xcode 26.6's (`-arch arm64_32`), on GitHub's `macos-26` image | the same as Cortex-M's; nothing linked or run, since only a watch runs arm64_32 code. Measured at VERIFY-280's run 1, every unit compiling; enforced since VERIFY-281, what the toolchain is and its types as pinned (`tools/arm64_32/probe.pinned`) | `arm64_32` (`platforms.yml`, `tools/embedded_compile_check.sh`, `tools/arm64_32/`) |
| PowerPC e200 with VLE (NXP MPC5xxx): the e200z0, VLE alone and no floating-point unit; the e200z4 in VLE and in Book E's encoding, each without and with its single-precision floating-point unit | newlib 2.2 | NXP's GCC 4.9.4 (`powerpc-eabivle`), built from NXP's sources and patches, their SHA-256 pinned (`tools/e200/build.sh`) | the same as Cortex-M's; nothing linked or run, since no emulator runs VLE code. Measured at VERIFY-283's run 1, reported only, with what the compiler is (`tools/e200/probe.sh`): 92 of the 229 units compiled at each target and level, 91 at `-O2` in VLE; at VERIFY-284's, with `checked.h`'s overflow builtins from GCC 5 and `diag.h`'s pragma for `-Wformat-truncation` from GCC 7, which added them, 222 and 221. Since VERIFY-285, `diag.h`'s `diag_init` names a member in its initializer where it wrote `{0}`, which GCC 4.9 warns of (`-Wmissing-braces`, `-Wmissing-field-initializers`), as `borrow_test.c` does. GCC before 7 warns too (`-Waddress`, in `-Wall`) where a caller passes the address of an object or a function's name to `ALGO_FOLD`, `ALGO_FOLD_RESULT`, their `_VEC` forms, `ARRAY_FOR`, `CANON_DROP` or `CANON_DROP_IF`: each compares it with NULL, and GCC 7 stopped warning of that in a macro's expansion. Under `-Werror` such a caller passes a pointer variable, as `fold_test.c`, `ownership_test.c` and `array_test.c` do since VERIFY-285, and as `ARRAY_FOR_PTR`'s documentation already asks, or adds `-Wno-address`. At `-O2` in VLE, NXP's VLE back end fails on `random_bool`, an internal compiler error; at VERIFY-285's run, 229 units at each target and level, and 228 at `-O2` in VLE. Enforced since VERIFY-287: the probe's output as pinned (`tools/e200/probe.pinned`), the three compiles of `random_test.c` failing as `tools/e200/compile.pinned` pins them, as NXP's compiler's, and every other compile passing (`tools/e200/README.md`) | `e200` (`platforms.yml`, `tools/embedded_compile_check.sh`, `tools/e200/`) |
| TI C6000 DSPs: the C66x (`-mv6600`), the C674x (`-mv6740`) and the C64x+ (`-mv6400+`), little-endian, and the C66x big-endian (`-mv6600 -me`) | TI's, the compiler's own | TI's C6000 compiler, `cl6x`, of its Code Generation Tools 8.5.0.LTS, fetched from TI, its SHA-256 TI's (`tools/c6000/`) | the same as Cortex-M's, at `cl6x`'s `--opt_level=off`, `--opt_level=2 --opt_for_speed=0` and `--opt_level=2`, at `--c99` and its warnings errors, through `tools/c6000/cl6x-gcc`, which takes the check's GCC options to `cl6x`'s; nothing linked or run, since no emulator runs C6000 code. `cl6x` is not GCC and predefines no `__GNUC__` (TI's guide, SPRUI04), so the headers take their portable branches. Measured at VERIFY-288's run 1 and VERIFY-289's run 2, reported only, with what the compiler is (`tools/c6000/probe.sh`); enforced since VERIFY-290, the probe as pinned (`tools/c6000/probe.pinned`) | `c6000` (`platforms.yml`, `tools/embedded_compile_check.sh`, `tools/c6000/`) |
| TI C29x, the CPU of TI's C29 real-time microcontrollers: `-mcpu=c29.c0` at its three FPU settings, `-mfpu=f32` (the default), `-mfpu=f64` and `-mfpu=none`; little-endian | TI's, the compiler's own | TI's C29 compiler, `c29clang`, of its Code Generation Tools 2.2.2.LTS, built on Clang and LLVM, fetched from TI, its SHA-256 TI's (`tools/c29/`) | the same as Cortex-M's, the check's GCC options taken by `c29clang` as they are; nothing linked or run, since no emulator runs C29 code. `c29clang` predefines `__GNUC__` and `__clang__` (TI's guide), so the headers take their GNU branches; plain `char` is signed and enumerations are of 4 bytes, as the compiler has them, where TI's guide has `char` unsigned and enumerations packed; no atomic is lock-free. Measured at VERIFY-291's run 1, reported only, with what the compiler is (`tools/c29/probe.sh`); enforced since VERIFY-292, the probe as pinned (`tools/c29/probe.pinned`), and `lifetime_test.c`'s debug ids, whose 8-byte `__atomic_fetch_add` `c29clang` rejects under `-Werror` (`-Watomic-alignment`), pinned to fail (`tools/c29/compile.pinned`) | `c29` (`platforms.yml`, `tools/embedded_compile_check.sh`, `tools/c29/`) |
| CHERI-RISC-V, 64-bit, under the pure-capability ABI, CheriABI: every pointer, and `uintptr_t`, a 128-bit capability, `size_t` an address's 64 bits; little-endian | CheriBSD's, its sysroot in the image | CHERI Clang, in Cambridge's CHERI SDK image for it, `ctsrd/cheribsd-sdk-qemu-riscv64-purecap`, build 397, pinned by its digest (`tools/cheri/`) | the same as Cortex-M's, at `-target riscv64-unknown-freebsd -march=rv64gcxcheri -mabi=l64pc128d -mno-relax`, as Cambridge's CHERI exercises give them, as is and with CHERI Clang's `-Wcheri`, through `tools/cheri/cc`; nothing linked or run. Canon-C converts no address back to a pointer there, and its tests check CheriABI's sizes (VERIFY-302; `docs/implementation-defined.md`, sections 3 and 4). VERIFY-297's run 1 measured, reported only: 95 of the 229 units failed at each target and level, all at `-Wcheri-provenance`, at `core/memory.h`'s `mem_get_alignment` and `ptr_test.c`'s mask checks, which VERIFY-298 computes on `usize`; enforced since VERIFY-298, the probe as pinned (`tools/cheri/probe.pinned`). Its run 2 found four more where CHERI Clang generates code, at `-Wcheri-provenance-pedantic`, one `uintptr_t` subtracted from another, in `mem_regions_overlap`, `ptr_range_in_range`, `CANON_PTR_TAG_MASK` and `DEFINE_DYNVEC`'s extend, which VERIFY-299 subtracts as `usize`. Linked, the tests run in the image's CheriBSD under QEMU-CHERI (`cheri-run`, `tools/cheri/vm.py`): VERIFY-301's run 2 ran them, 58 of 61 passing, the three others at their own checks of sizes; enforced since VERIFY-302, which teaches those checks CheriABI's sizes and keeps `ptr_align_up`'s and `ptr_align_down`'s capability | `cheri`, `cheri-run` (`platforms.yml`, `tools/embedded_compile_check.sh`, `tools/cheri/`) |

*Planned*, each compiled as the Cortex-M entries are, with code size
measured where the list says so:

- Xtensa (ESP32).
- 8051 and STM8, with SDCC: Tier 0, once `f64` is optional. SDCC has no
  64-bit `double` (it reads `double` as `float`), so `types.h` refuses it
  today.
- dsPIC and PIC24, run: compiled for with XC-DSC (above, VERIFY-107);
  run if Microchip's simulator (MPLAB X's, through its command-line
  debugger) runs in CI. QEMU has no model of them. XC16, Microchip's
  compiler for PIC24's devices, is not used: an installer, and its
  optimizations above `-O1` want a key from a Microchip account.

## Proved at

| machine model | data model, byte order | what is proved | job |
|---------------|------------------------|----------------|-----|
| x86-64 (Frama-C's default) | LP64, little | all 28 units, and the families of `7`: contracts in macros' bodies, `algo/`'s nine modules (since VERIFY-374) and nine headers of `util/` (since VERIFY-390) | `proofs-core.yml`, `proofs-semantics.yml`, `proofs-data.yml`, `proofs-cc.yml` |
| Cortex-M4, short enums | ILP32, little | all 28 units: the ten `core/` units, `saturating.h` (since VERIFY-437) and compare.h's order, and the sixteen of `semantics/` and `data/`, on their pins since VERIFY-212; and the families of `7`, as at x86-64 (since VERIFY-437) | `proofs-machdeps.yml`; `wp-cortex-m4` (`machdeps.yml`), weekly and when they change; `cortex-m4` (`proofs-cc.yml`) |
| RISC-V 32, bare metal | ILP32, little | the ten `core/` units, `saturating.h` and compare.h's order | `proofs-machdeps.yml` |
| RISC-V 64, bare metal | LP64, little | the ten `core/` units, `saturating.h` and compare.h's order | `proofs-machdeps.yml` |
| 32-bit Arm, Linux | ILP32, little | the ten `core/` units, `saturating.h` and compare.h's order | `proofs-machdeps.yml` |
| RISC-V 64, Linux | LP64, little | the ten `core/` units, `saturating.h` and compare.h's order | `proofs-machdeps.yml` |
| AArch64, Linux | LP64, little | the ten `core/` units, `saturating.h` and compare.h's order | `proofs-machdeps.yml` |
| PowerPC 32, Linux | ILP32, big | the ten `core/` units, `saturating.h` and compare.h's order | `proofs-machdeps.yml` |
| PowerPC 32 (Frama-C's `ppc_32`) | ILP32, big | the ten `core/` units, `saturating.h` and compare.h's order | `proofs-machdeps.yml` |
| x86-64, Windows (Frama-C's `msvc_x86_64`) | LLP64, little | the ten `core/` units, `saturating.h` and compare.h's order | `proofs-machdeps.yml`, and `memory.h` and `bits.h` again in `frama-c-win64` |
| SPARC LEON3, bare metal | ILP32, big, plain `char` signed | the ten `core/` units, `saturating.h` and compare.h's order (VERIFY-368) | `proofs-machdeps.yml` |
| TriCore TC39x, bare metal | ILP32, little, `long long` and `double` aligned at 4 | the ten `core/` units, `saturating.h` and compare.h's order (VERIFY-368) | `proofs-machdeps.yml` |
| x86, 32-bit (Frama-C's `gcc_x86_32`) | ILP32, little | `core/arena.h` only | `frama-c-arena-32` (`proofs-core.yml`) |
| MSP430X, small memory model (TI's GCC) | `int`, `size_t` and pointers of 16 bits, `long` of 32; little | the units below Tier 1, thirteen jobs: `checked.h`, `saturating.h` (since VERIFY-437), `bits.h`, `compare.h` and its order proof, `slice.h`, `lifetime.h`, `error.h`, `option.h`, `result.h`, `borrow.h`, `diag.h`, the hashmap | `wp-msp430` (`machdeps.yml`), weekly and when they change |

The eight models of `tools/machdeps/` are generated from the targets'
compilers and checked against them for drift (`machdeps.yml`), as are the
four of `tools/machdeps/more/`: LEON3, TriCore, and bare-metal AArch64 and
Cortex-R52, at which nothing is proved, their sizes and alignments being
RV64's and Cortex-M4's (VERIFY-366). At x86-64 and the first nine
models of `proofs-machdeps.yml`, not LEON3 and TriCore, Coq also proves 29 goals of
masks, shifts and counts that the provers leave, and 20 more at x86-64, the Cortex-M4
or the MSP430, where a job leaves them (`coq.yml`); and Eva runs the 30 programs of
`tools/eva/` (`eva.yml`), each result pinned.

Proofs by data model, as the author chose on 2026-11-23: a 16-bit model,
`int` and `size_t` of 16 bits as MSP430's, where `size_t` arithmetic
differs most from x86-64's, then every unit at one ILP32 model. At the
16-bit model, the units below Tier 1, as the author chose on 2026-12-06,
since Tier 1 refuses a `size_t` below 32 bits by design (five of the ten
`core/` units: `ptr.h`, `memory.h`,
`arena.h`, `pool.h`, `region.h`); Tier 1's units have ILP32 as their
smallest model. Done (VERIFY-191 to VERIFY-197): the model is MSP430X's
small memory model, generated from TI's GCC, and the units below Tier 1,
thirteen since VERIFY-437, are proved there, each goal but those x86-64 or ILP32 leaves too,
enforced since VERIFY-197 on the pins of the 16-bit class, weekly and when
what they read changes, not at each push. The proofs found one gap,
`diag_print`'s loop, whose proof at x86-64 rested on `size_t` and the
stream's fields having different types; `diag_print` reads the depth once
since VERIFY-195. Done too (VERIFY-198 to VERIFY-212): the ILP32 model is
Cortex-M4, as the author chose on 2026-12-06, where `proofs-machdeps.yml`
proves the `core/` units and `machdeps.yml`'s `wp-cortex-m4` the sixteen
units of `semantics/` and `data/`: each goal but those x86-64 leaves too
and one, which VERIFY-212 argues, enforced since VERIFY-212 on the pins of
the Cortex-M4 class, weekly and when what they read changes. They led to
one change in the library, `bitset_mask_of`'s shift count computed in 64
bits (VERIFY-201).

*Planned:* a model for PowerPC e200, generated from NXP's GCC as the twelve
are. Those for bare-metal AArch64, Cortex-R52, SPARC LEON3 and TriCore were
made by VERIFY-366.

## Waiting for a compiler

Some architectures can be checked only with a compiler that is
commercial, or free to use but downloaded behind a vendor's sign-in, which
a CI job cannot do. What holds them back is the toolchain, not Canon-C:
each is planned, and listed here with what holds it back and what would
let it in. This is the rule for every such architecture, those found so
far and those found later: one whose only C compilers are of this kind
goes in this table, not under "Not supported", which is for architectures
whose C implementation Canon-C cannot work with. When a compiler CI can
use appears, or the project has a licence and a runner for one, the entry
moves to the table its job then fills. The licence must not expire: a
trial's job would stop with it, and every later change to the library go
untested on that compiler.

A compiler is usable when CI can download it itself, its checksum pinned,
as the `msp430` job fetches TI's, `cortex-m` Arm's and `dspic` Microchip's, or build it from
sources in Ubuntu's archive, as `renesas` builds GCC for RH850 and RX,
and `powerpc` for PowerPC; a
free compiler with no emulator for its target is usable too, and its
target compiled only, as AVR is.

| architecture | its C compilers | what holds it back | what would let it in, and what it would check |
|--------------|-----------------|--------------------|-----------------------------------------------|
| NXP S12 (the HC12 and the HCS12), S12X and S12Z (16-bit, MagniV; Motorola's and Freescale's before) | NXP's CodeWarrior and Cosmic's, both commercial and for Windows | no free C compiler: GCC's 68HC11 and 68HC12 port, which covered HCS12, was declared obsolete in GCC 4.6 and removed; S12X and S12Z were never in GCC, and GNU binutils assembles S12Z with no compiler behind it | a licence for one of them, and a Windows runner. A 16-bit `int`; where `size_t` has 16 bits, Tier 0 only, as on AVR |
| Analog Devices SHARC+ addressing bytes (`-char-size-8`: ADSP-SC58x, ADSP-2158x) | Analog Devices' CrossCore Embedded Studio, commercial | no free C compiler: GCC has no SHARC port | a licence for it, and a runner it installs on. Its type sizes are not yet checked; the SHARC+ built for words is not supported (below) |

PowerPC e200 and TriCore left this table on 2026-11-23 (VERIFY-117).
NXP's `powerpc-eabivle-gcc` is GCC, under the GPL, and the patches it
carries for VLE are public, repackaged on GitHub: checked against NXP's
own source, its package for S32 Design Studio for Power 2017.R1's Update
2, and built from them and the projects' releases, e200 is under "Compiled for"
since VERIFY-283 (`tools/e200/README.md`).
For TriCore the author took the community port of GCC, tested since
VERIFY-308 (above); HighTec's and TASKING's compilers join it when one comes
with a licence that does not expire.

CompCert's `ppc-eabi-diab` waits for a compiler too, though its
architecture does not: PowerPC is tested with GCC, at Linux and on bare
metal, and with CompCert's `ppc-eabi` (above). It is CompCert configured to use Wind
River's Diab tools in place of GNU's: `dcc` to preprocess and to link,
`das` to assemble, `dar` to archive (CompCert 3.18's `configure`). Diab
is Wind River's commercial compiler, which CI cannot fetch or install
without a licence. What would let it in: a licence for Diab and a runner it
installs on. What it would check beyond `ppc-eabi`: Diab's preprocessor,
its C library's headers, and its assembler and linker with CompCert's
code; CompCert's code for PowerPC EABI is the same.

Vendors' compilers wait too where their architectures do not. Each
architecture below is tested here with GCC, Clang or CompCert; these
compilers, each with its own type sizes, extensions, preprocessor and
defects, are not, and they wait under the same rule: a licence that does
not expire, or a copy CI can fetch itself, its checksum pinned. Listed on
2026-12-06 at the author's request (VERIFY-193); none has been run here,
and what the table says of each is how it is had, not how Canon-C fares
with it.

| compiler | its vendor | its architectures among those here | what would let it in |
|----------|------------|------------------------------------|----------------------|
| IAR Embedded Workbench, and its build tools | IAR | Arm, RISC-V, RH850, RL78, MSP430 and AVR, among others; its functional-safety editions certified | a licence that does not expire; IAR's build tools for Linux would run on a GitHub runner |
| Arm Compiler for Embedded 6 (`armclang`), Keil MDK's compiler, and its FuSa edition, the one qualified for functional safety | Arm | Cortex-M, Cortex-R and Cortex-A | a licence that does not expire; whether a free edition is one CI can fetch is to be checked |
| Green Hills C/C++ (MULTI) | Green Hills Software | Arm, PowerPC, RH850 and TriCore, among others | a licence and a runner it installs on; sold through its sales team |
| TI's Arm Code Generation Tools (`tiarmclang`) | Texas Instruments | TI's Arm devices, Hercules' Cortex-R among them | free from TI: whether CI can fetch it as it fetches TI's MSP430 GCC is to be checked |
| CC-RX, CC-RH and CC-RL | Renesas | RX, RH850 and RL78 | a licence that does not expire, Renesas' free editions being limited; for RL78, whether CC-RL gives a 64-bit `double`, whose lack in GCC keeps RL78 out (below), is to be checked |
| MetaWare (`ccac`) | Synopsys | ARC | a licence and a runner it installs on |

HighTec's and TASKING's, for TriCore, are above; their free editions were
read for VERIFY-105 (the sources below): neither is a copy CI can fetch
under the rule.

## Not supported

None of Canon-C compiles on these: every header includes
`core/primitives/types.h`, which refuses them. A target where only part of
the library works is listed with its tier in the tables above. This is the
current design's limit, not a final one:
[issue #14](https://github.com/eclipse-canon-c/Canon-C/issues/14) records
what a subset for each kind of target would take (no 8-bit bytes, no
64-bit `double`, a 16-bit `size_t`), and it is revisited, as the README's
platform tiers say, "if and when a concrete user with a concrete 16-bit
target materializes".

| architecture | why |
|--------------|-----|
| TI C28x (C2000's classic core) and other processors with 16-bit bytes | the smallest addressable unit is 16 bits, so `uint8_t` cannot exist, and the C standard does not allow it to; Canon-C's `u8`, its byte views and its byte counts assume 8-bit bytes. Not supported by the current design: the semantic layer (contracts, scope, ownership, Error, Option, Result, Diag) compiles without `u8` and `i8`, the byte-based layers (arena, slice, memory, the 8-bit helpers) do not, so a subset is possible (issue #14). |
| TI C55x (the TMS320C55x DSPs) | 16-bit bytes, as on the C28x: TI's compiler makes `char` 16 bits, as `short` and `int` are, each of `sizeof` 1 ("C55x Byte Is 16 Bits"), so `uint8_t` cannot exist. And `long long` has 40 bits, so neither can `int64_t` or `uint64_t`; and `double` has 32 bits, IEEE single precision as `float` is (TI's compiler guide, SPRU281G, Table 5-1). A subset without `u8` and `i8` would lose `u64`, `i64` and `f64` too (issue #14). |
| MIL-STD-1750A (the US Air Force's sixteen-bit instruction set architecture) | word-addressed: its 16-bit logical addresses reach 65,536 words of 16 bits (the standard, 4.5.1), and GCC's port made the word its byte, `char` 16 bits (`BITS_PER_UNIT` and `CHAR_TYPE_SIZE` 16 in its `1750a.h`), so `uint8_t` cannot exist, as on the C28x. Its floating point is the standard's 32- and 48-bit formats, each a two's-complement mantissa and exponent, not IEEE 754 (4.1.5, 4.1.6), and the port's `double` is the 48-bit one (`DOUBLE_TYPE_SIZE` 48), so there is no 64-bit `double` either. GCC obsoleted the port in 3.1 and removed it in 3.3: 3.2.3 is its last release. |
| 8051 and STM8, for now | SDCC, their free compiler, has no 64-bit `double`; planned above, Tier 0 once `f64` is optional (issue #14) |
| Renesas RL78, for now | GCC 13.3's RL78 port has a 32-bit `double` and no option to change it: `rl78.h` fixes `DOUBLE_TYPE_SIZE` at 32, and the `-m64bit-doubles` that GCC's manual documents for RL78 is "unrecognized" (VERIFY-104). So `types.h` refuses it at its `f64` check, as it refuses 8051 and STM8. The toolchain builds from Ubuntu's source packages (`tools/renesas/build.sh rl78-elf`), and GDB's RL78 simulator carries a program's output and exit status; but in a scratch copy with only the `f64` check removed, nine tests do not link (newlib's `printf` alone is 64 KB of code, and RL78's 16-bit function pointers reach no further: "relocation truncated to fit: R_RL78_DIR16U"), files do not open under the simulator, and `log_test` does not end. Tier 0 once `f64` is optional, with that work to do (issue #14) |
| Renesas H8 (H8/300, H8/300H, H8S and H8SX), for now | GCC 13.3's H8 port has a 32-bit `double` and no option to change it: `h8300.h` fixes `DOUBLE_TYPE_SIZE` at 32, for every one of them, so that `types.h` would refuse it at its `f64` check, as it refuses the RL78 (read in GCC's source for VERIFY-448, not compiled). GCC 13.3's toolchain would build as the RX's does (`tools/renesas/build.sh h8300-elf`), and GDB has a simulator, for when `f64` is optional (issue #14) |
| Analog Devices SHARC before SHARC+ (ADSP-2106x to ADSP-2148x), and SHARC+ built with `-char-size-32` | word-addressed: `char` has 32 bits, as `short`, `int` and `long` do, each of `sizeof` 1, so `uint8_t` cannot exist, as on the C28x, nor `uint16_t`, so a subset would lose `u16` and `i16` too (issue #14). SHARC+ processors that address bytes (ADSP-SC58x and ADSP-2158x among them) do so by default, with `-char-size-8`, their `char` 8 bits: this row does not exclude them; they wait for a compiler (above). |

Sources for the compilers named here: [SDCC's
`double`](https://sourceforge.net/p/sdcc/feature-requests/351), [byte
accesses on the C28x](https://software-dl.ti.com/ccs/esd/documents/c2000_byte-accesses-with-the-c28x-cpu.html),
[TI's c29clang manual](https://software-dl.ti.com/codegen/docs/c29clang/compiler_tools_user_guide/compiler_manual/indexC29.html),
the SHARC compiler's sizes of types before SHARC+ ([its manual, Rev
1.5](https://www-cce.cldnet.analog.com/media/en/dsp-documentation/software-manuals/50_21k_cc_mn_rev_1.5.pdf),
"Data Type and Data Type Sizes") and its byte-addressing on SHARC+
([CrossCore Embedded Studio 2.9.0's
manual](https://www.analog.com/media/en/dsp-documentation/software-manuals/cces-sharccompiler-manual.pdf),
"Using Byte-Addressing"); for TI C55x, [TI's compiler
guide](https://ti.com/lit/pdf/spru281) (SPRU281G, section 5.4, "Data
Types", Table 5-1); for MIL-STD-1750A, [the standard's
text](https://www.mssl.ucl.ac.uk/swift/om/sw/mil-std-1750a.txt) (4.1.5,
4.1.6 and 4.5.1), [GCC 3.2.3's
`1750a.h`](https://raw.githubusercontent.com/gcc-mirror/gcc/releases/gcc-3.2.3/gcc/config/1750a/1750a.h)
and [GCC 3.1's list of obsolete
systems](https://gcc.gnu.org/gcc-3.1/changes.html); for TriCore, [HighTec's free entry
toolchain](https://free-entry-toolchain.hightec-rt.com/), [TASKING's free
VX-toolset](https://tasking.com/node/485) and [the community GCC
port](https://nomore201.github.io/tricore-gcc-toolchain); for PowerPC
e200, [the answer on NXP's forum that its VLE compiler is
GCC](https://community.nxp.com/t5/S32-Design-Studio/S32-Design-Studio-for-Power-Architecture-GCC-Compiler-license/td-p/1414546)
and [its VLE patches for GCC 4.9.4,
repackaged](https://github.com/fpoussin/gcc-powerpc-eabivle).
