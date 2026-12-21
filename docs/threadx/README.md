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
`tools/threadx/`. VERIFY-320 measures that ThreadX in CI before any of
this guide's code is written (`20 · ThreadX`): its Linux port at x86_64 and
i386, what each service the adapter will wrap returns, and its Cortex-M4
port. The adapter, its tests against the kernel, this guide and its
examples, the Cortex-M4 port under QEMU and the board follow, a record
each.
