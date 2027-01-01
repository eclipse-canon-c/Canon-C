# Canon-C with Eclipse ThreadX

Canon-C can be used in an application built on Eclipse ThreadX. This page
says how, what `integrations/threadx/canon_threadx.h` adds for it, and what
neither it nor Canon-C does. The adapter is tested against ThreadX itself,
the release pinned in `tools/threadx/` (v6.5.2.202603, its tag
`v6.5.2.202603b_rel`), on ThreadX's Linux port at x86_64 and at i386, and
under QEMU on its ports for the Cortex-M0, M4, M7, M33 and M55, the cores
Canon-C's own tests run under QEMU, and for the Cortex-R5, the Cortex-R52
and 32-bit and 64-bit RISC-V, each without an FPU and with one. It is tested
too on ThreadX built for several cores: on its Linux port, and under QEMU on
its port for the Cortex-A9, with four cores (see "On several cores"); and on
ThreadX's Windows ports, with Visual C++ (see "On Windows"). For a
board, an STM32 NUCLEO-F446RE, CI builds the same programs and runs them
under QEMU's model of an STM32F405, and a script runs them on the board
(see "What CI checks"). Nothing here is certified or qualified.

## The adapter

`integrations/threadx/canon_threadx.h` is opt-in: no other Canon-C header
includes it. It needs on the include path the repository's root, its own
directory, and ThreadX's `common/inc` and port's `inc` (for `tx_api.h` and
`tx_port.h`), with the definitions the application builds ThreadX with,
those ThreadX's CMake target gives: `TX_INCLUDE_USER_DEFINE_FILE`, and the
port's. ThreadX's error checking must be on, its default: it is what returns
a status for a wrong call. A build that turns it off, with
`TX_DISABLE_ERROR_CHECKING`, on the command line or in the application's
`tx_user.h`, does not compile: the adapter's `#error` says so (the author's
choice of 2026-12-22, VERIFY-332). ThreadX's headers can be included like any
other: GCC, Clang,
`arm-none-eabi-gcc` and `riscv64-unknown-elf-gcc` give them no warning at
`-std=c99 -Wall -Wextra -Wpedantic` (VERIFY-320, VERIFY-326). Those of its
Linux port for several cores are the exception: they name one type twice,
which C11 allows and C99 does not, so give their directories as system ones,
`-isystem` (VERIFY-343).

It gives four things:

- **ThreadX's statuses as Canon-C's `Error`**, and a status that says a call
  was wrong as a failed contract.
- **Wrappers** for the services that wait or allocate, each returning an
  `Error`.
- **Arenas on byte pools**.
- **A contract handler** that stops the thread whose check failed, and no
  other; or everything, where a check fails outside any thread.

The application supplies one function, the hook a failed check calls:

```c
void canon_threadx_contract_failed(const char* file, int line, const char* func,
                                   const char* expr, const char* msg);
```

It records or reports the failure, and may put the system in its safe state
or reset it. If it returns, the thread that failed is suspended for good, or,
outside a thread, everything stops. A program that installs the adapter's
handler does not link without it.

The pieces, in the order a program puts them:

```c
/* in exactly one .c file */
#define CANON_CONTRACT_IMPL             /* defines the handler's pointer */
#include "canon_threadx.h"

void canon_threadx_contract_failed(const char* file, int line, const char* func,
                                   const char* expr, const char* msg)
{
    /* the application's: log it, or reset */
}

void tx_application_define(void* first_unused_memory)
{
    canon_threadx_init();               /* before any other Canon-C call */
    /* the application's pools, queues and threads */
}
```

A C++17 file can include the adapter too, as every header of Canon-C (the
README, "From C++"), and the hook can be written in either language: the
adapter's declaration gives it its C name in both (VERIFY-336). Two things
that C++ does not take are ThreadX's own. `TX_NULL` is a `void*`, which C++
converts to no other pointer: write `nullptr`. And ThreadX's services take
an object's name as a `CHAR*`, to which C++ converts no string literal:
define `TX_ENABLE_CONST_NAMES` in the application's `tx_user.h`, ThreadX's
own option, which makes every name a `const CHAR*`.

