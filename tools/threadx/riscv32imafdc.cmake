# Copyright (C) 2026 Eclipse Canon-C contributors
# Copyright (c) 2024 - present Microsoft Corporation, what is ThreadX's
# SPDX-License-Identifier: MIT AND CC0-1.0
# AI Disclosure: This file was largely AI-generated; see NOTICE.md. The
# human contributor has reviewed it.
#
# ThreadX's cmake/riscv32_gnu.cmake, its RISC-V 32 port, for the core that
# file builds, rv32gc with an FPU and the ilp32d ABI, whose registers the
# port's trap frame then holds too. Named rv32imafdc, as Ubuntu's toolchain
# names it (VERIFY-326).
set(THREADX_ARCH "risc-v32")
set(ARCH_FLAGS "-march=rv32imafdc -mabi=ilp32d -mcmodel=medany")
include(${CMAKE_CURRENT_LIST_DIR}/riscv.cmake)
