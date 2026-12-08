# CI map

What runs, on which pushes, where it lives, and where a new job goes. The
workflows are numbered in the order a newcomer should read them. GitHub's
Actions sidebar sorts by name, so the sidebar shows them in this order too.
This layout was set by VERIFY-050 (`docs/deviations.md`). Before it, almost
everything lived in one file, `cmake-multi-platform.yml`, which older records
cite.

| # | file | sidebar name | holds | fails the push? |
|---|------|--------------|-------|-----------------|
| 1 | `ci.yml` | 1 · Build & test | Build and test matrix (Linux, Windows MSVC and MinGW, Windows under Cygwin since VERIFY-126, FreeBSD since VERIFY-133 and on its 32-bit libraries since VERIFY-137, macOS on Apple silicon and, since VERIFY-123, Intel; Release, and Debug with sanitizers), i386, 32-bit Windows with MSVC since VERIFY-179, Valgrind, libFuzzer, the lifetime token under concurrency, lifetime-debug. Runs when `CMakeLists.txt`, the library's folders, `test/` or its own file change, and by hand (VERIFY-167) | yes |
| 2 | `platforms.yml` | 2 · Platforms | musl, Linux AArch64, C11 to C23, 32-bit Arm, big-endian s390x and 32-bit PowerPC (qemu; PowerPC since VERIFY-095 and 32-bit Arm since VERIFY-112, with `CANON_LIFETIME=debug` too), 32-bit Arm on GitHub's Arm processor too, armhf's tests run in its 32-bit state (VERIFY-189), armhf's tests built for Armv8-A's 32-bit state, under qemu's `max` CPU, with a control that an Armv7 core without the divider refuses them (VERIFY-202), 32-bit Arm with big-endian data (qemu, with GCC and glibc built from Ubuntu's source packages, VERIFY-121, `tools/armeb/`), embedded compile checks (Cortex-M, RISC-V, AVR tiers), code size and build cost by header (VERIFY-070), each function's complexity by Frama-C's Metrics, by header (VERIFY-081), the tests on Cortex-M0+, Cortex-M4 and since VERIFY-206 Cortex-M7 under QEMU, with newlib and picolibc, with Ubuntu's toolchain and the Arm GNU Toolchain's (VERIFY-089, `tools/cortexm/`), the tests on MSP430X under the GDB simulator, at a 16-bit `int`, with TI's GCC (VERIFY-096, `tools/msp430/`), the tests on bare-metal AArch64 under QEMU, compiled for Cortex-A78AE and Cortex-R82, with picolibc (VERIFY-099, `tools/aarch64/`), the tests on bare-metal Cortex-R5F and Cortex-R52 on QEMU's models, with picolibc (VERIFY-113, `tools/cortexr/`), the tests on bare-metal RISC-V 32 and 64 on QEMU's `virt` machine, with picolibc (VERIFY-211, `tools/riscv/`), the tests on Renesas RH850 and RX under GDB's simulators, with GCC and newlib built from Ubuntu's source packages (VERIFY-101, VERIFY-102, `tools/renesas/`), and on bare-metal 32-bit PowerPC under GDB's PowerPC simulator, with GCC and newlib built the same way (VERIFY-119, `tools/renesas/`), the tests on SPARC LEON3 under QEMU and on ERC32 under GDB's simulator, with GCC and newlib built the same way for `sparc-elf` (VERIFY-207, VERIFY-208, `tools/leon/`), the tests on MIPS, PIC32MX's M4K and Mongoose-V's R3000, under QEMU, with GCC and newlib built the same way for `mips-elf` (VERIFY-209, `tools/mips/`), the tests on ESP8266's Xtensa core, the LX106, under QEMU, with Ubuntu's own GCC and picolibc for it (VERIFY-210, `tools/xtensa/`), the tests on AVR's ATmega1284P under simavr, with Ubuntu 26.04's avr-gcc 14 and avr-libc 2.2 at `-mdouble=64`, on the `ubuntu-26.04` runner (VERIFY-213, `tools/avr/`), and the headers and tests compiled for ARC with GCC built the same way (VERIFY-106), and the platform tiers for dsPIC and PIC24's core with Microchip's XC-DSC, fetched from Microchip (VERIFY-107, `tools/dspic/`); finite math refused, with GCC and Clang (VERIFY-110, `tools/finite_math_check.py`); and the headers a build without a C library can use, `CANON_FREESTANDING`'s, compiled with GCC and Clang at x86-64 and i386, what each calls held to its pins, and `contract.h`'s stop run (VERIFY-177, VERIFY-178, `tools/freestanding/`). Runs when what 1 reads changes, or the scripts of `tools/` its jobs run, the actions it uses or its own file, and by hand (VERIFY-167) | yes; since VERIFY-070's third run, a header's size or tokens not as pinned (`tools/size/pins.txt`) fails the embedded job. Metrics: yes, since VERIFY-081's run 2: a function whose cyclomatic complexity is not as pinned (`tools/metrics/pins.txt`), or that is measured and not pinned, or pinned and not measured, fails the metrics job. Cortex-M: since VERIFY-089's run 2, with Ubuntu's toolchain, a test whose outcome is not its pin's (`tools/cortexm/pins.txt`) fails its leg; and since run 3 with the Arm GNU Toolchain's. MSP430 since VERIFY-097, VERIFY-096's run 1 report-only. AArch64 since VERIFY-099's run 1 (`tools/aarch64/pins.txt`), Renesas since VERIFY-101's, RX since VERIFY-102's (`tools/renesas/pins.txt`). dsPIC since VERIFY-108's (`tools/dspic/probe.pinned`). Freestanding from VERIFY-177's run 1: a header freestanding or refused, or a call, not as pinned (`tools/freestanding/pins.txt`), or `contract.h`'s stop not as expected, fails the job |
| 3 | `analysis.yml` | 3 · Static analysis & coverage | clang-tidy and Cppcheck, clang-tidy's CERT C checks on the library's code (VERIFY-077), GCC's `-fanalyzer`, MSVC's `/analyze` and Clang's `--analyze` (since VERIFY-156, VERIFY-157 and VERIFY-160), each finding pinned and argued (since VERIFY-159), MISRA C:2012, MC/DC and branch coverage, CompCert at x86-64 and, since VERIFY-114, at 32-bit Arm, AArch64, PowerPC 32, x86, RISC-V 64 and (compiled only) RISC-V 32 Linux (AArch64 also natively, on GitHub's arm64 runner, since VERIFY-150), since VERIFY-116 on bare-metal Arm (Cortex-A9, Cortex-R5F, Cortex-M7, ARM1176, and since VERIFY-203 Cortex-R52, its Armv7-R code), since VERIFY-119 on bare-metal 32-bit PowerPC (`ppc-eabi`), under GDB's simulator, and since VERIFY-121 on big-endian 32-bit Arm Linux (`armeb-linux`), under qemu-user, and since VERIFY-123 on macOS (`aarch64-macos`, `x86_64-macos`), natively, and since VERIFY-128 under Cygwin (`x86_64-cygwin`), natively, and since VERIFY-134 in FreeBSD (`x86_64-bsd`, and since VERIFY-138 `x86_32-bsd`), FreeBSD's own image under QEMU. Runs when what 1 reads changes, or `vmacros/coverage/` with `vmacros/vdrivers/result_verify.h`, which a coverage unit includes (VERIFY-169), `canary/`, `.clang-tidy`, the scripts of `tools/` its jobs run (those of `compcert-ppc` and `compcert-armeb` among them, which started nothing here before VERIFY-167), the actions it uses or its own file, and by hand (VERIFY-167) | static-analysis and coverage's threshold: yes; a CERT C finding in the library's code fails static-analysis (`tools/cert/cert_check.py`). MISRA: yes, since VERIFY-068's third run: a real finding not as pinned by file and rule (`tools/misra/pins.txt`, each line naming its record) fails the job, as does a canary not seen. CompCert: informational |
| 4 | `proofs-core.yml` | 4 · Proofs: core/ | Frama-C WP, one job per unit of core/ and core/primitives/, plus arena at 32-bit and memory/bits at LLP64, and `frama-c-compare-order`: compare.h's 24 comparators as total orders, through the driver `vmacros/vdrivers/compare_order_verify.h`, the comparators' calls inlined (VERIFY-084). Runs when core/, the drivers, its own file or the Frama-C setup change, and by hand (VERIFY-167) | yes, each job on its pins |
| 5 | `proofs-semantics.yml` | 5 · Proofs: semantics/ | WP for error, option, result, borrow, diag. Runs when semantics/, core/, the drivers, its own file or the Frama-C setup change, and by hand (VERIFY-167) | yes |
| 6 | `proofs-data.yml` | 6 · Proofs: data/ | WP for vec, deque, bitset, priority_queue, range, vec_range, vec_fmt, stringbuf, stack, array, hashmap. Runs when data/, semantics/, core/, the drivers, its own file, the other two proof workflows (whose pins three of its jobs read), `tools/record_coverage.py` or the Frama-C setup change, and by hand (VERIFY-167) | yes |
| 7 | `proofs-cc.yml` | 7 · Proofs: -CC | The macro-body contracts proved under `-CC` (VERIFY-025), per family, for the six families whose driver jobs above run under `-C` (slice, option, result, borrow, vec, deque). The units written since (vec_range, vec_fmt, stack, array, hashmap) are preprocessed with `-CC` in their own jobs in `proofs-data.yml`, so their macro-body contracts are proved there and they have no job here. Runs when the library's three proved folders, its drivers and pins, its own file, the Frama-C setup or the three proof workflows change, whose pins its report reads (VERIFY-169), and by hand | per family's gates |
| 8 | `records.yml` | 8 · Records | Record coverage (argument blocks against roll-calls), the machine models' pins checked against x86_64's (VERIFY-060, `tools/machdeps/check_pins.py`; since VERIFY-212 with the one goal at Cortex-M4 that x86_64 proves, against its record), the prover agreement's units checked against the proof jobs (VERIFY-065, `tools/agreement/agreement.py check`), Eva's programs checked against the units and the models (VERIFY-066, `tools/eva/eva.py check`), the misra job's pins checked against their records (VERIFY-068, `tools/misra/misra.py check`), the size pins checked (VERIFY-070, `tools/size/size.py check`), the metrics pins checked (VERIFY-081, `tools/metrics/metrics.py check`), MetAcsl's units checked against the proof units (VERIFY-086, `tools/metacsl/metacsl.py check`), the smoke tests' pins checked against the units (VERIFY-088, `tools/smoke/smoke.py check`), the Cortex-M pins checked against the tests (VERIFY-089, `tools/cortexm/cortexm.py check`), the MSP430 pins checked against the tests (VERIFY-096, `tools/msp430/msp430.py check`), the bare-metal AArch64 pins checked against the tests (VERIFY-099, `tools/aarch64/aarch64.py check`), the Cortex-R pins checked against the tests (VERIFY-113, `tools/cortexr/cortexr.py check`), the RISC-V pins checked against the tests (VERIFY-211, `tools/riscv/riscv.py check`), the Renesas pins checked against the tests (VERIFY-101, `tools/renesas/renesas.py check`), the SPARC pins checked against the tests (VERIFY-207, VERIFY-208, `tools/leon/leon.py check`), the MIPS pins checked against the tests (VERIFY-209, `tools/mips/mips.py check`), the Xtensa pins checked against the tests (VERIFY-210, `tools/xtensa/xtensa.py check`), the AVR pins checked against the tests (VERIFY-213, `tools/avr/avr.py check`), CBMC's harnesses checked against `bits.h`'s functions, one for each (VERIFY-214, `tools/cbmc/cbmc.py check`), the headers' names checked against the C library's, POSIX's and common platforms' (VERIFY-143, `tools/header_names.py`; it runs on any change to the library's folders too), every workflow's list checked against what its jobs read, and each probe's filter against what its steps name (VERIFY-168 to VERIFY-170, `tools/which_workflows.py check`), and the workflow-size guard. Runs when the records, a workflow, the tests' list in `CMakeLists.txt`, the library, `test/`, `canary/`, `vmacros/` or `tools/` change, on push and pull request alike (VERIFY-169), and by hand | yes |
| 9 | `probes.yml` | 9 · Probes | The closed experiments of VERIFY-039/040 (G4, G11, G13, G19, Count, Round 3), VERIFY-057's pointer probe (every unit with `-warn-invalid-pointer`, report-only; since VERIFY-080 it runs on any change to `core/`, `semantics/` or `data/`), VERIFY-060's char probe (arena with `char`'s signedness flipped at x86_64 and AArch64), VERIFY-066's Eva error probe (Frama-C 29's error on entering `arena_alloc`: small programs that reproduce it, and `arena.c` three ways, report-only), VERIFY-073's diag_push probe (`diag_push`'s new contract and frame-by-frame shift, applied to a copy of the checkout: frama-c-diag's WP command, each prover alone, and Eva's `diag.c` at the ten models, report-only; closed at VERIFY-170, `diag.h` having changed under its patch), and VERIFY-079's vec_range probe (`vec_int_extend_from_range` with its loop's annotations as they are and changed, or under another WP model, each applied to a copy of the checkout: WP on the function with the three provers together and with each alone, and its invariants as WP gives them to the provers, report-only; the job's eight slots run the steps its file `steps` names, so a new run of it needs no change here), and VERIFY-084's order probe (whether WP proves each of `compare.h`'s 24 comparators reflexive, antisymmetric and transitive, through functions that call it and assert the three, the calls inlined: with the three provers together and with each alone, at one model of each class of 11, and two controls, without the inlining and with false assertions; one job a part, and a report, report-only; closed at run 2, its parts skipping Frama-C's setup, since `frama-c-compare-order` proves the driver), and VERIFY-085's Aorai probe (WP on the programs Aorai instruments with `tools/aorai/`'s three call-order rules: on each case's `main`, and on every function of the three programs that keep them; one job a part, report-only; closed, its parts skipping Frama-C's setup, since `14 · Eva`'s job `aorai` checks the rules with Eva), and VERIFY-087's smoke-test probe (WP's smoke tests, which try to prove `\false` at each function's entry, after each call, at each loop and in code WP does not find reachable, on each of the 27 proof units: the smoke tests alone, and every goal of the unit with them; one job a unit, report-only; closed at run 3, its parts skipping Frama-C's setup), and VERIFY-184's hashmap frame probe (the four goals of `hashmap_insert`'s and `hashmap_remove`'s frames that `frama-c-hashmap` pins, as WP prints them, and the two functions' frames and loop invariants in a copy whose two loops state that `map->capacity` and `map->slots` keep their entry values; report-only; closed at VERIFY-187), and VERIFY-188's alignment probe (the accesses an architecture may require aligned, under QEMU's user mode at each target the CI emulates, on the x86-64 processor, and on GitHub's Arm processor, 64-bit and 32-bit; two jobs, one a runner; report-only), and VERIFY-199's Cortex-M4 gap probe (the two goals that `semantics/`'s and `data/`'s units prove at x86_64 and not at Cortex-M4, `bitset_mask_of`'s `\result != 0` and part 3 of `vec_int_extend_from_range`'s loop invariant 5: the goals WP gives at both models, and repairs in copies, each prover alone; two jobs, one a part; report-only; closed at its run 2, VERIFY-200, its mask repair applied by VERIFY-201). Each runs only when its own paths change | a probe's MISS fails it; the pointer probe fails only without a summary, the Eva error probe only if it cannot set up a variant, the diag_push probe only if its patch neither applies nor is found applied, or a step gives no data, the vec_range probe only if WP gives no summary or no report for the checkout as it is, or is stopped after an hour, the order probe only if a part's WP gives no summary or no report, or is stopped after 230 minutes, the Aorai probe only if a WP run gives no summary or no table, or is stopped at its limit, the smoke-test probe only if a run is stopped at its limit, Frama-C exits with an error, or the full run gives no summary, the hashmap frame probe only if a run gives no summary or no per-goal report, or is stopped after an hour, or its copy cannot be made, the alignment probe only if a build fails or a run does not finish, the Cortex-M4 gap probe only if a run gives no summary or no per-goal report, or is stopped after an hour, or a copy cannot be made |
| 9 | `f4-control.yml`, `vc-identity.yml` | 9 · Probes (manual): … | Two experiments run only by hand | n/a |
| 10 | `machdeps.yml` | 10 · Machine models | VERIFY-060's machine models for Arm, RISC-V and big-endian PowerPC: generated with Frama-C's make-machdep from the cross-compilers, compared with the committed copies in `tools/machdeps/`; what Frama-C sees at each, whether the core/ units parse, and whether GCC mode changes their code; since VERIFY-197 an eighth, MSP430X's small memory model (16-bit `int`, `size_t` and pointers) from TI's GCC, fetched as the `msp430` job of 2 fetches it; and the units below Tier 1 proved at that model, twelve jobs (VERIFY-192, VERIFY-194): core/'s (checked, bits, compare and its order proof, slice, lifetime), and error, option, result, borrow, diag and the hashmap's driver; and the sixteen units of semantics/ and data/ proved at Cortex-M4, the ILP32 model of '18's second part, sixteen jobs (VERIFY-198). Runs when its own paths change, or what those units read (core/, semantics/, data/ and their drivers), and weekly | the drift check: yes (since phase C), the MSP430 model's too. The proofs at that model: yes, on the 16-bit class's pins (since VERIFY-197). The proofs at Cortex-M4: yes, on the Cortex-M4 class's pins (since VERIFY-212). The reads: no |
| 11 | `proofs-machdeps.yml` | 11 · Proofs: machine models | VERIFY-060's proofs of the ten core/ units, and since VERIFY-084 of compare.h's comparators as total orders, at nine machine models besides x86_64: the seven of `tools/machdeps/` (Cortex-M4 with short enums, RV32 and RV64 bare metal, 32-bit Arm, RV64 and AArch64 Linux, big-endian 32-bit PowerPC Linux) and Frama-C's `ppc_32` and `msvc_x86_64`; 99 jobs, a matrix of model and unit, at most 30 at once, each on its class's pins (`tools/machdeps/pins/`). Runs when core/, the order driver, the models, its own file or the Frama-C setup change, and by hand | yes, each job on its pins (since phase C) |
| 12 | `coq.yml` | 12 · Coq: bits.h | VERIFY-061: bits.h's twelve residual goals, proved in Coq 8.18.0, installed into the Frama-C switch in the job. It replays the twelve proof scripts of `tools/coq/session`: each compiled by Coq as Why3 runs it, then `frama-c-bits`'s command with Coq added, in WP's batch mode, at x86_64 and the nine machine models. Runs when its own paths change, and by hand | yes: each script accepted, resting only on its own declarations, and 100 / 100 with Coq credited with twelve at each of the ten models |
| 13 | `prover-agreement.yml` | 13 · Prover agreement | VERIFY-064's measure, made a check by VERIFY-065: each unit a push can affect, proved once with each prover alone (`tools/agreement/`). The units are those that include a changed file, as the compiler lists them, and those whose pins changed: a unit's pin file, or the names its proof job pins, compared with the push's base as `tools/record_coverage.py` reads them (VERIFY-171); a change to the script, the workflow, the Frama-C setup, or a header no unit includes runs all 27. Three jobs per unit, at most 30 at once (about an hour and 18 runner-hours for all of them), then one job per unit and a total. Runs when core/, semantics/, data/, the drivers, `tools/agreement/`, the three proof workflows, `tools/record_coverage.py`, its own file or the Frama-C setup change, and by hand | yes, since VERIFY-065's third run: the goals no prover proves alone are the job's pinned names, and those one or two prove are the unit's pins, proofs over 30 s left out |
| 14 | `eva.yml` | 14 · Eva: programs that use Canon-C | VERIFY-066: one small program per verified unit (`tools/eva/programs/`), which includes the unit's file with its own flags and calls its functions as a user would. Each is compiled with GCC and run under ASan and UBSan, and analysed by Eva at the ten machine models of the proofs: whether the analysis reaches the end of `main`, the alarms, and the calls whose preconditions Eva finds invalid or cannot decide. One job per model, then a total, which uploads the properties the pins hold open to code scanning, category `eva`: the alarms from MdR's SARIF, the assertion and the preconditions from Report's table (VERIFY-082, `tools/eva/mdr.py`). The job `e-acsl` instruments each program with E-ACSL, compiles it and runs it, so that it checks its annotations as it runs (VERIFY-083, `tools/eva/eacsl.py`). The job `aorai` checks three of the library's call-order rules, written as automata for Frama-C's Aorai (`tools/aorai/`): Aorai instruments each program that uses them, and each written to keep or break one, and Eva says whether it keeps the rule; and each of those programs is compiled and run, and again with `CANON_LIFETIME_DEBUG` (VERIFY-085, `tools/aorai/aorai.py`). Runs when core/, semantics/, data/, the drivers, `tools/eva/`, `tools/aorai/`, the models, its own file or the Frama-C setup change, and by hand | yes, since VERIFY-066's third run: a program that does not reach its end, or is not as pinned (`tools/eva/pins/`), fails its model's job. Since VERIFY-082's run 3, a program without its SARIF, or an alarm without MdR's open result, fails the total job, and nothing is uploaded. Since VERIFY-083's run 2, a program whose E-ACSL result is not as pinned (`tools/eva/eacsl_pins.txt`) fails the `e-acsl` job. Since VERIFY-085's run 2, a case not as `tools/aorai/aorai.py`'s `CASES` says, or a program not as its `LIFETIME_DEBUG` says, fails the `aorai` job |
| 15 | `metacsl.yml` | 15 · MetAcsl: the library's rules across its functions | VERIFY-086: two of the library's cross-cutting rules, written as meta-properties for Frama-C's MetAcsl (`tools/metacsl/rules/`): `core/primitives/contract.h`'s handler is written by `contract_set_handler` alone (at each write of every other function; and kept by every other function, at its return), and only documented functions call the heap (at each call: `malloc`, `calloc`, `realloc` and `free` only from `mem_alloc` and `mem_free`; `mem_alloc`, `mem_free` and `mem_alloc_array_checked` only from `mem_alloc_array_checked`, `vec_int_alloc` and `vec_int_free`). MetAcsl writes each as a check at each such point, and WP proves the checks on each of the 27 proof units, at the unit's model, one job for each of core, semantics and data (`tools/metacsl/metacsl.py`). Each job installs MetAcsl 0.7 in the Frama-C setup's switch (`--no-depexts`; failing that, with the system's packages), and removes it at its end. Runs when core/, semantics/, data/, the drivers, `tools/metacsl/`, agreement.py, its own file or the Frama-C setup change, and by hand. The functions whose checks WP does not prove are pinned in `tools/metacsl/pins.txt`: each calls through a pointer its caller passed, but `vec_int_fill` in the vec unit, whose loop loses its annotations there (no `-CC`) | yes, since VERIFY-086's run 2: a function not proved and not pinned, or one pinned and proved, fails its part, as does a run that gives no table or is stopped; report-only in runs 1 to 1c |
| 16 | `smoke.yml` | 16 · Smoke tests | VERIFY-087's probe, made a check by VERIFY-088: WP's smoke tests on each unit a push can affect (`tools/smoke/`), chosen as 13 chooses its units by the files they include. WP adds a goal of `\false` at each function's entry, under its requires and each behavior's assumes, after each call, at each loop and in code it does not find reachable, and runs the unit with its proof job's options, every goal at 1 s and the smoke tests at 2 s. A smoke test a prover proves has failed: WP's hypotheses there contradict each other, and what it proves past them it proves of nothing. In each unit the failures must be its pins (`tools/smoke/pins/`), by name without the statement number and as many: the branches no execution reaches, and the nine calls of `memcmp` whose precondition WP compiles as false (`docs/verification.md`, "Past `memcmp`'s call"). One job a unit, the longest about 26 minutes; about 5 runner-hours when every unit runs | yes, since VERIFY-088's run 2: a unit whose failed smoke tests are not its pins, by name and count, or that has a smoke test with no result, fails its job, as does a run that is stopped, ends in an error or gives no report; report-only in run 1 |
| 17 | `readme.yml` | 17 · README examples | VERIFY-109: the README's examples, built (`tools/readme/examples.py`). Usage's `my_types.h` and `main.c`, as the README shows them, built with GCC and Clang at `-std=c99 -Wall -Wextra -Wpedantic -Werror` and run: it must print "first even: 8" and exit 0. Each example's "WITH Canon-C" block compiled in its scaffold, `tools/readme/*.c`, which gives what the block leaves to its program (the Option and Result types, the program's own names, a function for statements shown at file scope) and no header of Canon-C's, at `-O0` and `-O2` with both compilers; a diagnostic names the README's line. It runs on a change to the README, which 1 to 6 do not read, to the library's folders, or to `tools/readme/`, on push and pull request alike (VERIFY-169) | yes: a Usage that does not build, or does not print its line and exit 0, or a block that does not compile, or a block or scaffold without the other |
| 18 | `cbmc.yml` | 18 · CBMC | VERIFY-214: `core/primitives/bits.h`'s eighteen functions under CBMC 5.95.1, Ubuntu's, each against its full specification for every input (`tools/cbmc/`). A harness for each function, `tools/cbmc/bits.c`: its arguments nondeterministic, its contract's `requires` assumed, and what it computes asserted bit by bit, the whole of it where WP's contract gives a range (popcount, clz, ctz, ffs, fls). Each harness on GCC's builtins and on the fallback WP proves (`CANON_BITS_FORCE_FALLBACK`), with CBMC's checks of undefined behaviour; a false claim about `bits_clz` must fail on each. Runs when `bits.h`, `types.h`, `tools/cbmc/` or its own file change, on push and pull request alike, and by hand | yes: every harness verified, and the control refuted, on both paths |

## Reading results

Every proof job ends with a step, **Result annotation**, that posts its
summary as an annotation, for example:

    frama-c-stack: proved 5714 / 5783 (pin 5714 / 5783); unproved 69: inherited 69, own 0; 0 difference(s)

`misra` (its count, and since VERIFY-068 the count against its pins), `coverage` (the MC/DC total and each cover file's row), `compcert` (since VERIFY-144 one per configuration, and one for their preprocessing), `compcert-targets` (since VERIFY-149, at `aarch64-linux`, one more for the functions' preludes in ccomp's assembly, read by `.github/actions/compcert-prelude`, as at `aarch64-macos`), `compcert-bare`, `compcert-ppc`, `compcert-armeb`, `compcert-macos`, `compcert-cygwin` and `compcert-bsd` (since VERIFY-145, at `x86_64-bsd`, one more per configuration, and one for their preprocessing),
`embedded`, the AVR check and, since VERIFY-070, the code size and build cost (one notice per target, one for the build, and since its run 2 one for the pins) do the same. Annotations are on the run's
summary page and readable through the GitHub API, so a run can be scored
without opening logs. The full log and the uploaded `wp-*` artifacts are
still there for detail.

## Where a new thing goes

- **A new test file**: add a `canon_c_test(...)` entry in `CMakeLists.txt`.
  For a test that needs a second translation unit, list both files under
  `SRC`, and name the second `X_defs.c` beside `X_test.c` so that CompCert
  links it too. Every build job then runs it, and the embedded check
  compiles it, with no workflow edit; the `cortex-m` job runs it on
  Cortex-M under QEMU, and a test that cannot pass there needs its line
  in `tools/cortexm/pins.txt`, with the reason (VERIFY-089); the
  `msp430` job builds it at a 16-bit `int`, where a test that includes a
  Tier 1 header is not built, and one that does not pass needs its line in
  `tools/msp430/pins.txt` (VERIFY-097); the `aarch64` job runs it on
  bare-metal AArch64 under QEMU, where one that cannot pass needs its line
  in `tools/aarch64/pins.txt` (VERIFY-099), the `cortex-r` job on
  Cortex-R5F and Cortex-R52, in `tools/cortexr/pins.txt` (VERIFY-113),
  the `riscv` job on bare-metal RISC-V, in `tools/riscv/pins.txt`
  (VERIFY-211), and the `renesas` job on RH850 and RX under GDB's
  simulators, in `tools/renesas/pins.txt` (VERIFY-101, VERIFY-102), as
  does the `powerpc` job on bare-metal 32-bit PowerPC (VERIFY-119); the
  `leon`, `mips` and `xtensa` jobs, on SPARC, MIPS and ESP8266's LX106,
  in theirs (VERIFY-207 to VERIFY-210); and the `avr` job builds it for an
  ATmega1284P, at a 16-bit `size_t` as `msp430` does, and one that does
  not pass needs its line in `tools/avr/pins.txt` (VERIFY-213).
- **A new function in `core/primitives/bits.h`**: its harness in
  `tools/cbmc/bits.c`, `harness_<function>`, with its full specification;
  `8 · Records` fails until it has one, and `18 · CBMC` checks it
  (VERIFY-214).
  A test that
  includes from directories outside the library's, as
  `test/integrations/autosar/autosar_test.c` does (VERIFY-075), needs them
  on three more include paths: the embedded check's
  (`tools/embedded_compile_check.sh`), CompCert's and the static-analysis
  job's Cppcheck's (`analysis.yml`).
- **A newly verified unit**: a new job in the proof file of its layer
  (`proofs-core.yml`, `proofs-semantics.yml` or `proofs-data.yml`).
  `frama-c-stack` in `proofs-data.yml` is the shortest complete template:
  - report-only until two runs agree, then enforced;
  - the proved line and the unproved names pinned;
  - its own annotation.

  Give it a "Result annotation" step like the others. Give it an entry
  in `tools/agreement/agreement.py` (`UNITS` and `ORDER`), which
  `8 · Records` checks against its job, and its pin file in
  `tools/agreement/pins/` once `13 · Prover agreement` has posted its
  names, and a program in `tools/eva/programs/` with its entry in
  `tools/eva/eva.py` (`PROGRAMS`), which `8 · Records` also checks, and
  its pin file in `tools/smoke/pins/` (a comment alone until
  `16 · Smoke tests` has posted the smoke tests that fail), which it
  checks too.
  Add an MC/DC cover
  file (`vmacros/coverage/`, registered in `CMakeLists.txt` and run by the
  coverage job) when its conditions would otherwise land in a test file; a
  header with written-out bodies is measured in place and needs none. Either
  way, add a per-line debug step for it in the coverage job (VERIFY-055 left
  hashmap's out; VERIFY-056 added it).
- **A new public header**: `2 · Platforms`' `freestanding` job compiles
  it without a C library, and fails until `tools/freestanding/pins.txt`
  holds its line, `freestanding`, or `refused` with the header it is
  refused at and what its code calls; `freestanding.py measure` prints
  the line as measured (VERIFY-177).
- **A new platform or portability check**: a job in `platforms.yml`,
  with the scripts of `tools/` it runs in the workflow's `paths`, push's
  and pull_request's (VERIFY-167).
  Its Ubuntu packages go through `.github/actions/apt-install`, as
  `embedded`'s and `cortex-m`'s do (VERIFY-093): their files come from the
  Actions cache, or from Canonical's archive before Azure's mirror, each
  checked against Ubuntu's signed index; each list of packages with its
  own `cache-name`. A target whose only C compilers are commercial, or
  free but downloaded behind a vendor's sign-in, gets no job: it goes in
  `docs/architectures.md`'s "Waiting for a compiler", planned, with what
  holds it back and what would let it in (VERIFY-100). A free compiler CI
  can download itself, its checksum pinned, is usable, as TI's is for
  `msp430`; so is one CI builds from sources in Ubuntu's archive, as
  `renesas` builds GCC for RH850 and RX (VERIFY-101, VERIFY-102),
  `powerpc` for PowerPC (VERIFY-119), and `armeb` GCC and glibc for
  big-endian Arm Linux (VERIFY-121).
- **Something experimental**: a job in `probes.yml`, with its paths added to
  the `changes` job's filter. Workflows 1 to 6 start only on the files
  their jobs read (VERIFY-167; `probes.yml` left out since VERIFY-080,
  `smoke.yml` since VERIFY-088), so editing `probes.yml` starts 8 and 9
  alone, and in 9 every probe, since each watches it; editing `smoke.yml`
  starts 8 and 16 alone.
- **Any change**: `python3 tools/which_workflows.py --files FILE...` lists
  the workflows the push starts, then 13's units, 9's probes, 14's
  programs and 16's units that read the changed files. An annotation
  added inside a macro reaches the programs it marks as reading macro
  bodies (`-CC`): their Eva pins can change with it, as VERIFY-079's run 2
  found. A job that comes to read a file its workflow's `paths` do not
  name needs it named there, push's and pull_request's: each workflow
  starts only on the files its jobs read (VERIFY-167, VERIFY-169), and 8
  fails on a file its steps name, its scripts import at their top level,
  or its C files include, that the list leaves out (VERIFY-168,
  VERIFY-169). A file a script opens by a name it builds, or imports
  inside a function, 8 cannot see. A probe of 9 · Probes starts on its
  FILTERS entry, which holds what its steps name, not what they include
  (VERIFY-170).

Keep every workflow file under GitHub's **500 KB** limit (512,000 bytes). A
file over it does not run at all, and GitHub reports only "a workflow file
issue" (VERIFY-047: CI #1394). The `workflow-size` job in `records.yml` fails
at the limit and warns from 480 KB.

## Special cases, kept as they are

- `frama-c-arena-32` gates arena's 32-bit run on equality with the 64-bit
  residual set, and checks that its embedded copy of that set matches
  `frama-c-arena`'s. `frama-c-priority-queue` reads `frama-c-memory`'s pins
  at run time, and the `-CC` workflow reads each driver job's pins. All
  three read `proofs-core.yml`, `proofs-semantics.yml` and `proofs-data.yml`
  joined into one text.
- `frama-c-win64` proves two units at two machine models in each leg, and
  gates on equal unproved sets.
- `frama-c-vec` runs about an hour and a half, `frama-c-bitset` and
  `frama-c-stack` about an hour, and the others from under a minute to 45
  minutes (at 06718b0).

## Things that stay fixed

- Job names (`build`, `frama-c-vec`, `misra`, …) are what branch protection
  and the records cite. Moving a job between files does not change its
  name.
- Every Linux job runs on a pinned image, never `ubuntu-latest`:
  `ubuntu-24.04`, but `avr` on `ubuntu-26.04`, whose avr-gcc is the first
  of Ubuntu's with a 64-bit `double` (VERIFY-213; see the note in
  `ci.yml`).
- A job that leaves `ci.yml` no longer waits for `build`: `needs:` cannot
  cross workflow files.