## Statuses

Each ThreadX service returns a `UINT` status. As the author chose on
2026-12-21 (VERIFY-321), the adapter reads it in one of two ways.

A status that says how a correct call came out is an `Error`.
`canon_threadx_error(status, wait)` gives it, for the services that wait
or allocate. ThreadX returns the same status when a call that did not wait
finds nothing and when a call that waited timed out, so the adapter reads
the wait it was given: `TX_NO_WAIT` gives the status's own `Error`, any
other wait `ERR_TIMEOUT`.

| status | from a correct call | without a wait | after a wait |
|--------|---------------------|----------------|--------------|
| `TX_SUCCESS` | done | `ERR_OK` | `ERR_OK` |
| `TX_SUSPEND_LIFTED` | a delayed suspension lifted | `ERR_OK` | `ERR_OK` |
| `TX_DELETED` | the object deleted while waited on | `ERR_INVALID_STATE` | `ERR_INVALID_STATE` |
| `TX_WAIT_ABORTED` | another thread ended the wait | `ERR_INVALID_STATE` | `ERR_INVALID_STATE` |
| `TX_NO_EVENTS` | the flags not set | `ERR_NOT_FOUND` | `ERR_TIMEOUT` |
| `TX_QUEUE_EMPTY` | nothing to receive | `ERR_EMPTY` | `ERR_TIMEOUT` |
| `TX_QUEUE_FULL` | no room to send | `ERR_CAPACITY_EXCEEDED` | `ERR_TIMEOUT` |
| `TX_NO_INSTANCE` | a semaphore at 0 | `ERR_EMPTY` | `ERR_TIMEOUT` |
| `TX_NO_MEMORY` | a pool without the memory | `ERR_OUT_OF_MEMORY` | `ERR_TIMEOUT` |
| `TX_NOT_AVAILABLE` | a mutex another thread owns | `ERR_INVALID_STATE` | `ERR_TIMEOUT` |
| `TX_CEILING_EXCEEDED` | a semaphore at its ceiling | `ERR_CAPACITY_EXCEEDED` | |
| `TX_FEATURE_NOT_ENABLED` | ThreadX built without the service | `ERR_NOT_SUPPORTED` | |

Any other status says the call itself was wrong: a pointer, a size, an
option, a priority, an object not created, a call made from where it may
not be. That is a failed contract, as a broken precondition of Canon-C's
own functions is: the adapter passes it to Canon-C's contract handler, the
status's name as the message. Under `CANON_NO_REQUIRE`, where Canon-C's
checks are off, it returns `canon_threadx_wrong_call_error(status)`
instead: `ERR_INVALID_ARG` for a wrong argument, `ERR_NOT_SUPPORTED`,
`ERR_UNKNOWN` for a value ThreadX does not define, and `ERR_INVALID_STATE`
for the rest, a call made in the wrong state or from the wrong place.

Read a status with the service that returned it: 0x10 is `TX_NO_MEMORY` from
an allocation and `TX_START_ERROR` from `tx_thread_create`, for an
auto-start other than `TX_AUTO_START` and `TX_DONT_START` (VERIFY-320
measured it). `canon_threadx_error()` is for the services that wait or
allocate, which never return `TX_START_ERROR`;
`canon_threadx_success(status)` for those whose one correct outcome is
`TX_SUCCESS`, creating and deleting among them, where any other status is a
wrong call:

```c
(void) canon_threadx_success(tx_queue_create(&queue, "values", TX_1_ULONG,
                                             queue_area, sizeof queue_area));
```

`tx_thread_resume`, which can return `TX_SUSPEND_LIFTED`, is not one of
them. `canon_threadx_status_name(status)` gives a status's name, and
`canon_threadx_is_outcome(status)` whether it is one of the table's.

## The wrappers

Each calls its ThreadX service and returns the `Error` of what it returned:
by `canon_threadx_error()` for those that wait or allocate, by
`canon_threadx_success()` for the rest.

