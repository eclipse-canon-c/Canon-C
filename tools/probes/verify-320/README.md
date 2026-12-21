# VERIFY-320's probe: ThreadX at the pin, measured before any adapter code

'92 on the to-do list is Canon-C's ThreadX integration: an adapter header
(ThreadX's status codes as Canon-C's Error, arenas on byte pools, a
contract handler, the ownership of ThreadX's handles), its guide and
examples, tested against the real kernel and on a real microcontroller,
the author's STM32 Nucleo with a Cortex-M4F. Before any of it is written,
this probe measures, in CI, the ThreadX it will be built against: the
release the author chose, v6.5.2.202603, at the commit of its tag
`v6.5.2.202603b_rel`, pinned by `tools/threadx/threadx.py`.

`threadx_probe.py` runs in `20 · ThreadX`'s jobs:

- **`probe-linux (x86_64)` and `probe-linux (i386)`**: the pin fetched and
  checked; ThreadX's Linux port built as its README and CMake files say
  (`cmake/linux.cmake`, its sample with `-DTHREADX_SAMPLE=ON`), at x86_64
  as that file builds it and at i386 with `linux-i386.cmake`, the same file
  at `-m32` as ThreadX's own regression tests build it; `sample_threadx`
  run for 10 s, its last report read; `tx_status.c` built against the
  library, with the library's own include directories and definitions as
  system headers and Canon-C's warnings, and run; `tx_api.h` compiled alone
  with Canon-C's warnings and those directories as `-I`, by GCC and Clang.
- **`probe-cortex-m4`**: the pin; the library built by Ubuntu's
  `arm-none-eabi-gcc`, through ThreadX's `cmake/cortex_m4.cmake` (no FPU
  flags: soft float) and through `cortex-m4f.cmake` (the same with
  `-mfloat-abi=hard -mfpu=fpv4-sp-d16`), each archive's objects, the float
  ABI each records and its size read; `tx_api.h` alone, hard float.

`tx_status.c` is the measurement the adapter rests on. Each of its 107
checks is a call made where its outcome is known from ThreadX's sources at
the pinned commit (`common/src/txe_*.c`, the checks the API runs with
error checking on, the default, and the services behind them), or a
number they determine: from initialization, where nothing may wait or
sleep; a byte pool's errors and its geometry (what a fresh pool of 4096
bytes reports available, the largest block it gives, where three blocks
land and what each costs, what a release gives back); a block pool's
blocks; a queue, a semaphore's ceiling, a mutex's owner, event flags, a
thread's creation errors, suspension, resumption, abort and deletion, a
timer and the tick. It prints each status got beside the one expected,
written from the sources before any run, and exits 0 only if all agree.
Expectations that differ by width are written for x86_64 (`ALIGN_TYPE` 8
bytes) and for 32 bits (`-m32`, and Cortex-M: 4 bytes).

Report-only: a job fails only if it cannot fetch the pin or build at all.
The file `steps` says whether the probe runs. Its predictions and their
scores are VERIFY-320's, in `docs/deviations.md`. Nothing of ThreadX was
built or run where this was written; `tx_status.c`'s own C was checked
there against a stub of the API written from `tx_api.h`, not against
ThreadX.
