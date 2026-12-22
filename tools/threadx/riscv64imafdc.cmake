# Copyright (C) 2026 Eclipse Canon-C contributors
# Copyright (c) 2024 - present Microsoft Corporation, what is ThreadX's
# SPDX-License-Identifier: MIT AND CC0-1.0
# AI Disclosure: This file was largely AI-generated; see NOTICE.md. The
# human contributor has reviewed it.
#
# ThreadX's cmake/riscv64_gnu.cmake, its RISC-V 64 port, for the core that
# file builds, rv64gc with an FPU and the lp64d ABI, whose registers the
# port's trap frame then holds too. Named rv64imafdc: by the name rv64gc,
# Ubuntu's GCC does not find picolibc's library for it, which is where the
# toolchain's default is (VERIFY-326).
set(THREADX_ARCH "risc-v64")
set(ARCH_FLAGS "-march=rv64imafdc -mabi=lp64d -mcmodel=medany")
include(${CMAKE_CURRENT_LIST_DIR}/riscv.cmake)
