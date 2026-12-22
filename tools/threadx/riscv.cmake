# Copyright (C) 2026 Eclipse Canon-C contributors
# Copyright (c) 2024 - present Microsoft Corporation, what is ThreadX's
# SPDX-License-Identifier: MIT AND CC0-1.0
# AI Disclosure: This file was largely AI-generated; see NOTICE.md. The
# human contributor has reviewed it.
#
# riscv.cmake -- what riscv32imac.cmake, riscv32imafdc.cmake,
# riscv64imac.cmake and riscv64imafdc.cmake share, each including it once it
# has set THREADX_ARCH and ARCH_FLAGS, as ThreadX's cmake/riscv32_gnu.cmake
# and riscv64_gnu.cmake include riscv32-unknown-elf.cmake and
# riscv64-unknown-elf.cmake (VERIFY-326). It is those two for Ubuntu's
# toolchain: riscv64-unknown-elf-gcc at both widths, where ThreadX's 32-bit
# one is riscv32-unknown-elf-gcc, and its C library picolibc, whose headers
# GCC finds by picolibc.specs: the ports' tx_port.h includes <string.h>. As
# ThreadX's do, it writes the flags to CMake's cache, forced. Everything
# else is theirs, for a project in C and assembly, which ThreadX's is.
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR ${THREADX_ARCH})

set(THREADX_TOOLCHAIN "gnu")

set(CMAKE_C_COMPILER riscv64-unknown-elf-gcc)

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_C_FLAGS   "-g ${ARCH_FLAGS} --specs=picolibc.specs" CACHE INTERNAL "c compiler flags")
set(CMAKE_ASM_FLAGS "-g ${ARCH_FLAGS} -D__ASSEMBLER__" CACHE INTERNAL "asm compiler flags")
set(CMAKE_EXE_LINKER_FLAGS "-g ${ARCH_FLAGS}" CACHE INTERNAL "exe link flags")
