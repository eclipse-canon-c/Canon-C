# Canon-C with Eclipse ThreadX

This directory will contain the integration guide for using Canon-C in
Eclipse ThreadX applications.

## Scope

This guide will cover ThreadX-specific usage patterns:

- Using Canon-C arenas alongside ThreadX byte pools
- Mapping Canon-C `Result<T, E>` to ThreadX status codes at API boundaries
- Annotating ThreadX handle lifetimes with Canon-C ownership macros
- Contract checking around ThreadX service calls
- Example applications demonstrating Canon-C + ThreadX patterns

## Status

In progress ('92 on the to-do list). The author chose, on 2026-12-21, the
board (an STM32 Nucleo with a Cortex-M4F), how its tests run (a script the
author runs, its output pasted back) and the release: ThreadX
v6.5.2.202603, pinned at the commit of its tag `v6.5.2.202603b_rel` by
`tools/threadx/`. VERIFY-320 measured that ThreadX in CI before any code
for it was written (`20 · ThreadX`): its Linux port at x86_64 and i386,
what each service the adapter wraps returns, and its Cortex-M4 port.

The adapter is `integrations/threadx/canon_threadx.h` (VERIFY-321), opt-in,
its header comment its documentation until this guide is written. As the
author chose on 2026-12-21:

- a status that says a call to ThreadX was wrong (a pointer, a size, an
  option, a call from where it may not be made) is a failed contract,
  passed to Canon-C's contract handler; under `CANON_NO_REQUIRE`, an
  `Error`;
- a status that says how a correct call came out is an `Error`, and
  `ERR_TIMEOUT` when the call waited and the wait ran out, since ThreadX
  returns the same status either way;
- the contract handler `canon_threadx_init()` installs calls the
  application's `canon_threadx_contract_failed()`, then suspends the
  thread whose check failed, for good, while the other threads run on.

It also wraps the services that wait or allocate, and puts Canon-C's arenas
on byte pools (`CANON_THREADX_POOL_BYTES(n)`, the pool that gives an arena
of `n` bytes). `tools/threadx/adapter_test.c` tests it against ThreadX's
Linux port at both widths, with contracts on and under `CANON_NO_REQUIRE`,
and compiles it for the Cortex-M4F. This guide and its examples, the
Cortex-M4 port under QEMU and the board follow, a record each.