| wrapper | service | |
|---------|---------|---|
| `canon_threadx_byte_allocate(pool, size, wait, &p)` | `tx_byte_allocate` | `p` the memory, or `NULL`; a size above `ULONG`'s range is a wrong call |
| `canon_threadx_byte_release(p)` | `tx_byte_release` | a block released twice is a wrong call |
| `canon_threadx_block_allocate(pool, wait, &p)` | `tx_block_allocate` | `p` the block, or `NULL` |
| `canon_threadx_block_release(p)` | `tx_block_release` | |
| `canon_threadx_queue_send(queue, &message, wait)` | `tx_queue_send` | the message copied in |
| `canon_threadx_queue_receive(queue, &message, wait)` | `tx_queue_receive` | the message copied out |
| `canon_threadx_semaphore_get(semaphore, wait)` | `tx_semaphore_get` | |
| `canon_threadx_semaphore_put(semaphore)` | `tx_semaphore_put` | |
| `canon_threadx_semaphore_ceiling_put(semaphore, ceiling)` | `tx_semaphore_ceiling_put` | `ERR_CAPACITY_EXCEEDED` at the ceiling |
| `canon_threadx_mutex_get(mutex, wait)` | `tx_mutex_get` | |
| `canon_threadx_mutex_put(mutex)` | `tx_mutex_put` | by a thread that does not own the mutex, a wrong call |
| `canon_threadx_event_flags_get(group, requested, option, &actual, wait)` | `tx_event_flags_get` | |
| `canon_threadx_event_flags_set(group, flags, option)` | `tx_event_flags_set` | |
| `canon_threadx_sleep(ticks)` | `tx_thread_sleep` | `ERR_INVALID_STATE` if another thread aborted it |

A wait is ThreadX's: `TX_NO_WAIT`, a number of ticks, or `TX_WAIT_FOREVER`.
The control blocks (`TX_BYTE_POOL`, `TX_QUEUE` and the rest) are the
application's, created and deleted by it: every function here borrows them
(`borrowed`, `core/ownership.h`). Memory a pool gives is the caller's
(`owned`) until it is released.

## Arenas on byte pools

`canon_threadx_arena_create(&arena, pool, n, wait)` takes one block of `n`
bytes from a byte pool and makes it an arena (`core/arena.h`): `ERR_OK` and
the arena ready, or the allocation's `Error` and the arena untouched.
`canon_threadx_arena_release(&arena)` gives the block back and empties the
arena; its allocations are no longer valid.

A byte pool keeps a header before each block, a pointer and an
`ALIGN_TYPE`, and an end block of the same size; each block's size is
rounded up to `ALIGN_TYPE`. `CANON_THREADX_POOL_BYTES(n)` is the size of a
fresh pool that gives one block of `n` bytes: `n` rounded up, and two
headers. VERIFY-320 measured the geometry on ThreadX itself: 16 bytes a
header at x86_64, where the Linux port's `ALIGN_TYPE` is 8 bytes, as the
RISC-V 64 port's is, and 8 at 32 bits, i386, Cortex-M and RISC-V 32, where
it is 4; `CANON_THREADX_POOL_BYTES(256)` is 288 and 272, and the test
checks, on every port it runs on, that such a pool gives an arena of 256
bytes and not a byte more (VERIFY-321). ThreadX refuses a pool of fewer than
`TX_BYTE_POOL_MIN`, 100 bytes. A block starts on `ALIGN_TYPE`'s alignment
from the pool's start, not on `max_align_t`'s; the arena aligns each of its
allocations itself.

```c
static TX_BYTE_POOL pool;
static ALIGN_TYPE pool_area[CANON_THREADX_POOL_BYTES(128) / sizeof(ALIGN_TYPE)];

Arena scratch;
if (canon_threadx_arena_create(&scratch, &pool, 128, TX_WAIT_FOREVER) == ERR_OK) {
    /* arena_alloc(&scratch, ...) */
    (void) canon_threadx_arena_release(&scratch);
}
```

## Failed contract checks

Canon-C checks its functions' preconditions at run time with `require()`
(`core/primitives/contract.h`) and calls a handler when one fails; the
adapter passes ThreadX's wrong calls to the same handler. The handler must
not return. By default it writes to `stderr` and calls `abort()`, which
would stop every thread. `canon_threadx_init()` installs
`canon_threadx_contract_handler` in its place. It calls the application's
`canon_threadx_contract_failed()`, with the file, line, function, expression
and message of the check, and then, if that returns, as the author chose on
2026-12-21 and 2026-12-22:

