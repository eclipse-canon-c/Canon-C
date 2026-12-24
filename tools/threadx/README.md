# ThreadX: the kernel Canon-C's ThreadX work builds against

Canon-C's ThreadX integration ('92 on the to-do list; its guide is
`docs/threadx/README.md`) is built and tested against Eclipse ThreadX itself, at
one commit, pinned here (VERIFY-320):

| | |
|---|---|
| repository | https://github.com/eclipse-threadx/threadx (MIT) |
| release | v6.5.2.202603, the author's choice of 2026-12-21; its hotfix tag `v6.5.2.202603b_rel`, 2026-11-01 |
| commit | `b2868c3d2849aab95d04cedcf8885d3f81798c86` |
| manifest | `ca4eb48f1316f5224f7694f189e58af81525f2548adb2aac8353622b53d9acc2`, 9028 files |

`threadx.py fetch DEST` fetches that commit by its hash, so a tag moved
later changes nothing, checks it out, and checks the commit and the
manifest: a SHA-256 over one line for each file, sorted by path, of its
mode, the SHA-256 of its content as git stores it, and its path. The
content is read from git's objects, not from the checkout, which
`.gitattributes` changes for 195 files (`*.bat` and `*.sln`, CRLF), so the
manifest is the same wherever it is computed. `threadx.py manifest DIR`
computes it for a checkout, as it was computed here from a clone of the
tag, two ways (from git's objects, and from the checked-out files with
git's bytes for those 195), with the same result. `threadx.py tag` asks
the repository which commit the tag names now.

Nothing of ThreadX is run or built where this was written: CI measures
first. `20 · ThreadX` fetches and builds it: VERIFY-320's probe,
`tools/probes/verify-320/threadx_probe.py`, measured it; VERIFY-321's
`adapter.py` builds it and tests Canon-C's adapter,
`integrations/threadx/canon_threadx.h`, against it:

- `adapter.py linux x86_64|i386` builds ThreadX's Linux port as its CMake
  files do (`cmake/linux.cmake`, or `linux-i386.cmake`, the same at `-m32`),
  then `adapter_test.c` twice, as it is and under `CANON_NO_REQUIRE`, by GCC
  at Canon-C's warnings with `-Werror` and `-O2`, with ThreadX's include
  directories and definitions as the library's own compile has them; runs
  each, and compiles each with Clang;
- `adapter.py cortex-m CPU`, for each core of Canon-C's Cortex-M tests
  under QEMU (`tools/cortexm/cortexm.py`), builds ThreadX's port for it
  with the core's flags as `cortexm.py` has them: `cortex-m0plus.cmake`
  (the Cortex-M0 port), `cortex-m4f.cmake`, `cortex-m7f.cmake`,
  `cortex-m33f.cmake` and `cortex-m55f.cmake`, each ThreadX's own file for
  the port with the core's FPU, the last two with `TX_SINGLE_MODE_SECURE`,
  ThreadX wholly in the Secure state where those tests run. Then it builds
  `adapter_test.c` for the core, both ways, and links each as Canon-C's
  Cortex-M tests under QEMU are linked (`tools/cortexm/`: `startup.c`,
  `cortexm.ld` with the board's memory, newlib and its semihosting
  library), with `cortex_m.c`: what ThreadX's ports take from an
  application, `_tx_initialize_low_level` and the tick's `SysTick_Handler`,
  as ThreadX's examples for the ports give them, in C, built for the QEMU
  board's clock; `startup.c`'s vector table takes the port's
  `PendSV_Handler` and that `SysTick_Handler`. It runs each on the core's
  QEMU board, as `cortexm.py` runs Canon-C's tests there (VERIFY-323 for
  the M4, VERIFY-325 for the others). For `m4` it then links the same
  objects for the author's board, a NUCLEO-F446RE (VERIFY-324): its
  memory, flash at 0x08000000 and RAM at 0x20000000, given to
  `cortexm.ld`, and `cortex_m.c` built for its 16 MHz clock at reset;
  runs each on QEMU's `netduinoplus2`, an STM32F405
  with that memory at those addresses; and keeps them, with what each
  printed and `SHA256SUMS`, in `threadx_adapter_out/threadx-nucleo-f446re/`,
  which the job attaches to its run as the artifact `threadx-nucleo-f446re`;
