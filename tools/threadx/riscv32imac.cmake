# Copyright (C) 2026 Eclipse Canon-C contributors
# Copyright (c) 2024 - present Microsoft Corporation, what is ThreadX's
# SPDX-License-Identifier: MIT AND CC0-1.0
# AI Disclosure: This file was largely AI-generated; see NOTICE.md. The
# human contributor has reviewed it.
#
# ThreadX's cmake/riscv32_gnu.cmake, its RISC-V 32 port, for RV32IMAC, the
# core of Canon-C's rv32 tests on QEMU's virt machine (tools/riscv/): no
# FPU, and a trap frame without its registers. riscv32_gnu.cmake builds
# rv32gc, or, where SOFT_FLOAT is defined, rv32ima_zicsr. Zicsr is named, as
# GCC 13 does not take it as part of rv32imac and the port's assembly uses
# its instructions (VERIFY-326).
set(THREADX_ARCH "risc-v32")
set(ARCH_FLAGS "-march=rv32imac_zicsr -mabi=ilp32 -mcmodel=medany")
include(${CMAKE_CURRENT_LIST_DIR}/riscv.cmake)