- **in a thread**, it suspends that thread, and again whenever it is
  resumed: it never returns to the code whose check failed. The other
  threads run on, and can see it suspended (`tx_thread_info_get`);
- **anywhere else**, it stops everything: ThreadX's interrupts off, and an
  endless loop. That is before `tx_kernel_enter()`, in
  `tx_application_define()`, in an interrupt handler, and in a timer's
  expiration function, which ThreadX's own timer thread runs. No thread is
  at fault there: the one an interrupt stopped did nothing wrong, and
  without the timer thread the others would run on with no timeout ever
  ending. A watchdog can then reset the system (VERIFY-327).

Points to keep in mind:

- **The usual mistake outside a thread is a call that waits.** Only a thread
  may wait: anywhere else ThreadX refuses any wait but `TX_NO_WAIT`, as
  `TX_WAIT_ERROR`, a wrong call.
- **The hook runs where the check failed**: in the thread, on its stack, or
  in the interrupt, the timer's function or start-up. There it must not
  wait, and what `tx_thread_identify()` names is not at fault.
  `tx_thread_sleep(0)` tells it which: it returns at once, `TX_SUCCESS` in a
  thread of the application and `TX_CALLER_ERROR` anywhere else. A check
  that fails in the hook calls the hook again: keep what it calls small.
- **A timer's function has little stack**: that of ThreadX's timer thread,
  `TX_TIMER_THREAD_STACK_SIZE`, 1024 bytes unless the application says more
  on the Cortex-M and RISC-V ports. A hook that prints with `printf` may not
  fit there. What each of Canon-C's functions needs is in
  [`../stack-use.md`](../stack-use.md).
- **Where everything stops, the hook is the last of the application to
  run**: what must be left safe, an output or a motor, it leaves so.
- **"Interrupts off" is ThreadX's**, by `tx_interrupt_control()`: on most
  ports, all the processor can mask. A Cortex-M port built to mask them by
  priority (`TX_PORT_USE_BASEPRI`) masks `TX_PORT_BASEPRI` and the less
  urgent; the more urgent run on, as they do through everything ThreadX does.
- **An interrupt handler that calls Canon-C must be one ThreadX knows of.**
  On a Cortex-M every one is. On a port whose handlers begin with
  `_tx_thread_context_save()`, RISC-V's among them, one that does not begin
  so looks like the thread it stopped.
- **A suspended thread keeps what it holds**: a mutex it owned, an arena's
  memory. A thread that waits for it waits its whole timeout, and for good
  with `TX_WAIT_FOREVER`.
- **Install the handler first**, in `tx_application_define()` or before
  `tx_kernel_enter()`: a check that fails before reaches the default
  handler. `contract_set_handler()` is not thread-safe; call
  `canon_threadx_init()` once, before the threads run
  (`docs/thread-safety.md`). On ThreadX's Linux port, any call to ThreadX
  before `tx_kernel_enter()` waits for good on a lock not yet made: there
  the handler stops so, after the hook, which must not call ThreadX either.
- **Canon-C's checks are on** unless `CANON_NO_REQUIRE` is defined, which
  `contract.h` keeps for builds whose formal proof covers every call site;
  the adapter's wrong calls then come back as `Error` values, and nothing
  stops the thread.

## On several cores

ThreadX has ports for several cores, its SMP ports, which its CMake files
build with `-DTHREADX_SMP=ON`: threads run at the same time, each on any core
that `tx_thread_smp_core_exclude()` does not keep it from. The adapter needs
nothing for them. Each service it calls takes ThreadX's own lock, and a
status says what it says on one core. Three things differ (VERIFY-343):

- **A check that fails in a thread** stops that thread, and those on the
  other cores run on, as on one core; but they run on at the same time. A
  thread that the hook wakes can look at the failed one before it is
  suspended, which comes after the hook: `failed_check.c` waits until it is.