- `adapter.py riscv CORE` builds ThreadX's port for 32-bit or 64-bit
  RISC-V, each without an FPU and with one, whose registers the port's
  frames then hold too (VERIFY-326): `rv32imac` and `rv64imac`, the cores
  of Canon-C's own tests on QEMU's `virt` machine (`tools/riscv/`), and
  `rv32imafdc` and `rv64imafdc`, those ThreadX's `cmake/riscv32_gnu.cmake`
  and `riscv64_gnu.cmake` build, `rv32gc` and `rv64gc`. Its toolchain files,
  `riscv32imac.cmake` and the three like it, with `riscv.cmake`, what they
  share, are ThreadX's for Ubuntu's `riscv64-unknown-elf-gcc`, which builds
  both widths, and picolibc. Then it builds `adapter_test.c` for the core,
  both ways, and links each as `riscv.py` links Canon-C's tests: picolibc's
  semihosting start file and library, and its linker script, its memory in
  the `virt` machine's RAM; with `riscv_virt.c` and `riscv_trap.S`, what
  ThreadX's RISC-V ports take from an application:
  `_tx_initialize_low_level`, the trap entry, and the tick, the machine
  timer's. A fault of a program goes to the start file's own handler, which
  prints the registers and ends the run with exit status 1. It runs each on
  the `virt` machine, by `tools/riscv/qemu.sh`;
- `adapter.py cortex-r CORE` builds ThreadX's port for the Cortex-R5 (`r5`,
  and `r5f` with its FPU) or the Cortex-R52 (`r52`, `r52f`), the two cores of
  Canon-C's own tests in `tools/cortexr/` (VERIFY-341). Its toolchain files,
  `cortex-r5.cmake` and the three like it, with `cortex-r.cmake`, what they
  share, are ThreadX's `cmake/cortex_r5.cmake` and `cortex_r52.cmake` for
  picolibc; those with the FPU have the port keep its registers,
  `TX_ENABLE_VFP_SUPPORT`, an option ThreadX's file for the R52 has too.
  Then it builds `adapter_test.c` for the core, both ways, and links each as
  `cortexr.py` links Canon-C's tests: picolibc's semihosting start file and
  library, and its linker script, the vectors at address 0; with
  `cortex_r.c` and `cortex_r_irq.S`, what ThreadX's Cortex-R ports take from
  an application: `_tx_initialize_low_level`, the interrupt entry, and the
  tick, the board timer's. An interrupt comes by the start file's own
  vector table, whose entry for it a program may define; a fault goes to
  its handlers, which print the registers and end the run with exit
  status 1. It runs each on QEMU's `versatilepb`, an Arm926 board that takes
  either core and has a timer and an interrupt controller: QEMU 8.2 has no
  board of its own for a Cortex-R52, and gives the Cortex-R5F of its
  `xlnx-zcu102` no interrupt controller.

- `adapter.py smp PORT` builds ThreadX for several cores, by its CMake files'
  option `THREADX_SMP`, four in each of its ports here (VERIFY-343).
  `linux-x86_64` and `linux-i386` are its Linux port, `ports_smp/linux`,
  through the toolchain files of `linux`; its cores are threads of Linux, and
  a thread of the application runs when one of them has it. `cortex-a9` is
  its Cortex-A9 port, `ports_smp/cortex_a9_smp`, through
  `cortex-a9-smp.cmake`, ThreadX's `cmake/cortex_a9.cmake` for picolibc by
  `cortex-r.cmake`, run on QEMU's `vexpress-a9` with four cores, each in a
  thread of the host's. Its programs are linked as those of `cortex-r`, in
  the board's memory, with `cortex_a9.c` and `cortex_a9_cores.S`, what the
  port takes from an application: the start of the four cores, the program's
  entry point, where core 0 goes to picolibc's start file and the others wait
  for it; `_tx_initialize_low_level`; the interrupt entry; the tick, core 0's
  private timer's; and `sendSGI`, the interrupt one core sends another. The
  test's threads are kept to core 0 there, by ThreadX's
  `tx_thread_smp_core_exclude()`, as they count on running one at a time;
  `smp_test.c`, built and run the same ways, has one on each core. ThreadX's
  directories are system ones on these legs, as its Linux port names a type
  twice, which C99 does not allow;
