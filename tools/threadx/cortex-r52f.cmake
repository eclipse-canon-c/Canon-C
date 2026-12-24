# Copyright (C) 2026 Eclipse Canon-C contributors
# Copyright (c) 2024 - present Microsoft Corporation, what is ThreadX's
# SPDX-License-Identifier: MIT AND CC0-1.0
# AI Disclosure: This file was largely AI-generated; see NOTICE.md. The
# human contributor has reviewed it.
#
# ThreadX's cmake/cortex_r52.cmake, its Cortex-R52 port, as that file builds
# it with TX_R52_FLOAT_ABI=hard and TX_R52_ENABLE_VFP=ON: FPv5-D16, hard
# float, and the FPU's registers kept for each thread that has called
# tx_thread_vfp_enable() (VERIFY-341). The port's CMakeLists.txt reads the
# two options, and defines TX_ENABLE_VFP_SUPPORT.
set(THREADX_ARCH "cortex_r52")
set(TX_R52_FLOAT_ABI "hard")
set(TX_R52_ENABLE_VFP ON CACHE BOOL "Build with lazy VFP context save/restore")
set(ARCH_FLAGS "-marm -mcpu=cortex-r52 -mfpu=fpv5-d16 -mfloat-abi=hard")
include(${CMAKE_CURRENT_LIST_DIR}/cortex-r.cmake)