- **A check that fails anywhere else** stops its own core as on one, ThreadX's
  interrupts off and an endless loop. For the others, as the author chose on
  2026-12-24, the handler also takes ThreadX's lock, the one each of its
  services takes, and never gives it back: another core stops at its next
  call to ThreadX, and the one that takes the tick at its next tick. A thread
  that makes no call runs on, and interrupt handlers still run on the other
  cores until they make one. (`tx_time_get()` is no call on several cores:
  there it is a macro that reads a variable.) What must stop at once on every
  core, the hook must stop.
- **The hook can be called on several cores at the same time**, for threads
  whose checks fail together. What it writes down, it must keep apart for
  each core (`tx_thread_smp_core_get()` says which it is on) or behind a lock
  that a hook may take.

Two habits of one core do not carry over, in the application's own code as in
its use of Canon-C: turning interrupts off, `tx_interrupt_control()`, stops
this core alone; and a more urgent thread that runs no longer means that a
less urgent one does not. A Canon-C object that two threads use needs a
ThreadX mutex, or one thread that owns it (`docs/thread-safety.md`).

## On Windows

ThreadX has ports for Windows, at x64 and x86, and at x64 for several cores:
simulators to develop and test on, as its Linux port is one. The adapter is
the same there, and so is all of the above. Built with Visual C++, a program
needs to know this much more (VERIFY-345):

- **ThreadX's directories as external ones**: `/external:I` for each, and
  `/external:W0`. `tx_port.h` includes `windows.h`. The adapter, and what of
  Canon-C it includes, gives no warning after it at `/W4` ("What CI checks"
  has the options), and uses none of the names `windows.h` makes macros of,
  `min` and `max` among them; define `NOMINMAX` if the application does.
- **The C library ThreadX was built for.** Its CMake files name no build type,
  and with Visual C++ CMake then builds for Debug, for the debug C library in
  DLLs (`/MDd`). `cl` on its own builds a program for the release one, linked
  in (`/MT`). Give both the same, by that option or by `CMAKE_BUILD_TYPE`:
  mixed, a program does not link at x86, and at x64 it has both libraries in
  it, of which the linker warns (`LNK4098`).
- **An interrupt is a thread of Windows'**, between
  `_tx_thread_context_save()` and `_tx_thread_context_restore()`: the tick
  is one, and an application makes its own so. A check that fails in one is
  outside any thread of ThreadX's, and stops everything. CI has it fail in the
  tick's: a test with an interrupt of its own besides hung on the x64 port for
  one core, before any check failed, and ran on the one for several cores
  (VERIFY-345).
- **Before `tx_kernel_enter()`** the ports for one core have not made the
  lock that stands for their interrupts, a critical section of Windows'. After
  the hook, the handler's first call to ThreadX waits for good on it, or ends
  the program by an access violation: either way nothing runs on. The port for
  several cores has a lock that needs no making.
- **The end of a program**: `exit()` ends it, called from a thread, once that
  thread has turned ThreadX's interrupts off
  (`tx_interrupt_control(TX_INT_DISABLE)`), as both examples do. The tick
  stops the thread that runs, for a moment, each time it comes; if the process
  ends in that moment, the port for several cores can leave the thread
  stopped, and the process with it.
- **`setvbuf(stdout, NULL, _IOLBF, 0)`**, usual elsewhere, ends the program
  there: Microsoft's C library takes no size below 2, and has no buffer by the
  line. The examples give it `BUFSIZ`, which every C library takes.

## Examples

`docs/threadx/examples/` holds two programs, built and run in CI on
ThreadX's Linux and Windows ports and, under QEMU, on its Cortex-M, Cortex-R
and RISC-V ports, and on the ports for several cores that CI builds, each
printing what its `.out` file beside it holds:

- **`producer_consumer.c`**: a producer and a consumer thread and a queue
  that holds two messages between them. The producer makes three batches of
  four values, each in an arena of 128 bytes on a byte pool sized for one,
  sends them, waiting while the queue is full, and gives the arena back; the
  consumer receives the twelve, then waits 10 ticks more, a wait that runs
  out:

  ```
  producer_consumer: 3 batches of 4 values, a queue of 2, an arena of 128 bytes a batch
  consumer: 12 values, sum 138; a wait of 10 ticks more: Operation timed out
  ```

