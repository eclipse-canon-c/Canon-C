# Canon-C at a glance

What is checked, on which targets, and how strongly, on one page. Every
line here sums up a fact kept elsewhere:
[`architectures.md`](architectures.md) for the targets,
[`verification.md`](verification.md) for the proofs and the other checks,
[`deviations.md`](deviations.md) for each change's record. Where this page
and those files differ, they are right and this page is wrong; please say
so in an issue. A record that changes a fact stated here updates this
page with it.

*Written for VERIFY-118, 2026-11-24; read whole against CI and brought up to
date by VERIFY-381, 2026-12-29.*

## The words used

- **Runs**: the test suite is built for the target and run on it, natively
  or on an emulator, by CI.
- **Builds**: the code compiles for the target; nothing runs there.
- **Proved**: Frama-C/WP proves that the library's functions meet their
  contracts and have no run-time error, with the target's type sizes.
- **Pinned**: a test that does not pass on a target is named, with the
  reason, and any other outcome fails the job. No failure is let through
  silently.
- **Informational**: the job's result blocks nothing; CompCert's jobs are
  so, by the terms of the project's permission to use CompCert
  ([`compcert-licensing.md`](compcert-licensing.md)).

## Targets

With GCC, Clang, MSVC, TinyCC or a vendor's compiler:

