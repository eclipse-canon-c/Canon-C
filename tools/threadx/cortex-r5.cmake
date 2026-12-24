# Copyright (C) 2026 Eclipse Canon-C contributors
# Copyright (c) 2024 - present Microsoft Corporation, what is ThreadX's
# SPDX-License-Identifier: MIT AND CC0-1.0
# AI Disclosure: This file was largely AI-generated; see NOTICE.md. The
# human contributor has reviewed it.
#
# ThreadX's cmake/cortex_r5.cmake, its Cortex-R5 port as it builds it, Arm
# code and soft float (VERIFY-341).
set(THREADX_ARCH "cortex_r5")
set(ARCH_FLAGS "-marm -mcpu=cortex-r5 -mfloat-abi=soft")
include(${CMAKE_CURRENT_LIST_DIR}/cortex-r.cmake)
