# Copyright (C) 2026 Eclipse Canon-C contributors
# Copyright (c) 2024 - present Microsoft Corporation, what is ThreadX's
# SPDX-License-Identifier: MIT AND CC0-1.0
# AI Disclosure: This file was largely AI-generated; see NOTICE.md. The
# human contributor has reviewed it.
#
# cortex-r.cmake -- what cortex-r5.cmake, cortex-r5f.cmake, cortex-r52.cmake
# and cortex-r52f.cmake share, and cortex-a9-smp.cmake too (VERIFY-343), each
# including it once it has set THREADX_ARCH and ARCH_FLAGS, as ThreadX's
# cmake/cortex_r5.cmake and cortex_r52.cmake include arm-none-eabi.cmake
# (VERIFY-341). It is that file for the C library of Canon-C's own tests on
# the Cortex-R cores (tools/cortexr/), picolibc, whose
# headers GCC finds by picolibc.specs, where ThreadX's takes newlib's
# nosys.specs. As ThreadX's does, it writes the flags to CMake's cache,
# forced. Everything else is ThreadX's, for a project in C and assembly,
# which ThreadX's is.
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR ${THREADX_ARCH})

set(THREADX_TOOLCHAIN "gnu")

set(CMAKE_C_COMPILER arm-none-eabi-gcc)

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_C_FLAGS   "${ARCH_FLAGS} --specs=picolibc.specs -fdata-sections -ffunction-sections -mlong-calls" CACHE INTERNAL "c compiler flags")
set(CMAKE_ASM_FLAGS "${ARCH_FLAGS} -x assembler-with-cpp" CACHE INTERNAL "asm compiler flags")
set(CMAKE_EXE_LINKER_FLAGS "${ARCH_FLAGS} -Wl,--gc-sections" CACHE INTERNAL "exe link flags")