- **`failed_check.c`**: a worker thread receives from a queue into `NULL`, a
  wrong call; the hook reports it and wakes a supervisor, the worker is
  suspended, and the supervisor finds it so:

  ```
  failed_check: a wrong call in one thread
  worker: receiving into NULL
  contract failed in canon_threadx_error: TX_PTR_ERROR
  supervisor: the worker is suspended, never back in its code; the supervisor runs on
  ```

## What Canon-C does not do

- **Change ThreadX.** It is built as its own CMake files build it, with its
  error checking on; nothing of it is patched.
- **Wrap every service.** The adapter wraps those that wait or allocate and
  their counterparts; for the others, read the status with
  `canon_threadx_success()` or `canon_threadx_error()`, as their outcomes
  are. ThreadX's modules, and FileX, NetX Duo and the other Eclipse ThreadX
  components, are not covered.
- **Certified MISRA C:2012 compliance.** CI reads the adapter with
  Cppcheck's addon, which knows a part of the rules, and finds nothing in it
  ("What CI checks"). A certified checker, and what the application itself
  must show, are the project's; ThreadX's own code is not assessed here.
- **No certification or qualification** for ISO 26262, IEC 61508 or any
  other standard; see `docs/verification.md` for what CI checks and what its
  proofs rest on.

## What CI checks

`20 · ThreadX` (`.github/workflows/threadx.yml`):

- **The pin.** Each job fetches ThreadX's pinned commit by its hash and
  checks it against the manifest of its 9028 files, a SHA-256 over each
  file's SHA-256 (`tools/threadx/threadx.py`).
- **C++.** Each job below builds the test as C++17 too, both ways, by its
  GCC's C++ compiler, on Windows by Visual C++, at the same warnings, links it
  as the C one and runs it: the same checks (VERIFY-336).
- **`adapter-linux`, at x86_64 and i386.** ThreadX's Linux port built as its
  CMake files build it, at i386 at `-m32` as ThreadX's own regression tests
  build it; `tools/threadx/adapter_test.c` built by GCC at `-std=c99 -Wall
  -Wextra -Wpedantic -Werror -O2`, as it is and under `CANON_NO_REQUIRE`,
  run against it, and compiled by Clang: 183 checks with contracts on and
  144 under `CANON_NO_REQUIRE` at x86_64, 184 and 145 at i386. They cover
  the mapping of every status, each wrapper's outcomes on ThreadX's own
  objects without a wait and after a real wait of 2 ticks, a wait another
  thread aborts, an object deleted under a waiting thread, arenas sized to
  the byte, and eight wrong calls, each reaching the hook once and leaving
  its thread suspended for good. The two examples built the same way and
  run (VERIFY-321, VERIFY-322).
- **`adapter-cortex-m`, a job a core.** ThreadX's port for each core of
  Canon-C's own Cortex-M tests under QEMU, built with Ubuntu's
  `arm-none-eabi-gcc` and the core's flags as those tests have them: the
  Cortex-M0 port for `m0plus`, soft float; the M4's, with the board's
  FPU, FPv4-SP; the M7's, FPv5-D16; the M33's and the M55's, their FPU
  and the M55's MVE, wholly in their Secure state, where those tests run
  (`TX_SINGLE_MODE_SECURE`). The test, both ways, and the examples built
  for it at the same warnings, linked as Canon-C's own Cortex-M tests under
  QEMU are, with their start-up code and linker script (`tools/cortexm/`)
  and newlib, and with `tools/threadx/cortex_m.c`, what ThreadX's ports
  take from an application: `_tx_initialize_low_level` and the tick's
  `SysTick_Handler`, which the start-up's vector table takes, with the
  port's `PendSV_Handler`. Each is run on the core's QEMU board
  (`microbit`, `mps2-an386`, `mps2-an500`, `mps2-an505`, `mps3-an547`):
  the test's 184 checks with contracts on and 145 under
  `CANON_NO_REQUIRE`, as at i386, and each example's `.out`. Each job
  posts each program's size too (VERIFY-323, VERIFY-325).
