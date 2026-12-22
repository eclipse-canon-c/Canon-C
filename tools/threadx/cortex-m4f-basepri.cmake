# Copyright (C) 2026 Eclipse Canon-C contributors
# Copyright (c) 2024 - present Microsoft Corporation, what is ThreadX's
# SPDX-License-Identifier: MIT AND CC0-1.0
# AI Disclosure: This file was largely AI-generated; see NOTICE.md. The
# human contributor has reviewed it.
#
# cortex-m4f.cmake with ThreadX's Cortex-M4 port built to mask interrupts
# by priority, as its tx_port.h offers: TX_PORT_USE_BASEPRI, for the C and
# the assembly, and TX_PORT_BASEPRI, the most urgent priority it masks,
# here 0x40, SysTick's in cortex_m.c, which calls ThreadX; an interrupt
# more urgent than that is never held up by ThreadX (VERIFY-327). ThreadX's
# own builds do not use it.
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR cortex-m4)

set(THREADX_ARCH "cortex_m4")
set(THREADX_TOOLCHAIN "gnu")

set(MCPU_FLAGS "-mthumb -mcpu=cortex-m4")
set(VFP_FLAGS "-mfloat-abi=hard -mfpu=fpv4-sp-d16")
set(SPEC_FLAGS "--specs=nosys.specs")
set(PORT_FLAGS "-DTX_PORT_USE_BASEPRI -DTX_PORT_BASEPRI=0x40")

set(CMAKE_C_COMPILER arm-none-eabi-gcc)

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_C_FLAGS   "${MCPU_FLAGS} ${VFP_FLAGS} ${PORT_FLAGS} ${SPEC_FLAGS} -fdata-sections -ffunction-sections -mlong-calls" CACHE INTERNAL "c compiler flags")
set(CMAKE_ASM_FLAGS "${MCPU_FLAGS} ${VFP_FLAGS} ${PORT_FLAGS} -x assembler-with-cpp" CACHE INTERNAL "asm compiler flags")
set(CMAKE_EXE_LINKER_FLAGS "${MCPU_FLAGS} -Wl,--gc-sections" CACHE INTERNAL "exe link flags")
