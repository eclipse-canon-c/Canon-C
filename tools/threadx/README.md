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
- `adapter.py cortex-m4` builds the library for the board's Cortex-M4F,
  hard float (`cortex-m4f.cmake`), then `adapter_test.c` for it, both
  ways, and links each as Canon-C's Cortex-M tests under QEMU are linked
  (`tools/cortexm/`: `startup.c`, `cortexm.ld`, newlib and its
  semihosting library), with `cortex_m4.c`: what ThreadX's port takes from
  an application, a vector table with the port's `PendSV_Handler` and the
  tick's `SysTick_Handler`, and `_tx_initialize_low_level`, as ThreadX's
  example for the port gives them, in C. It runs each on QEMU's
  `mps2-an386`, a Cortex-M4F, as `cortexm.py` runs Canon-C's tests there
  (VERIFY-323). The board's run is the next record.

Both build the guide's examples too, `docs/threadx/examples/*.c`, as the
test is built, with contracts on, run each and compare what it prints
with its `.out` file (VERIFY-322; under QEMU, VERIFY-323); `cortex-m4`
posts each program's size too, as `arm-none-eabi-size` gives it.

`adapter_test.c` checks the header's mapping of each status, each wrapper
on ThreadX's own objects (each outcome without a wait and after a real
timeout, a wait aborted, an object deleted under a waiting thread), arenas
on byte pools, and, with contracts on, that a wrong call reaches the
application's hook and leaves its thread suspended for good; under
`CANON_NO_REQUIRE`, the `Error` each wrong call returns instead.