| family | target | compilers | the tests | proved at its type sizes |
|--------|--------|-----------|-----------|--------------------------|
| x86-64 | Linux (glibc), Linux (musl), Windows, Windows under Cygwin, FreeBSD, macOS (Intel) | GCC, Clang (on Windows too, since VERIFY-349), TinyCC (since VERIFY-263), MSVC, MinGW, Cygwin's GCC, FreeBSD's Clang, Apple Clang | run, all pass; also with sanitizers, Valgrind and fuzzing | every unit; at Windows' type sizes, `core/` |
| x86 | Linux, 32-bit; FreeBSD, on its 32-bit libraries; Windows, 32-bit (since VERIFY-179) | GCC; FreeBSD's Clang; MSVC | run, all pass; on Linux also with sanitizers (since VERIFY-348) | `core/arena.h` |
| AArch64 | Linux; macOS (Apple silicon); Windows (since VERIFY-265) | GCC, Clang; Apple Clang; MSVC | run, all pass | `core/` (Linux) |
| AArch64, bare metal | Cortex-A78AE, Cortex-R82 | GCC, picolibc | run, exceptions pinned | `core/`, at bare-metal RISC-V 64's, the same (VERIFY-366) |
| 32-bit Arm | Linux (Armv7-A; and Armv8-A's 32-bit state, under QEMU, since VERIFY-202) | GCC | run, all pass | `core/` |
| 32-bit Arm, ARM9 and ARM11 | Linux (armel; the ARM926EJ-S, Armv5TEJ, and the ARM1136JF-S, Armv6, under QEMU, since VERIFY-304) | GCC 13.3, glibc 2.39 (Ubuntu's armel packages) | run, all pass | — |
| 32-bit Arm, big-endian | Linux (Armv7-A, BE8) | GCC 13.3, glibc 2.39, built from Ubuntu's source packages | run, all pass | `core/` |
| Arm Cortex-R, bare metal | Cortex-R5F, Cortex-R52 | GCC, picolibc | run, exceptions pinned | R52: `core/`, at Cortex-M4's, the same (VERIFY-366) |
| Arm Cortex-M, bare metal | Cortex-M0+, Cortex-M4, Cortex-M7 (since VERIFY-206) | GCC 13.2 and 15.3, newlib, picolibc | run, exceptions pinned | every unit (Cortex-M4; `semantics/` and `data/` on their pins since VERIFY-212) |
| Arm Cortex-M, Armv8-M, bare metal | Cortex-M33, Cortex-M55 (since VERIFY-205; run since VERIFY-303) | GCC 13.2 and 15.3, newlib, picolibc | run, exceptions pinned | — |
| SPARC, bare metal | LEON3 (since VERIFY-207), ERC32 (since VERIFY-208) | GCC 13.3, newlib, built from Ubuntu's sources; at LEON3, Gaisler's BCC2 2.3.1 too, GCC 13.2.1 and newlib (since VERIFY-271) | run, exceptions pinned | `core/` at LEON3 (since VERIFY-368) |
| MIPS, bare metal | PIC32MX's M4K, Mongoose-V's R3000 (since VERIFY-209) | GCC 13.3, newlib, built from Ubuntu's sources | run, exceptions pinned | — |
| Xtensa, bare metal | ESP8266's LX106 (since VERIFY-210) | Ubuntu's GCC 13.2 and picolibc | run, exceptions pinned | — |
| MicroBlaze, big- and little-endian | Linux, on GCC's smallest MicroBlaze (since VERIFY-269) | GCC 13.3, glibc 2.39, built from Ubuntu's source packages | run, all pass | — |
| PowerPC 32, big-endian | Linux, on the PowerPC 750, the RAD750's core (since VERIFY-267) | GCC | run, all pass | `core/` |
| PowerPC 64, big- and little-endian | Linux (since VERIFY-264); big-endian also on the e5500, the RAD5545's core (since VERIFY-268) | GCC; for the e5500, GCC 13.3 and glibc 2.39 built for it from Ubuntu's sources | run, all pass | — |
| PowerPC 32, big-endian, bare metal | with its FPU and without | GCC 13.3, newlib | run, exceptions pinned | — |
| LoongArch64 | Linux, on QEMU's `la464` (since VERIFY-282) | GCC 13.3 | run, all pass | — |
| Qualcomm Hexagon | Linux, musl, under the toolchain's `qemu-hexagon` (since VERIFY-293) | Qualcomm's Clang 23.1.6 | run, enforced since VERIFY-296: the 63 tests at the four legs; VERIFY-293's to VERIFY-295's runs reported only | — |
| s390x, big-endian | Linux | GCC | run, all pass | — |
| RISC-V 32 and 64, bare metal | RV32IMAC and RV64IMAC (run since VERIFY-211) | GCC, picolibc; Gaisler's NCC 1.0.11 for NOEL-V too, GCC 10.2.0 and newlib (since VERIFY-277) | run, exceptions pinned | `core/` |
| MSP430X, 16-bit `int` | bare metal | TI's GCC, newlib | run where a 16-bit `size_t` allows (below Tier 1), every one that builds passes (`saturating_test` at the large model since VERIFY-314, at every build type) | the twelve units below Tier 1 (since VERIFY-197) |
| Renesas RH850 | bare metal, with and without its FPU | GCC 13.3, newlib | run, exceptions pinned | — |
| Renesas RX | bare metal, with its FPU, without it, big-endian data | GCC 13.3, newlib | run, exceptions pinned | — |
| AVR | bare metal, 16-bit `size_t`: ATmega328P; ATmega1284P (run since VERIFY-213) | avr-gcc 7; Ubuntu 26.04's avr-gcc 14 at `-mdouble=64`, avr-libc | build (Tier 0); run where a 16-bit `size_t` allows (below Tier 1), exceptions pinned | — |
| WebAssembly | `wasm32-wasi`, under Node.js's WASI (since VERIFY-266) | clang 18, wasi-libc | run, exceptions pinned | — |
| dsPIC33, PIC24 | bare metal, 16-bit `size_t` | Microchip's XC-DSC | build (Tier 0) | — |
| ARC | bare metal: EM, HS, ARC700 | GCC 13.3, newlib | build; at the EM and the HS, run on Synopsys's QEMU for ARC since VERIFY-305, held to its pins since VERIFY-307: 60 of 63 pass at each | — |
| TriCore | bare metal: TriCore 1.6.1 and 1.6.2, the AURIX TC2x's and TC3x's cores, on Ubuntu's QEMU (since VERIFY-308) | the community's GCC 13.4.1, newlib 4.2.0, built from their sources | run, held to its pins since VERIFY-310: 62 of 63 pass, `stopwatch_test` not built | `core/` (since VERIFY-368) |
| AArch64 with 32-bit pointers, `long` and `size_t` (arm64_32) | watchOS, the Apple Watch's ABI since Series 4 (since VERIFY-280) | Apple Clang, Xcode 26.6's, with its watchOS SDK | build (enforced since VERIFY-281) | — |
| PowerPC e200 with VLE | bare metal: the e200z0, the e200z4 (since VERIFY-283) | NXP's GCC 4.9.4, built from NXP's sources and patches, newlib 2.2 | build, enforced since VERIFY-287: every header and test at each target and level, but `random_test.c` at `-O2` in VLE, where NXP's compiler fails, as pinned (`tools/e200/compile.pinned`); reported only at VERIFY-283's to VERIFY-285's runs, 92, 222 and 229 | — |
| TI C6000 DSP | bare metal: the C66x, the C674x, the C64x+ (since VERIFY-288) | TI's `cl6x` 8.5.0.LTS, fetched from TI | build, enforced since VERIFY-290: every header and test at each target and level, and the probe as pinned; VERIFY-288's and VERIFY-289's runs reported only | — |
| TI C29x | bare metal: `-mcpu=c29.c0`, at the FPU settings f32, f64 and none (since VERIFY-291) | TI's `c29clang` 2.2.2.LTS, fetched from TI | build, enforced since VERIFY-292: every header and test at each target and level, but `lifetime_test.c`, whose debug ids' 8-byte atomic `c29clang` rejects under `-Werror`, as pinned; the probe as pinned; VERIFY-291's run 1 reported only | — |
| CHERI-RISC-V, pure-capability | CheriBSD's CheriABI: pointers and `uintptr_t` 128-bit capabilities (since VERIFY-297) | CHERI Clang, in Cambridge's CHERI SDK image | build, enforced since VERIFY-298: every header and test at each target and level, and the probe as pinned; VERIFY-297's run 1 reported only; VERIFY-298's run 2 red at four subtractions of addresses, which VERIFY-299 makes on `usize`; run in CheriBSD under QEMU-CHERI (`cheri-run`): VERIFY-301's run 2 reported only, 58 of 61 passing; enforced since VERIFY-302, the three others taught CheriABI's sizes | — |

With CompCert, the formally verified compiler (informational), 3.18 on
Linux and bare metal since VERIFY-147, at macOS since VERIFY-148, under
Cygwin since VERIFY-153 (with Coq pinned at 8.16.1 since VERIFY-154) and
at FreeBSD since VERIFY-155:

| target | the tests |
|--------|-----------|
| x86-64, x86, 32-bit Arm, AArch64, PowerPC 32 and RISC-V 64 Linux | run, 63 of 63 at each (at 32-bit Arm with two options, `architectures.md` says which and why), all but x86 under QEMU; AArch64 also on an Arm processor since VERIFY-150, as QEMU does not make every check a processor makes (VERIFY-149): there 62 of 63, pinned, one test stopping on a CompCert 3.18 bug, fixed upstream after the release, which QEMU lets through (VERIFY-151) |
| bare-metal Arm: Cortex-A9 (both floating-point ABIs), Cortex-R5F, Cortex-M7, ARM1176, with picolibc; and Cortex-R52, CompCert's Armv7-R code (since VERIFY-203) | run, 57 of 63 at each, pinned: the six use what picolibc on bare metal does not have, or its `<math.h>`, which CompCert cannot compile and which no header of the library includes |
| RISC-V 32, picolibc's headers | build, 56 of 63, pinned |
| bare-metal PowerPC 32 (`ppc-eabi`), with newlib | run, 58 of 63, pinned: the five use what newlib on bare metal or GDB's simulator does not have, or print `%ls` on big-endian data |
| big-endian 32-bit Arm Linux (`armeb-linux`), with glibc | run, 63 of 63 |
| macOS on Apple silicon and Intel (`aarch64-macos`, `x86_64-macos`) | run, 62 of 63 at Intel (with a header given to CompCert first, `architectures.md` says which and why), pinned: one test needs POSIX barriers, which macOS does not have; at Apple silicon, 42 of 63 under CompCert 3.18, pinned: 20 tests stop on a CompCert 3.18 bug, fixed upstream after the release (VERIFY-148, VERIFY-149) |
| Windows under Cygwin (`x86_64-cygwin`), with newlib | run, 63 of 63 (with a header given to CompCert first, `architectures.md` says which and why) |
| FreeBSD (`x86_64-bsd`), its own C library | run, 63 of 63 (with a header given to CompCert first, `architectures.md` says which and why) |
| FreeBSD at 32 bits (`x86_32-bsd`), on 64-bit FreeBSD's 32-bit libraries | run, 63 of 63 (with a header given to CompCert first, `architectures.md` says which and why) |

Every CompCert job builds the tests with the same three flags,
`CANON_NO_GNU_EXTENSIONS`, `CANON_CHECKED_FORCE_FALLBACK` and
`CANON_BITS_FORCE_FALLBACK`. At x86-64 Linux, `compcert` also builds them
with none of the three, with the first alone and with the other two alone,
since VERIFY-144: the configurations GitHub issue #9 names. At FreeBSD
(`x86_64-bsd`), `compcert-bsd` does the same since VERIFY-145: there the
flags change the code, FreeBSD's preprocessor being Clang. With the two
`FORCE_FALLBACK` flags all 63 tests compile and run; without them 23 do,
CompCert refusing the builtins the other 40 reach (held since
VERIFY-146).

In the GCC jobs on bare metal, each test runs at four levels of
optimization (`-O0`, `-O2`, `-O3`, `-Os`). Each pinned exception, and
why, is in the job's pins file or matrix, and in its record.

## The other checks

| check | how | where |
|-------|-----|-------|
| Proofs | Frama-C/WP with three provers (Alt-Ergo, Z3, CVC5), and Coq for the goals of `bits.h` they leave: 28 units of `core/`, `semantics/` and `data/`, over 99% of the proof obligations proved automatically, each one left named; and `algo/`'s nine modules since VERIFY-374, whose contracts state each answer and what each leaves in the array or the accumulator, the order that the sorts leave since VERIFY-388. Of `util/`'s 98 functions, 81 have a contract (VERIFY-390, VERIFY-406), proved but for a few goals, each argued (VERIFY-394) | `verification.md`, its first table and its roadmap, the last section |
| Bounded model checking | CBMC on `bits.h`'s eighteen functions (since VERIFY-214), `checked.h`'s thirty-five (since VERIFY-215, the five at `i64` since VERIFY-399), `saturating.h`'s thirty but its four 64-bit products, which no solver tried decides in minutes (since VERIFY-311), `compare.h`'s twenty-four (since VERIFY-216), `ptr.h`'s twenty-one (since VERIFY-217), `contract.h`'s three and `lifetime.h`'s ids (since VERIFY-218), `core/memory.h`'s twenty-seven on ranges of up to 16 bytes (since VERIFY-219), `core/arena.h`'s twenty-three for any arena (since VERIFY-220), `core/pool.h`'s twenty-one for any pool of up to 32 slots of up to 512 bytes (since VERIFY-221), `core/region.h`'s twelve for any Region (since VERIFY-222), `core/slice.h`'s forty-one on views of up to 16 bytes (since VERIFY-227, five of `cbytes_t`'s since VERIFY-400), and `core/ownership.h`'s eight for wrappers of `NULL` or of a pointer into an object (since VERIFY-228), each against what it computes, for every input, on GCC's builtins and the proved fallback, but six runs of `checked.h`'s wider multiplications no solver decides, one property of `ptr_diff`'s that CBMC reports false, set aside, and MSVC's x86 loop in `lifetime.h`, which no GCC build reaches; and beyond `core/`, `data/vec/vec.h`'s six functions whose goals WP leaves unproved, at `int`, against what `vec_impl.h` says each does, on vectors of up to 8 elements, an allocation's of any capacity, as built and under `CANON_NO_REQUIRE` (since VERIFY-259); and Option's six combinators at `int` and Result's five at `(int, VErr)` whose goals WP leaves unproved, each the check at a call through a callback, `\valid_function`, which WP 29 does not implement: each against what `option_defn.h` and `result_defn.h` say, its callback called exactly where the contract says, once, through the pointer given (since VERIFY-260); and `data/bitset.h`'s twelve functions whose goals WP leaves unproved, against what `bitset.h` says each does, on bitsets of up to 192 bits, `find_next` the least set bit above `prev`, as built and under `CANON_NO_REQUIRE` (since VERIFY-261); and the nine functions left in `data/` and `semantics/` whose goals WP leaves unproved: the hashmap's masks (`hm_home` alone since VERIFY-414), `array.h`'s `equal`, `as_bytes` and `as_cbytes`, `borrow.h`'s two equalities, `vec_fmt.h`'s callback formatter and the priority queue's `pq_cmp_`, each against what its header says; every function outside `core/` in which WP leaves a goal of its own is then checked by CBMC, `cc-vec_struct`'s, the vector's at a struct type, at `int`, the same macro body (since VERIFY-262); and so are vec.h's `as_bytes` and six of the priority queue's typed functions, at `int` (since VERIFY-369); and all of `algo/`'s functions, each one's whole result: the 21 generic ones on arrays of up to 5 elements, the longer sorts of 10 and 16 (since VERIFY-370), the 19 typed ones on slices of up to 4 ints (since VERIFY-374); and every function of the three containers that grow in the heap, `dynvec.h`, `smallvec.h` and `dynstring.h`, on small ones, each allocation succeeding or not (since VERIFY-387); and every function of `util/`, 98, on short texts, messages and files, whatever the C library, the system's clock and the heap answer (since VERIFY-389); and every function of `data/hashmap/`, sixteen, on any sound map of up to 4 slots, which element a call finds among it (since VERIFY-412); and the priority queue's order, for any comparator, on any queue of up to 7 elements (since VERIFY-416) | `verification.md`, `tools/cbmc/` |
| Model checking by a second tool | CPAchecker 4.3, by other methods than CBMC's, on CBMC's harnesses of `bits.h`'s eighteen functions: on the proved fallback all eighteen held true (since VERIFY-229, held since VERIFY-230, `bits_popcount`'s since VERIFY-231), on GCC's builtins eleven held true and the seven through `__builtin_clzll`, `__builtin_ctzll` and `__builtin_bswap16` to `64` set aside, FALSE where CBMC verifies them (measured since VERIFY-235, held since VERIFY-236); `checked.h`'s thirty-five: on its proved fallback thirty-one held true, the four 64-bit multiplications CBMC leaves undecided left out, undecided here too (measured since VERIFY-231, held since VERIFY-232, the five at `i64` since VERIFY-399), on the builtins thirty held true, five multiplications left out, undecided (VERIFY-235, VERIFY-236, VERIFY-399); `compare.h`'s twenty-four held true (measured since VERIFY-233, held since VERIFY-234); each unit's false claim held FALSE at its claim (VERIFY-237), `checked.h`'s also at `checked.h`'s own assertion, named first, a false report; under CPAchecker's own signed-overflow analysis, every harness but the undecided held free of signed overflow, and a control's overflow found at its line (measured since VERIFY-238, held since VERIFY-239); `ptr.h`'s twenty-one held true, both checks, `contract.h`'s three held true on `hosted` and two on `freestanding`, three overflow runs it leaves UNKNOWN left out, and `lifetime.h`'s one on `plain`, its control too since VERIFY-384 (measured since VERIFY-240, held since VERIFY-241); `lifetime.h`'s `c11` and `gnu` paths measured, where CPAchecker stops with an exception; the allocators' harnesses, `memory.h`'s to `ownership.h`'s, on CBMC's paths, measured (VERIFY-242): `arena.h`'s sixteen and `pool.h`'s seventeen on `release` held true, both checks, their controls FALSE at their claims, those CPAchecker leaves UNKNOWN left out, and beside their `debug` paths and `region.h`'s one without `lifetime.h`'s atomics, measured (VERIFY-243); `ownership.h`'s eight held true on both paths, both checks, and `arena.h`'s and `pool.h`'s on that path without atomics as on `release`; `slice.h`'s and `memory.h`'s measured under CPAchecker's predicate analysis too (VERIFY-244), told to handle `memcpy`; `region.h`'s held true under the signed-overflow analysis on its five paths without atomics, its claims measured, a job per path (VERIFY-245); `region.h`'s claims held there but those that reach 900 s or pass 600 s, `slice.h`'s and `memory.h`'s held under the predicate analysis but those that reach it, seven false reports set aside, and their signed-overflow checks held (VERIFY-247); side by side with CBMC's, unit by unit and path by path, what each checks and on which inputs, the same: of the 465 runs CBMC verifies on `core/`, 308 held true again and 395 free of signed overflow, the others left out or set aside, each with why (VERIFY-253, VERIFY-386, VERIFY-399, VERIFY-400); and `algo/`'s 40 functions, each held free of signed overflow, their claims measured and undecided (since VERIFY-373, VERIFY-377) | `verification.md`, `tools/cpachecker/` |
| No run-time error, by abstract interpretation | Frama-C's Eva, 30 programs, at x86-64 and nine other machine models | `verification.md`, `using-eva.md` |
| Rules across functions | Frama-C's Aorai (the order of calls) and MetAcsl (who may call what) | `verification.md` |
| Coverage | MC/DC of the proved paths, GCC 14; each file held to its pin since VERIFY-384 | `traceability.md`, which has a row for each header: its tests, coverage and proofs |
| Guidelines | MISRA C:2012 with Cppcheck's addon, every finding pinned and argued, the ThreadX adapter against ThreadX's own headers (since VERIFY-332); CERT C and CWE with clang-tidy; NASA's Power of Ten, assessed rule by rule (since VERIFY-249) | `misra-campaign.md`, `cert-cwe.md`, `power-of-ten.md` |
| What it costs | the code size of each header and, since VERIFY-425, the stack that its functions need, on Cortex-M0+, Cortex-M4 and RV32; each function's complexity and length (since VERIFY-081); every figure pinned | `code-size.md`, `stack-use.md`, `power-of-ten.md` |
| Compilers' analyzers | GCC's `-fanalyzer`, MSVC's `/analyze` and Clang's `--analyze` on every test; every finding in the repository pinned and argued, a new one failing the job | `verification.md`, `tools/analyzers/` |
| CodeQL | GitHub's analyzer on the library and its tests, the workflows and the scripts (since VERIFY-350); every finding in the repository pinned and argued, a new one failing the job (since VERIFY-353) | `verification.md`, `tools/codeql/` |
| Memory and undefined behaviour at run time | AddressSanitizer, UndefinedBehaviorSanitizer (each finding ends the test, since VERIFY-331), ThreadSanitizer, Valgrind, fuzzing | `verification.md` |
| C standards | written to C99; tested at C11, C17 and C23 too | `verification.md` |
| In an operating system | the adapter for Eclipse ThreadX and its two examples, against ThreadX itself (since VERIFY-321): on Linux, on Windows (since VERIFY-345), under QEMU on Cortex-M, Cortex-R and RISC-V, and on several cores (since VERIFY-343); the adapter for AUTOSAR Classic against stand-ins for its headers (since VERIFY-075) | `threadx/README.md`, `autosar-classic.md` |
| C++ | the headers in a C++ program, C++17 and later: the tests compiled as C++17, C++20 and C++23 and run, on Linux with GCC and Clang, and on Cortex-M under QEMU without the C++ runtime (since VERIFY-335), on macOS with Apple Clang and on Windows with MinGW (since VERIFY-336) and MSVC (since VERIFY-338). The proofs, MISRA and CompCert read C | `verification.md`; the README, "From C++" |
| Without a C library | every public header compiled freestanding (`CANON_FREESTANDING`), with GCC and Clang at x86-64 and i386: 77 of 88 compile, with no heap, and what each other needs of a C library is pinned | the README, "Freestanding"; `tools/freestanding/` |
| The README's examples | built and run as shown | `.github/workflows/README.md` |
| The headers' examples | the 303 blocks of code in their comments, built and run, what they say they give held (since VERIFY-387) | `tools/header_examples/examples.py` |

## How it stays honest

Every change is a record in `deviations.md`, written and committed
before CI runs it: what changes, what was measured beforehand, and what
CI is predicted to show, each prediction with what would prove it wrong.
After the run, each is scored as it fell, a miss as a miss, and the
record is closed. A target's exceptions are pinned, so that a new failure,
or a test that starts passing, is seen at once.

## What is missing

- **Automotive**: Infineon TriCore (AURIX): the tests built with the
  community port of GCC, from its sources, and run on QEMU at TriCore
  1.6.1 and 1.6.2 since VERIFY-308, held to their pins since VERIFY-310
  (`tools/tricore/README.md`); a commercial compiler for it waits for a
  licence that does not expire. NXP's
  PowerPC e200 with VLE is compiled for with NXP's GCC 4.9.4 since
  VERIFY-283, and the check enforced since VERIFY-287: every unit at
  each target and level, but `random_test.c` at `-O2` in VLE, where
  NXP's VLE back end fails, pinned as its compiler's. To get there,
  `checked.h` takes GCC's overflow builtins from GCC 5 and `diag.h` its
  pragma from GCC 7, which added them (VERIFY-284), and `diag.h`'s
  `diag_init` and `borrow_test.c` name a member where they wrote `{0}`,
  which GCC 4.9 warns of, and three tests pass pointer variables where
  it warned of an address compared with NULL in a macro's expansion
  (VERIFY-285) (`tools/e200/README.md`).
- **Proofs of `util/`'s other 17 functions**: those that allocate from the
  heap, and those that write to a stream or take a list of arguments, have no
  contract. CBMC checks them (VERIFY-389).
- **Proofs beyond `core/`** at the other models: `semantics/` and `data/` are
  proved at x86-64 and Cortex-M4 (on their pins there since VERIFY-212), and
  the units below Tier 1 at MSP430X's 16-bit model (since VERIFY-197), not at
  the other ten; `algo/` at x86-64 alone.
- **PowerPC e200's machine model**, for the proofs at its type sizes: planned,
  in `architectures.md`.
- **Commercial compilers** (TriCore's, Wind River's Diab, S12's, SHARC+'s):
  only with a licence that does not expire, since the library keeps
  growing and every change has to be re-checked.
- **Not supported**: targets whose bytes are not 8 bits (TI C28x and
  C55x, MIL-STD-1750A, SHARC addressing words); and those with no 64-bit
  `double` (8051, STM8, RL78) until `f64` is optional. `architectures.md`
  says why.
