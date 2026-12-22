# Copyright (C) 2026 Eclipse Canon-C contributors
# Copyright (c) 2024 - present Microsoft Corporation, what is ThreadX's
# SPDX-License-Identifier: MIT AND CC0-1.0
# AI Disclosure: This file was largely AI-generated; see NOTICE.md. The
# human contributor has reviewed it.
#
# ThreadX's cmake/riscv64_gnu.cmake, its RISC-V 64 port, for RV64IMAC, the
# core of Canon-C's rv64 tests on QEMU's virt machine (tools/riscv/): no
# FPU, and a trap frame without its registers, where riscv64_gnu.cmake
# builds rv64gc. Zicsr is named, as the port's tx_port.h requires
# (VERIFY-326).
set(THREADX_ARCH "risc-v64")
set(ARCH_FLAGS "-march=rv64imac_zicsr -mabi=lp64 -mcmodel=medany")
include(${CMAKE_CURRENT_LIST_DIR}/riscv.cmake)
