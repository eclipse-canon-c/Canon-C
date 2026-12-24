# Copyright (C) 2026 Eclipse Canon-C contributors
# Copyright (c) 2024 - present Microsoft Corporation, what is ThreadX's
# SPDX-License-Identifier: MIT AND CC0-1.0
# AI Disclosure: This file was largely AI-generated; see NOTICE.md. The
# human contributor has reviewed it.
#
# ThreadX's cmake/cortex_r52.cmake, its Cortex-R52 port as it builds it by
# default, Arm code and the soft-float ABI: every Cortex-R52 has an FPU,
# which this leaves unused (VERIFY-341).
set(THREADX_ARCH "cortex_r52")
set(TX_R52_FLOAT_ABI "soft")
set(ARCH_FLAGS "-marm -mcpu=cortex-r52 -mfloat-abi=soft")
include(${CMAKE_CURRENT_LIST_DIR}/cortex-r.cmake)