- `adapter.py windows PORT`, on Windows, builds ThreadX's Windows ports
  (VERIFY-345): `x64` is `ports/win64/vs_2022`, by ThreadX's
  `cmake/win64.cmake`; `x86` is `ports/win32/vs_2019`, by `win32.cmake`; and
  `smp-x64` is `ports_smp/win64/vs_2022`, four cores, by `win64.cmake` with
  `THREADX_SMP`. It asks `vswhere.exe` for the newest Visual C++, has that
  one's `vcvarsall.bat` set it up, and builds ThreadX by CMake and Ninja, as
  ThreadX's own scripts for Windows do. Then `adapter_test.c`, both ways, and
  the other programs, by `cl` at the options `CMakeLists.txt` gives Canon-C's
  own tests there, with ThreadX's directories as external ones, for the C
  library ThreadX's own build is for (`/MDd`, CMake's Debug, which it takes
  from the library's compile command); and `smp_test.c` on `smp-x64`. Unlike
  the other legs it goes on after something fails, and fails at its end, so
  that one run says all there is to say. Nothing of it can run where this was
  written, on Linux: there it was run on stand-ins, GCC for Windows, Wine and a
  small kernel, not ThreadX.

Each builds the test as C++17 too, both ways: the same file, compiled by
the C++ compiler of its GCC at the same warnings, without exceptions and
RTTI, linked by the C one, and run (VERIFY-336). ThreadX's directories are
system ones there, so that a warning of its headers in C++ is not this
repository's; `linux` compiles the test with `clang++` as well. On `windows`
Visual C++ builds it at `/std:c++17`.

Each builds the guide's examples too, `docs/threadx/examples/*.c`, as the
test is built, with contracts on, runs each and compares what it prints
with its `.out` file (VERIFY-322; under QEMU, VERIFY-323, VERIFY-326,
VERIFY-341 and VERIFY-343; on Windows, VERIFY-345); the legs under QEMU post
each program's size too, as `arm-none-eabi-size` and
`riscv64-unknown-elf-size` give it.

Each then builds `outside_test.c` five times, once for each place its check
can fail, and runs it (VERIFY-327): in a thread, before `tx_kernel_enter()`,
in `tx_application_define()`, in the tick's interrupt, and in a timer's
function. The first must exit 0, the thread at fault suspended and a second
thread, a timer and the interrupt seen to run on. The other four must stop:
`adapter.py` watches each for 2 seconds after its last line, the handler
turning the interrupts off, then ends it, and fails the leg if it printed
anything more or ended by itself. The tick's interrupt runs the program's
part by the linker's `--wrap`, so `cortex_m.c`, `riscv_virt.c`, `cortex_r.c`,
`cortex_a9.c` and ThreadX are as they are for the other programs. On `smp`
the handler takes ThreadX's lock as well, which stops the other cores where
they call ThreadX: a thread that calls it all the time, on a core of its own,
must stop too, and the thread that calls nothing must be seen to run on.
`smp cortex-a9` then builds the program that fails in a timer's function once
more with the lock left out, `-DWITHOUT_LOCK`, and must see every core run
on: that is what the lock is there for. On `windows` Microsoft's linker has no
`--wrap`: there the program's function has ThreadX's name,
`_tx_timer_interrupt`, which keeps the library's out, and ThreadX's own file is
compiled once more with that name made `__real__tx_timer_interrupt`, what
`--wrap` would call it (VERIFY-346). The thread that calls nothing of ThreadX's
gives its processor up in its loop there, as the threads of the ports for one
core do where they wait; and a program for one core that is still there after
20 seconds says how often each of the three has run and what ThreadX runs: with
an interrupt of its own beside the tick, and no such pause, it hung
(VERIFY-345). The program whose check fails before `tx_kernel_enter()` stops
there, on the ports for one core, at the port's critical section, not yet made,
and may end by an access violation in place of waiting: the leg takes either,
and says which. `cortex-m m4-basepri` (`cortex-m4f-basepri.cmake`) is the M4's
leg with ThreadX's port built to mask interrupts by priority,
`TX_PORT_USE_BASEPRI`, where the handler must turn them off by
`TX_PORT_BASEPRI`, not `TX_INT_DISABLE`; it has every program but the board's.

