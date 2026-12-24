# Copyright (C) 2026 Eclipse Canon-C contributors
# Copyright (c) 2024 - present Microsoft Corporation, what is ThreadX's
# SPDX-License-Identifier: MIT AND CC0-1.0
# AI Disclosure: This file was largely AI-generated; see NOTICE.md. The
# human contributor has reviewed it.
#
# ThreadX's cmake/cortex_a9.cmake, for its Cortex-A9 port for several cores,
# which adapter.py asks for by ThreadX's own option, -DTHREADX_SMP=ON: Arm
# code and soft float, for picolibc, by cortex-r.cmake, as the Cortex-R
# ports here (VERIFY-343).
set(THREADX_ARCH "cortex_a9")
set(ARCH_FLAGS "-marm -mcpu=cortex-a9 -mfloat-abi=soft")
include(${CMAKE_CURRENT_LIST_DIR}/cortex-r.cmake)
