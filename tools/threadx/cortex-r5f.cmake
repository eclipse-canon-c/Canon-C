# Copyright (C) 2026 Eclipse Canon-C contributors
# Copyright (c) 2024 - present Microsoft Corporation, what is ThreadX's
# SPDX-License-Identifier: MIT AND CC0-1.0
# AI Disclosure: This file was largely AI-generated; see NOTICE.md. The
# human contributor has reviewed it.
#
# ThreadX's cmake/cortex_r5.cmake, its Cortex-R5 port, with the FPU a
# Cortex-R5F has, VFPv3-D16, and hard float; and with TX_ENABLE_VFP_SUPPORT,
# by which the port keeps the FPU's registers of each thread that has called
# tx_thread_vfp_enable() (VERIFY-341).
set(THREADX_ARCH "cortex_r5")
set(ARCH_FLAGS "-marm -mcpu=cortex-r5 -mfpu=vfpv3-d16 -mfloat-abi=hard -DTX_ENABLE_VFP_SUPPORT")
include(${CMAKE_CURRENT_LIST_DIR}/cortex-r.cmake)