- **`adapter-riscv`, a job a core.** ThreadX's ports for 32-bit and 64-bit
  RISC-V, built with Ubuntu's `riscv64-unknown-elf-gcc` and picolibc, each
  for two cores: without an FPU, `rv32imac` and `rv64imac`, those of
  Canon-C's own RISC-V tests under QEMU; and with one, `rv32imafdc` and
  `rv64imafdc`, those ThreadX's own toolchain files build, where the port
  keeps the FPU's registers in its frames too. The test, both ways, and the
  examples built for each core at the same warnings, linked as Canon-C's own
  tests are (`tools/riscv/`), and with `tools/threadx/riscv_virt.c` and
  `riscv_trap.S`, what ThreadX's RISC-V ports take from an application:
  `_tx_initialize_low_level`, the trap entry, and the tick, from the machine
  timer. Each is run on QEMU's `virt` machine: at 32 bits the test's 184
  checks with contracts on and 145 under `CANON_NO_REQUIRE`, as at i386, at
  64 bits 183 and 144, as at x86_64, and each example's `.out`. Each job
  posts each program's size too (VERIFY-326).
- **`adapter-cortex-r`, a job a core.** ThreadX's ports for the Cortex-R5
  and the Cortex-R52, Arm code, built with Ubuntu's `arm-none-eabi-gcc` and
  picolibc, each without the FPU and with it: `r5` and `r5f`, VFPv3-D16;
  `r52` and `r52f`, FPv5-D16. The test, both ways, and the examples built for
  each core at the same warnings, Thumb code, linked as Canon-C's own tests
  on the two cores are (`tools/cortexr/`), and with
  `tools/threadx/cortex_r.c` and `cortex_r_irq.S`, what ThreadX's Cortex-R
  ports take from an application:
  `_tx_initialize_low_level`, the interrupt entry, and the tick, from the
  board's timer. A Cortex-R52 starts in Hyp mode, and goes on in Supervisor
  mode there, where the port's threads run. Each is run on QEMU's
  `versatilepb` board, which takes either core and has the timer and the
  interrupt controller that the machine of those tests has not: the test's
  184 checks with contracts on and 145 under `CANON_NO_REQUIRE`, as at
  i386, and each example's `.out`. With the FPU, ThreadX keeps its registers
  for those threads alone that call `tx_thread_vfp_enable()`; every thread
  of these programs does, by the linker, and an application's threads that
  use floating point must. Each job posts each program's size too
  (VERIFY-341).
- **`adapter-smp`, a job a port.** ThreadX built for several cores by its
  CMake files' own option, four cores in each: its Linux port, at x86_64 and
  i386, whose cores are threads of Linux; and its Cortex-A9 port, Arm code,
  without the FPU, on QEMU's `vexpress-a9` board, whose four cores each run
  in a thread of the host, at the same time. The Cortex-A9's programs are
  linked as those of `adapter-cortex-r` are, with
  `tools/threadx/cortex_a9.c` and `cortex_a9_cores.S`, what the port takes
  from an application: the four cores' start, `_tx_initialize_low_level`, the
  interrupt entry, the tick, from core 0's private timer, and `sendSGI`, by
  which one core interrupts another. The test, both ways, with all its
  threads kept to core 0, makes the checks it makes on one core: 183 and 144
  at x86_64, 184 and 145 at i386 and on the Cortex-A9. And
  `tools/threadx/smp_test.c`, both ways, has a thread on every core, all at
  the same time: waits that a thread on another core ends, a wait that runs
  out on each core at once, a mutex, a queue and a pool's arenas that the
  four share, with nothing lost or done twice, a check that fails on one core
  while the others run on, and one on each core at the same moment, the hook
  called on each for its own thread: 57 checks with contracts on and 46 under
  `CANON_NO_REQUIRE`. Both examples print their `.out` (VERIFY-343).