Each then compiles `adapter_test.c` once more with ThreadX's error checking
turned off, `TX_DISABLE_ERROR_CHECKING`, which `canon_threadx.h` must refuse
with its own `#error`; and has the static analyzers read `canon_threadx.h`
against the port's own headers, by `analysis.py` (VERIFY-332). `3 · Static
analysis & coverage` reads the library's other headers so, but not this one,
which needs ThreadX's. On every leg but `windows` that is MISRA C:2012 by
Cppcheck's addon: Cppcheck is given the leg's include directories, its
definitions and the macros its GCC predefines, and reads the header with
contracts on, under
`CANON_NO_REQUIRE` and under `CANON_LIFETIME_DEBUG`; it does so again on a
copy with a violation planted in each of the header's functions, and must
find every one. On `linux` it is also GCC's `-fanalyzer`,
`clang --analyze`, and clang-tidy, with the repository's `.clang-tidy` and
with its CERT C checks, on the test, both ways, on `outside_test.c` at each
of its places and on the examples. On `windows` it is Visual C++'s
`/analyze`, on the same programs, and on the test with a copy of the header
that writes through a null pointer, which it must find. A finding in the
header fails the leg.
What is found in the headers it includes, and in the programs' own code, is
printed and not counted.

**On the board**, `nucleo.py` (VERIFY-324), run by the author on Linux
with OpenOCD and the NUCLEO-F446RE on USB:

1. From the run of `20 · ThreadX` for the commit to test, download the
   artifact `threadx-nucleo-f446re` (the run's page, or `gh run download
   RUN --repo eclipse-canon-c/Canon-C --name threadx-nucleo-f446re --dir
   DIR`) and unpack it into a directory DIR.
2. `sudo apt install openocd` (0.12.0 on Ubuntu 24.04), and plug the board
   in.
3. `python3 tools/threadx/nucleo.py DIR`, from a checkout of the same
   commit.

It checks the eight files against `SHA256SUMS`, writes each program to the
board's flash by OpenOCD and runs it, its output by semihosting, and
compares what it prints with what it printed under QEMU's STM32F405 in CI.
Its report, a dozen lines and no path of the computer it ran on, is what
the author pastes; each program's whole output stays in DIR/board/. The
same script, `nucleo.py --qemu DIR`, runs the programs on QEMU's
`netduinoplus2` in place of the board, as the job does before it attaches
them.

`adapter_test.c` checks the header's mapping of each status, each wrapper
on ThreadX's own objects (each outcome without a wait and after a real
timeout, a wait aborted, an object deleted under a waiting thread), arenas
on byte pools, and, with contracts on, that a wrong call reaches the
application's hook and leaves its thread suspended for good; under
`CANON_NO_REQUIRE`, the `Error` each wrong call returns instead.
`smp_test.c`, for the legs of `smp`, checks what only several cores show:
threads that run at the same time, waits ended from another core, a mutex, a
queue and a byte pool shared by all the cores with nothing lost, and checks
that fail on one core and on every core at once.