- **`adapter-windows`, a job a port.** ThreadX's Windows ports, on Windows:
  at x64, at x86, and at x64 for several cores, four of them (`smp-x64`),
  built as its CMake files build them (`cmake/win64.cmake`, `win32.cmake`), by
  Ninja and the newest Visual C++ of GitHub's runner. The test, both ways, and
  the examples built by it at the options of Canon-C's own tests there, `/W4
  /WX /O2` with `/wd4127`, `/wd4996`, `/wd4146` and `/wd4308`, ThreadX's
  directories external ones, for the C library of ThreadX's own build, the
  linker's warnings errors too (VERIFY-346): the test's 183 checks with
  contracts on and 144 under `CANON_NO_REQUIRE` at x64, as at x86_64, and 184
  and 145 at x86, as at i386; `smp_test.c`'s 57 and 46 at `smp-x64`; and each
  example's `.out` (VERIFY-345).
- **A check that fails outside a thread, in every one of these jobs.**
  `tools/threadx/outside_test.c`, built five times: its check fails in a
  thread, before `tx_kernel_enter()`, in `tx_application_define()`, in the
  tick's interrupt, or in a timer's function. In a thread, that thread is
  suspended, and another thread, a timer and the interrupt are seen to run
  on. In the other four the hook is called once and the interrupts are
  turned off, and the program, watched for 2 seconds, 200 ticks, more, runs
  nothing else (VERIFY-327). `adapter-cortex-m`'s `m4-basepri` runs all of
  this and the test on the M4's port built to mask interrupts by priority
  (`TX_PORT_USE_BASEPRI`), which ThreadX's own builds do not try. On several
  cores each witness has a core of its own, and there is a second thread,
  which calls ThreadX all the time: it stops, with the tick and the timer's
  function, and the thread that makes no call runs on. On the Cortex-A9 the
  same program with ThreadX's lock left out shows that all of them run on
  without it (VERIFY-343). On Windows the program whose check fails before
  `tx_kernel_enter()` may end by an access violation, as said above; the job
  says which it does.
- **ThreadX's error checking turned off, in every one of these jobs.** The
  test compiled once more with `TX_DISABLE_ERROR_CHECKING` must not compile,
  stopped by the adapter's own `#error` (VERIFY-332).
- **The static analyzers that read the library's other headers, on the
  adapter, in every one of these jobs**, against the port's own headers
  (`tools/threadx/analysis.py`, VERIFY-332). In `adapter-windows` that is
  Visual C++'s `/analyze`, through the test and the other programs; it must
  find the null pointer written through in a copy of the adapter. In the rest
  it is MISRA C:2012 by Cppcheck's addon: the adapter read as the job's GCC
  compiles it, with contracts on, under `CANON_NO_REQUIRE` and under
  `CANON_LIFETIME_DEBUG`, every rule the addon knows but two advisory ones the
  library deviates from, 15.5 (one exit a function) and 2.5 (macros nothing
  uses), MISRA-DEV-001 and MISRA-DEV-002 in `docs/deviations.md`. A finding
  fails the job, and so does a scan that misses one of the violations planted
  in a copy, one in each of the adapter's functions. `adapter-linux` has four
  more read it, through the test, `outside_test.c` and the examples: GCC's
  `-fanalyzer`, `clang --analyze`, and clang-tidy with the repository's checks
  and with those of CERT C.
- **The NUCLEO-F446RE's programs**, by the `m4` job. The same objects,
  linked for the board's memory (flash at 0x08000000, RAM at 0x20000000)
  with `cortex_m.c` built for its 16 MHz clock at reset; each run on QEMU's
  `netduinoplus2`, an STM32F405 with that memory at those addresses, where
  it prints what it printed on `mps2-an386`; then attached to the run as
  the artifact `threadx-nucleo-f446re`. `tools/threadx/nucleo.py` writes
  each to the board by OpenOCD and runs it, reading what it prints by
  semihosting; CI runs the same script on QEMU's STM32F405 (VERIFY-324).
- **VERIFY-320's measurements**, before any of the adapter was written:
  ThreadX's Linux port at both widths, what 107 calls of its services
  return, the byte pool's geometry, its Cortex-M4 port soft and hard float.

On the board itself, the author runs `nucleo.py`, as
`tools/threadx/README.md` says; VERIFY-324 records what it reports.
